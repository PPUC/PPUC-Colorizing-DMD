#pragma once

#include <QCoreApplication>
#include <QDialog>
#include <QStringList>

#include <vector>

#include "Appearance.h"
#include "DmdOutput.h"
#include "DynamicZoneMode.h"
#include "KeyboardShortcuts.h"
#include "Signing.h"
#include "SpeakerLightView.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QTabWidget;
class QToolButton;

namespace colorizing::app {

class DmdOutputSettingsPage;
class PluginForm;
class ShortcutsSettingsPage;
class SigningSettingsPage;

// The editor's settings, one page per topic: Appearance (the theme, the language, how the canvas
// draws DMD pixels), DMD Output, Plugins, Projects (the author's name), Signing (the author's
// signing key), Shortcuts, and one per plugin that has settings. It only shows and collects them;
// the caller stores and applies what it returns.
class SettingsDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(SettingsDialog)

public:
    enum class Page {
        Appearance,
        DmdOutput,
        Plugins,
        Projects,
        Signing,
        Shortcuts,
    };

    SettingsDialog(Theme theme,
                   const DmdRenderOptions& canvas,
                   const DmdOutputSettings& dmdOutput,
                   bool dmdOutputAvailable,
                   QWidget* parent = nullptr);

    void showPage(Page page);

    [[nodiscard]] Theme theme() const;
    // As Translations.h has it: empty to follow the system.
    void setLanguage(const QString& language);
    [[nodiscard]] QString language() const;
    [[nodiscard]] DmdRenderOptions canvasOptions() const;
    // The speaker light preview beside the canvas and in the frame tester.
    void setSpeakerLightPreview(const SpeakerLightPreviewOptions& options);
    [[nodiscard]] SpeakerLightPreviewOptions speakerLightPreview() const;
    // The sprite list's thumbnails (Appearance.h).
    void setSpriteThumbnailsZoomed(bool zoomed);
    [[nodiscard]] bool spriteThumbnailsZoomed() const;
    // How dynamic zones are painted (DynamicZoneMode.h).
    void setDynamicZoneOptions(const DynamicZoneOptions& options);
    [[nodiscard]] DynamicZoneOptions dynamicZoneOptions() const;
    [[nodiscard]] DmdOutputSettings dmdOutputSettings() const;
    // Who saves (AuthorName.h).
    void setAuthorName(const QString& name);
    [[nodiscard]] QString authorName() const;
    // The author's signing key (Signing.h).
    void setSigningKey(const AuthorSigningKey& key);
    [[nodiscard]] AuthorSigningKey signingKey() const;
    [[nodiscard]] SigningSettingsPage* signingPage() const { return m_signingPage; }

    // The editor's plugins that can be chosen, and those chosen (EditorPlugins).
    struct PluginChoice {
        QString id;
        QString name;
        QString description;
        QString version;
        // Listed checked, and cannot be unchecked: the editor loads it itself (builtInUse:
        // for what).
        bool builtIn = false;
        QString builtInUse;
    };
    void setPlugins(const std::vector<PluginChoice>& plugins, const QStringList& enabled);
    // The folder for the plugins the user installs, shown with a button that opens it (and
    // makes it if it is not there yet). Empty: neither is shown.
    void setUserPluginFolder(const QString& folder);
    // The menu entries and their keys (KeyboardShortcuts).
    void setShortcuts(std::vector<ShortcutEntry> entries);
    [[nodiscard]] const std::vector<ShortcutEntry>& shortcuts() const;
    [[nodiscard]] QStringList enabledPlugins() const;
    // A plugin's own page, behind the editor's; takes the form over.
    void addPluginTab(const QString& title, PluginForm* form);
    // For tests: the pages, in order.
    [[nodiscard]] const QTabWidget* tabs() const { return m_tabs; }

private:
    void setOffPixelColorShown(const QColor& color);

    QTabWidget* m_tabs = nullptr;
    QComboBox* m_themeComboBox = nullptr;
    QComboBox* m_languageComboBox = nullptr;
    QComboBox* m_pixelShapeComboBox = nullptr;
    QSpinBox* m_pixelSizeSpinBox = nullptr;
    QToolButton* m_offPixelColorButton = nullptr;
    QColor m_offPixelColor;
    QCheckBox* m_spriteThumbnailsZoomed = nullptr;
    QComboBox* m_dynamicLeftButton = nullptr;
    QCheckBox* m_dynamicZonesOnOriginal = nullptr;
    QCheckBox* m_speakersShown = nullptr;
    QComboBox* m_speakerShape = nullptr;
    QSpinBox* m_speakerLeds = nullptr;
    QComboBox* m_leftChannel = nullptr;
    QComboBox* m_rightChannel = nullptr;
    DmdOutputSettingsPage* m_dmdOutputPage = nullptr;
    ShortcutsSettingsPage* m_shortcutsPage = nullptr;
    SigningSettingsPage* m_signingPage = nullptr;
    QLineEdit* m_authorNameEdit = nullptr;
    QListWidget* m_pluginList = nullptr;
    QLabel* m_pluginNote = nullptr;
    QWidget* m_userPluginRow = nullptr;
    QLabel* m_userPluginFolder = nullptr;
    QString m_userPluginPath;
};

}  // namespace colorizing::app
