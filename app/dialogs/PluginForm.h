#pragma once

#include <QCoreApplication>
#include <QWidget>

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "vpx/EditorApi.h"

class QButtonGroup;
class QCheckBox;
class QLabel;

namespace colorizing::app {

// The fields of a plugin's form, one row each, showing the plugin's value of the key, or the
// field's default while it has none: in a window of its own (PluginSettingsDialog) or in the
// plugin's tab of the settings (SettingsDialog::addPluginTab()). The plugin can change its fields
// while they are shown (update()) and hears of the author's changes and of pressed buttons.
class PluginForm final : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(PluginForm)

public:
    // values: the plugin's settings by key (empty: not set).
    PluginForm(std::vector<vpx::SettingField> fields,
               const std::map<std::string, std::string>& values,
               QWidget* parent = nullptr);

    [[nodiscard]] const std::vector<vpx::SettingField>& fields() const { return m_fields; }
    // The form's values by key: a checkbox or consent "1" or "0", a choice its value; notes,
    // images and buttons have none.
    [[nodiscard]] std::map<std::string, std::string> values() const;
    // Those of them kept as the plugin's settings.
    [[nodiscard]] std::map<std::string, std::string> settingValues() const;
    // The value of one field; nothing for no such field with a value.
    [[nodiscard]] std::optional<std::string> value(const std::string& key) const;
    // For tests: the field's input (QLineEdit, QCheckBox or QComboBox; a file field's
    // QLineEdit; a radio field's buttons, each with its value as the property "choice").
    [[nodiscard]] QWidget* input(const std::string& key) const;
    // For tests: the field's row (the input, a file field's row with its button, a note's text,
    // an image field's pictures, a button in its row), its label and its help line.
    [[nodiscard]] QWidget* row(const std::string& key) const;
    [[nodiscard]] QLabel* rowLabel(const std::string& key) const;
    [[nodiscard]] QLabel* helpLabel(const std::string& key) const;
    // Whether every consent box is checked.
    [[nodiscard]] bool canAccept() const;
    // Runs when canAccept() may have changed.
    void setAcceptAction(std::function<void()> changed);

    // Runs with the field's key when the author changes its value (not when update() does).
    void setChangedAction(std::function<void(const std::string& key)> changed);
    // Runs with the field's key when the author presses a button field.
    void setPressedAction(std::function<void(const std::string& key)> pressed);
    // Changes the field; false, changing nothing, for no such field or a change it cannot
    // take (see SetFormField in plugin-api/ColorizingDMDPlugin.h).
    bool update(const std::string& key, const vpx::FormFieldUpdate& update);

private:
    struct Row {
        // The label beside the field; for a checkbox the box itself has the text.
        QLabel* label = nullptr;
        // What is shown and enabled with the field.
        QWidget* field = nullptr;
        // Where the value is: nullptr for a note and an image.
        QWidget* input = nullptr;
        // A radio field's buttons, in input.
        QButtonGroup* radios = nullptr;
        QLabel* help = nullptr;
    };

    void updateAccept();
    void changed(const std::string& key);
    void pressed(const std::string& key);
    [[nodiscard]] std::optional<std::size_t> indexOf(const std::string& key) const;
    void showRow(std::size_t index);
    void fillImages(std::size_t index);
    void fillRadios(std::size_t index, const std::string& value);

    std::vector<vpx::SettingField> m_fields;
    std::vector<Row> m_rows;
    std::vector<QCheckBox*> m_consents;
    std::function<void()> m_acceptChanged;
    std::function<void(const std::string&)> m_changed;
    std::function<void(const std::string&)> m_pressed;
};

}  // namespace colorizing::app
