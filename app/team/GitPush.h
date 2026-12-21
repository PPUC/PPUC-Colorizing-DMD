#pragma once

#include <QByteArray>
#include <QString>

#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace colorizing::app {

// What Save to GitHub needs of git, without git: the objects of a commit (blobs, trees, the
// commit), a pack of them and git's smart HTTP protocol for pushing it (git-receive-pack), as
// documented in git's gitformat-pack and gitprotocol-http. A push sends the commit as one pack
// in one request; GitHub's REST API would take a request per file and limits how many a
// minute, too few for a project of thousands of frames.

// A git object: its type (1 commit, 2 tree, 3 blob) and content.
struct GitObject {
    int type = 3;
    QByteArray content;
    // Its ID, the SHA-1 of the type, the size and the content (20 bytes).
    QByteArray id;
};

// The ID of an object of the type ("blob", "tree", "commit") and content, 20 bytes.
[[nodiscard]] QByteArray gitObjectId(const char* type, const QByteArray& content);

// A commit of files (path -> content, '/' between folders) on top of what the branch has
// (path -> blob ID in hex, from the remote's tree): the remote's files that are not among
// `files` and not `ownPath()` stay as they are. New: the objects the remote lacks, to send.
struct GitCommitPlan {
    QByteArray commitId; // hex
    QByteArray treeId;   // hex
    std::vector<GitObject> objects;
    // Whether the tree is the parent's, so that there is nothing to commit.
    bool unchanged = false;
};
struct GitAuthor {
    QString name;
    QString email;
    qint64 seconds = 0; // UTC, since 1970
};
// ownPath: the files this commit decides on, present or not (the project's entries); the
// remote's others stay. parentTreeHex: the parent commit's tree, empty without a parent.
[[nodiscard]] GitCommitPlan planGitCommit(const std::map<QString, QByteArray>& files,
                                          const std::map<QString, QByteArray>& remoteBlobs,
                                          const std::function<bool(const QString&)>& ownPath,
                                          const QByteArray& parentHex,
                                          const QByteArray& parentTreeHex,
                                          const GitAuthor& author,
                                          const QString& message);

// A pack (version 2) of the objects, undeltified.
[[nodiscard]] QByteArray gitPack(const std::vector<GitObject>& objects);

// One pkt-line of git's protocol: its length in four hex digits, then the data.
[[nodiscard]] QByteArray pktLine(const QByteArray& data);
// The data of the pkt-lines, a flush ("0000") as an empty one; nothing for a damaged stream.
[[nodiscard]] std::optional<std::vector<QByteArray>> parsePktLines(const QByteArray& stream);

// The refs a git-receive-pack advertises (info/refs?service=git-receive-pack): ref -> hex ID.
// An empty repository advertises none. Nothing for an answer that is no advertisement.
[[nodiscard]] std::optional<std::map<QByteArray, QByteArray>> parseReceivePackRefs(
    const QByteArray& advertisement);

// The request that moves the ref from oldHex (40 zeros when it is new) to newHex with the
// pack.
[[nodiscard]] QByteArray receivePackRequest(const QByteArray& ref,
                                            const QByteArray& oldHex,
                                            const QByteArray& newHex,
                                            const QByteArray& pack);

// The error of git-receive-pack's report-status, empty when the pack was unpacked and the ref
// updated.
[[nodiscard]] QString receivePackError(const QByteArray& report);

}  // namespace colorizing::app
