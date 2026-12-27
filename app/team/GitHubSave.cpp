#include "team/GitHubSave.h"

#include <QRegularExpression>
#include <QStringList>
#include <QTemporaryFile>

#include <algorithm>
#include <memory>
#include <utility>

#include "project/ProjectFolder.h"
#include "project/ZipArchive.h"

namespace colorizing::app {

namespace {

// What one push needs between its requests.
struct SaveRun {
    GitHubClient* client = nullptr;
    QString repository;
    QString branch;
    std::map<QString, QByteArray> files;
    GitAuthor author;
    QString message;
    QByteArray basedOn;
    QByteArray head;
    std::function<void(GitHubSaveResult)> done;

    void fail(const QString& error)
    {
        GitHubSaveResult result;
        result.error = error;
        result.branch = branch;
        result.headHex = head;
        done(std::move(result));
    }
};

void push(const std::shared_ptr<SaveRun>& run,
          const QByteArray& head,
          const std::map<QString, QByteArray>& remote,
          const QByteArray& headTree)
{
    // A clone is an unpacked project, so it ignores project files as one does. A .gitignore the
    // repository has stays as it is.
    const QString gitignore = QStringLiteral(".gitignore");
    if (!remote.count(gitignore)) {
        run->files[gitignore] = QByteArray::fromStdString(project::ignoringProjectFiles({}));
    }
    const GitCommitPlan plan = planGitCommit(
        run->files, remote,
        [](const QString& path) { return project::isProjectEntryName(path.toStdString()); },
        head, headTree, run->author, run->message);
    if (plan.unchanged) {
        GitHubSaveResult result;
        result.branch = run->branch;
        result.headHex = head;
        run->done(std::move(result));
        return;
    }
    const QByteArray oldHex = head.isEmpty() ? QByteArray(40, '0') : head;
    const QByteArray request = receivePackRequest("refs/heads/" + run->branch.toUtf8(), oldHex,
                                                  plan.commitId, gitPack(plan.objects));
    run->client->receivePack(run->repository, request,
                             [run, commit = plan.commitId](QString error) {
                                 if (!error.isEmpty()) {
                                     run->fail(error);
                                     return;
                                 }
                                 GitHubSaveResult result;
                                 result.commitHex = commit;
                                 result.headHex = run->head;
                                 result.branch = run->branch;
                                 run->done(std::move(result));
                             });
}

}  // namespace

void saveToGitHub(GitHubClient& client,
                  const QString& repository,
                  std::map<QString, QByteArray> files,
                  GitAuthor author,
                  QString message,
                  QByteArray basedOn,
                  std::function<void(GitHubSaveResult)> done)
{
    auto run = std::make_shared<SaveRun>();
    run->client = &client;
    run->repository = repository;
    run->files = std::move(files);
    run->author = std::move(author);
    run->message = std::move(message);
    run->basedOn = basedOn.toLower();
    run->done = std::move(done);
    client.defaultBranch(repository, [run](QString branch, QString error) {
        if (!error.isEmpty()) {
            run->fail(error);
            return;
        }
        run->branch = branch;
        run->client->branchHead(run->repository, branch, [run](QByteArray head, QString error) {
            if (!error.isEmpty()) {
                run->fail(error);
                return;
            }
            run->head = head;
            if (!run->basedOn.isEmpty() && head != run->basedOn) {
                GitHubSaveResult result;
                result.outdated = true;
                result.headHex = head;
                result.branch = run->branch;
                result.error = QStringLiteral("the repository has a newer version than the one "
                                              "this project is based on");
                run->done(std::move(result));
                return;
            }
            if (head.isEmpty()) {
                push(run, head, {}, QByteArray());
                return;
            }
            run->client->commitFiles(
                run->repository, head,
                [run, head](std::map<QString, QByteArray> remote, QByteArray tree, bool truncated,
                            QString error) {
                    if (!error.isEmpty()) {
                        run->fail(error);
                        return;
                    }
                    if (truncated) {
                        // Without the whole tree the files kept would be lost.
                        run->fail(QStringLiteral("the repository has too many files for GitHub "
                                                 "to list them all"));
                        return;
                    }
                    push(run, head, remote, tree);
                });
        });
    });
}

void GitHubCommitQueue::add(Commit commit)
{
    m_waiting.push_back(std::move(commit));
    if (!m_busy) {
        runNext();
    }
}

void GitHubCommitQueue::runNext()
{
    if (m_waiting.empty()) {
        return;
    }
    const Commit commit = std::move(m_waiting.front());
    m_waiting.pop_front();
    m_busy = true;
    commit([this]() {
        m_busy = false;
        runNext();
    });
}

std::optional<std::map<std::string, std::string>> projectEntriesOfArchive(const QByteArray& zip,
                                                                          QString& error)
{
    // The zip reader opens files.
    QTemporaryFile file;
    if (!file.open() || file.write(zip) != zip.size() || !file.flush()) {
        error = QStringLiteral("could not keep the download: %1").arg(file.errorString());
        return std::nullopt;
    }
    file.close();
    project::ZipReader reader(file.fileName().toStdString());
    if (!reader.isOpen()) {
        error = QStringLiteral("the download is no zip archive: %1")
                    .arg(QString::fromStdString(reader.error()));
        return std::nullopt;
    }
    std::map<std::string, std::string> entries;
    for (const std::string& name : reader.entryNames()) {
        const std::size_t slash = name.find('/');
        if (slash == std::string::npos) {
            continue;
        }
        const std::string entry = name.substr(slash + 1);
        if (!project::isProjectEntryName(entry)) {
            continue;
        }
        std::optional<std::string> bytes = reader.read(name);
        if (!bytes) {
            error = QString::fromStdString(reader.error());
            return std::nullopt;
        }
        entries[entry] = std::move(*bytes);
    }
    if (!entries.count("manifest.json")) {
        error = QStringLiteral("this version of the repository holds no project");
        return std::nullopt;
    }
    return entries;
}

QString gitHubCommitMessage(const QString& firstLine, const QStringList& steps, int limit)
{
    QStringList lines;
    for (const QString& step : steps) {
        if (lines.isEmpty() || lines.back() != step) {
            lines << step;
        }
    }
    QString message = firstLine;
    if (!lines.isEmpty()) {
        message += QStringLiteral("\n\n");
        const int shown = std::min<int>(limit, static_cast<int>(lines.size()));
        for (int i = 0; i < shown; ++i) {
            message += QStringLiteral("- ") + lines[i] + QLatin1Char('\n');
        }
        if (lines.size() > shown) {
            message += QStringLiteral("- ... (%1 more)\n").arg(lines.size() - shown);
        }
    }
    return message;
}

QString gitHubRepositoryFromInput(const QString& input)
{
    static const QRegularExpression pattern(
        QStringLiteral("^(?:(?:https?://)?(?:www\\.)?github\\.com/)?([A-Za-z0-9-]+)/"
                       "([A-Za-z0-9._-]+?)(?:\\.git)?(?:/.*)?$"));
    const QRegularExpressionMatch match = pattern.match(input.trimmed());
    if (!match.hasMatch()) {
        return QString();
    }
    return match.captured(1) + QLatin1Char('/') + match.captured(2);
}

QString gitHubRepositoryName(const QString& projectName)
{
    QString name;
    for (const QChar c : projectName) {
        const bool allowed = (c >= QLatin1Char('a') && c <= QLatin1Char('z')) ||
                             (c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ||
                             (c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
                             c == QLatin1Char('.') || c == QLatin1Char('_') ||
                             c == QLatin1Char('-');
        name += allowed ? c : QLatin1Char('-');
    }
    while (name.startsWith(QLatin1Char('.'))) {
        name.remove(0, 1);
    }
    return name.isEmpty() ? QStringLiteral("colorization") : name;
}

}  // namespace colorizing::app
