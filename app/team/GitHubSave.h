#pragma once

#include <QByteArray>
#include <QString>

#include <functional>
#include <map>

#include "team/GitHub.h"
#include "team/GitPush.h"

namespace colorizing::app {

// Save to GitHub: the project's entries (project/ProjectFolder.h, as an unpacked project has
// them) as one commit on the repository's default branch, pushed with git's protocol
// (team/GitPush.h). Each push is a commit with the steps since the last save as its message,
// so the repository's history shows what was done; GitHub keeps every version.
//
// The files of the repository that are not the project's (a README, a .gitattributes) stay
// as they are; the project's files it no longer has go.

struct GitHubSaveResult {
    // Empty on success.
    QString error;
    // The new commit (hex); empty when nothing changed since the branch's commit.
    QByteArray commitHex;
    QString branch;
};

// Pushes the files (entry name -> content) as a commit by the author with the message. The
// client must be signed in.
void saveToGitHub(GitHubClient& client,
                  const QString& repository,
                  std::map<QString, QByteArray> files,
                  GitAuthor author,
                  QString message,
                  std::function<void(GitHubSaveResult)> done);

// The commit message: a first line, then the steps since the last save, the same steps in a
// row once, at most `limit` of them.
[[nodiscard]] QString gitHubCommitMessage(const QString& firstLine,
                                          const QStringList& steps,
                                          int limit = 100);

// A repository name GitHub takes, from a project's name: letters, digits, '.', '_' and '-',
// other characters as '-'.
[[nodiscard]] QString gitHubRepositoryName(const QString& projectName);

}  // namespace colorizing::app
