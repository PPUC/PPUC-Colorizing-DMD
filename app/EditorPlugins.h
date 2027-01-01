#pragma once

#include <QCoreApplication>
#include <QDialog>
#include <QMessageBox>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <vector>

#include "dialogs/PictureReviewDialog.h"
#include "dialogs/PluginSettingsDialog.h"
#include "vpx/EditorApi.h"

class QAction;
class QMenu;
class QWidget;

namespace colorizing::app {

class GitHubClient;
class HttpTransport;
class PluginStoreDialog;
class SettingsDialog;
struct StorePlugin;

// The editor's plugins: VPX plugins in the plugin folder that use the editor API
// (plugin-api/ColorizingDMDPlugin.h), chosen under Settings -> Plugins and loaded at the
// editor's start. DMDUtil is not one of them: the DMD output loads it.
//
// It answers the editor API (vpx::EditorBackend) with what the window gives it, runs the
// plugin bus while a plugin is loaded, and tells the plugins when the project or the selection
// changed.
class EditorPlugins final : public vpx::EditorBackend {
    Q_DECLARE_TR_FUNCTIONS(EditorPlugins)

public:
    // What the window provides.
    struct Window {
        QWidget* parent = nullptr;
        // The Plugins menu, shown while it has entries (the editor's own, such as the plugin
        // store, or a plugin's).
        QMenu* menu = nullptr;
        std::function<const document::ProjectDocument*()> document;
        std::function<document::ProjectDocument*()> editableDocument;
        // Records an applied command as one undoable step (a plugin's edit batch); false when
        // the editor refused it and took it back.
        std::function<bool(std::unique_ptr<edit::EditCommand>)> recordEdit;
        std::function<std::optional<std::size_t>()> currentFrame;
        std::function<std::vector<std::size_t>()> selectedFrames;
        std::function<void(std::size_t current, const std::vector<std::size_t>& selected)>
            showFrames;
        std::function<void(const QString& text)> showStatus;
        // What the background and sprite panels show.
        std::function<std::optional<std::size_t>()> currentBackground;
        std::function<std::optional<std::size_t>()> currentSprite;
        // The menu action with this shortcut id (its object name); nullptr for none.
        std::function<QAction*(const QString& id)> menuAction;
        // Whether the author's signing key can sign (canSign()).
        std::function<bool()> canSign;
        // Why the project's settings cannot be changed now (a team member is changing them).
        std::function<std::optional<QString>()> settingsRefusal;
        // The project's release terms were fixed, outside the undo histories.
        std::function<void()> releaseTermsFixed;
        // GitHub as the author, after signing them in when signed out; nullptr when they did
        // not sign in.
        std::function<GitHubClient*()> gitHub;
    };

    // The editor actions a plugin may run with RunEditorAction (editor API version 12), by the
    // ids of the keyboard shortcut settings: the Edit menu's helpers that work on the frame
    // shown and its selection and open no window. The list only grows, as the API does.
    [[nodiscard]] static const std::vector<std::string>& pluginEditorActionIds();

    explicit EditorPlugins(Window window);
    ~EditorPlugins() override;
    EditorPlugins(const EditorPlugins&) = delete;
    EditorPlugins& operator=(const EditorPlugins&) = delete;

    struct Plugin {
        QString id;
        QString name;
        QString description;
        QString version;
        // Loaded by the editor itself when it needs it (DMDUtil for the DMD output): listed,
        // not chosen. builtInUse says what uses it.
        bool builtIn = false;
        QString builtInUse;
    };
    // The plugins in the plugin folder: the built-in ones and those that can be chosen.
    [[nodiscard]] static std::vector<Plugin> available();
    // The plugins chosen to load at start, kept in the settings.
    [[nodiscard]] static QStringList enabledInSettings();

    // Loads the plugins chosen in the settings. Returns the messages of those that did not load.
    QStringList loadEnabled();
    // Chooses the plugins: loads the new ones, unloads the others, keeps the choice. Returns
    // the messages of those that did not load.
    QStringList setEnabled(const QStringList& ids);
    [[nodiscard]] QStringList loaded() const;

    // Opens the plugin store, which installs into the folder of the user's plugins. transport:
    // for tests, the network without one.
    PluginStoreDialog* openStore(HttpTransport* transport = nullptr);
    // Installs a package of the store and loads the plugin; one installed already is replaced,
    // and stays off if it was. Returns what to tell the author.
    QString installFromStore(const StorePlugin& plugin, const QByteArray& zip);

    // vpx::EditorBackend
    [[nodiscard]] const document::ProjectDocument* document() const override;
    [[nodiscard]] document::ProjectDocument* editableDocument() override;
    bool recordEdit(std::unique_ptr<edit::EditCommand> command) override;
    [[nodiscard]] std::optional<std::size_t> currentFrame() const override;
    [[nodiscard]] std::vector<std::size_t> selectedFrames() const override;
    void showFrames(std::size_t current, const std::vector<std::size_t>& selected) override;
    [[nodiscard]] std::optional<std::size_t> currentBackground() const override;
    [[nodiscard]] std::optional<std::size_t> currentSprite() const override;
    void addMenuEntry(const std::string& pluginId,
                      const std::string& text,
                      std::function<void()> action) override;
    void removeMenuEntries(const std::string& pluginId) override;
    void showMessage(const std::string& pluginId,
                     const std::string& title,
                     const std::string& text) override;
    void showStatus(const std::string& pluginId, const std::string& text) override;
    [[nodiscard]] std::string setting(const std::string& pluginId,
                                      const std::string& key) const override;
    void setSetting(const std::string& pluginId,
                    const std::string& key,
                    const std::string& value) override;
    bool reviewPictures(const std::string& pluginId,
                        const std::string& title,
                        const std::string& undoName,
                        std::vector<vpx::ProposedPicture> pictures,
                        std::function<void(std::size_t applied)> done) override;
    bool editSettings(const std::string& pluginId,
                      const std::string& title,
                      const std::string& acceptLabel,
                      std::vector<vpx::SettingField> fields,
                      std::function<void(bool saved)> done) override;
    void setSettingsTab(const std::string& pluginId,
                        const std::string& title,
                        std::vector<vpx::SettingField> fields,
                        std::function<void()> saved,
                        std::function<void(const std::string& key)> pressed) override;
    bool showLiveForm(const std::string& pluginId,
                      const std::string& title,
                      const std::string& acceptLabel,
                      std::vector<std::string> extraButtons,
                      std::vector<vpx::SettingField> fields,
                      std::function<void(const std::string& key)> changed,
                      std::function<void(int result)> closed) override;
    [[nodiscard]] std::string language() const override;
    [[nodiscard]] bool darkTheme() const override;
    bool runEditorAction(const std::string& id) override;
    [[nodiscard]] bool editorActionEnabled(const std::string& id) const override;
    [[nodiscard]] ReleaseTerms releaseTerms() const override;
    TermsAnswer requestReleaseTerms(const std::string& pluginId, bool askAgain) override;
    void readGitHubFile(const std::string& pluginId,
                        const std::string& repository,
                        const std::string& path,
                        GitHubDone done) override;
    void openGitHubIssue(const std::string& pluginId,
                         const std::string& repository,
                         const std::string& title,
                         const std::string& body,
                         GitHubDone done) override;
    bool checkDump(const std::string& pluginId, const std::string& path, DumpDone done) override;
    [[nodiscard]] std::optional<std::string> formValue(const std::string& pluginId,
                                                       const std::string& key) const override;
    bool updateFormField(const std::string& pluginId,
                         const std::string& key,
                         const vpx::FormFieldUpdate& update) override;
    bool closeForm(const std::string& pluginId) override;

    // Puts the tabs of the loaded plugins into the settings window, which is about to open.
    void addSettingsTabs(SettingsDialog& dialog);
    // The author pressed OK in it: keeps the values and tells the plugins whose values changed.
    void saveSettingsTabs();

    // The plugin's open windows, for tests; nullptr without one.
    [[nodiscard]] PictureReviewDialog* reviewWindow(const std::string& pluginId) const;
    [[nodiscard]] PluginSettingsDialog* settingsWindow(const std::string& pluginId) const;
    // The fields of the plugin's settings tab, for tests; nullptr while the settings are closed.
    [[nodiscard]] PluginForm* settingsForm(const std::string& pluginId) const;
    // The question about the release terms, for tests; nullptr when nobody is asked.
    [[nodiscard]] QMessageBox* termsWindow() const { return m_termsQuestion; }
    // The question whether a plugin may use GitHub, for tests; nullptr when nobody is asked.
    [[nodiscard]] QMessageBox* gitHubWindow() const { return m_gitHubQuestion; }
    // Applies the chosen pictures of the plugin's review window (its Apply button).
    void applyReview(const std::string& pluginId);

    // Runs the plugin bus once and tells the plugins about changes (the timer does this while
    // a plugin is loaded; for tests).
    void tick();

private:
    // The name of the plugin's plugin.cfg, or its ID.
    [[nodiscard]] static QString pluginName(const std::string& pluginId);
    bool load(const QString& id, QStringList& errors);
    void unload(const QString& id);
    void updateMenu();
    // Closes the plugin's windows without telling it (it is unloading).
    void closeWindows(const std::string& pluginId);
    void runDumpCheck();
    // Opens the plugin's form; false when it has one open.
    bool openForm(const std::string& pluginId,
                  const std::string& title,
                  const std::string& acceptLabel,
                  std::vector<std::string> extraButtons,
                  std::vector<vpx::SettingField> fields,
                  bool live,
                  std::function<void(int result)> closed);

    Window m_window;
    QStringList m_loaded;
    // The plugin store's network, from its first use on, and its window.
    std::unique_ptr<HttpTransport> m_storeTransport;
    QPointer<QDialog> m_storeWindow;
    QTimer m_timer;
    std::map<std::string, std::vector<QAction*>> m_menuEntries;
    // A plugin's open review window: the project and revision it was proposed for, and what to
    // tell the plugin when it closes.
    struct Review {
        QPointer<PictureReviewDialog> dialog;
        const document::ProjectDocument* document = nullptr;
        uint64_t revision = 0;
        std::string undoName;
        std::function<void(std::size_t)> done;
    };
    std::map<std::string, Review> m_reviews;
    // A plugin's open form (EditSettings, ShowForm, ShowLiveForm) and what to tell the plugin
    // when it closes.
    struct Settings {
        QPointer<PluginSettingsDialog> dialog;
        bool live = false;
        std::function<void(int)> closed;
    };
    std::map<std::string, Settings> m_settings;
    // The plugins' tabs in the settings window; form while it is open.
    struct SettingsTab {
        std::string title;
        std::vector<vpx::SettingField> fields;
        std::function<void()> saved;
        std::function<void(const std::string&)> pressed;
        QPointer<PluginForm> form;
    };
    std::map<std::string, SettingsTab> m_settingsTabs;
    // The settings window with the tabs, while it is open.
    QPointer<QWidget> m_settingsWindow;
    // A live form while the plugin hears that it closed: its values can still be read, and the
    // plugin can open the next form.
    std::map<std::string, QPointer<PluginSettingsDialog>> m_closingForms;
    // Fixes the open project's release terms for the plugin and says so; false when the
    // project's settings cannot be changed now.
    bool fixReleaseTerms(const QString& pluginName);

    // The question about the release terms, the project and the plugin it is asked for.
    QPointer<QMessageBox> m_termsQuestion;
    std::string m_termsPlugin;
    // The projects whose author declined, until the editor ends.
    std::set<std::string> m_termsDeclined;
    // A plugin's requests to GitHub that are not answered yet. An answer looks its request up
    // here: it is gone when the plugin unloaded or the window closed meanwhile.
    struct GitHubRequest {
        std::string pluginId;
        QString repository;
        std::function<void(GitHubClient&, GitHubDone)> send;
        GitHubDone done;
    };
    using GitHubRequests = std::map<uint64_t, GitHubRequest>;
    void requestGitHub(GitHubRequest request);
    // Sends the request with this number, after asking the author where they have not allowed
    // it yet. One question at a time; the requests waiting for it go on with the answer.
    void proceedGitHub(uint64_t number);
    void sendGitHub(uint64_t number);
    static void answerGitHub(const std::weak_ptr<GitHubRequests>& requests,
                             uint64_t number,
                             GitHubResult result,
                             const std::string& data);
    std::shared_ptr<GitHubRequests> m_gitHubRequests = std::make_shared<GitHubRequests>();
    uint64_t m_gitHubNumber = 0;
    // The check a plugin asked for, until it was told the result.
    struct DumpRequest {
        std::string pluginId;
        std::string path;
        DumpDone done;
    };
    std::optional<DumpRequest> m_dumpRequest;
    // While a check runs: plugins wait, as they could change the project under it.
    bool m_checkingDump = false;
    QPointer<QMessageBox> m_gitHubQuestion;
    std::string m_gitHubPlugin;
    // The parent of what runs later, so that it does not after the window is gone.
    QObject m_gitHubContext;

    // What the plugins were last told about.
    const document::ProjectDocument* m_toldDocument = nullptr;
    uint64_t m_toldRevision = 0;
    std::optional<std::size_t> m_toldCurrent;
    std::vector<std::size_t> m_toldSelection;
};

}  // namespace colorizing::app
