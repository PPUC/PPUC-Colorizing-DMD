#pragma once

#include <QCoreApplication>
#include <QDialog>

#include <functional>
#include <vector>

#include "team/GitHub.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTimer;

namespace colorizing::app {

// File -> Open from GitHub...: a repository (the user's, listed, or one typed or pasted as
// "owner/name" or its address) and one of its versions, the commits of its default branch,
// newest first, which load as soon as the repository is known. The newest is the project as it
// was saved last; an older one restores the project as it was then.
class GitHubOpenDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(GitHubOpenDialog)

public:
    // folderFor: the folder on this computer proposed for a repository ("owner/name"): the one
    // it was opened into before, else a new one.
    GitHubOpenDialog(GitHubClient& client,
                     const QString& repository,
                     std::function<QString(const QString& repository)> folderFor,
                     QWidget* parent = nullptr);

    [[nodiscard]] QString repository() const;
    [[nodiscard]] QString branch() const { return m_branch; }
    // The version chosen, and the newest of the branch.
    [[nodiscard]] GitHubClient::Commit version() const;
    [[nodiscard]] QByteArray newest() const;
    // The project folder on this computer (project::unpackedProjectFolderFor()).
    [[nodiscard]] QString folder() const { return m_folder; }

private:
    void loadVersions();
    void updateState();
    void setFolder(const QString& folder);

    GitHubClient& m_client;
    QString m_branch;
    std::vector<GitHubClient::Commit> m_commits;
    // Answers of an earlier repository are dropped.
    int m_request = 0;
    QComboBox* m_repository = nullptr;
    // Loads the versions a moment after the typing stopped.
    QTimer* m_typing = nullptr;
    QString m_shown;
    QPushButton* m_showButton = nullptr;
    QListWidget* m_versions = nullptr;
    QLabel* m_note = nullptr;
    std::function<QString(const QString&)> m_folderFor;
    QString m_folder;
    // The folder was chosen with Change...: a new repository keeps it.
    bool m_folderChosen = false;
    QLabel* m_folderLabel = nullptr;
    QLabel* m_folderState = nullptr;
    QPushButton* m_okButton = nullptr;
};

}  // namespace colorizing::app
