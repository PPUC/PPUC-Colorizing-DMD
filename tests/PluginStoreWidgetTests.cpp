// The plugin store (PluginStore.h, dialogs/PluginStoreDialog.h) against a transport that answers
// as GitHub does: the list, packages and their check, unpacking into the plugin folder, and a
// plugin installed and updated while the editor runs.

#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>

#include "AppInfo.h"
#include "EditorPlugins.h"
#include "PluginStore.h"
#include "dialogs/PluginStoreDialog.h"
#include "project/ZipArchive.h"
#include "team/GitHub.h"
#include "vpx/VpxHost.h"

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: plugin store: " << message << '\n';
        std::exit(1);
    }
}

QByteArray contentOf(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QByteArray manifest(const QString& id, const QString& version, const QString& library)
{
    QByteArray text = "[configuration]\nid = \"" + id.toUtf8() +
                      "\"\nname = \"Store Test\"\ndescription = \"Tests, the store\"\n"
                      "author = \"Test\"\nversion = \"" +
                      version.toUtf8() + "\"\nlink = \"\"\n\n[libraries]\n";
    for (const char* platform : {"windows.x64", "linux.x64", "linux.aarch64", "macos.arm64"}) {
        text += QByteArray(platform) + " = \"" + library.toUtf8() + "\"\n";
    }
    return text;
}

QByteArray zipOf(const std::vector<std::pair<std::string, QByteArray>>& files)
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("package.zip"));
    project::ZipWriter writer(path.toStdString());
    for (const auto& [name, bytes] : files) {
        expect(writer.add(name, bytes.toStdString(), 1), "a package's entry");
    }
    expect(writer.finish(), "a package");
    return contentOf(path);
}

QByteArray packageOf(const QString& version, const QByteArray& library)
{
    return zipOf({{"StoreTest/plugin.cfg",
                   manifest(QStringLiteral("StoreTest"), version, QStringLiteral("test.lib"))},
                  {"StoreTest/test.lib", library},
                  {"StoreTest/docs/README.md", "read me"}});
}

QJsonObject entryOf(const QString& version, const QByteArray& zip)
{
    const QJsonObject package{
        {QStringLiteral("file"), QStringLiteral("StoreTest-%1.zip").arg(version)},
        {QStringLiteral("size"), zip.size()},
        {QStringLiteral("sha256"),
         QString::fromLatin1(QCryptographicHash::hash(zip, QCryptographicHash::Sha256).toHex())}};
    return {{QStringLiteral("id"), QStringLiteral("StoreTest")},
            {QStringLiteral("name"), QStringLiteral("Store Test")},
            {QStringLiteral("description"), QStringLiteral("<b>Tests</b> the store")},
            {QStringLiteral("author"), QStringLiteral("Ann")},
            {QStringLiteral("version"), version},
            {QStringLiteral("license"), QStringLiteral("GPL-3.0")},
            {QStringLiteral("repository"), QStringLiteral("ann/store-test")},
            {QStringLiteral("updated"), QStringLiteral("2026-12-30")},
            {QStringLiteral("api"), 1},
            {QStringLiteral("release"), QStringLiteral("StoreTest-") + version},
            {QStringLiteral("packages"),
             QJsonObject{{QStringLiteral("any"), package},
                         {app::PluginStore::platform(), package}}}};
}

QByteArray indexOf(const QJsonArray& plugins)
{
    return QJsonDocument(QJsonObject{{QStringLiteral("format"), 1},
                                     {QStringLiteral("plugins"), plugins}})
        .toJson();
}

// Answers by address, at once or when released.
class StoreTransport final : public app::HttpTransport {
public:
    void send(const app::HttpRequest& request, std::function<void(app::HttpReply)> done) override
    {
        expect(request.method == "GET", "the store is only read");
        for (const auto& [name, value] : request.headers) {
            expect(name != "Authorization", "without an account");
        }
        const auto found = files.find(request.url.toString());
        app::HttpReply reply = found == files.end() ? app::HttpReply{404, "Not Found", {}}
                                                    : app::HttpReply{200, found->second, {}};
        if (hold) {
            held = [reply, done = std::move(done)]() { done(reply); };
        } else {
            done(reply);
        }
    }

    // The store with this one plugin.
    void offer(const QString& version, const QByteArray& zip)
    {
        files[app::kPluginStoreIndexUrl] = indexOf({entryOf(version, zip)});
        files[app::kPluginStoreUrl +
              QStringLiteral("/releases/download/StoreTest-%1/StoreTest-%1.zip").arg(version)] =
            zip;
    }

    std::map<QString, QByteArray> files;
    bool hold = false;
    std::function<void()> held;
};

void testIndex()
{
    const QString any = QStringLiteral("any");
    QString error;
    QJsonObject good = entryOf(QStringLiteral("1.2"), "zip");
    QJsonObject badId = good;
    badId[QStringLiteral("id")] = QStringLiteral("../Test");
    QJsonObject badFile = good;
    badFile[QStringLiteral("packages")] = QJsonObject{
        {any, QJsonObject{{QStringLiteral("file"), QStringLiteral("../../x/y.zip")},
                          {QStringLiteral("size"), 3},
                          {QStringLiteral("sha256"), QString(64, QLatin1Char('0'))}}}};
    const std::vector<app::StorePlugin> plugins =
        app::PluginStore::parseIndex(indexOf({good, badId, badFile}), any, error);
    expect(error.isEmpty() && plugins.size() == 2 && plugins[0].id == QStringLiteral("StoreTest") &&
               plugins[0].version == QStringLiteral("1.2") && plugins[0].api == 1 &&
               plugins[0].package && plugins[0].package->size == 3,
           "the list is read, without an entry whose id is no name");
    expect(!plugins[1].package, "a package outside the release is none");
    expect(!app::PluginStore::parseIndex(indexOf({good}), QStringLiteral("other"), error)
                .front()
                .package,
           "none for another platform");
    expect(app::PluginStore::parseIndex("<html>", any, error).empty() && !error.isEmpty(),
           "what is no list is an error");
    error.clear();
    expect(app::PluginStore::parseIndex("{\"format\": 2, \"plugins\": []}", any, error).empty() &&
               !error.isEmpty(),
           "a list of a later format is an error");
}

void testUnpacking()
{
    if (app::PluginStore::platform().isEmpty()) {
        return;
    }
    QTemporaryDir directory;
    const QString folder = directory.filePath(QStringLiteral("plugins"));
    const QString id = QStringLiteral("StoreTest");
    const auto file = [&folder](const char* name) {
        return QDir(folder).filePath(QLatin1String(name));
    };
    const QByteArray first = packageOf(QStringLiteral("1.0"), "one");
    const QByteArray second = packageOf(QStringLiteral("2.0"), "two");
    expect(app::installPluginPackage(first, id, folder).isEmpty() &&
               contentOf(file("StoreTest/test.lib")) == "one" &&
               contentOf(file("StoreTest/docs/README.md")) == "read me",
           "a package is unpacked into the plugin's folder");
    std::optional<app::PluginFolder> found = app::findPluginFolder(folder, id);
    expect(found && found->version == QStringLiteral("1.0") &&
               found->library == QStringLiteral("test.lib"),
           "and found there");

    // A folder the author unpacked by hand under another name is the one replaced, whole.
    expect(QDir(folder).rename(id, QStringLiteral("by-hand")), "another name");
    QFile extra(file("by-hand/old.txt"));
    expect(extra.open(QIODevice::WriteOnly), "a file of the old version");
    extra.close();
    expect(app::installPluginPackage(second, id, folder).isEmpty() &&
               contentOf(file("by-hand/test.lib")) == "two" &&
               !QFile::exists(file("by-hand/old.txt")) && !QFile::exists(file("StoreTest")),
           "an update replaces the plugin's folder");

    // Whatever is wrong with a package, the installed plugin stays as it is.
    const QByteArray config = manifest(id, QStringLiteral("3.0"), QStringLiteral("test.lib"));
    const std::vector<std::pair<std::string, QByteArray>> good{{"StoreTest/plugin.cfg", config},
                                                              {"StoreTest/test.lib", "three"}};
    const auto with = [&good](const std::string& name) {
        auto files = good;
        files.emplace_back(name, "x");
        return zipOf(files);
    };
    // Names miniz does not write are put into the finished archive.
    const auto renamed = [&with](const char* name, const char* evil) {
        return with(name).replace(name, evil);
    };
    for (const QByteArray& bad :
         {QByteArray("no zip"), with("StoreTest/../../escaped"),
          renamed("_StoreTest/escaped", "/StoreTest/escaped"), with("Other/file"),
          renamed("StoreTest/C_file", "StoreTest/C:file"),
          renamed("StoreTest/a_b", "StoreTest/a\\b"),
          zipOf({good[0]}), zipOf({good[1]}),
          zipOf({{"StoreTest/plugin.cfg", manifest(QStringLiteral("Other"), QStringLiteral("3.0"),
                                                   QStringLiteral("test.lib"))},
                 good[1]}),
          zipOf({{"StoreTest/plugin.cfg",
                  manifest(id, QStringLiteral("3.0"), QStringLiteral("../by-hand/test.lib"))},
                 good[1]})}) {
        expect(!app::installPluginPackage(bad, id, folder).isEmpty() &&
                   contentOf(file("by-hand/test.lib")) == "two",
               "a bad package changes nothing");
    }
    expect(!QFile::exists(directory.filePath(QStringLiteral("escaped"))) &&
               QDir(folder).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot) ==
                   QStringList{QStringLiteral("by-hand")},
           "nothing is left behind");

    expect(QDir(folder).rename(QStringLiteral("by-hand"), QStringLiteral("gone")) &&
               QDir(file("gone")).removeRecursively() && QDir(folder).mkdir(id),
           "a folder with the plugin's name that holds no plugin");
    expect(!app::installPluginPackage(zipOf(good), id, folder).isEmpty() &&
               QDir(file("StoreTest")).isEmpty(),
           "is not touched");
}

void testWindow()
{
    if (app::PluginStore::platform().isEmpty()) {
        return;
    }
    StoreTransport transport;
    const QByteArray zip = packageOf(QStringLiteral("1.10"), "library");
    transport.offer(QStringLiteral("1.10"), zip);
    std::optional<app::PluginStoreDialog::Installed> installed;
    QByteArray received;
    app::PluginStoreDialog::Editor editor;
    editor.apiVersion = 21;
    editor.installed = [&installed](const QString&) { return installed; };
    editor.install = [&](const app::StorePlugin& plugin, const QByteArray& bytes) {
        received = bytes;
        installed = app::PluginStoreDialog::Installed{plugin.version, false};
        return QStringLiteral("done");
    };
    auto dialog = std::make_unique<app::PluginStoreDialog>(transport, editor);
    auto* list = dialog->findChild<QListWidget*>(QStringLiteral("plugins"));
    auto* details = dialog->findChild<QLabel*>(QStringLiteral("details"));
    auto* status = dialog->findChild<QLabel*>(QStringLiteral("status"));
    auto* install = dialog->findChild<QPushButton*>(QStringLiteral("install"));
    auto* refresh = dialog->findChild<QPushButton*>(QStringLiteral("refresh"));
    expect(list->count() == 1 && list->item(0)->text() == QStringLiteral("Store Test 1.10") &&
               details->text().contains(QStringLiteral("<b>Tests</b> the store")) &&
               details->textFormat() == Qt::PlainText &&
               details->text().contains(QStringLiteral("github.com/ann/store-test")) &&
               install->isEnabled() && install->text() == QStringLiteral("Install"),
           "the store's plugin is listed with what the author needs to know");
    install->click();
    expect(received == zip && status->text() == QStringLiteral("done") && !install->isEnabled() &&
               list->item(0)->text() == QStringLiteral("Store Test 1.10 (installed)"),
           "one click installs it");

    // 1.9 is older than 1.10; 1.11 is newer and stays.
    installed->version = QStringLiteral("1.9");
    refresh->click();
    expect(install->isEnabled() && install->text() == QStringLiteral("Update") &&
               list->item(0)->text() == QStringLiteral("Store Test 1.10 (update available)"),
           "an older version can be updated");
    installed->version = QStringLiteral("1.11");
    refresh->click();
    expect(!install->isEnabled(), "a newer one is not replaced");
    installed = app::PluginStoreDialog::Installed{QStringLiteral("1.0"), true};
    refresh->click();
    expect(!install->isEnabled(), "nor one of the program's own folder");
    installed.reset();

    QJsonObject later = entryOf(QStringLiteral("1.10"), zip);
    later[QStringLiteral("api")] = 22;
    transport.files[app::kPluginStoreIndexUrl] = indexOf({later});
    refresh->click();
    expect(!install->isEnabled() &&
               details->text().contains(QStringLiteral("newer version of the editor")),
           "a plugin for a later editor cannot be installed");
    later[QStringLiteral("api")] = 21;
    later[QStringLiteral("packages")] = QJsonObject();
    transport.files[app::kPluginStoreIndexUrl] = indexOf({later});
    refresh->click();
    expect(!install->isEnabled(), "nor one without a package for this platform");

    // A download that is not what the list names is not handed on.
    transport.offer(QStringLiteral("1.10"), zip);
    for (auto& [url, bytes] : transport.files) {
        if (url.endsWith(QStringLiteral(".zip"))) {
            bytes[bytes.size() / 2] = static_cast<char>(bytes[bytes.size() / 2] ^ 1);
        }
    }
    refresh->click();
    received.clear();
    install->click();
    expect(received.isEmpty() && status->text().startsWith(QStringLiteral("Not installed")) &&
               install->isEnabled(),
           "a changed package is refused");

    transport.files.clear();
    refresh->click();
    expect(status->text().contains(QStringLiteral("404")) && list->count() == 1,
           "an unreachable store is named, and the list stays");
    transport.hold = true;
    refresh->click();
    expect(!refresh->isEnabled() && !install->isEnabled(), "one request at a time");
    dialog.reset();
    transport.held();
}

// With plugin hosting: the test's plugin, installed from the store into the running editor,
// updated, and left alone when it is switched off.
void testInstalling()
{
    if (!vpx::Host::isBuiltIn() || app::PluginStore::platform().isEmpty()) {
        return;
    }
    QTemporaryDir directory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("PluginStoreWidgetTests"));
    {
        const QByteArray library = contentOf(QStringLiteral(COLORIZING_STORE_TEST_PLUGIN));
        expect(!library.isEmpty(), "the test's plugin");
        const QString id = QStringLiteral("StoreTest");
        const auto version = [&id]() {
            for (const app::EditorPlugins::Plugin& plugin : app::EditorPlugins::available()) {
                if (plugin.id == id) {
                    return plugin.version;
                }
            }
            return QString();
        };
        app::EditorPlugins plugins(app::EditorPlugins::Window{});
        expect(version().isEmpty(), "the plugin is not there yet");
        StoreTransport transport;
        transport.offer(QStringLiteral("1.0"), packageOf(QStringLiteral("1.0"), library));
        app::PluginStoreDialog* store = plugins.openStore(&transport);
        auto* install = store->findChild<QPushButton*>(QStringLiteral("install"));
        auto* refresh = store->findChild<QPushButton*>(QStringLiteral("refresh"));
        auto* status = store->findChild<QLabel*>(QStringLiteral("status"));
        install->click();
        expect(plugins.loaded() == QStringList{id} &&
                   app::EditorPlugins::enabledInSettings() == QStringList{id} &&
                   version() == QStringLiteral("1.0"),
               "installing loads the plugin, now and at every start: " +
                   status->text().toStdString());

        transport.offer(QStringLiteral("1.1"), packageOf(QStringLiteral("1.1"), library));
        refresh->click();
        install->click();
        expect(plugins.loaded() == QStringList{id} && version() == QStringLiteral("1.1"),
               "an update replaces the loaded plugin: " + status->text().toStdString());

        // A package that does not unpack leaves the plugin loaded as it was.
        transport.offer(QStringLiteral("1.2"), QByteArray("no zip"));
        refresh->click();
        install->click();
        expect(plugins.loaded() == QStringList{id} && version() == QStringLiteral("1.1"),
               "a failed update keeps the plugin in use");

        expect(plugins.setEnabled({}).isEmpty() && plugins.loaded().isEmpty(), "switched off");
        transport.offer(QStringLiteral("1.3"), packageOf(QStringLiteral("1.3"), library));
        refresh->click();
        install->click();
        expect(plugins.loaded().isEmpty() && app::EditorPlugins::enabledInSettings().isEmpty() &&
                   version() == QStringLiteral("1.3"),
               "a plugin that is switched off is updated and stays off");
        const std::optional<app::PluginFolder> folder = app::findPluginFolder(
            QString::fromStdString(vpx::Host::userPluginDirectory()), id);
        expect(folder && QDir(folder->path).removeRecursively(), "cleaned up");
    }
    QCoreApplication::setOrganizationName(QString());
    QSettings::setDefaultFormat(QSettings::NativeFormat);
}

}  // namespace

void runPluginStoreWidgetTests()
{
    testIndex();
    testUnpacking();
    testWindow();
    testInstalling();
}
