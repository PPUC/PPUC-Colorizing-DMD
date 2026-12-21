#include "team/GitPush.h"

#include <QCryptographicHash>
#include <QStringList>

#include <algorithm>
#include <set>

namespace colorizing::app {

namespace {

QByteArray bigEndian32(quint32 value)
{
    QByteArray bytes(4, '\0');
    for (int i = 0; i < 4; ++i) {
        bytes[i] = static_cast<char>((value >> (24 - 8 * i)) & 0xff);
    }
    return bytes;
}

// A folder of the commit's tree: its files (name -> blob ID) and folders.
struct TreeNode {
    std::map<QString, QByteArray> files;
    std::map<QString, TreeNode> folders;
};

// The tree's ID (20 bytes); its objects and those of its folders go into objects.
QByteArray writeTree(const TreeNode& node, std::vector<GitObject>& objects,
                     std::set<QByteArray>& known)
{
    // git sorts the entries by name, a folder's name as if it ended in '/'.
    std::vector<std::pair<QByteArray, QByteArray>> entries; // sort key, entry bytes
    for (const auto& [name, id] : node.files) {
        const QByteArray utf8 = name.toUtf8();
        entries.emplace_back(utf8, QByteArray("100644 ") + utf8 + '\0' + id);
    }
    for (const auto& [name, folder] : node.folders) {
        const QByteArray utf8 = name.toUtf8();
        const QByteArray id = writeTree(folder, objects, known);
        entries.emplace_back(utf8 + '/', QByteArray("40000 ") + utf8 + '\0' + id);
    }
    std::sort(entries.begin(), entries.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    QByteArray content;
    for (const auto& entry : entries) {
        content += entry.second;
    }
    GitObject tree{2, content, gitObjectId("tree", content)};
    if (known.insert(tree.id).second) {
        objects.push_back(tree);
    }
    return tree.id;
}

}  // namespace

QByteArray gitObjectId(const char* type, const QByteArray& content)
{
    QCryptographicHash hash(QCryptographicHash::Sha1);
    hash.addData(QByteArray(type) + ' ' + QByteArray::number(content.size()) + '\0');
    hash.addData(content);
    return hash.result();
}

GitCommitPlan planGitCommit(const std::map<QString, QByteArray>& files,
                            const std::map<QString, QByteArray>& remoteBlobs,
                            const std::function<bool(const QString&)>& ownPath,
                            const QByteArray& parentHex,
                            const QByteArray& parentTreeHex,
                            const GitAuthor& author,
                            const QString& message)
{
    GitCommitPlan plan;
    std::set<QByteArray> remoteIds;
    for (const auto& [path, hex] : remoteBlobs) {
        remoteIds.insert(QByteArray::fromHex(hex));
    }
    std::set<QByteArray> known = remoteIds;

    // Every file of the commit: the project's, and the remote's others as they are.
    std::map<QString, QByteArray> tree;
    for (const auto& [path, content] : files) {
        GitObject blob{3, content, gitObjectId("blob", content)};
        tree[path] = blob.id;
        if (known.insert(blob.id).second) {
            plan.objects.push_back(std::move(blob));
        }
    }
    for (const auto& [path, hex] : remoteBlobs) {
        if (!files.count(path) && !ownPath(path)) {
            tree[path] = QByteArray::fromHex(hex);
        }
    }
    TreeNode root;
    for (const auto& [path, id] : tree) {
        const QStringList parts = path.split(QLatin1Char('/'));
        TreeNode* node = &root;
        for (qsizetype i = 0; i + 1 < parts.size(); ++i) {
            node = &node->folders[parts[i]];
        }
        node->files[parts.back()] = id;
    }
    plan.treeId = writeTree(root, plan.objects, known).toHex();
    plan.unchanged = !parentTreeHex.isEmpty() && plan.treeId == parentTreeHex.toLower();

    const QByteArray who = author.name.toUtf8() + " <" + author.email.toUtf8() + "> " +
                           QByteArray::number(author.seconds) + " +0000";
    QByteArray commit = "tree " + plan.treeId + '\n';
    if (!parentHex.isEmpty()) {
        commit += "parent " + parentHex.toLower() + '\n';
    }
    commit += "author " + who + "\ncommitter " + who + "\n\n" + message.toUtf8();
    if (!commit.endsWith('\n')) {
        commit += '\n';
    }
    GitObject commitObject{1, commit, gitObjectId("commit", commit)};
    plan.commitId = commitObject.id.toHex();
    plan.objects.push_back(std::move(commitObject));
    return plan;
}

QByteArray gitPack(const std::vector<GitObject>& objects)
{
    QByteArray pack = "PACK" + bigEndian32(2) + bigEndian32(static_cast<quint32>(objects.size()));
    for (const GitObject& object : objects) {
        // The type and the size: 4 bits of the size in the first byte, 7 in each one after.
        quint64 size = static_cast<quint64>(object.content.size());
        quint8 byte = static_cast<quint8>((object.type << 4) | (size & 0x0f));
        size >>= 4;
        while (size) {
            pack += static_cast<char>(byte | 0x80);
            byte = static_cast<quint8>(size & 0x7f);
            size >>= 7;
        }
        pack += static_cast<char>(byte);
        // qCompress() puts the size before the zlib stream.
        pack += qCompress(object.content, 6).mid(4);
    }
    pack += QCryptographicHash::hash(pack, QCryptographicHash::Sha1);
    return pack;
}

QByteArray pktLine(const QByteArray& data)
{
    return QByteArray::number(data.size() + 4, 16).rightJustified(4, '0') + data;
}

std::optional<std::vector<QByteArray>> parsePktLines(const QByteArray& stream)
{
    std::vector<QByteArray> lines;
    qsizetype at = 0;
    while (at < stream.size()) {
        if (at + 4 > stream.size()) {
            return std::nullopt;
        }
        bool ok = false;
        const int length = stream.mid(at, 4).toInt(&ok, 16);
        if (!ok || (length != 0 && length < 4) || at + length > stream.size()) {
            return std::nullopt;
        }
        lines.push_back(length == 0 ? QByteArray() : stream.mid(at + 4, length - 4));
        at += length == 0 ? 4 : length;
    }
    return lines;
}

std::optional<std::map<QByteArray, QByteArray>> parseReceivePackRefs(
    const QByteArray& advertisement)
{
    const std::optional<std::vector<QByteArray>> lines = parsePktLines(advertisement);
    if (!lines || lines->empty()) {
        return std::nullopt;
    }
    std::map<QByteArray, QByteArray> refs;
    bool advertised = false;
    for (QByteArray line : *lines) {
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        line = line.left(line.indexOf('\0') >= 0 ? line.indexOf('\0') : line.size()).trimmed();
        const qsizetype space = line.indexOf(' ');
        if (space != 40) {
            return std::nullopt;
        }
        advertised = true;
        const QByteArray name = line.mid(space + 1);
        // An empty repository advertises its capabilities on a ref of zeros.
        if (name != "capabilities^{}") {
            refs[name] = line.left(40).toLower();
        }
    }
    if (!advertised) {
        return std::nullopt;
    }
    return refs;
}

QByteArray receivePackRequest(const QByteArray& ref,
                              const QByteArray& oldHex,
                              const QByteArray& newHex,
                              const QByteArray& pack)
{
    return pktLine(oldHex + ' ' + newHex + ' ' + ref + '\0' +
                   "report-status agent=ppuc-colorizing-dmd\n") +
           "0000" + pack;
}

QString receivePackError(const QByteArray& report)
{
    const std::optional<std::vector<QByteArray>> lines = parsePktLines(report);
    if (!lines) {
        return QStringLiteral("an answer that is no git report");
    }
    bool unpacked = false;
    bool updated = false;
    for (const QByteArray& raw : *lines) {
        const QByteArray line = raw.trimmed();
        if (line == "unpack ok") {
            unpacked = true;
        } else if (line.startsWith("unpack ")) {
            return QString::fromUtf8(line);
        } else if (line.startsWith("ok ")) {
            updated = true;
        } else if (line.startsWith("ng ")) {
            return QString::fromUtf8(line.mid(3));
        }
    }
    if (!unpacked || !updated) {
        return QStringLiteral("the push was not confirmed");
    }
    return QString();
}

}  // namespace colorizing::app
