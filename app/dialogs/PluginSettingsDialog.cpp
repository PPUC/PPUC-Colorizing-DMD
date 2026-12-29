#include "dialogs/PluginSettingsDialog.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace colorizing::app {

PluginSettingsDialog::PluginSettingsDialog(const QString& title,
                                           const QString& acceptLabel,
                                           std::vector<vpx::SettingField> fields,
                                           const std::map<std::string, std::string>& values,
                                           QWidget* parent,
                                           const std::vector<std::string>& extraButtons)
    : QDialog(parent)
    , m_form(new PluginForm(std::move(fields), values, this))
{
    setWindowTitle(title.isEmpty() ? tr("Plugin settings") : title);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    if (acceptLabel.isEmpty()) {
        m_accept = buttons->addButton(QDialogButtonBox::Save);
    } else {
        m_accept = buttons->addButton(acceptLabel, QDialogButtonBox::AcceptRole);
    }
    m_accept->setDefault(true);
    for (std::size_t index = 0; index < extraButtons.size(); ++index) {
        QPushButton* button = buttons->addButton(QString::fromStdString(extraButtons[index]),
                                                 QDialogButtonBox::ActionRole);
        const int result = vpx::kFormButton + static_cast<int>(index);
        connect(button, &QPushButton::clicked, this, [this, result]() { done(result); });
        m_extraButtons.push_back(button);
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_form);
    layout->addWidget(buttons);
    m_form->setAcceptAction([this]() { m_accept->setEnabled(canAccept()); });
    m_accept->setEnabled(canAccept());
}

void PluginSettingsDialog::accept()
{
    if (canAccept()) {
        QDialog::accept();
    }
}

void PluginSettingsDialog::setChangedAction(std::function<void(const std::string& key)> changed)
{
    m_form->setChangedAction(std::move(changed));
}

bool PluginSettingsDialog::update(const std::string& key, const vpx::FormFieldUpdate& update)
{
    if (!m_form->update(key, update)) {
        return false;
    }
    growToContent();
    return true;
}

void PluginSettingsDialog::growToContent()
{
    // A window does not grow by itself when a wrapped text needs more lines or a field appears;
    // the fields would lie over each other.
    m_form->layout()->activate();
    layout()->invalidate();
    layout()->activate();
    int needed = layout()->hasHeightForWidth() ? layout()->totalHeightForWidth(width())
                                               : layout()->totalMinimumSize().height();
    if (const QScreen* shownOn = screen()) {
        needed = std::min(needed, shownOn->availableGeometry().height());
    }
    if (height() < needed) {
        resize(width(), needed);
    }
}

QPushButton* PluginSettingsDialog::extraButton(std::size_t index) const
{
    return index < m_extraButtons.size() ? m_extraButtons[index] : nullptr;
}

}  // namespace colorizing::app
