#include "dialogs/GitHubOpenDialog.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>

#include "project/ProjectFolder.h"
#include "team/GitHubSave.h"

namespace colorizing::app {

GitHubOpenDialog::GitHubOpenDialog(GitHubClient& client,
                                   const QString& repository,
                                   std::function<QString(const QString&)> folderFor,
                                   QWidget* parent)
    : QDialog(parent),
      m_client(client),
      m_folderFor(std::move(folderFor))
{
    setWindowTitle(tr("Open from GitHub"));
    resize(560, 420);
    auto* layout = new QVBoxLayout(this);
    auto* intro = new QLabel(
        tr("Opens a project saved to GitHub as an unpacked project on this computer. The "
           "newest version is the project as it was saved last; an older one restores the "
           "project as it was then, and the next save commits it as the newest."),
        this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* row = new QHBoxLayout();
    row->addWidget(new QLabel(tr("Repository"), this));
    m_repository = new QComboBox(this);
    m_repository->setObjectName(QStringLiteral("repository"));
    m_repository->setEditable(true);
    m_repository->setInsertPolicy(QComboBox::NoInsert);
    m_repository->lineEdit()->setPlaceholderText(
        tr("owner/name or https://github.com/owner/name"));
    m_repository->setEditText(repository);
    row->addWidget(m_repository, 1);
    m_showButton = new QPushButton(tr("Show Versions"), this);
    row->addWidget(m_showButton);
    layout->addLayout(row);

    m_versions = new QListWidget(this);
    m_versions->setObjectName(QStringLiteral("versions"));
    layout->addWidget(m_versions, 1);
    m_note = new QLabel(this);
    m_note->setObjectName(QStringLiteral("note"));
    m_note->setWordWrap(true);
    layout->addWidget(m_note);

    // Where the project goes on this computer: shown, so that nothing is asked after Open.
    auto* folderRow = new QHBoxLayout();
    folderRow->addWidget(new QLabel(tr("The project goes into:"), this));
    m_folderLabel = new QLabel(this);
    m_folderLabel->setObjectName(QStringLiteral("folder"));
    m_folderLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_folderLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    folderRow->addWidget(m_folderLabel, 1);
    auto* changeButton = new QPushButton(tr("Change..."), this);
    folderRow->addWidget(changeButton);
    layout->addLayout(folderRow);
    m_folderState = new QLabel(this);
    m_folderState->setObjectName(QStringLiteral("folderState"));
    m_folderState->setWordWrap(true);
    layout->addWidget(m_folderState);
    connect(changeButton, &QPushButton::clicked, this, [this]() {
        // A folder picker: Windows' save dialog cannot choose a folder that exists.
        const QString chosen = QFileDialog::getExistingDirectory(
            this, tr("Folder for the Project"), QFileInfo(m_folder).absolutePath());
        if (chosen.isEmpty()) {
            return;
        }
        const QString name = this->repository().section(QLatin1Char('/'), 1);
        m_folderChosen = true;
        setFolder(QString::fromStdString(project::unpackedProjectFolderFor(
            chosen.toStdString(), (name.isEmpty() ? QStringLiteral("project") : name)
                                      .toStdString())));
    });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_okButton = buttons->button(QDialogButtonBox::Ok);
    m_okButton->setText(tr("Open"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    m_typing = new QTimer(this);
    m_typing->setSingleShot(true);
    m_typing->setInterval(600);
    connect(m_typing, &QTimer::timeout, this, [this]() {
        if (!this->repository().isEmpty()) {
            loadVersions();
        }
    });
    connect(m_showButton, &QPushButton::clicked, this, [this]() { loadVersions(); });
    connect(m_repository->lineEdit(), &QLineEdit::returnPressed, this,
            [this]() { loadVersions(); });
    connect(m_repository, &QComboBox::activated, this, [this]() { loadVersions(); });
    connect(m_repository, &QComboBox::editTextChanged, this, [this]() {
        if (this->repository() == m_shown && !m_shown.isEmpty()) {
            return;
        }
        ++m_request;
        if (!m_folderChosen && !this->repository().isEmpty()) {
            setFolder(m_folderFor(this->repository()));
        }
        m_shown.clear();
        m_commits.clear();
        m_versions->clear();
        m_note->clear();
        updateState();
        m_typing->start();
    });
    connect(m_versions, &QListWidget::currentRowChanged, this, [this]() { updateState(); });
    connect(m_versions, &QListWidget::itemDoubleClicked, this, [this]() {
        if (m_okButton->isEnabled()) {
            accept();
        }
    });
    if (!this->repository().isEmpty()) {
        setFolder(m_folderFor(this->repository()));
    }
    updateState();

    // The user's repositories to choose from; typing one works as well.
    const QPointer<GitHubOpenDialog> self(this);
    m_client.listRepositories([self](QStringList names, QString) {
        if (!self || names.isEmpty()) {
            return;
        }
        const QString typed = self->m_repository->currentText();
        const QSignalBlocker blocker(self->m_repository);
        self->m_repository->addItems(names);
        self->m_repository->setEditText(typed);
    });
    if (!this->repository().isEmpty()) {
        loadVersions();
    }
}

QString GitHubOpenDialog::repository() const
{
    return gitHubRepositoryFromInput(m_repository->currentText());
}

GitHubClient::Commit GitHubOpenDialog::version() const
{
    const int row = m_versions->currentRow();
    return row >= 0 && row < static_cast<int>(m_commits.size()) ? m_commits[row]
                                                                 : GitHubClient::Commit{};
}

QByteArray GitHubOpenDialog::newest() const
{
    return m_commits.empty() ? QByteArray() : m_commits.front().sha;
}

void GitHubOpenDialog::loadVersions()
{
    m_typing->stop();
    const QString name = repository();
    if (name.isEmpty()) {
        m_note->setText(tr("Enter the repository as owner/name, or its address."));
        return;
    }
    const int request = ++m_request;
    m_shown = name;
    m_commits.clear();
    m_versions->clear();
    m_note->setText(tr("Asking GitHub..."));
    updateState();
    const QPointer<GitHubOpenDialog> self(this);
    m_client.defaultBranch(name, [self, request, name](QString branch, QString error) {
        if (!self || request != self->m_request) {
            return;
        }
        if (!error.isEmpty()) {
            self->m_note->setText(tr("GitHub did not answer: %1").arg(error));
            return;
        }
        self->m_branch = branch;
        self->m_client.listCommits(
            name, branch,
            [self, request](std::vector<GitHubClient::Commit> commits, QString error) {
                if (!self || request != self->m_request) {
                    return;
                }
                if (!error.isEmpty()) {
                    self->m_note->setText(tr("GitHub did not answer: %1").arg(error));
                    return;
                }
                self->m_commits = std::move(commits);
                for (std::size_t index = 0; index < self->m_commits.size(); ++index) {
                    const GitHubClient::Commit& commit = self->m_commits[index];
                    const QDateTime when =
                        QDateTime::fromString(commit.date, Qt::ISODate).toLocalTime();
                    self->m_versions->addItem(
                        QStringLiteral("%1  %2  %3  %4  %5")
                            .arg(index == 0 ? tr("[newest]") : tr("[restore point]"),
                                 QLocale().toString(when, QLocale::ShortFormat),
                                 QString::fromLatin1(commit.sha.left(7)), commit.author,
                                 commit.message.section(QLatin1Char('\n'), 0, 0)));
                }
                self->m_note->setText(self->m_commits.empty()
                                          ? tr("The repository has no versions yet.")
                                          : tr("%n version(s); the first is the newest.",
                                               nullptr,
                                               static_cast<int>(self->m_commits.size())));
                if (!self->m_commits.empty()) {
                    self->m_versions->setCurrentRow(0);
                }
                self->updateState();
            });
    });
}

void GitHubOpenDialog::setFolder(const QString& folder)
{
    m_folder = folder;
    m_folderLabel->setText(QDir::toNativeSeparators(folder));
    m_folderLabel->setToolTip(QDir::toNativeSeparators(folder));
    updateState();
}

void GitHubOpenDialog::updateState()
{
    const int row = m_versions->currentRow();
    // What happens with the folder, so that a folder that is not there yet reads as one that
    // Open makes.
    const QFileInfo place(m_folder);
    const bool fileThere = place.isFile();
    if (m_folder.isEmpty()) {
        m_folderState->clear();
    } else if (fileThere) {
        m_folderState->setText(tr("A project file has this name, so the folder cannot be made "
                                  "there."));
    } else if (QFileInfo::exists(QDir(m_folder).filePath(QStringLiteral("manifest.json")))) {
        m_folderState->setText(tr("This folder holds the project already: Open brings it to the "
                                  "version chosen, or opens it as it is when it holds that "
                                  "version."));
    } else if (place.isDir() && !QDir(m_folder).isEmpty()) {
        m_folderState->setText(tr("This folder exists: the project's files go into it, its "
                                  "other files stay."));
    } else {
        m_folderState->setText(tr("A new folder, made when you open the project."));
    }
    m_okButton->setEnabled(row >= 0 && !m_commits.empty() && !m_folder.isEmpty() && !fileThere);
    if (fileThere) {
        m_note->setText(tr("%1 is a project file, not a folder: choose another folder with "
                           "Change....")
                            .arg(QDir::toNativeSeparators(m_folder)));
        return;
    }
    // An earlier version is a restore: said on the button and below the list.
    const bool restore = row > 0;
    m_okButton->setText(restore ? tr("Restore This Version") : tr("Open"));
    if (restore) {
        m_note->setText(tr("Restores the project as it was in this version. It opens with "
                           "unsaved changes; the next save makes it the newest version on "
                           "GitHub, and the versions after it stay in the history."));
    } else if (row == 0 && m_commits.size() > 1) {
        m_note->setText(tr("The newest version. Choose an earlier one to go back to it."));
    }
}

}  // namespace colorizing::app
