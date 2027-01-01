#include "EditorPlugins.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QMenu>
#include <QPushButton>
#include <QSettings>

#include <algorithm>
#include <memory>
#include <utility>

#include "Appearance.h"
#include "PluginStore.h"
#include "Translations.h"
#include "dialogs/PluginStoreDialog.h"
#include "dialogs/ProjectTaskDialog.h"
#include "dialogs/SettingsDialog.h"
#include "document/ProjectDocument.h"
#include "edit/EditBatch.h"
#include "edit/EditCommand.h"
#include "runtime/DumpCheck.h"
#include "team/GitHub.h"
#include "vpx/VpxHost.h"

namespace colorizing::app {

namespace {

const QString kEnabledKey = QStringLiteral("plugins/enabled");
// Loaded by the editor itself when it needs them, not chosen here: DMDUtil by the DMD output,
// PUP by the PuP tester.
const QString kDmdUtilId = QStringLiteral("DMDUtil");
const QString kPupId = QStringLiteral("PUP");

QString settingKey(const std::string& pluginId, const std::string& key)
{
    return QStringLiteral("plugins/%1/%2")
        .arg(QString::fromStdString(pluginId), QString::fromStdString(key));
}

// Whether the plugin is in the program's own plugin folder, which goes before the user's.
bool isShipped(const QString& id)
{
    const QString shipped = QString::fromStdString(vpx::Host::pluginDirectory());
    return shipped != QString::fromStdString(vpx::Host::userPluginDirectory()) &&
           findPluginFolder(shipped, id).has_value();
}

// The plugin in the folder of the user's plugins, unless the program's own one is used.
std::optional<PluginFolder> userPlugin(const QString& id)
{
    return isShipped(id) ? std::nullopt
                         : findPluginFolder(
                               QString::fromStdString(vpx::Host::userPluginDirectory()), id);
}

}  // namespace

EditorPlugins::EditorPlugins(Window window)
    : m_window(std::move(window))
{
    vpx::setEditorBackend(this);
    // Plugins hand work to the UI thread through the bus, and learn about changes from here.
    m_timer.setInterval(20);
    QObject::connect(&m_timer, &QTimer::timeout, [this]() { tick(); });
    updateMenu();
}

EditorPlugins::~EditorPlugins()
{
    m_timer.stop();
    for (const QString& id : QStringList(m_loaded)) {
        unload(id);
    }
    delete m_storeWindow.data();
    delete m_termsQuestion.data();
    while (!m_reviews.empty()) {
        closeWindows(m_reviews.begin()->first);
    }
    while (!m_settings.empty()) {
        closeWindows(m_settings.begin()->first);
    }
    vpx::setEditorBackend(nullptr);
}

std::vector<EditorPlugins::Plugin> EditorPlugins::available()
{
    std::vector<Plugin> plugins;
    if (!vpx::Host::isBuiltIn()) {
        return plugins;
    }
    for (const vpx::Host::PluginDescription& plugin : vpx::Host::instance().plugins()) {
        const QString id = QString::fromStdString(plugin.id);
        Plugin entry;
        entry.id = id;
        entry.name = QString::fromStdString(plugin.name);
        entry.description = QString::fromStdString(plugin.description);
        entry.version = QString::fromStdString(plugin.version);
        if (id == kDmdUtilId) {
            entry.builtIn = true;
            entry.builtInUse = tr("DMD output");
        } else if (id == kPupId) {
            entry.builtIn = true;
            entry.builtInUse = tr("PuP tester");
        }
        // The bus describes a plugin as it found it first; the store may have replaced it since.
        if (const std::optional<PluginFolder> installed = userPlugin(id)) {
            entry.version = installed->version;
        }
        plugins.push_back(std::move(entry));
    }
    return plugins;
}

QStringList EditorPlugins::enabledInSettings()
{
    return QSettings().value(kEnabledKey).toStringList();
}

QStringList EditorPlugins::loadEnabled()
{
    QStringList errors;
    for (const QString& id : enabledInSettings()) {
        if (!m_loaded.contains(id)) {
            load(id, errors);
        }
    }
    return errors;
}

QStringList EditorPlugins::setEnabled(const QStringList& ids)
{
    QSettings().setValue(kEnabledKey, ids);
    for (const QString& id : QStringList(m_loaded)) {
        if (!ids.contains(id)) {
            unload(id);
        }
    }
    QStringList errors;
    for (const QString& id : ids) {
        if (!m_loaded.contains(id)) {
            load(id, errors);
        }
    }
    return errors;
}

QStringList EditorPlugins::loaded() const
{
    return m_loaded;
}

PluginStoreDialog* EditorPlugins::openStore(HttpTransport* transport)
{
    if (!transport) {
        if (!m_storeTransport) {
            m_storeTransport = std::make_unique<NetworkTransport>();
        }
        transport = m_storeTransport.get();
    }
    PluginStoreDialog::Editor editor;
    editor.apiVersion = vpx::editorApiVersion();
    editor.installed = [](const QString& id) -> std::optional<PluginStoreDialog::Installed> {
        if (isShipped(id)) {
            const std::optional<PluginFolder> shipped =
                findPluginFolder(QString::fromStdString(vpx::Host::pluginDirectory()), id);
            return PluginStoreDialog::Installed{shipped ? shipped->version : QString(), true};
        }
        if (const std::optional<PluginFolder> plugin = userPlugin(id)) {
            return PluginStoreDialog::Installed{plugin->version, false};
        }
        return std::nullopt;
    };
    editor.install = [this](const StorePlugin& plugin, const QByteArray& zip) {
        return installFromStore(plugin, zip);
    };
    auto* dialog = new PluginStoreDialog(*transport, std::move(editor), m_window.parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    m_storeWindow = dialog;
    // It blocks the editor's other windows: a plugin that is replaced must not have its tab
    // open in the settings.
    dialog->open();
    return dialog;
}

QString EditorPlugins::installFromStore(const StorePlugin& plugin, const QByteArray& zip)
{
    const QString folder = QString::fromStdString(vpx::Host::userPluginDirectory());
    const std::optional<PluginFolder> before = findPluginFolder(folder, plugin.id);
    const bool wasLoaded = m_loaded.contains(plugin.id);
    if (wasLoaded) {
        unload(plugin.id);
    }
    // The library the process keeps although the plugin is unloaded would be used again.
    const bool stays =
        before && vpx::Host::isLibraryInMemory(
                      QDir(before->path).filePath(before->library).toStdString());
    QStringList errors;
    const QString error = installPluginPackage(zip, plugin.id, folder);
    if (!error.isEmpty()) {
        if (wasLoaded) {
            load(plugin.id, errors);
        }
        return tr("Not installed: %1").arg(error);
    }
    if (!before) {
        QStringList enabled = enabledInSettings();
        if (!enabled.contains(plugin.id)) {
            QSettings().setValue(kEnabledKey, enabled << plugin.id);
        }
        vpx::Host::instance().findNewUserPlugins();
    }
    if (!enabledInSettings().contains(plugin.id)) {
        return tr("%1 %2 is installed. It is not in use: check it in Settings -> Plugins.")
            .arg(plugin.name, plugin.version);
    }
    const std::optional<PluginFolder> after = findPluginFolder(folder, plugin.id);
    if (stays || (before && after && before->library != after->library)) {
        return tr("%1 %2 is installed. Restart the editor to use it.")
            .arg(plugin.name, plugin.version);
    }
    if (!load(plugin.id, errors)) {
        return tr("%1 %2 is installed, but did not load: %3")
            .arg(plugin.name, plugin.version, errors.join(QLatin1Char(' ')));
    }
    return tr("%1 %2 is installed and in use.").arg(plugin.name, plugin.version);
}

QString EditorPlugins::pluginName(const std::string& pluginId)
{
    const QString id = QString::fromStdString(pluginId);
    for (const Plugin& plugin : available()) {
        if (plugin.id == id && !plugin.name.isEmpty()) {
            return plugin.name;
        }
    }
    return id;
}

bool EditorPlugins::load(const QString& id, QStringList& errors)
{
    if (id == kDmdUtilId || id == kPupId) {
        return false;
    }
    std::string error;
    if (!vpx::Host::instance().load(id.toStdString(), {}, &error)) {
        errors << tr("Plugin %1: %2").arg(id, QString::fromStdString(error));
        return false;
    }
    m_loaded << id;
    if (!m_timer.isActive()) {
        m_timer.start();
    }
    return true;
}

void EditorPlugins::unload(const QString& id)
{
    vpx::Host::instance().unload(id.toStdString());
    removeMenuEntries(id.toStdString());
    m_settingsTabs.erase(id.toStdString());
    closeWindows(id.toStdString());
    if (m_dumpRequest && m_dumpRequest->pluginId == id.toStdString()) {
        m_dumpRequest.reset();
    }
    vpx::forgetPlugin(id.toStdString());
    m_loaded.removeAll(id);
    if (m_loaded.isEmpty()) {
        m_timer.stop();
    }
}

void EditorPlugins::tick()
{
    if (m_checkingDump) {
        return;
    }
    vpx::Host::instance().process();
    vpx::finishOpenEditBatch();
    const document::ProjectDocument* current = document();
    for (auto& [pluginId, review] : m_reviews) {
        if (review.dialog && !review.dialog->isOutdated() &&
            (current != review.document || current->revision() != review.revision)) {
            review.dialog->setOutdated(tr("The project changed since the plugin made its "
                                          "proposal; it can no longer be applied."));
        }
    }
    const uint64_t revision = current ? current->revision() : 0;
    if (current != m_toldDocument || revision != m_toldRevision) {
        m_toldDocument = current;
        m_toldRevision = revision;
        vpx::notifyProjectChanged();
    }
    const std::optional<std::size_t> frame = currentFrame();
    std::vector<std::size_t> selection = selectedFrames();
    if (frame != m_toldCurrent || selection != m_toldSelection) {
        m_toldCurrent = frame;
        m_toldSelection = std::move(selection);
        vpx::notifySelectionChanged();
    }
}

const document::ProjectDocument* EditorPlugins::document() const
{
    return m_window.document ? m_window.document() : nullptr;
}

document::ProjectDocument* EditorPlugins::editableDocument()
{
    return m_window.editableDocument ? m_window.editableDocument() : nullptr;
}

bool EditorPlugins::recordEdit(std::unique_ptr<edit::EditCommand> command)
{
    return m_window.recordEdit && command && m_window.recordEdit(std::move(command));
}

std::optional<std::size_t> EditorPlugins::currentFrame() const
{
    return m_window.currentFrame ? m_window.currentFrame() : std::nullopt;
}

std::vector<std::size_t> EditorPlugins::selectedFrames() const
{
    return m_window.selectedFrames ? m_window.selectedFrames() : std::vector<std::size_t>{};
}

void EditorPlugins::showFrames(std::size_t current, const std::vector<std::size_t>& selected)
{
    if (m_window.showFrames) {
        m_window.showFrames(current, selected);
    }
}

std::optional<std::size_t> EditorPlugins::currentBackground() const
{
    return m_window.currentBackground ? m_window.currentBackground() : std::nullopt;
}

std::optional<std::size_t> EditorPlugins::currentSprite() const
{
    return m_window.currentSprite ? m_window.currentSprite() : std::nullopt;
}

void EditorPlugins::addMenuEntry(const std::string& pluginId,
                                 const std::string& text,
                                 std::function<void()> action)
{
    if (!m_window.menu) {
        return;
    }
    QAction* entry = m_window.menu->addAction(QString::fromStdString(text));
    QObject::connect(entry, &QAction::triggered, [action = std::move(action)]() { action(); });
    m_menuEntries[pluginId].push_back(entry);
    updateMenu();
}

void EditorPlugins::removeMenuEntries(const std::string& pluginId)
{
    const auto entries = m_menuEntries.find(pluginId);
    if (entries == m_menuEntries.end()) {
        return;
    }
    for (QAction* entry : entries->second) {
        delete entry;
    }
    m_menuEntries.erase(entries);
    updateMenu();
}

void EditorPlugins::updateMenu()
{
    if (m_window.menu) {
        m_window.menu->menuAction()->setVisible(!m_window.menu->actions().isEmpty());
    }
}

void EditorPlugins::showMessage(const std::string&,
                                const std::string& title,
                                const std::string& text)
{
    // Not modal: the plugin's call returns at once, and the text can be selected and copied. In
    // front of the settings while they are open (a button in the plugin's tab), as they block
    // the other windows.
    auto* box = new QMessageBox(QMessageBox::Information, QString::fromStdString(title),
                                QString::fromStdString(text), QMessageBox::Close,
                                m_settingsWindow ? m_settingsWindow.data() : m_window.parent);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setTextInteractionFlags(Qt::TextSelectableByMouse);
    box->setModal(false);
    box->show();
}

void EditorPlugins::showStatus(const std::string&, const std::string& text)
{
    if (m_window.showStatus) {
        m_window.showStatus(QString::fromStdString(text));
    }
}

std::string EditorPlugins::setting(const std::string& pluginId, const std::string& key) const
{
    return QSettings().value(settingKey(pluginId, key)).toString().toStdString();
}

void EditorPlugins::setSetting(const std::string& pluginId,
                               const std::string& key,
                               const std::string& value)
{
    QSettings().setValue(settingKey(pluginId, key), QString::fromStdString(value));
}

bool EditorPlugins::reviewPictures(const std::string& pluginId,
                                   const std::string& title,
                                   const std::string& undoName,
                                   std::vector<vpx::ProposedPicture> pictures,
                                   std::function<void(std::size_t applied)> done)
{
    const document::ProjectDocument* project = document();
    if (!project || pictures.empty() || reviewWindow(pluginId)) {
        return false;
    }
    auto* dialog = new PictureReviewDialog(*project, QString::fromStdString(title),
                                           std::move(pictures), m_window.parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    // Not modal: the author can look at the frames in the editor meanwhile; an edit there
    // outdates the proposal (tick()).
    dialog->setModal(false);
    m_reviews[pluginId] = Review{dialog, project, project->revision(), undoName, std::move(done)};
    dialog->setApplyAction([this, pluginId]() { applyReview(pluginId); });
    QObject::connect(dialog, &QDialog::rejected, [this, pluginId]() {
        const auto review = m_reviews.find(pluginId);
        if (review == m_reviews.end()) {
            return;
        }
        std::function<void(std::size_t)> done = std::move(review->second.done);
        m_reviews.erase(review);
        if (done) {
            done(0);
        }
    });
    dialog->show();
    return true;
}

void EditorPlugins::applyReview(const std::string& pluginId)
{
    const auto review = m_reviews.find(pluginId);
    if (review == m_reviews.end() || !review->second.dialog) {
        return;
    }
    PictureReviewDialog* dialog = review->second.dialog;
    document::ProjectDocument* project = editableDocument();
    if (!project || project != review->second.document ||
        project->revision() != review->second.revision) {
        dialog->setOutdated(tr("The project changed since the plugin made its proposal; it "
                               "can no longer be applied."));
        return;
    }
    const std::vector<std::size_t> chosen = dialog->chosen();
    if (chosen.empty()) {
        return;
    }
    edit::EditBatch batch(review->second.undoName);
    try {
        for (std::size_t index : chosen) {
            batch.add(edit::setPicture(*project, dialog->pictures()[index].picture));
        }
    } catch (const std::exception& error) {
        batch.cancel(*project);
        dialog->setOutdated(tr("The pictures could not be applied: %1")
                                .arg(QString::fromUtf8(error.what())));
        return;
    }
    if (std::unique_ptr<edit::EditBatchCommand> command = batch.finish()) {
        // A refusal is the editor's to explain (the status bar).
        (void)recordEdit(std::move(command));
    }
    std::function<void(std::size_t)> done = std::move(review->second.done);
    m_reviews.erase(review);
    // Closed without rejecting, so that the plugin hears of it once.
    dialog->close();
    if (done) {
        done(chosen.size());
    }
}

bool EditorPlugins::editSettings(const std::string& pluginId,
                                 const std::string& title,
                                 const std::string& acceptLabel,
                                 std::vector<vpx::SettingField> fields,
                                 std::function<void(bool saved)> done)
{
    return openForm(pluginId, title, acceptLabel, {}, std::move(fields), false,
                    [done = std::move(done)](int result) {
                        if (done) {
                            done(result == vpx::kFormAccepted);
                        }
                    });
}

void EditorPlugins::setSettingsTab(const std::string& pluginId,
                                   const std::string& title,
                                   std::vector<vpx::SettingField> fields,
                                   std::function<void()> saved,
                                   std::function<void(const std::string& key)> pressed)
{
    if (fields.empty()) {
        m_settingsTabs.erase(pluginId);
        return;
    }
    SettingsTab& tab = m_settingsTabs[pluginId];
    tab.title = title;
    tab.fields = std::move(fields);
    tab.saved = std::move(saved);
    tab.pressed = std::move(pressed);
}

void EditorPlugins::addSettingsTabs(SettingsDialog& dialog)
{
    m_settingsWindow = &dialog;
    for (auto& [pluginId, tab] : m_settingsTabs) {
        std::map<std::string, std::string> values;
        for (const vpx::SettingField& field : tab.fields) {
            if (field.isSetting()) {
                values[field.key] = setting(pluginId, field.key);
            }
        }
        auto* form = new PluginForm(tab.fields, values, &dialog);
        form->setPressedAction([this, id = pluginId](const std::string& key) {
            const auto pressed = m_settingsTabs.find(id);
            if (pressed != m_settingsTabs.end() && pressed->second.pressed) {
                // A copy: the plugin may set its tab anew meanwhile.
                const std::function<void(const std::string&)> tell = pressed->second.pressed;
                tell(key);
            }
        });
        tab.form = form;
        dialog.addPluginTab(tab.title.empty() ? pluginName(pluginId)
                                              : QString::fromStdString(tab.title),
                            form);
    }
}

void EditorPlugins::saveSettingsTabs()
{
    // Told once all are kept, and from a list of its own: a plugin may set its tab anew.
    std::vector<std::function<void()>> changed;
    for (auto& [pluginId, tab] : m_settingsTabs) {
        if (!tab.form) {
            continue;
        }
        const std::map<std::string, std::string> values = tab.form->values();
        bool another = false;
        for (const vpx::SettingField& field : tab.form->fields()) {
            const auto value = values.find(field.key);
            if (value == values.end() || !field.isSetting()) {
                continue;
            }
            const std::string stored = setting(pluginId, field.key);
            if (value->second != (stored.empty() ? field.defaultValue : stored)) {
                setSetting(pluginId, field.key, value->second);
                another = true;
            }
        }
        if (another && tab.saved) {
            changed.push_back(tab.saved);
        }
    }
    for (const std::function<void()>& saved : changed) {
        saved();
    }
}

bool EditorPlugins::showLiveForm(const std::string& pluginId,
                                 const std::string& title,
                                 const std::string& acceptLabel,
                                 std::vector<std::string> extraButtons,
                                 std::vector<vpx::SettingField> fields,
                                 std::function<void(const std::string& key)> changed,
                                 std::function<void(int result)> closed)
{
    if (!openForm(pluginId, title, acceptLabel, std::move(extraButtons), std::move(fields), true,
                  std::move(closed))) {
        return false;
    }
    settingsWindow(pluginId)->setChangedAction(std::move(changed));
    return true;
}

bool EditorPlugins::openForm(const std::string& pluginId,
                             const std::string& title,
                             const std::string& acceptLabel,
                             std::vector<std::string> extraButtons,
                             std::vector<vpx::SettingField> fields,
                             bool live,
                             std::function<void(int result)> closed)
{
    if (fields.empty() || settingsWindow(pluginId)) {
        return false;
    }
    std::map<std::string, std::string> values;
    for (const vpx::SettingField& field : fields) {
        if (field.isSetting()) {
            values[field.key] = setting(pluginId, field.key);
        }
    }
    auto* dialog = new PluginSettingsDialog(QString::fromStdString(title),
                                            QString::fromStdString(acceptLabel),
                                            std::move(fields), values, m_window.parent,
                                            extraButtons);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    m_settings[pluginId] = Settings{dialog, live, std::move(closed)};
    QObject::connect(dialog, &QDialog::finished, [this, pluginId](int result) {
        const auto settings = m_settings.find(pluginId);
        if (settings == m_settings.end()) {
            return;
        }
        QPointer<PluginSettingsDialog> form = settings->second.dialog;
        const bool live = settings->second.live;
        // An extra button keeps the values as the accept button does.
        if (result != vpx::kFormCancelled && form) {
            for (const auto& [key, value] : form->settingValues()) {
                setSetting(pluginId, key, value);
            }
        }
        std::function<void(int)> closed = std::move(settings->second.closed);
        m_settings.erase(settings);
        if (live) {
            m_closingForms[pluginId] = form;
        }
        if (closed) {
            closed(result);
        }
        if (live) {
            m_closingForms.erase(pluginId);
        }
    });
    if (live) {
        // Beside the editor: the author can look at frames and change the selection meanwhile.
        dialog->setModal(false);
        dialog->show();
    } else {
        dialog->open();
    }
    return true;
}

std::string EditorPlugins::language() const
{
    return currentLanguage().toStdString();
}

bool EditorPlugins::darkTheme() const
{
    return isDarkThemeShown();
}

const std::vector<std::string>& EditorPlugins::pluginEditorActionIds()
{
    static const std::vector<std::string> ids = []() {
        std::vector<std::string> list{
            "copy",
            "select-all",
            "select-none",
            "invert-selection",
            "undo-selection",
            "redo-selection",
            "selection-from-background-mask",
            "mirror-selection-horizontally",
            "mirror-selection-vertically",
            "black-original-to-black",
            "remove-dynamic-zones",
            "assign-dynamic-set",
            "dynamic-to-static",
        };
        // Shadow Next To Selection and Grow Selection, in every direction.
        for (const char* group : {"shadow", "grow"}) {
            for (const char* direction :
                 {"all-around", "all-around-stern-style", "left", "bottom-left", "bottom",
                  "bottom-right", "right", "top-right", "top", "top-left"}) {
                list.push_back(std::string(group) + '-' + direction);
            }
        }
        return list;
    }();
    return ids;
}

bool EditorPlugins::editorActionEnabled(const std::string& id) const
{
    const std::vector<std::string>& ids = pluginEditorActionIds();
    if (std::find(ids.begin(), ids.end(), id) == ids.end() || !m_window.menuAction) {
        return false;
    }
    const QAction* action = m_window.menuAction(QString::fromStdString(id));
    return action && action->isEnabled();
}

bool EditorPlugins::runEditorAction(const std::string& id)
{
    if (!editorActionEnabled(id)) {
        return false;
    }
    m_window.menuAction(QString::fromStdString(id))->trigger();
    return true;
}

EditorPlugins::ReleaseTerms EditorPlugins::releaseTerms() const
{
    ReleaseTerms terms;
    terms.canSign = m_window.canSign && m_window.canSign();
    if (const document::ProjectDocument* project = document()) {
        terms.ppucDmdOnly = project->hasPpucReleaseTerms();
        terms.fixed = project->license().fixed;
    }
    return terms;
}

bool EditorPlugins::fixReleaseTerms(const QString& pluginName)
{
    document::ProjectDocument* project = editableDocument();
    if (!project) {
        return false;
    }
    if (const std::optional<QString> refusal =
            m_window.settingsRefusal ? m_window.settingsRefusal() : std::nullopt) {
        showStatus({}, tr("The license was not changed: %1").arg(*refusal).toStdString());
        return false;
    }
    project->fixReleaseTerms();
    if (m_window.releaseTermsFixed) {
        m_window.releaseTermsFixed();
    }
    showStatus({}, tr("The project's license and signature are now fixed, as %1 needs it")
                       .arg(pluginName)
                       .toStdString());
    return true;
}

EditorPlugins::TermsAnswer EditorPlugins::requestReleaseTerms(const std::string& pluginId,
                                                              bool askAgain)
{
    const document::ProjectDocument* project = document();
    if (!project) {
        return TermsAnswer::Refused;
    }
    if (!m_window.canSign || !m_window.canSign()) {
        return TermsAnswer::NoKey;
    }
    if (project->license().fixed) {
        return TermsAnswer::Fixed;
    }
    const QString name = pluginName(pluginId);
    if (project->hasPpucReleaseTerms()) {
        return fixReleaseTerms(name) ? TermsAnswer::Fixed : TermsAnswer::Refused;
    }
    if (m_termsQuestion) {
        return TermsAnswer::Asking;
    }
    const std::string projectId = project->projectId().toString();
    if (m_termsDeclined.count(projectId) && !askAgain) {
        return TermsAnswer::Declined;
    }
    if (m_window.settingsRefusal && m_window.settingsRefusal()) {
        return TermsAnswer::Refused;
    }
    auto* box = new QMessageBox(QMessageBox::Question, tr("License of This Project"),
                                tr("%1 changes only projects that are released under the PPUC "
                                   "Colorization License 1.0, PPUC/DMD only "
                                   "(PPUC-CL-1.0-PDO), and signed.")
                                    .arg(name),
                                QMessageBox::NoButton, m_window.parent);
    box->setInformativeText(
        tr("If you agree, this project gets this license, and its exported .cROMc is signed "
           "with your key. Neither can be changed afterwards, also not with Undo.\n\n"
           "On a real pinball machine the colorization may then be used with a PPUC/DMD only. "
           "Virtual pinball is not affected. Copies you released before keep their license.\n\n"
           "Agree only if everyone who worked on the colorization does. Without it the project "
           "stays as it is, and you can go on working on it without %1.")
            .arg(name));
    QPushButton* agree = box->addButton(tr("Agree"), QMessageBox::AcceptRole);
    QPushButton* decline = box->addButton(tr("Do Not Change"), QMessageBox::RejectRole);
    box->setDefaultButton(decline);
    box->setEscapeButton(decline);
    box->setAttribute(Qt::WA_DeleteOnClose);
    m_termsQuestion = box;
    m_termsPlugin = pluginId;
    QObject::connect(box, &QMessageBox::finished, box, [this, box, agree, name, projectId]() {
        const bool agreed = box->clickedButton() == agree;
        m_termsQuestion = nullptr;
        const document::ProjectDocument* now = document();
        if (!now || now->projectId().toString() != projectId) {
            // Another project was opened meanwhile: the answer is not about it.
            return;
        }
        if (!agreed) {
            m_termsDeclined.insert(projectId);
            return;
        }
        m_termsDeclined.erase(projectId);
        fixReleaseTerms(name);
    });
    // The window waits for the answer, the plugin's call does not.
    box->open();
    return TermsAnswer::Asking;
}

std::optional<std::string> EditorPlugins::formValue(const std::string& pluginId,
                                                    const std::string& key) const
{
    if (const auto settings = m_settings.find(pluginId);
        settings != m_settings.end() && settings->second.live) {
        return settings->second.dialog ? settings->second.dialog->value(key) : std::nullopt;
    }
    if (const auto closing = m_closingForms.find(pluginId); closing != m_closingForms.end()) {
        return closing->second ? closing->second->value(key) : std::nullopt;
    }
    const auto tab = m_settingsTabs.find(pluginId);
    return tab != m_settingsTabs.end() && tab->second.form ? tab->second.form->value(key)
                                                           : std::nullopt;
}

bool EditorPlugins::updateFormField(const std::string& pluginId,
                                    const std::string& key,
                                    const vpx::FormFieldUpdate& update)
{
    if (const auto settings = m_settings.find(pluginId);
        settings != m_settings.end() && settings->second.live) {
        return settings->second.dialog && settings->second.dialog->update(key, update);
    }
    const auto tab = m_settingsTabs.find(pluginId);
    return tab != m_settingsTabs.end() && tab->second.form && tab->second.form->update(key, update);
}

bool EditorPlugins::closeForm(const std::string& pluginId)
{
    const auto settings = m_settings.find(pluginId);
    if (settings == m_settings.end() || !settings->second.live) {
        return false;
    }
    // Forgotten first, so that closing tells the plugin nothing.
    QPointer<PluginSettingsDialog> dialog = settings->second.dialog;
    m_settings.erase(settings);
    if (dialog) {
        dialog->close();
    }
    return true;
}

PictureReviewDialog* EditorPlugins::reviewWindow(const std::string& pluginId) const
{
    const auto review = m_reviews.find(pluginId);
    return review == m_reviews.end() ? nullptr : review->second.dialog.data();
}

PluginSettingsDialog* EditorPlugins::settingsWindow(const std::string& pluginId) const
{
    const auto settings = m_settings.find(pluginId);
    return settings == m_settings.end() ? nullptr : settings->second.dialog.data();
}

PluginForm* EditorPlugins::settingsForm(const std::string& pluginId) const
{
    const auto tab = m_settingsTabs.find(pluginId);
    return tab == m_settingsTabs.end() ? nullptr : tab->second.form.data();
}

void EditorPlugins::readGitHubFile(const std::string& pluginId,
                                   const std::string& repository,
                                   const std::string& path,
                                   GitHubDone done)
{
    const QString name = QString::fromStdString(repository);
    requestGitHub({pluginId, name,
                   [name, path](GitHubClient& client, const GitHubDone& answer) {
                       client.getFile(name, QString::fromStdString(path),
                                      [answer](const std::optional<GitHubClient::File>& file,
                                               const QString& error) {
                                          if (!error.isEmpty()) {
                                              answer(GitHubResult::Failed, error.toStdString());
                                          } else if (!file) {
                                              answer(GitHubResult::NotFound, {});
                                          } else {
                                              answer(GitHubResult::Ok, file->bytes.toStdString());
                                          }
                                      });
                   },
                   std::move(done)});
}

void EditorPlugins::openGitHubIssue(const std::string& pluginId,
                                    const std::string& repository,
                                    const std::string& title,
                                    const std::string& body,
                                    GitHubDone done)
{
    const QString name = QString::fromStdString(repository);
    requestGitHub({pluginId, name,
                   [name, title, body](GitHubClient& client, const GitHubDone& answer) {
                       client.createIssue(
                           name, QString::fromStdString(title), QString::fromStdString(body),
                           [name, answer](int number, const QString& error) {
                               if (!error.isEmpty()) {
                                   answer(GitHubResult::Failed, error.toStdString());
                                   return;
                               }
                               answer(GitHubResult::Ok,
                                      QStringLiteral("https://github.com/%1/issues/%2")
                                          .arg(name)
                                          .arg(number)
                                          .toStdString());
                           });
                   },
                   std::move(done)});
}

void EditorPlugins::requestGitHub(GitHubRequest request)
{
    const uint64_t number = ++m_gitHubNumber;
    m_gitHubRequests->emplace(number, std::move(request));
    // The plugin's call returns before a window opens or an answer comes.
    QTimer::singleShot(0, &m_gitHubContext, [this, number]() { proceedGitHub(number); });
}

void EditorPlugins::proceedGitHub(uint64_t number)
{
    const auto found = m_gitHubRequests->find(number);
    if (found == m_gitHubRequests->end() || m_gitHubQuestion) {
        return;
    }
    const std::string pluginId = found->second.pluginId;
    const QString repository = found->second.repository;
    const QString key = QStringLiteral("plugins/github/%1/%2")
                            .arg(QString::fromStdString(pluginId),
                                 QString(repository).replace(QLatin1Char('/'), QLatin1Char('|')));
    if (QSettings().value(key).toBool()) {
        sendGitHub(number);
        return;
    }
    const QString name = pluginName(pluginId);
    auto* box = new QMessageBox(QMessageBox::Question, tr("Use GitHub"),
                                tr("%1 wants to use the GitHub repository %2 with your account.")
                                    .arg(name, repository),
                                QMessageBox::NoButton, m_window.parent);
    box->setInformativeText(tr("It can then read the repository's files and open issues there in "
                               "your name. It does not get your password or access to your other "
                               "repositories."));
    QPushButton* allow = box->addButton(tr("Allow"), QMessageBox::AcceptRole);
    QPushButton* decline = box->addButton(tr("Do Not Allow"), QMessageBox::RejectRole);
    box->setDefaultButton(decline);
    box->setEscapeButton(decline);
    box->setAttribute(Qt::WA_DeleteOnClose);
    m_gitHubQuestion = box;
    m_gitHubPlugin = pluginId;
    QObject::connect(box, &QMessageBox::finished, &m_gitHubContext,
                     [this, box, allow, key, pluginId, repository]() {
                         const bool allowed = box->clickedButton() == allow;
                         m_gitHubQuestion = nullptr;
                         if (allowed) {
                             QSettings().setValue(key, true);
                         }
                         std::vector<uint64_t> waiting;
                         for (const auto& [each, request] : *m_gitHubRequests) {
                             waiting.push_back(each);
                         }
                         for (const uint64_t each : waiting) {
                             const auto request = m_gitHubRequests->find(each);
                             if (request == m_gitHubRequests->end()) {
                                 continue;
                             }
                             if (!allowed && request->second.pluginId == pluginId &&
                                 request->second.repository == repository) {
                                 answerGitHub(m_gitHubRequests, each, GitHubResult::Declined, {});
                             } else if (request->second.send) {
                                 proceedGitHub(each);
                             }
                         }
                     });
    // The window waits for the answer, the plugin does not.
    box->open();
}

void EditorPlugins::sendGitHub(uint64_t number)
{
    const auto request = m_gitHubRequests->find(number);
    // Taken out: it is sent once, also when signing in lets other events run.
    const auto send = std::exchange(request->second.send, nullptr);
    if (!send) {
        return;
    }
    GitHubClient* client = m_window.gitHub ? m_window.gitHub() : nullptr;
    const std::weak_ptr<GitHubRequests> requests = m_gitHubRequests;
    if (!client) {
        answerGitHub(requests, number, GitHubResult::Declined, {});
        return;
    }
    if (m_gitHubRequests->count(number) == 0) {
        return;
    }
    send(*client, [requests, number](GitHubResult result, const std::string& data) {
        answerGitHub(requests, number, result, data);
    });
}

void EditorPlugins::answerGitHub(const std::weak_ptr<GitHubRequests>& requests,
                                 uint64_t number,
                                 GitHubResult result,
                                 const std::string& data)
{
    const std::shared_ptr<GitHubRequests> open = requests.lock();
    if (!open) {
        return;
    }
    const auto request = open->find(number);
    if (request == open->end()) {
        return;
    }
    const GitHubDone done = std::move(request->second.done);
    open->erase(request);
    done(result, data);
}

bool EditorPlugins::checkDump(const std::string& pluginId,
                              const std::string& path,
                              DumpDone done)
{
    if (m_dumpRequest || m_checkingDump) {
        return false;
    }
    m_dumpRequest = DumpRequest{pluginId, path, std::move(done)};
    // The plugin's call returns before the progress window opens.
    QTimer::singleShot(0, &m_gitHubContext, [this]() { runDumpCheck(); });
    return true;
}

void EditorPlugins::runDumpCheck()
{
    if (!m_dumpRequest) {
        return;
    }
    const DumpRequest request = *std::exchange(m_dumpRequest, std::nullopt);
    const document::ProjectDocument* project = document();
    if (!project) {
        request.done(DumpResult::Failed, nullptr, tr("No project is open.").toStdString());
        return;
    }
    // A window such as the frame tester holds libserum, or the editor is at work.
    if (QApplication::activeModalWidget()) {
        request.done(DumpResult::Failed, nullptr,
                     tr("Another window of the editor is open. Close it first.").toStdString());
        return;
    }
    const auto dump = std::make_shared<CheckedDump>();
    dump->revision = project->revision();
    legacy::LegacyIoProgress progress;
    progress.setStage(legacy::LegacyIoStage::Reading);
    m_checkingDump = true;
    const std::optional<std::string> failure =
        runProjectTask(m_window.parent, tr("Checking Dump"), progress, [&]() {
            dump->recording = runtime::readTesterRecording(request.path, *project, progress);
            const runtime::TesterDump& frames = dump->recording.dump;
            if (!frames.error.empty() || frames.cancelled) {
                return;
            }
            progress.done = 0;
            progress.total = frames.frames.size();
            progress.setStage(legacy::LegacyIoStage::CheckingFrames);
            const importing::ColoredDump& played = dump->recording.played;
            dump->check = runtime::checkDump(
                *project, frames.frames, played.frames.empty() ? nullptr : &played,
                [&progress](std::size_t done, std::size_t total) {
                    progress.done = done;
                    progress.total = total;
                    return !progress.cancel.load();
                });
        });
    m_checkingDump = false;
    const std::string error = failure                               ? *failure
                              : !dump->recording.dump.error.empty() ? dump->recording.dump.error
                                                                    : dump->check.error;
    if (!error.empty()) {
        request.done(DumpResult::Failed, nullptr, error);
    } else if (dump->recording.dump.cancelled || dump->check.cancelled) {
        request.done(DumpResult::Cancelled, nullptr, {});
    } else {
        request.done(DumpResult::Ok, dump, {});
    }
}

void EditorPlugins::closeWindows(const std::string& pluginId)
{
    std::erase_if(*m_gitHubRequests, [&pluginId](const auto& request) {
        return request.second.pluginId == pluginId;
    });
    if (m_gitHubQuestion && m_gitHubPlugin == pluginId) {
        delete m_gitHubQuestion.data();
        // Another plugin's requests may have waited behind the question.
        for (const auto& [number, request] : *m_gitHubRequests) {
            if (request.send) {
                QTimer::singleShot(0, &m_gitHubContext,
                                   [this, number = number]() { proceedGitHub(number); });
            }
        }
    }
    if (m_termsQuestion && m_termsPlugin == pluginId) {
        // Not answered: the author is asked again another time.
        delete m_termsQuestion.data();
    }
    // Forgotten first, so that closing tells the plugin nothing.
    if (const auto review = m_reviews.find(pluginId); review != m_reviews.end()) {
        QPointer<PictureReviewDialog> dialog = review->second.dialog;
        m_reviews.erase(review);
        if (dialog) {
            dialog->close();
        }
    }
    if (const auto settings = m_settings.find(pluginId); settings != m_settings.end()) {
        QPointer<PluginSettingsDialog> dialog = settings->second.dialog;
        m_settings.erase(settings);
        if (dialog) {
            dialog->close();
        }
    }
    m_closingForms.erase(pluginId);
}

}  // namespace colorizing::app
