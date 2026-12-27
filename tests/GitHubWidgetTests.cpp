// The GitHub client (team/GitHub.h) against a transport that answers as GitHub's REST API
// does: requests, sign-in by device flow, files, folders, repositories.

#include <cstdlib>
#include <deque>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <QComboBox>
#include <QCryptographicHash>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QLabel>
#include <QListWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QUrlQuery>

#include "project/ZipArchive.h"
#include "dialogs/GitHubOpenDialog.h"
#include "team/CertificateRequest.h"
#include "team/GitHub.h"
#include "team/GitHubLinks.h"
#include "team/GitHubSave.h"
#include "team/GitPush.h"

namespace {

using namespace colorizing;
using app::GitHubClient;
using app::HttpReply;
using app::HttpRequest;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: GitHub: " << message << '\n';
        std::exit(1);
    }
}

// Answers each request with the next reply, at once, and keeps the requests.
class FakeTransport final : public app::HttpTransport {
public:
    void send(const HttpRequest& request, std::function<void(HttpReply)> done) override
    {
        requests.push_back(request);
        expect(!replies.empty(), "a reply for " + request.url.toString().toStdString());
        HttpReply reply = replies.front();
        replies.pop_front();
        done(reply);
    }

    void answer(int status, const QByteArray& body) { replies.push_back({status, body, {}}); }

    [[nodiscard]] QByteArray header(std::size_t index, const QByteArray& name) const
    {
        for (const auto& [key, value] : requests[index].headers) {
            if (key == name) {
                return value;
            }
        }
        return {};
    }

    std::vector<HttpRequest> requests;
    std::deque<HttpReply> replies;
};

void testDeviceFlow()
{
    FakeTransport transport;
    GitHubClient client(transport, QStringLiteral("Iv1.client"));
    transport.answer(200, R"({"device_code":"dc","user_code":"WDJB-MJHT",
        "verification_uri":"https://github.com/login/device","expires_in":900,"interval":5})");
    std::optional<GitHubClient::DeviceCode> code;
    client.requestDeviceCode([&](std::optional<GitHubClient::DeviceCode> answer, QString) {
        code = answer;
    });
    expect(transport.requests[0].url.toString() ==
                   QStringLiteral("https://github.com/login/device/code") &&
               transport.requests[0].method == "POST" &&
               transport.requests[0].body == "client_id=Iv1.client&scope=repo",
           "the device code is asked for with the app's ID and the repo scope");
    expect(code && code->userCode == QStringLiteral("WDJB-MJHT") && code->intervalSeconds == 5,
           "and read");

    std::vector<GitHubClient::TokenPoll> polls;
    const auto poll = [&]() {
        client.pollAccessToken(*code, [&](GitHubClient::TokenPoll result, QString) {
            polls.push_back(result);
        });
    };
    transport.answer(200, R"({"error":"authorization_pending"})");
    poll();
    transport.answer(200, R"({"error":"slow_down"})");
    poll();
    transport.answer(200, R"({"access_token":"gho_token","token_type":"bearer"})");
    poll();
    expect(polls == std::vector<GitHubClient::TokenPoll>{GitHubClient::TokenPoll::Pending,
                                                         GitHubClient::TokenPoll::SlowDown,
                                                         GitHubClient::TokenPoll::Granted} &&
               client.token() == QStringLiteral("gho_token"),
           "pending, slower, then the token");
    const QUrlQuery form(QString::fromUtf8(transport.requests[1].body));
    expect(form.queryItemValue(QStringLiteral("grant_type"), QUrl::FullyDecoded) ==
                   QStringLiteral("urn:ietf:params:oauth:grant-type:device_code") &&
               form.queryItemValue(QStringLiteral("device_code")) == QStringLiteral("dc") &&
               form.queryItemValue(QStringLiteral("client_id")) == QStringLiteral("Iv1.client"),
           "the token is asked for with the device code");
    transport.answer(200, R"({"error":"access_denied"})");
    poll();
    expect(polls.back() == GitHubClient::TokenPoll::Denied, "a denial");

    transport.answer(200, R"({"login":"kraken"})");
    QString login;
    client.currentUser([&](QString answer, QString) { login = answer; });
    expect(login == QStringLiteral("kraken") &&
               transport.header(transport.requests.size() - 1, "Authorization") ==
                   "Bearer gho_token" &&
               transport.header(transport.requests.size() - 1, "X-GitHub-Api-Version") ==
                   "2022-11-28",
           "API calls carry the token and the API version");
}

void testFiles()
{
    FakeTransport transport;
    GitHubClient client(transport, QStringLiteral("id"));
    client.setToken(QStringLiteral("t"));
    const QByteArray claims = "{\"claims\": []}\n";
    QJsonObject file;
    // GitHub breaks its base64 into lines.
    QByteArray encoded = claims.toBase64();
    encoded.insert(8, '\n');
    file.insert(QStringLiteral("content"), QString::fromLatin1(encoded));
    file.insert(QStringLiteral("encoding"), QStringLiteral("base64"));
    file.insert(QStringLiteral("sha"), QStringLiteral("abc"));
    transport.answer(200, QJsonDocument(file).toJson());
    std::optional<GitHubClient::File> read;
    client.getFile(QStringLiteral("serum-team/afm colorization"), QStringLiteral("claims.json"),
                   [&](std::optional<GitHubClient::File> answer, QString) { read = answer; });
    expect(transport.requests[0].url.toString(QUrl::FullyEncoded) ==
                   QStringLiteral("https://api.github.com/repos/serum-team/afm%20colorization/"
                                  "contents/claims.json") &&
               read && read->bytes == claims && read->sha == QStringLiteral("abc"),
           "a file is read with its sha, the names encoded");

    transport.answer(404, R"({"message":"Not Found"})");
    bool called = false;
    QString error = QStringLiteral("unset");
    client.getFile(QStringLiteral("o/r"), QStringLiteral("claims.json"),
                   [&](std::optional<GitHubClient::File> answer, QString message) {
                       called = !answer;
                       error = message;
                   });
    expect(called && error.isEmpty(), "a missing file is no error");

    QJsonObject large;
    large.insert(QStringLiteral("encoding"), QStringLiteral("none"));
    large.insert(QStringLiteral("sha"), QStringLiteral("big"));
    transport.answer(200, QJsonDocument(large).toJson());
    transport.answer(200, QByteArray(2000000, 'x'));
    client.getFile(QStringLiteral("o/r"), QStringLiteral("packages/p.cdmdchanges"),
                   [&](std::optional<GitHubClient::File> answer, QString) { read = answer; });
    expect(read && read->bytes.size() == 2000000 && read->sha == QStringLiteral("big") &&
               transport.header(transport.requests.size() - 1, "Accept") ==
                   "application/vnd.github.raw+json",
           "a large file comes raw, in a second request");

    transport.answer(201, R"({"content":{"sha":"new"}})");
    QString sha;
    client.putFile(QStringLiteral("o/r"), QStringLiteral("claims.json"), claims,
                   QStringLiteral("Claims"), QStringLiteral("abc"),
                   [&](QString newSha, QString, bool) { sha = newSha; });
    const QJsonObject body = QJsonDocument::fromJson(transport.requests.back().body).object();
    expect(transport.requests.back().method == "PUT" && sha == QStringLiteral("new") &&
               QByteArray::fromBase64(body.value(QStringLiteral("content")).toString().toLatin1()) ==
                   claims &&
               body.value(QStringLiteral("sha")).toString() == QStringLiteral("abc"),
           "a file is written with the sha it replaces");
    transport.answer(409, R"({"message":"claims.json does not match abc"})");
    bool conflict = false;
    client.putFile(QStringLiteral("o/r"), QStringLiteral("claims.json"), claims,
                   QStringLiteral("Claims"), QStringLiteral("abc"),
                   [&](QString, QString, bool answer) { conflict = answer; });
    expect(conflict, "a file written meanwhile is a conflict");

    transport.answer(200, R"([{"type":"file","name":"a.cdmdchanges","path":"packages/a.cdmdchanges",
        "sha":"1","size":10},{"type":"dir","name":"old","path":"packages/old"}])");
    std::vector<GitHubClient::Entry> entries;
    client.listFolder(QStringLiteral("o/r"), QStringLiteral("packages"),
                      [&](std::vector<GitHubClient::Entry> answer, QString) { entries = answer; });
    expect(entries.size() == 1 && entries[0].name == QStringLiteral("a.cdmdchanges") &&
               entries[0].size == 10,
           "a folder lists its files");
}

void testRepositories()
{
    FakeTransport transport;
    GitHubClient client(transport, QStringLiteral("id"));
    client.setToken(QStringLiteral("t"));
    transport.answer(201, R"({"full_name":"serum-team/afm-colorization"})");
    QString name;
    client.createRepository(QStringLiteral("serum-team"), QStringLiteral("afm-colorization"),
                            QStringLiteral("AFM"), [&](QString full, QString) { name = full; });
    const QJsonObject body = QJsonDocument::fromJson(transport.requests.back().body).object();
    expect(transport.requests.back().url.path() == QStringLiteral("/orgs/serum-team/repos") &&
               body.value(QStringLiteral("private")).toBool() &&
               name == QStringLiteral("serum-team/afm-colorization"),
           "a private repository of the organization");
    transport.answer(201, R"({"full_name":"kraken/afm"})");
    client.createRepository(QString(), QStringLiteral("afm"), QString(),
                            [&](QString full, QString) { name = full; });
    expect(transport.requests.back().url.path() == QStringLiteral("/user/repos") &&
               name == QStringLiteral("kraken/afm"),
           "or of the user");
    transport.answer(204, {});
    QString error = QStringLiteral("unset");
    client.inviteCollaborator(QStringLiteral("kraken/afm"), QStringLiteral("enthusiast"),
                              [&](QString message) { error = message; });
    expect(error.isEmpty() && transport.requests.back().url.path() ==
                                  QStringLiteral("/repos/kraken/afm/collaborators/enthusiast"),
           "a partner is invited");
    transport.answer(403, R"({"message":"Must have admin rights"})");
    client.inviteCollaborator(QStringLiteral("kraken/afm"), QStringLiteral("x"),
                              [&](QString message) { error = message; });
    expect(error.contains(QStringLiteral("admin rights")), "GitHub's message comes along");
    transport.answer(202, R"({"full_name":"enthusiast/afm"})");
    client.forkRepository(QStringLiteral("kraken/afm"),
                          [&](QString full, QString) { name = full; });
    expect(name == QStringLiteral("enthusiast/afm"), "a fork");
    transport.replies.push_back({0, {}, QStringLiteral("Host not found")});
    client.currentUser([&](QString, QString message) { error = message; });
    expect(error == QStringLiteral("Host not found"), "without an answer, the network's error");
}

// The commit of a project's entries, as real git computes it (the IDs were checked with git
// 2.56: git receive-pack took the pack, git fsck --strict found nothing).
std::map<QString, QByteArray> projectFiles()
{
    return {{QStringLiteral("order.json"), "{\"a\":1}\n"},
            {QStringLiteral("frames/0001.bin"), QByteArray("\x01\x02\x00\x03", 4)},
            {QStringLiteral("frames/0002.bin"), QByteArray(5000, 'x')},
            {QStringLiteral("manifest.json"), "{}\n"}};
}

bool projectPath(const QString& path)
{
    return path.startsWith(QStringLiteral("frames/")) || path.endsWith(QStringLiteral(".json"));
}

void testGitObjects()
{
    expect(app::gitObjectId("blob", "hello\n").toHex() ==
               "ce013625030ba8dba906f756967f9e9ca394464a",
           "a blob's ID as git's");
    expect(app::gitObjectId("tree", QByteArray()).toHex() ==
               "4b825dc642cb6eb9a060e54bf8d69288fbee4904",
           "the empty tree's ID");
    const app::GitAuthor author{QStringLiteral("Tester"), QStringLiteral("t@example.com"),
                                1700000000};
    const QString message = QStringLiteral("Save test\n\n- drawing (frame 1)");
    const app::GitCommitPlan first =
        app::planGitCommit(projectFiles(), {}, projectPath, {}, {}, author, message);
    expect(first.treeId == "09deb6f9d451af80074d0752d900f9ef0caed5a5" &&
               first.commitId == "d699b154139d2df78ad4095ff7101709e5304146" &&
               first.objects.size() == 7,
           "the first commit: four blobs, two trees and the commit, as git has them");

    // On top of a commit with a README (not the project's) and a frame the project no longer
    // has: the README stays, the frame goes, the blobs GitHub has are not sent again.
    std::map<QString, QByteArray> remote{
        {QStringLiteral("README.md"), "45b983be36b73c0788dc9cbcb76cbb80fc7bb057"},
        {QStringLiteral("frames/0003.bin"), "1269488f7fb1f4b56a8c0e5eb48cecbfadfa9219"}};
    for (const auto& [path, content] : projectFiles()) {
        remote[path] = app::gitObjectId("blob", content).toHex();
    }
    const app::GitCommitPlan second = app::planGitCommit(
        projectFiles(), remote, projectPath, "c3222650000000000000000000000000000000ff",
        "0000000000000000000000000000000000000001", author, message);
    expect(second.treeId == "7eb2cde7b706c24a9fd9c757b43effc16b66cd41" && !second.unchanged &&
               second.objects.size() == 3,
           "the README kept, the old frame gone, only the trees and the commit sent");
    const app::GitCommitPlan same = app::planGitCommit(projectFiles(), remote, projectPath,
                                                       "c3222650000000000000000000000000000000ff",
                                                       second.treeId, author, message);
    expect(same.unchanged, "nothing changed since the parent: unchanged");

    // The pack: its header, each object's type and size, the content inflated.
    const QByteArray pack = app::gitPack(first.objects);
    expect(pack.startsWith(QByteArray("PACK\0\0\0\2\0\0\0\7", 12)), "a pack of seven objects");
    expect(QCryptographicHash::hash(pack.left(pack.size() - 20), QCryptographicHash::Sha1) ==
               pack.right(20),
           "with its checksum");

    // git's protocol.
    expect(app::pktLine("abc") == "0007abc", "a pkt-line");
    const auto lines = app::parsePktLines("0007abc00000005x");
    expect(lines && lines->size() == 3 && (*lines)[1].isEmpty() && (*lines)[2] == "x",
           "pkt-lines read with the flush");
    expect(!app::parsePktLines("0002"), "a damaged stream");
    const QByteArray advertisement =
        app::pktLine("# service=git-receive-pack\n") + "0000" +
        app::pktLine("d699b154139d2df78ad4095ff7101709e5304146 refs/heads/main" +
                     QByteArray(1, '\0') + "report-status\n") +
        app::pktLine("e99f32ae618732733d08510cc9c107af519d32b2 refs/heads/other\n") + "0000";
    const auto refs = app::parseReceivePackRefs(advertisement);
    expect(refs && refs->size() == 2 &&
               refs->at("refs/heads/main") == "d699b154139d2df78ad4095ff7101709e5304146",
           "the branches advertised");
    const auto empty = app::parseReceivePackRefs(
        app::pktLine("0000000000000000000000000000000000000000 capabilities^{}" +
                     QByteArray(1, '\0') + "report-status\n") +
        "0000");
    expect(empty && empty->empty(), "an empty repository advertises no branch");
    expect(app::receivePackError("000eunpack ok\n0017ok refs/heads/main\n0000").isEmpty(),
           "a push confirmed");
    expect(app::receivePackError(app::pktLine("unpack ok\n") +
                                 app::pktLine("ng refs/heads/main fetch first\n") + "0000") ==
               QStringLiteral("refs/heads/main fetch first"),
           "a push refused: the branch moved");

    expect(app::gitHubCommitMessage(QStringLiteral("Save x"),
                                    {QStringLiteral("a"), QStringLiteral("a"),
                                     QStringLiteral("b"), QStringLiteral("c")},
                                    2) == QStringLiteral("Save x\n\n- a\n- b\n- ... (1 more)\n"),
           "the message: the steps, the same in a row once, at most the limit");
    expect(app::gitHubRepositoryName(QStringLiteral(".Attack from Mars")) ==
               QStringLiteral("Attack-from-Mars"),
           "a repository name of a project's");
}

// Save to GitHub through the client: the default branch, its commit and files, the push.
void testSaveToGitHub()
{
    FakeTransport transport;
    GitHubClient client(transport, QStringLiteral("Iv1.client"));
    client.setToken(QStringLiteral("token"));
    transport.answer(200, R"({"default_branch":"main"})");
    transport.answer(200, app::pktLine("# service=git-receive-pack\n") + "0000" +
                              app::pktLine("d699b154139d2df78ad4095ff7101709e5304146 "
                                           "refs/heads/main\n") +
                              "0000");
    transport.answer(200, R"({"sha":"09deb6f9d451af80074d0752d900f9ef0caed5a5","truncated":false,
        "tree":[{"path":"README.md","type":"blob","sha":"45b983be36b73c0788dc9cbcb76cbb80fc7bb057"},
                {"path":"frames","type":"tree","sha":"aa"}]})");
    transport.answer(200, "000eunpack ok\n0017ok refs/heads/main\n0000");
    std::optional<app::GitHubSaveResult> result;
    app::saveToGitHub(client, QStringLiteral("author/afm"), projectFiles(),
                      {QStringLiteral("Tester"), QStringLiteral("t@example.com"), 1700000000},
                      QStringLiteral("Save"), "D699B154139D2DF78AD4095FF7101709E5304146",
                      [&](app::GitHubSaveResult answer) { result = answer; });
    expect(result && result->error.isEmpty() && result->commitHex.size() == 40 &&
               result->branch == QStringLiteral("main"),
           "committed: " + (result ? result->error.toStdString() : std::string("no answer")));
    expect(transport.requests.size() == 4 &&
               transport.requests[1].url.toString() ==
                   QStringLiteral("https://github.com/author/afm.git/info/refs"
                                  "?service=git-receive-pack") &&
               transport.header(1, "Authorization") ==
                   "Basic " + QByteArray("token:x-oauth-basic").toBase64() &&
               transport.requests[2].url.path() ==
                   QStringLiteral("/repos/author/afm/git/trees/"
                                  "d699b154139d2df78ad4095ff7101709e5304146") &&
               transport.requests[3].method == "POST" &&
               transport.requests[3].url.path() ==
                   QStringLiteral("/author/afm.git/git-receive-pack") &&
               transport.requests[3].body.startsWith(
                   app::pktLine("d699b154139d2df78ad4095ff7101709e5304146 " +
                                result->commitHex + " refs/heads/main" + QByteArray(1, '\0') +
                                "report-status agent=ppuc-colorizing-dmd\n") +
                   "0000PACK"),
           "the branch, its files and one push of the pack, with the token as git's password");

    // The commit adds the .gitignore of an unpacked project; one the repository has stays.
    const auto commitWith = [&](const QByteArray& gitignoreEntry) {
        transport.requests.clear();
        transport.answer(200, R"({"default_branch":"main"})");
        transport.answer(200, app::pktLine("d699b154139d2df78ad4095ff7101709e5304146 "
                                           "refs/heads/main\n") +
                                  "0000");
        transport.answer(200, R"({"sha":"09deb6f9d451af80074d0752d900f9ef0caed5a5",)"
                              R"("truncated":false,"tree":[)" +
                                  gitignoreEntry + "]}");
        transport.answer(200, "000eunpack ok\n0017ok refs/heads/main\n0000");
        result.reset();
        app::saveToGitHub(client, QStringLiteral("author/afm"), projectFiles(),
                          {QStringLiteral("Tester"), QStringLiteral("t@example.com"), 1700000000},
                          QStringLiteral("Save"), QByteArray(),
                          [&](app::GitHubSaveResult answer) { result = answer; });
        return result ? result->commitHex : QByteArray();
    };
    const auto expectedCommit = [&](const QByteArray& gitignoreId) {
        return app::planGitCommit(projectFiles(), {{QStringLiteral(".gitignore"), gitignoreId}},
                                  projectPath, "d699b154139d2df78ad4095ff7101709e5304146",
                                  "09deb6f9d451af80074d0752d900f9ef0caed5a5",
                                  {QStringLiteral("Tester"), QStringLiteral("t@example.com"),
                                   1700000000},
                                  QStringLiteral("Save"))
            .commitId;
    };
    expect(commitWith("") == expectedCommit(app::gitObjectId("blob", "*.cdmd\n").toHex()),
           "a repository without a .gitignore gets one that keeps project files out");
    const QByteArray theirs = "45b983be36b73c0788dc9cbcb76cbb80fc7bb057";
    expect(commitWith(R"({"path":".gitignore","type":"blob","sha":")" + theirs + "\"}") ==
               expectedCommit(theirs),
           "the repository's own .gitignore stays as it is");

    transport.requests.clear();
    transport.answer(200, R"({"default_branch":"main"})");
    transport.answer(403, "");
    result.reset();
    app::saveToGitHub(client, QStringLiteral("other/afm"), projectFiles(),
                      {QStringLiteral("Tester"), QStringLiteral("t@example.com"), 1700000000},
                      QStringLiteral("Save"), QByteArray(),
                      [&](app::GitHubSaveResult answer) { result = answer; });
    expect(result && result->error.contains(QStringLiteral("no access")),
           "a repository the user cannot push to says so");

    // Another computer committed since the project was opened: nothing is pushed.
    transport.requests.clear();
    transport.answer(200, R"({"default_branch":"main"})");
    transport.answer(200, app::pktLine("e99f32ae618732733d08510cc9c107af519d32b2 "
                                       "refs/heads/main\n") +
                              "0000");
    result.reset();
    app::saveToGitHub(client, QStringLiteral("author/afm"), projectFiles(),
                      {QStringLiteral("Tester"), QStringLiteral("t@example.com"), 1700000000},
                      QStringLiteral("Save"), "d699b154139d2df78ad4095ff7101709e5304146",
                      [&](app::GitHubSaveResult answer) { result = answer; });
    expect(result && result->outdated &&
               result->headHex == "e99f32ae618732733d08510cc9c107af519d32b2" &&
               transport.requests.size() == 2,
           "a newer version on GitHub: refused before anything is sent");
}

// GitHub with one branch, whose answers come only when they are let through: the branch moves
// with a push, and a push based on another commit is refused as GitHub refuses it.
class SlowGitHub final : public app::HttpTransport {
public:
    void send(const HttpRequest& request, std::function<void(HttpReply)> done) override
    {
        const QString url = request.url.toString();
        waiting.push_back([this, url, body = request.body, done = std::move(done)]() {
            done({200, answer(url, body), {}});
        });
    }

    // Each request in turn, those the answers lead to as well.
    void run()
    {
        while (!waiting.empty()) {
            const std::function<void()> next = std::move(waiting.front());
            waiting.pop_front();
            next();
        }
    }

    QByteArray head = "d699b154139d2df78ad4095ff7101709e5304146";
    std::deque<std::function<void()>> waiting;

private:
    QByteArray answer(const QString& url, const QByteArray& body)
    {
        if (url.contains(QStringLiteral("info/refs"))) {
            return app::pktLine("# service=git-receive-pack\n") + "0000" +
                   app::pktLine(head + " refs/heads/main\n") + "0000";
        }
        if (url.contains(QStringLiteral("/git/trees/"))) {
            return R"({"sha":"09deb6f9d451af80074d0752d900f9ef0caed5a5","truncated":false,
                "tree":[]})";
        }
        if (url.endsWith(QStringLiteral("git-receive-pack"))) {
            // "<length><old> <new> <ref>"
            const QByteArray expected = body.mid(4, 40);
            if (expected != head) {
                return app::pktLine("unpack ok\n") +
                       app::pktLine("ng refs/heads/main cannot lock ref 'refs/heads/main': is at " +
                                    head + " but expected " + expected + "\n") +
                       "0000";
            }
            head = body.mid(45, 40);
            return app::pktLine("unpack ok\n") + app::pktLine("ok refs/heads/main\n") + "0000";
        }
        return R"({"default_branch":"main"})";
    }
};

// A save while the commit of the one before is still being sent: committed after it.
void testCommitsOneAfterTheOther()
{
    const auto twoSaves = [](bool queued) {
        SlowGitHub transport;
        GitHubClient client(transport, QStringLiteral("Iv1.client"));
        client.setToken(QStringLiteral("token"));
        QByteArray base = transport.head;
        QStringList errors;
        app::GitHubCommitQueue queue;
        for (int save = 1; save <= 2; ++save) {
            const app::GitHubCommitQueue::Commit commit =
                [&, save](std::function<void()> finished) {
                    std::map<QString, QByteArray> files = projectFiles();
                    files[QStringLiteral("manifest.json")] = QByteArray::number(save);
                    app::saveToGitHub(
                        client, QStringLiteral("author/afm"), files,
                        {QStringLiteral("Tester"), QStringLiteral("t@example.com"), 1700000000},
                        QStringLiteral("Save"), base,
                        [&, finished](const app::GitHubSaveResult& result) {
                            errors << result.error;
                            if (result.error.isEmpty()) {
                                base = result.commitHex;
                            }
                            finished();
                        });
                };
            if (queued) {
                queue.add(commit);
            } else {
                commit([]() {});
            }
        }
        expect(queue.busy() == queued, "busy while a commit is being sent");
        transport.run();
        expect(!queue.busy() && base == transport.head, "nothing is left to send");
        return errors;
    };
    const QStringList together = twoSaves(false);
    expect(together.size() == 2 && together[0].isEmpty() &&
               together[1].contains(QStringLiteral("cannot lock ref")),
           "two commits at the same time: GitHub refuses the second");
    expect(twoSaves(true) == QStringList({QString(), QString()}),
           "one after the other, both are committed");
}

// Open from GitHub: the versions of the branch, and a version's project from its archive.
void testOpenFromGitHub()
{
    FakeTransport transport;
    GitHubClient client(transport, QStringLiteral("Iv1.client"));
    client.setToken(QStringLiteral("token"));
    transport.answer(200, R"json([{"sha":"e99f32ae618732733d08510cc9c107af519d32b2",
        "commit":{"message":"Save afm\n\n- drawing (frame 3)",
                  "author":{"name":"Tester","date":"2026-12-21T20:00:00Z"}}}])json");
    std::vector<GitHubClient::Commit> commits;
    client.listCommits(QStringLiteral("author/afm"), QStringLiteral("main"),
                       [&](std::vector<GitHubClient::Commit> answer, QString) {
                           commits = std::move(answer);
                       });
    expect(commits.size() == 1 && commits[0].author == QStringLiteral("Tester") &&
               commits[0].message.startsWith(QStringLiteral("Save afm")) &&
               transport.requests[0].url.query() == QStringLiteral("sha=main&per_page=100"),
           "the versions of the branch");
    transport.answer(409, R"({"message":"Git Repository is empty."})");
    QString error = QStringLiteral("none");
    client.listCommits(QStringLiteral("author/new"), QStringLiteral("main"),
                       [&](std::vector<GitHubClient::Commit> answer, QString message) {
                           commits = std::move(answer);
                           error = message;
                       });
    expect(commits.empty() && error.isEmpty(), "an empty repository has no versions");

    // The archive as GitHub makes it: the files in a folder of the repository and commit.
    QTemporaryDir folder;
    const QString zipPath = folder.filePath(QStringLiteral("archive.zip"));
    {
        project::ZipWriter writer(zipPath.toStdString());
        expect(writer.add("author-afm-e99f32a/manifest.json", "{}", 1) &&
                   writer.add("author-afm-e99f32a/frames/a.bin", "frame", 1) &&
                   writer.add("author-afm-e99f32a/README.md", "readme", 1) &&
                   writer.finish(),
               "an archive is written");
    }
    QFile file(zipPath);
    expect(file.open(QIODevice::ReadOnly), "the archive is read");
    const QByteArray zip = file.readAll();
    transport.answer(200, zip);
    QByteArray downloaded;
    client.downloadArchive(QStringLiteral("author/afm"),
                           "e99f32ae618732733d08510cc9c107af519d32b2",
                           [&](QByteArray answer, QString) { downloaded = answer; });
    expect(downloaded == zip && transport.requests.back().url.path() ==
                                    QStringLiteral("/repos/author/afm/zipball/"
                                                   "e99f32ae618732733d08510cc9c107af519d32b2"),
           "a version downloaded as an archive");
    const auto entries = app::projectEntriesOfArchive(downloaded, error);
    expect(entries && entries->size() == 2 && entries->at("frames/a.bin") == "frame" &&
               !entries->count("README.md"),
           "the project's entries, without the folder and the other files: " +
               error.toStdString());
    expect(!app::projectEntriesOfArchive("no zip", error), "a download that is no archive");

    // The repository as typed or pasted.
    for (const char* input :
         {"PastorL69/acd_170h", "https://github.com/PastorL69/acd_170h",
          "https://github.com/PastorL69/acd_170h.git", "github.com/PastorL69/acd_170h/",
          " https://www.github.com/PastorL69/acd_170h/tree/main "}) {
        expect(app::gitHubRepositoryFromInput(QString::fromLatin1(input)) ==
                   QStringLiteral("PastorL69/acd_170h"),
               std::string("a repository from ") + input);
    }
    expect(app::gitHubRepositoryFromInput(QStringLiteral("acd_170h")).isEmpty() &&
               app::gitHubRepositoryFromInput(QStringLiteral("https://example.com/a/b/c"))
                   .isEmpty(),
           "no repository from a name alone or another site");

    // The window: the user's repositories to choose from, the versions loading by themselves
    // for a pasted address, Open with the newest chosen.
    transport.requests.clear();
    transport.answer(200, R"([{"full_name":"author/afm","permissions":{"push":true}},
        {"full_name":"other/readonly","permissions":{"push":false}}])");
    transport.answer(200, R"({"default_branch":"main"})");
    transport.answer(200, R"json([{"sha":"e99f32ae618732733d08510cc9c107af519d32b2",
        "commit":{"message":"Save afm","author":{"name":"Tester","date":"2026-12-21T20:00:00Z"}}},
        {"sha":"d699b154139d2df78ad4095ff7101709e5304146",
        "commit":{"message":"Save afm","author":{"name":"Tester","date":"2026-12-20T20:00:00Z"}}}])json");
    app::GitHubOpenDialog dialog(
        client, QStringLiteral("https://github.com/author/afm.git"),
        [](const QString& repository) {
            return QStringLiteral("/projects/") + repository.section(QLatin1Char('/'), 1) +
                   QStringLiteral(".cdmd");
        });
    auto* ok = dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
    auto* repositories = dialog.findChild<QComboBox*>(QStringLiteral("repository"));
    auto* versions = dialog.findChild<QListWidget*>(QStringLiteral("versions"));
    expect(repositories && repositories->count() == 1 &&
               repositories->itemText(0) == QStringLiteral("author/afm"),
           "the repositories the user may push to are listed");
    expect(dialog.repository() == QStringLiteral("author/afm") && versions &&
               versions->count() == 2 && versions->currentRow() == 0 &&
               dialog.version().sha == dialog.newest() && dialog.branch() == QStringLiteral("main"),
           "a pasted address shows the versions, the newest chosen");
    expect(dialog.folder() == QStringLiteral("/projects/afm.cdmd") && ok->isEnabled() &&
               ok->text() == QStringLiteral("Open"),
           "the folder on this computer shown, nothing asked after Open");
    expect(dialog.findChild<QLabel*>(QStringLiteral("folderState"))->text() ==
               QStringLiteral("A new folder, made when you open the project."),
           "a folder that is not there yet is one Open makes");
    versions->setCurrentRow(1);
    expect(dialog.version().sha == "d699b154139d2df78ad4095ff7101709e5304146" &&
               dialog.newest() == "e99f32ae618732733d08510cc9c107af519d32b2" &&
               ok->text() == QStringLiteral("Restore This Version") &&
               versions->item(1)->text().startsWith(QStringLiteral("[restore point]")),
           "an earlier version is a restore point, and the button says so");

    // A project file where the folder would go (the project saved as a file): no Open.
    const QString packed = folder.filePath(QStringLiteral("afm.cdmd"));
    {
        QFile file(packed);
        expect(file.open(QIODevice::WriteOnly) && file.write("zip") == 3, "a project file");
    }
    transport.answer(200, "[]");
    transport.answer(200, R"({"default_branch":"main"})");
    transport.answer(200, R"([{"sha":"e99f32ae618732733d08510cc9c107af519d32b2",
        "commit":{"message":"Save","author":{"name":"Tester","date":"2026-12-21T20:00:00Z"}}}])");
    app::GitHubOpenDialog blocked(client, QStringLiteral("author/afm"),
                                  [&](const QString&) { return packed; });
    auto* note = blocked.findChild<QLabel*>(QStringLiteral("note"));
    expect(!blocked.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->isEnabled() &&
               note && note->text().contains(QStringLiteral("is a project file")),
           "a folder where a project file is cannot be opened into, and the window says why");
}

}  // namespace

// A certificate request is an issue in the signing repository; its answer is the workflow's
// comment with the certificate, a comment that finds no key, or the issue closed without one.
void testCertificateRequest()
{
    FakeTransport transport;
    GitHubClient client(transport, QStringLiteral("Iv1.client"));
    client.setToken(QStringLiteral("token"));
    app::CertificateRequest request(client);
    transport.answer(201, R"({"number":17})");
    int number = 0;
    request.request(QStringLiteral("ab12"), QStringLiteral("3.99.31"),
                    [&](int answer, const QString& error) {
                        expect(error.isEmpty(), "the request is sent");
                        number = answer;
                    });
    const QJsonObject sent = QJsonDocument::fromJson(transport.requests[0].body).object();
    expect(number == 17 && transport.requests[0].method == "POST" &&
               transport.requests[0].url.path() ==
                   QStringLiteral("/repos/PPUC/colorization-signing/issues") &&
               sent.value(QStringLiteral("title")).toString() ==
                   QStringLiteral("Certificate request") &&
               sent.value(QStringLiteral("body")).toString().contains(
                   QStringLiteral("### Public key\n\nab12\n")),
           "as an issue titled for the workflow, with the key as the form writes it");

    const auto check = [&](const QByteArray& issue, const QByteArray& comments) {
        transport.answer(200, issue);
        transport.answer(200, comments);
        app::CertificateRequest::Answer result;
        request.check(17, [&](app::CertificateRequest::Answer answer, const QString& error) {
            expect(error.isEmpty(), "GitHub answers");
            result = answer;
        });
        return result;
    };
    using State = app::CertificateRequest::Answer::State;
    expect(check(R"({"state":"open"})",
                 R"([{"user":{"login":"author","type":"User"},"body":"SERUM-CERTIFICATE-1:AB="}])")
                   .state == State::Waiting,
           "a certificate the author pasted is no answer");
    const app::CertificateRequest::Answer issued =
        check(R"({"state":"closed"})",
              R"([{"user":{"login":"github-actions[bot]","type":"Bot"},
                  "body":"Certificate for @author.\n\n```\nSERUM-CERTIFICATE-1:AQCz+/9=\n```"}])");
    expect(issued.state == State::Issued &&
               issued.certificate == QStringLiteral("SERUM-CERTIFICATE-1:AQCz+/9="),
           "the workflow's comment brings the certificate");
    expect(transport.requests.back().url.path() ==
               QStringLiteral("/repos/PPUC/colorization-signing/issues/17/comments"),
           "read from the issue's comments");
    expect(check(R"({"state":"open"})",
                 R"([{"user":{"login":"github-actions[bot]","type":"Bot"},
                     "body":"No public key found: it is 64 hex digits."}])")
                   .state == State::Refused,
           "a request without a key is refused");
    expect(check(R"({"state":"closed"})", "[]").state == State::Refused,
           "a request closed without a certificate is refused");
}

// A copy of a project has its project ID, but not its repository: saving the copy must not
// commit over the project it was made from, and opening it must not turn that one's commits to
// the copy's repository.
void testLinksPerFile()
{
    QTemporaryDir directory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("GitHubWidgetTests"));

    const QString id = QStringLiteral("5f0c1d1e-0000-4000-8000-000000000001");
    const QString first = directory.filePath(QStringLiteral("first.cdmd"));
    const QString copy = directory.filePath(QStringLiteral("copy.cdmd"));
    const QString third = directory.filePath(QStringLiteral("third.cdmd"));
    expect(!app::gitHubLink(id, first) && !app::gitHubLinkElsewhere(id, first, QString()),
           "a project is linked to no repository at first");
    app::setGitHubLink(id, first, {QStringLiteral("author/first"), false, "aa"});
    const auto linked = app::gitHubLink(id, first);
    expect(linked && linked->repository == QStringLiteral("author/first") &&
               !linked->everySave && linked->base == "aa",
           "the link is kept");
    expect(app::gitHubLink(id, directory.path() + QStringLiteral("/./x/../first.cdmd")).has_value(),
           "for the file, however its path is written");

    // The copy: no link of its own, only the question whether it is the same project.
    expect(!app::gitHubLink(id, copy), "a copy is not linked to the project's repository");
    const auto elsewhere = app::gitHubLinkElsewhere(id, copy, first);
    expect(elsewhere && elsewhere->repository == QStringLiteral("author/first") &&
               elsewhere->base == "aa",
           "the repository of the project it was saved from is offered");
    app::setGitHubLink(id, copy, {QStringLiteral("author/copy"), true, "bb"});
    expect(app::gitHubLink(id, first)->repository == QStringLiteral("author/first") &&
               app::gitHubLink(id, first)->base == "aa",
           "the copy's repository leaves the project's as it is");
    app::setGitHubLinkBase(id, copy, QStringLiteral("author/copy"), "cc");
    app::setGitHubLinkBase(id, first, QStringLiteral("author/copy"), "dd");
    expect(app::gitHubLink(id, copy)->base == "cc" && app::gitHubLink(id, first)->base == "aa",
           "a commit is kept for its file and repository");

    // A copy the author wants no commits of: neither it nor a copy of it is asked about again.
    app::setGitHubLink(id, copy, {QString(), true, QByteArray()});
    expect(app::gitHubLink(id, copy) && app::gitHubLink(id, copy)->repository.isEmpty() &&
               !app::gitHubLinkElsewhere(id, third, copy),
           "a refused link is kept");
    expect(app::gitHubLinkElsewhere(id, third, QString())->repository ==
               QStringLiteral("author/first"),
           "a file found without its source is asked about");
    app::removeGitHubLink(id, first);
    expect(!app::gitHubLink(id, first) && !app::gitHubLinkElsewhere(id, third, QString()),
           "a removed link is gone");

    // Links kept by the project's ID alone, before: a file is not linked by them unasked.
    const QString old = QStringLiteral("5f0c1d1e-0000-4000-8000-000000000002");
    QSettings().setValue(QStringLiteral("gitHub/repository/") + old, QStringLiteral("author/old"));
    QSettings().setValue(QStringLiteral("gitHub/base/") + old, QByteArray("ee"));
    expect(!app::gitHubLink(old, first), "an earlier link counts for no file by itself");
    const auto earlier = app::gitHubLinkElsewhere(old, first, QString());
    expect(earlier && earlier->repository == QStringLiteral("author/old") &&
               earlier->everySave && earlier->base == "ee",
           "but is offered");

    QCoreApplication::setOrganizationName(QString());
    QSettings::setDefaultFormat(QSettings::NativeFormat);
}

void runGitHubWidgetTests()
{
    testLinksPerFile();
    testDeviceFlow();
    testFiles();
    testRepositories();
    testCertificateRequest();
    testGitObjects();
    testSaveToGitHub();
    testCommitsOneAfterTheOther();
    testOpenFromGitHub();
}
