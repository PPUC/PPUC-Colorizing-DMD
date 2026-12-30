#pragma once

#include <QByteArray>
#include <QCoreApplication>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>
#include <vector>

namespace colorizing::app {

class HttpTransport;

// The plugin store: a public GitHub repository (kPluginStoreUrl) whose review group approves
// each release of a plugin and whose workflow builds it for every platform. The editor reads its
// plugins/index.json and downloads packages from its releases; no account is needed.

// A plugin of the store, with its package for this computer.
struct StorePlugin {
    QString id;
    QString name;
    QString description;
    QString author;
    QString version;
    QString license;
    // "owner/name" of the plugin's own repository.
    QString repository;
    // The day it got into the store (yyyy-mm-dd).
    QString updated;
    // The oldest editor API version it works with.
    int api = 0;
    // The tag of the store's release with the packages.
    QString release;
    // None when the plugin is not built for this platform.
    struct Package {
        QString file;
        qint64 size = 0;
        // Hex.
        QByteArray sha256;
    };
    std::optional<Package> package;
};

class PluginStore {
    Q_DECLARE_TR_FUNCTIONS(PluginStore)

public:
    explicit PluginStore(HttpTransport& transport);

    // The store's name of this platform ("macos-arm64"); empty for one it has no packages for.
    [[nodiscard]] static QString platform();
    // The plugins of an index.json; error says why it cannot be read. An entry that names
    // nothing usable (an id or file name that is no plain name) is left out.
    [[nodiscard]] static std::vector<StorePlugin> parseIndex(const QByteArray& json,
                                                             const QString& platform,
                                                             QString& error);

    void fetch(std::function<void(std::vector<StorePlugin>, QString error)> done);
    // The plugin's package, checked against the size and the hash of the index.
    void download(const StorePlugin& plugin,
                  std::function<void(QByteArray zip, QString error)> done);

private:
    HttpTransport& m_transport;
};

// A plugin in a plugin folder, as its plugin.cfg describes it.
struct PluginFolder {
    // The plugin's own folder.
    QString path;
    QString version;
    // The library for this platform; empty when plugin.cfg names none.
    QString library;
};
// The plugin with this id in the folder; nothing when it is not there.
[[nodiscard]] std::optional<PluginFolder> findPluginFolder(const QString& folder,
                                                           const QString& id);

// Unpacks a package of the store into the folder of the user's plugins, in place of the plugin's
// present folder if there is one. Nothing changes when it fails; answers why, empty on success.
[[nodiscard]] QString installPluginPackage(const QByteArray& zip,
                                           const QString& id,
                                           const QString& folder);

}  // namespace colorizing::app
