#pragma once

#include <QCoreApplication>
#include <QDialog>
#include <QString>

#include <functional>
#include <optional>
#include <vector>

#include "PluginStore.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace colorizing::app {

// Plugins -> Plugin Store...: the plugins of the store, and a button that installs the selected
// one or updates it. Requests that are answered after the window closed are dropped.
class PluginStoreDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(PluginStoreDialog)

public:
    struct Installed {
        QString version;
        // In the program's own plugin folder, which the editor does not change.
        bool shipped = false;
    };
    struct Editor {
        int apiVersion = 0;
        std::function<std::optional<Installed>(const QString& id)> installed;
        // Installs the package and loads the plugin; answers what to tell the author.
        std::function<QString(const StorePlugin& plugin, const QByteArray& zip)> install;
    };

    PluginStoreDialog(HttpTransport& transport, Editor editor, QWidget* parent = nullptr);

private:
    void refresh();
    void showPlugins();
    void showSelected();
    void installSelected();
    [[nodiscard]] const StorePlugin* selected() const;
    // What the list says behind the plugin's name.
    [[nodiscard]] QString stateText(const StorePlugin& plugin) const;

    PluginStore m_store;
    Editor m_editor;
    std::vector<StorePlugin> m_plugins;
    bool m_busy = false;
    QListWidget* m_list = nullptr;
    QLabel* m_details = nullptr;
    QLabel* m_status = nullptr;
    QPushButton* m_install = nullptr;
    QPushButton* m_refresh = nullptr;
};

}  // namespace colorizing::app
