#pragma once

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

class QNetworkAccessManager;

namespace colorizing::app {

// One HTTP request and its answer: what the GitHub client needs of the network.
struct HttpRequest {
    QByteArray method;
    QUrl url;
    QList<QPair<QByteArray, QByteArray>> headers;
    QByteArray body;
};

struct HttpReply {
    // 0 when no answer came; networkError says why.
    int status = 0;
    QByteArray body;
    QString networkError;
};

class HttpTransport {
public:
    virtual ~HttpTransport() = default;
    // done is called once, on the thread of the caller's event loop.
    virtual void send(const HttpRequest& request, std::function<void(HttpReply)> done) = 0;
};

// Through Qt's network access (HTTPS with the platform's TLS backend).
class NetworkTransport final : public HttpTransport {
public:
    NetworkTransport();
    ~NetworkTransport() override;
    void send(const HttpRequest& request, std::function<void(HttpReply)> done) override;

private:
    std::unique_ptr<QNetworkAccessManager> m_manager;
};

// What the team features need of GitHub's REST API (docs.github.com/rest): signing in with
// the device flow (a code entered in the browser, no password in the editor), the team's
// repository, its files (claims.json, packages/) and forks. Every call answers through its
// callback; an error is a text for the user, empty on success.
class GitHubClient {
public:
    // clientId: the GitHub OAuth app the editor signs in through, with the device flow on.
    GitHubClient(HttpTransport& transport, QString clientId);

    [[nodiscard]] const QString& clientId() const { return m_clientId; }
    void setToken(QString token) { m_token = std::move(token); }
    [[nodiscard]] const QString& token() const { return m_token; }

    struct DeviceCode {
        QString deviceCode;
        // What the user enters at verificationUri.
        QString userCode;
        QString verificationUri;
        int intervalSeconds = 5;
        int expiresSeconds = 900;
    };
    void requestDeviceCode(std::function<void(std::optional<DeviceCode>, QString error)> done);

    enum class TokenPoll {
        // The user has not entered the code yet: ask again after the interval.
        Pending,
        // Asked too often: ask again after five seconds more.
        SlowDown,
        // The token is there (and set).
        Granted,
        Denied,
        Expired,
        Failed,
    };
    void pollAccessToken(const DeviceCode& code,
                         std::function<void(TokenPoll, QString error)> done);

    // The login of the user the token belongs to.
    void currentUser(std::function<void(QString login, QString error)> done);

    // A private repository; owner empty: the user's own, else an organization's. Answers its
    // full name, "owner/name".
    void createRepository(const QString& owner,
                          const QString& name,
                          const QString& description,
                          std::function<void(QString fullName, QString error)> done);
    void inviteCollaborator(const QString& repository,
                            const QString& login,
                            std::function<void(QString error)> done);
    // A fork in the user's account; answers its full name.
    void forkRepository(const QString& repository,
                        std::function<void(QString fullName, QString error)> done);

    struct File {
        QByteArray bytes;
        // What putFile() needs to replace it.
        QString sha;
    };
    // Nothing (and no error) for a file that does not exist.
    void getFile(const QString& repository,
                 const QString& path,
                 std::function<void(std::optional<File>, QString error)> done);
    // sha: the file's present one, empty for a new file. conflict is set when the file
    // changed meanwhile (another sha): read it again and retry.
    void putFile(const QString& repository,
                 const QString& path,
                 const QByteArray& bytes,
                 const QString& message,
                 const QString& sha,
                 std::function<void(QString newSha, QString error, bool conflict)> done);

    struct Entry {
        QString name;
        QString path;
        QString sha;
        qint64 size = 0;
    };
    // The files of a folder; none (and no error) for a folder that does not exist.
    void listFolder(const QString& repository,
                    const QString& path,
                    std::function<void(std::vector<Entry>, QString error)> done);

    // An issue in the repository, opened as the user; answers its number.
    void createIssue(const QString& repository,
                     const QString& title,
                     const QString& body,
                     std::function<void(int number, QString error)> done);
    struct IssueComment {
        QString login;
        // Written by an app (a workflow's comments come from "github-actions[bot]").
        bool byBot = false;
        QString body;
    };
    // The issue's state ("open", "closed") and its comments, oldest first (the first 100).
    void issueComments(const QString& repository,
                       int number,
                       std::function<void(QString state, std::vector<IssueComment>, QString error)>
                           done);

    // ---- Pushing a commit (Save to GitHub, team/GitPush.h) --------------------------------
    // The repository's default branch ("main" for most).
    void defaultBranch(const QString& repository,
                       std::function<void(QString branch, QString error)> done);
    // The branch's commit, as the repository's git-receive-pack advertises it (hex; empty for
    // a branch or repository without commits yet).
    void branchHead(const QString& repository,
                    const QString& branch,
                    std::function<void(QByteArray commitHex, QString error)> done);
    // The files of the commit's tree, all folders down: path -> blob ID (hex), and the tree's
    // ID. truncated: GitHub left files out (a very large tree).
    void commitFiles(const QString& repository,
                     const QByteArray& commitHex,
                     std::function<void(std::map<QString, QByteArray> blobs, QByteArray treeHex,
                                        bool truncated, QString error)> done);
    // The repositories the user may push to ("owner/name"), the ones pushed to last first (the
    // first 100).
    void listRepositories(std::function<void(QStringList, QString error)> done);
    // The branch's commits, newest first (the first 100): Open from GitHub's versions.
    struct Commit {
        QByteArray sha;
        QString message;
        QString author;
        // ISO 8601, UTC.
        QString date;
    };
    void listCommits(const QString& repository,
                     const QString& branch,
                     std::function<void(std::vector<Commit>, QString error)> done);
    // The repository's files at the commit as one zip archive (GitHub's zipball: the files in
    // a folder named after the repository and the commit).
    void downloadArchive(const QString& repository,
                         const QByteArray& commitHex,
                         std::function<void(QByteArray zip, QString error)> done);
    // Sends a git-receive-pack request (receivePackRequest()); the error of its report.
    void receivePack(const QString& repository,
                     const QByteArray& request,
                     std::function<void(QString error)> done);

    // The API's address; tests and GitHub Enterprise use another.
    void setApiBase(QUrl api, QUrl web);

private:
    [[nodiscard]] HttpRequest apiRequest(const QByteArray& method, const QString& path) const;
    [[nodiscard]] static QString errorOf(const HttpReply& reply);
    // A request to the repository's git endpoint, with the token as git's password.
    [[nodiscard]] HttpRequest gitRequest(const QByteArray& method, const QString& repository,
                                         const QString& path) const;

    HttpTransport& m_transport;
    QString m_clientId;
    QString m_token;
    QUrl m_api{QStringLiteral("https://api.github.com")};
    QUrl m_web{QStringLiteral("https://github.com")};
};

}  // namespace colorizing::app
