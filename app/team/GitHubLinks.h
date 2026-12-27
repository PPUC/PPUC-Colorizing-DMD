#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace colorizing::app {

// The GitHub repository a project is saved to, kept on this computer (QSettings) for the
// project's ID together with its file or folder. The ID alone does not tell projects apart:
// it is in the project file, so a copy (Save As, or a file copied) has the same one, and a copy
// that became a project of its own would commit over the project it was made from.
struct GitHubLink {
    // "owner/name". Empty: this file is a copy the author wants no commits of there.
    QString repository;
    // Every Save commits to it too.
    bool everySave = true;
    // The commit the file was last committed to or opened from (hex): a push on top of another
    // one is refused, as another computer or copy saved meanwhile.
    QByteArray base;
};

// The link of this file (or project folder); nothing when none was made for it.
[[nodiscard]] std::optional<GitHubLink> gitHubLink(const QString& projectId, const QString& path);
void setGitHubLink(const QString& projectId, const QString& path, const GitHubLink& link);
void removeGitHubLink(const QString& projectId, const QString& path);
// The commit a push of the file to the repository made. Nothing changes when the file is linked
// to another repository by now.
void setGitHubLinkBase(const QString& projectId,
                       const QString& path,
                       const QString& repository,
                       const QByteArray& base);

// The link another file with this project ID has, for a file without one: whether this file is
// that project (moved, or linked before links were kept per file) or a copy, only the author
// knows. savedFrom: the file it was just saved from with Save As, whose link alone counts if it
// has one; empty for none.
[[nodiscard]] std::optional<GitHubLink> gitHubLinkElsewhere(const QString& projectId,
                                                            const QString& path,
                                                            const QString& savedFrom);

}  // namespace colorizing::app
