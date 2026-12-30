#include "dialogs/ExportVersionDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

namespace colorizing::app {

ExportVersionDialog::ExportVersionDialog(const edit::ExportState& state,
                                         const std::string& previous,
                                         uint64_t timeMs,
                                         QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Version of the Export"));
    QStringList facts;
    facts << tr("%1 of %2 frames are colorized.").arg(state.colorized).arg(state.frames);
    if (!previous.empty()) {
        const QString last = QString::fromStdString(previous);
        facts << (!state.anyChange ? tr("Nothing changed since version %1.").arg(last)
                  : state.changed > 0
                      ? tr("Frames changed since version %1: %2.").arg(last).arg(state.changed)
                      : tr("No frame changed since version %1, but other parts of the project "
                           "did.")
                            .arg(last));
    }
    const uint64_t minutes = timeMs / 60000;
    facts << tr("Time spent on the project: %1 h %2 min.").arg(minutes / 60).arg(minutes % 60);
    auto* basis = new QLabel(facts.join(QLatin1Char('\n')), this);
    basis->setObjectName(QStringLiteral("basis"));
    basis->setTextFormat(Qt::PlainText);

    m_version = new QLineEdit(
        QString::fromStdString(edit::suggestedExportVersion(state, previous)), this);
    m_version->setObjectName(QStringLiteral("version"));
    m_version->setMaxLength(32);
    m_version->selectAll();
    auto* form = new QFormLayout;
    form->addRow(tr("Version"), m_version);

    auto* note = new QLabel(
        tr("The version is a suggestion; type your own if it does not fit. The editor never "
           "suggests 1.0: only you can say when the colorization is finished. Players find the "
           "version at the start of the .cROMc. Leave it empty to name none."),
        this);
    note->setWordWrap(true);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Export..."));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(basis);
    layout->addLayout(form);
    layout->addWidget(note);
    layout->addWidget(buttons);
    setMinimumWidth(440);
}

std::string ExportVersionDialog::version() const
{
    return edit::cleanExportVersion(m_version->text().toStdString());
}

}  // namespace colorizing::app
