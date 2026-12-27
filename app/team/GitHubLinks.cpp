#include "team/GitHubLinks.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace colorizing::app {

namespace {

QString projectGroup(const QString& projectId)
{
    return QStringLiteral("gitHub/files/") + projectId;
}

// A hash, as a path is no key: its slashes would be groups.
QString fileKey(const QString& path)
{
    QString clean = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
#ifdef Q_OS_WIN
    clean = clean.toLower();
#endif
    return QString::fromLatin1(
        QCryptographicHash::hash(clean.toUtf8(), QCryptographicHash::Sha1).toHex());
}

QString fileGroup(const QString& projectId, const QString& path)
{
    return projectGroup(projectId) + QLatin1Char('/') + fileKey(path);
}

std::optional<GitHubLink> readLink(const QString& group)
{
    const QSettings settings;
    const QVariant repository = settings.value(group + QStringLiteral("/repository"));
    if (!repository.isValid()) {
        return std::nullopt;
    }
    return GitHubLink{repository.toString(),
                      settings.value(group + QStringLiteral("/everySave"), true).toBool(),
                      settings.value(group + QStringLiteral("/base")).toByteArray()};
}

}  // namespace

std::optional<GitHubLink> gitHubLink(const QString& projectId, const QString& path)
{
    return path.isEmpty() ? std::nullopt : readLink(fileGroup(projectId, path));
}

void setGitHubLink(const QString& projectId, const QString& path, const GitHubLink& link)
{
    if (path.isEmpty()) {
        return;
    }
    const QString group = fileGroup(projectId, path);
    QSettings settings;
    settings.setValue(group + QStringLiteral("/repository"), link.repository);
    settings.setValue(group + QStringLiteral("/everySave"), link.everySave);
    settings.setValue(group + QStringLiteral("/base"), link.base);
}

void removeGitHubLink(const QString& projectId, const QString& path)
{
    if (!path.isEmpty()) {
        QSettings().remove(fileGroup(projectId, path));
    }
}

void setGitHubLinkBase(const QString& projectId,
                       const QString& path,
                       const QString& repository,
                       const QByteArray& base)
{
    std::optional<GitHubLink> link = gitHubLink(projectId, path);
    if (link && link->repository == repository) {
        link->base = base;
        setGitHubLink(projectId, path, *link);
    }
}

std::optional<GitHubLink> gitHubLinkElsewhere(const QString& projectId,
                                              const QString& path,
                                              const QString& savedFrom)
{
    if (const std::optional<GitHubLink> source = gitHubLink(projectId, savedFrom)) {
        return source->repository.isEmpty() ? std::nullopt : source;
    }
    QSettings settings;
    settings.beginGroup(projectGroup(projectId));
    const QStringList files = settings.childGroups();
    settings.endGroup();
    for (const QString& file : files) {
        if (file == fileKey(path)) {
            continue;
        }
        const std::optional<GitHubLink> link =
            readLink(projectGroup(projectId) + QLatin1Char('/') + file);
        if (link && !link->repository.isEmpty()) {
            return link;
        }
    }
    // Kept by the project's ID alone before the links were kept per file.
    const QString repository =
        settings.value(QStringLiteral("gitHub/repository/") + projectId).toString();
    if (repository.isEmpty()) {
        return std::nullopt;
    }
    return GitHubLink{
        repository,
        settings.value(QStringLiteral("gitHub/everySave/") + projectId, true).toBool(),
        settings.value(QStringLiteral("gitHub/base/") + projectId).toByteArray()};
}

}  // namespace colorizing::app
