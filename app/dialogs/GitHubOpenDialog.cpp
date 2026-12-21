#include "dialogs/GitHubOpenDialog.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace colorizing::app {

GitHubOpenDialog::GitHubOpenDialog(GitHubClient& client,
                                   const QString& repository,
                                   QWidget* parent)
    : QDialog(parent),
      m_client(client)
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
    m_repository = new QLineEdit(repository, this);
    m_repository->setObjectName(QStringLiteral("repository"));
    m_repository->setPlaceholderText(tr("owner/name"));
    row->addWidget(m_repository, 1);
    m_showButton = new QPushButton(tr("Show Versions"), this);
    row->addWidget(m_showButton);
    layout->addLayout(row);

    m_versions = new QListWidget(this);
    m_versions->setObjectName(QStringLiteral("versions"));
    layout->addWidget(m_versions, 1);
    m_note = new QLabel(this);
    m_note->setWordWrap(true);
    layout->addWidget(m_note);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_okButton = buttons->button(QDialogButtonBox::Ok);
    m_okButton->setText(tr("Open"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_showButton, &QPushButton::clicked, this, [this]() { loadVersions(); });
    connect(m_repository, &QLineEdit::returnPressed, this, [this]() { loadVersions(); });
    connect(m_repository, &QLineEdit::textChanged, this, [this]() {
        ++m_request;
        m_commits.clear();
        m_versions->clear();
        m_note->clear();
        updateState();
    });
    connect(m_versions, &QListWidget::currentRowChanged, this, [this]() { updateState(); });
    connect(m_versions, &QListWidget::itemDoubleClicked, this, [this]() {
        if (m_okButton->isEnabled()) {
            accept();
        }
    });
    updateState();
    if (!repository.isEmpty()) {
        loadVersions();
    }
}

QString GitHubOpenDialog::repository() const
{
    return m_repository->text().trimmed();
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
    static const QRegularExpression fullName(QStringLiteral("^[A-Za-z0-9-]+/[A-Za-z0-9._-]+$"));
    const QString name = repository();
    if (!fullName.match(name).hasMatch()) {
        m_note->setText(tr("Enter the repository as owner/name."));
        return;
    }
    const int request = ++m_request;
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
                for (const GitHubClient::Commit& commit : self->m_commits) {
                    const QDateTime when =
                        QDateTime::fromString(commit.date, Qt::ISODate).toLocalTime();
                    self->m_versions->addItem(
                        QStringLiteral("%1  %2  %3  %4")
                            .arg(QLocale().toString(when, QLocale::ShortFormat),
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

void GitHubOpenDialog::updateState()
{
    m_okButton->setEnabled(m_versions->currentRow() >= 0 && !m_commits.empty());
}

}  // namespace colorizing::app
