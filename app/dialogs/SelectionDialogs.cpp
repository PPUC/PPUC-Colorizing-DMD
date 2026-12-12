#include "dialogs/SelectionDialogs.h"

#include <utility>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace colorizing::app {

AutoSelectDialog::AutoSelectDialog(QWidget* parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("autoSelectDialog"));
    setWindowTitle(tr("Auto Select"));
    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    m_offset = new QSpinBox(this);
    m_offset->setRange(0, 256);
    m_offset->setToolTip(tr("First row or column of the first stripe"));
    m_selected = new QSpinBox(this);
    m_selected->setRange(1, 256);
    m_selected->setToolTip(tr("Rows or columns selected in each stripe"));
    m_skipped = new QSpinBox(this);
    m_skipped->setRange(1, 256);
    m_skipped->setToolTip(tr("Rows or columns left out between two stripes"));
    m_columns = new QCheckBox(tr("Columns instead of rows"), this);
    form->addRow(tr("Offset"), m_offset);
    //: Number of rows or columns selected in each stripe
    form->addRow(tr("Selected"), m_selected);
    //: Number of rows or columns left out between two stripes
    form->addRow(tr("Skipped"), m_skipped);
    form->addRow(m_columns);
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Select"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    setPattern(edit::StripePattern{});
}

void AutoSelectDialog::setPattern(const edit::StripePattern& pattern)
{
    m_offset->setValue(pattern.offset);
    m_selected->setValue(pattern.selected);
    m_skipped->setValue(pattern.skipped);
    m_columns->setChecked(pattern.columns);
}

edit::StripePattern AutoSelectDialog::pattern() const
{
    return edit::StripePattern{m_offset->value(),
                               m_selected->value(),
                               m_skipped->value(),
                               m_columns->isChecked()};
}

BrightnessDialog::BrightnessDialog(bool hasSelection,
                                   const QString& otherPlaneName,
                                   QWidget* parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("brightnessDialog"));
    setWindowTitle(tr("Brightness"));
    auto* layout = new QVBoxLayout(this);
    auto* intro = new QLabel(
        hasSelection ? tr("Brightness of the selected pixels on the selected frames, in percent "
                          "of their color (below 100 darker, above brighter).")
                     : tr("Brightness of the whole picture of the selected frames, in percent "
                          "of its colors (below 100 darker, above brighter). Select pixels to "
                          "change only those."),
        this);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    auto* form = new QFormLayout();
    m_percent = new QSpinBox(this);
    m_percent->setRange(0, 2000);
    m_percent->setSingleStep(5);
    m_percent->setSuffix(tr(" %"));
    form->addRow(tr("Brightness"), m_percent);
    layout->addLayout(form);
    if (!otherPlaneName.isEmpty()) {
        m_otherPlane = new QCheckBox(tr("Also on the %1 picture").arg(otherPlaneName), this);
        m_otherPlane->setToolTip(
            hasSelection ? tr("The same pixels on the %1 picture, where a frame has one")
                               .arg(otherPlaneName)
                         : tr("The whole %1 picture too, where a frame has one")
                               .arg(otherPlaneName));
        layout->addWidget(m_otherPlane);
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    m_percent->setFocus();
}

void BrightnessDialog::setPercent(int percent)
{
    m_percent->setValue(percent);
    m_percent->selectAll();
}

void BrightnessDialog::setOtherPlane(bool otherPlane)
{
    if (m_otherPlane) {
        m_otherPlane->setChecked(otherPlane);
    }
}

int BrightnessDialog::percent() const
{
    return m_percent->value();
}

bool BrightnessDialog::otherPlane() const
{
    return m_otherPlane && m_otherPlane->isChecked();
}

AutoCopyDialog::AutoCopyDialog(bool hasSelectedFrames,
                               std::function<QString(bool selectedFramesOnly)> describe,
                               QWidget* parent)
    : QDialog(parent),
      m_describe(std::move(describe))
{
    setObjectName(QStringLiteral("autoCopyDialog"));
    setWindowTitle(tr("Auto Copy"));
    auto* layout = new QVBoxLayout(this);
    auto* intro = new QLabel(tr("Copy the current frame's colorization inside the selection to "
                                "every frame whose original frame shows the same there."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    m_allFrames = new QRadioButton(tr("All frames"), this);
    m_selectedFrames = new QRadioButton(tr("Selected frames only"), this);
    m_selectedFrames->setEnabled(hasSelectedFrames);
    m_allFrames->setChecked(true);
    layout->addWidget(m_allFrames);
    layout->addWidget(m_selectedFrames);
    m_summary = new QLabel(this);
    m_summary->setObjectName(QStringLiteral("autoCopySummary"));
    m_summary->setWordWrap(true);
    layout->addWidget(m_summary);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Apply"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    connect(m_allFrames, &QRadioButton::toggled, this, [this](bool) { refresh(); });
    refresh();
}

bool AutoCopyDialog::selectedFramesOnly() const
{
    return m_selectedFrames->isChecked();
}

void AutoCopyDialog::refresh()
{
    if (m_describe) {
        m_summary->setText(m_describe(selectedFramesOnly()));
    }
}

}  // namespace colorizing::app
