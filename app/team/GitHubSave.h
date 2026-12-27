#pragma once

#include <QByteArray>
#include <QString>

#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "team/GitHub.h"
#include "team/GitPush.h"

namespace colorizing::app {

// Save to GitHub: the project's entries (project/ProjectFolder.h, as an unpacked project has
// them) as one commit on the repository's default branch, pushed with git's protocol
// (team/GitPush.h). Each push is a commit with the steps since the last save as its message,
// so the repository's history shows what was done; GitHub keeps every version.
//
// The files of the repository that are not the project's (a README, a .gitattributes) stay
// as they are; the project's files it no longer has go. A repository without a .gitignore gets
// the one of an unpacked project (project::ignoringProjectFiles()).

struct GitHubSaveResult {
    // Empty on success.
    QString error;
    // The branch has a commit other than the one the project is based on: another computer
    // committed meanwhile. Nothing was pushed; error says so.
    bool outdated = false;
    // The new commit (hex); empty when nothing changed since the branch's commit.
    QByteArray commitHex;
    // The branch's commit as it was found (hex; empty for a branch without one).
    QByteArray headHex;
    QString branch;
};

// Pushes the files (entry name -> content) as a commit by the author with the message. The
// client must be signed in. basedOn: the commit the project was last saved to or opened from
// (hex); the push is refused (outdated) when the branch has another one, so that a version
// another computer committed is not replaced unseen. Empty: on top of whatever the branch has.
void saveToGitHub(GitHubClient& client,
                  const QString& repository,
                  std::map<QString, QByteArray> files,
                  GitAuthor author,
                  QString message,
                  QByteArray basedOn,
                  std::function<void(GitHubSaveResult)> done);

// The commits on their way to GitHub, one after the other. A save can come while the commit of
// the one before is still being sent; sent at the same time, both would be based on the same
// commit of the branch, and GitHub refuses the second ("cannot lock ref").
class GitHubCommitQueue {
public:
    // Sends one commit and calls `finished` once when it has ended, either way.
    using Commit = std::function<void(std::function<void()> finished)>;

    // Runs the commit at once, or when the ones before it have ended.
    void add(Commit commit);
    // Whether a commit is being sent.
    [[nodiscard]] bool busy() const { return m_busy; }

private:
    void runNext();

    std::deque<Commit> m_waiting;
    bool m_busy = false;
};

// The project's entries of a version downloaded from GitHub (downloadArchive()): the archive's
// files of the project's layout (project::isProjectEntryName()), without the folder GitHub puts
// them in. Nothing, with error set, for an archive that cannot be read or holds no project.
[[nodiscard]] std::optional<std::map<std::string, std::string>> projectEntriesOfArchive(
    const QByteArray& zip, QString& error);

// The commit message: a first line, then the steps since the last save, the same steps in a
// row once, at most `limit` of them.
[[nodiscard]] QString gitHubCommitMessage(const QString& firstLine,
                                          const QStringList& steps,
                                          int limit = 100);

// A repository as "owner/name" from what the user typed or pasted: "owner/name", or its
// address ("https://github.com/owner/name", with ".git" or a path behind it, or
// "github.com/owner/name"); empty for anything else.
[[nodiscard]] QString gitHubRepositoryFromInput(const QString& input);

// A repository name GitHub takes, from a project's name: letters, digits, '.', '_' and '-',
// other characters as '-'.
[[nodiscard]] QString gitHubRepositoryName(const QString& projectName);

}  // namespace colorizing::app
