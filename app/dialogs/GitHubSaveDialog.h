#pragma once

#include <QCoreApplication>
#include <QDialog>

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QRadioButton;

namespace colorizing::app {

// File -> Save to GitHub...: the repository the project is saved to (a new private one of the
// signed-in user, or one there already, "owner/name"), whether every Save commits to it too,
// and the message of this commit.
class GitHubSaveDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(GitHubSaveDialog)

public:
    struct Choice {
        // Create the repository first (a private one of the user's, named `repository`).
        bool create = false;
        // A new repository's name, or "owner/name".
        QString repository;
        bool everySave = true;
        // The commit's first line; empty for the editor's.
        QString message;
    };

    // linked: the repository the project is saved to now ("owner/name"), empty for none;
    // proposedName: a new repository's name; steps: the steps since the last save.
    GitHubSaveDialog(const QString& linked,
                     const QString& proposedName,
                     bool everySave,
                     const QStringList& steps,
                     QWidget* parent = nullptr);

    [[nodiscard]] Choice choice() const;

private:
    void updateState();

    QRadioButton* m_newButton = nullptr;
    QRadioButton* m_existingButton = nullptr;
    QLineEdit* m_newName = nullptr;
    QLineEdit* m_existingName = nullptr;
    QCheckBox* m_everySave = nullptr;
    QLineEdit* m_message = nullptr;
    QPlainTextEdit* m_steps = nullptr;
    QPushButton* m_okButton = nullptr;
};

}  // namespace colorizing::app
