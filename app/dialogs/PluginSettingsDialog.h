#pragma once

#include <QCoreApplication>
#include <QDialog>

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "dialogs/PluginForm.h"

class QLabel;
class QPushButton;
class QWidget;

namespace colorizing::app {

// A plugin's form in a window (the editor API's EditSettings, ShowForm and ShowLiveForm). A
// consent box shows unchecked, and the form is accepted only while every consent box is
// checked. A live form's extra buttons close it with vpx::kFormButton plus their index as the
// result.
class PluginSettingsDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(PluginSettingsDialog)

public:
    // values: the plugin's settings by key (empty: not set). acceptLabel: the accept button's
    // text; empty for Save.
    PluginSettingsDialog(const QString& title,
                         const QString& acceptLabel,
                         std::vector<vpx::SettingField> fields,
                         const std::map<std::string, std::string>& values,
                         QWidget* parent = nullptr,
                         const std::vector<std::string>& extraButtons = {});

    // Those of the form, see PluginForm.
    [[nodiscard]] std::map<std::string, std::string> values() const { return m_form->values(); }
    [[nodiscard]] std::map<std::string, std::string> settingValues() const
    {
        return m_form->settingValues();
    }
    [[nodiscard]] std::optional<std::string> value(const std::string& key) const
    {
        return m_form->value(key);
    }
    [[nodiscard]] QWidget* input(const std::string& key) const { return m_form->input(key); }
    [[nodiscard]] QWidget* row(const std::string& key) const { return m_form->row(key); }
    [[nodiscard]] QLabel* rowLabel(const std::string& key) const { return m_form->rowLabel(key); }
    [[nodiscard]] QLabel* helpLabel(const std::string& key) const
    {
        return m_form->helpLabel(key);
    }
    [[nodiscard]] bool canAccept() const { return m_form->canAccept(); }
    void setChangedAction(std::function<void(const std::string& key)> changed);
    bool update(const std::string& key, const vpx::FormFieldUpdate& update);

    // For tests: the accept button and the extra buttons.
    [[nodiscard]] QPushButton* acceptButton() const { return m_accept; }
    [[nodiscard]] QPushButton* extraButton(std::size_t index) const;

    void accept() override;

private:
    // Makes the window as high as its fields need now; it never shrinks.
    void growToContent();

    PluginForm* m_form = nullptr;
    std::vector<QPushButton*> m_extraButtons;
    QPushButton* m_accept = nullptr;
};

}  // namespace colorizing::app
