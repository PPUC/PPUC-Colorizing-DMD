#include "dialogs/GitHubSaveDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QVBoxLayout>

#include "team/GitHubSave.h"

namespace colorizing::app {

GitHubSaveDialog::GitHubSaveDialog(const QString& linked,
                                   const QString& proposedName,
                                   bool everySave,
                                   const QStringList& steps,
                                   QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Save to GitHub"));
    auto* layout = new QVBoxLayout(this);
    auto* intro = new QLabel(
        tr("The project is saved as usual and then committed to a GitHub repository, a file "
           "per frame, mask, background and sprite. Every commit lists the steps since the last "
           "save, and GitHub keeps every version."),
        this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    m_newButton = new QRadioButton(tr("New private repository"), this);
    m_newName = new QLineEdit(proposedName, this);
    m_newName->setObjectName(QStringLiteral("newRepositoryName"));
    form->addRow(m_newButton, m_newName);
    m_existingButton = new QRadioButton(tr("Repository"), this);
    m_existingName = new QLineEdit(linked, this);
    m_existingName->setObjectName(QStringLiteral("existingRepository"));
    m_existingName->setPlaceholderText(tr("owner/name or https://github.com/owner/name"));
    form->addRow(m_existingButton, m_existingName);
    layout->addLayout(form);
    (linked.isEmpty() ? m_newButton : m_existingButton)->setChecked(true);

    m_everySave = new QCheckBox(tr("Every Save commits to this repository too"), this);
    m_everySave->setChecked(everySave);
    layout->addWidget(m_everySave);

    layout->addWidget(new QLabel(tr("Message (optional):"), this));
    m_message = new QLineEdit(this);
    m_message->setObjectName(QStringLiteral("message"));
    layout->addWidget(m_message);
    layout->addWidget(new QLabel(tr("The steps since the last save, listed in the commit:"), this));
    m_steps = new QPlainTextEdit(this);
    m_steps->setReadOnly(true);
    m_steps->setPlainText(steps.isEmpty() ? tr("(none)") : steps.join(QLatin1Char('\n')));
    m_steps->setMaximumHeight(120);
    layout->addWidget(m_steps);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_okButton = buttons->button(QDialogButtonBox::Ok);
    m_okButton->setText(tr("Save to GitHub"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    for (QRadioButton* button : {m_newButton, m_existingButton}) {
        connect(button, &QRadioButton::toggled, this, [this]() { updateState(); });
    }
    for (QLineEdit* edit : {m_newName, m_existingName}) {
        connect(edit, &QLineEdit::textChanged, this, [this]() { updateState(); });
    }
    updateState();
}

GitHubSaveDialog::Choice GitHubSaveDialog::choice() const
{
    Choice choice;
    choice.create = m_newButton->isChecked();
    choice.repository = choice.create ? m_newName->text().trimmed()
                                      : gitHubRepositoryFromInput(m_existingName->text());
    choice.everySave = m_everySave->isChecked();
    choice.message = m_message->text().trimmed();
    return choice;
}

void GitHubSaveDialog::updateState()
{
    static const QRegularExpression name(QStringLiteral("^[A-Za-z0-9._-]+$"));
    m_newName->setEnabled(m_newButton->isChecked());
    m_existingName->setEnabled(m_existingButton->isChecked());
    const bool valid = m_newButton->isChecked()
                           ? name.match(m_newName->text().trimmed()).hasMatch()
                           : !gitHubRepositoryFromInput(m_existingName->text()).isEmpty();
    m_okButton->setEnabled(valid);
}

}  // namespace colorizing::app
