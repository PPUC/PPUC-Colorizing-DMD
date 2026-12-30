#include "dialogs/PluginStoreDialog.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>
#include <QVersionNumber>

#include <utility>

#include "AppInfo.h"

namespace colorizing::app {

namespace {

// Whether the store's version is newer than the installed one. Versions that are no numbers
// are newer when they differ, as the store only has a plugin's current release.
bool isNewer(const QString& store, const QString& installed)
{
    qsizetype storeEnd = 0;
    qsizetype installedEnd = 0;
    const QVersionNumber left = QVersionNumber::fromString(store, &storeEnd);
    const QVersionNumber right = QVersionNumber::fromString(installed, &installedEnd);
    if (storeEnd < store.size() || installedEnd < installed.size()) {
        return store != installed;
    }
    return QVersionNumber::compare(left.normalized(), right.normalized()) > 0;
}

}  // namespace

PluginStoreDialog::PluginStoreDialog(HttpTransport& transport, Editor editor, QWidget* parent)
    : QDialog(parent),
      m_store(transport),
      m_editor(std::move(editor))
{
    setWindowTitle(tr("Plugin Store"));
    resize(720, 460);
    auto* intro = new QLabel(
        tr("Plugins other authors made. A review group approves every release, and the store "
           "builds it from its source. A plugin runs inside the editor with all your rights: "
           "install only what you want to use."),
        this);
    intro->setWordWrap(true);

    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("plugins"));
    m_details = new QLabel(this);
    m_details->setObjectName(QStringLiteral("details"));
    m_details->setWordWrap(true);
    // Texts of the store are shown as they are, never as markup.
    m_details->setTextFormat(Qt::PlainText);
    m_details->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_details->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_details->setMargin(6);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(m_details);
    auto* middle = new QHBoxLayout();
    middle->addWidget(m_list, 1);
    middle->addWidget(scroll, 1);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("status"));
    m_status->setWordWrap(true);
    m_status->setTextFormat(Qt::PlainText);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    m_install = buttons->addButton(tr("Install"), QDialogButtonBox::ActionRole);
    m_install->setObjectName(QStringLiteral("install"));
    auto* source = buttons->addButton(tr("Show Source"), QDialogButtonBox::ActionRole);
    source->setToolTip(tr("Open the plugin's repository in the browser"));
    m_refresh = buttons->addButton(tr("Refresh"), QDialogButtonBox::ActionRole);
    m_refresh->setObjectName(QStringLiteral("refresh"));
    auto* publish = buttons->addButton(tr("Publish a Plugin..."), QDialogButtonBox::ActionRole);
    publish->setToolTip(tr("Open the store's request form in the browser"));
    for (QAbstractButton* button : buttons->buttons()) {
        if (auto* push = qobject_cast<QPushButton*>(button)) {
            push->setAutoDefault(false);
        }
    }

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(intro);
    layout->addLayout(middle, 1);
    layout->addWidget(m_status);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_list, &QListWidget::currentRowChanged, this, [this]() { showSelected(); });
    connect(m_install, &QPushButton::clicked, this, [this]() { installSelected(); });
    connect(m_refresh, &QPushButton::clicked, this, [this]() { refresh(); });
    connect(source, &QPushButton::clicked, this, [this]() {
        if (const StorePlugin* plugin = selected()) {
            QDesktopServices::openUrl(
                QUrl(QStringLiteral("https://github.com/") + plugin->repository));
        }
    });
    connect(publish, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(
            QUrl(kPluginStoreUrl + QStringLiteral("/issues/new?template=publish.yml")));
    });
    refresh();
}

const StorePlugin* PluginStoreDialog::selected() const
{
    const int row = m_list->currentRow();
    return row >= 0 && static_cast<std::size_t>(row) < m_plugins.size()
               ? &m_plugins[static_cast<std::size_t>(row)]
               : nullptr;
}

void PluginStoreDialog::refresh()
{
    m_busy = true;
    m_status->setText(tr("Reading the store's list..."));
    showSelected();
    m_store.fetch([self = QPointer<PluginStoreDialog>(this)](std::vector<StorePlugin> plugins,
                                                             const QString& error) {
        if (!self) {
            return;
        }
        self->m_busy = false;
        if (!error.isEmpty()) {
            self->m_status->setText(tr("The store cannot be reached: %1").arg(error));
        } else {
            self->m_plugins = std::move(plugins);
            self->m_status->setText(self->m_plugins.empty() ? tr("The store is empty.")
                                                            : QString());
        }
        self->showPlugins();
    });
}

QString PluginStoreDialog::stateText(const StorePlugin& plugin) const
{
    const std::optional<Installed> installed = m_editor.installed(plugin.id);
    if (!installed) {
        return {};
    }
    return isNewer(plugin.version, installed->version) ? tr("update available") : tr("installed");
}

void PluginStoreDialog::showPlugins()
{
    const StorePlugin* before = selected();
    const QString kept = before ? before->id : QString();
    m_list->clear();
    int row = 0;
    for (std::size_t index = 0; index < m_plugins.size(); ++index) {
        const StorePlugin& plugin = m_plugins[index];
        const QString state = stateText(plugin);
        const QString name = plugin.name + QLatin1Char(' ') + plugin.version;
        m_list->addItem(state.isEmpty() ? name : tr("%1 (%2)").arg(name, state));
        if (plugin.id == kept) {
            row = static_cast<int>(index);
        }
    }
    m_list->setCurrentRow(m_plugins.empty() ? -1 : row);
    showSelected();
}

void PluginStoreDialog::showSelected()
{
    const StorePlugin* plugin = selected();
    m_refresh->setEnabled(!m_busy);
    if (!plugin) {
        m_details->clear();
        m_install->setText(tr("Install"));
        m_install->setEnabled(false);
        return;
    }
    const std::optional<Installed> installed = m_editor.installed(plugin->id);
    const bool newer = !installed || isNewer(plugin->version, installed->version);
    QStringList lines{plugin->name + QLatin1Char(' ') + plugin->version, QString(),
                      plugin->description, QString(), tr("Author: %1").arg(plugin->author),
                      tr("License: %1").arg(plugin->license),
                      tr("Source: %1").arg(QStringLiteral("github.com/") + plugin->repository),
                      tr("In the store since: %1").arg(plugin->updated)};
    if (installed) {
        lines << tr("Installed: %1").arg(installed->version);
    }
    QString refusal;
    if (installed && installed->shipped) {
        refusal = tr("It is in the program's own plugin folder, which the store does not change.");
    } else if (plugin->api > m_editor.apiVersion) {
        refusal = tr("It needs a newer version of the editor.");
    } else if (!plugin->package) {
        refusal = tr("It is not built for this platform.");
    }
    if (!refusal.isEmpty()) {
        lines << QString() << refusal;
    }
    m_details->setText(lines.join(QLatin1Char('\n')));
    m_install->setText(!installed ? tr("Install") : newer ? tr("Update") : tr("Installed"));
    m_install->setEnabled(!m_busy && newer && refusal.isEmpty());
}

void PluginStoreDialog::installSelected()
{
    const StorePlugin* chosen = selected();
    if (!chosen || m_busy) {
        return;
    }
    m_busy = true;
    m_status->setText(tr("Downloading %1...").arg(chosen->name));
    showSelected();
    m_store.download(*chosen, [self = QPointer<PluginStoreDialog>(this), plugin = *chosen](
                                  const QByteArray& zip, const QString& error) {
        if (!self) {
            return;
        }
        self->m_busy = false;
        self->m_status->setText(error.isEmpty() ? self->m_editor.install(plugin, zip)
                                                : tr("Not installed: %1").arg(error));
        self->showPlugins();
    });
}

}  // namespace colorizing::app
