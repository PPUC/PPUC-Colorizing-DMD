#include "PluginStore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QUrl>

#include <utility>

#include "AppInfo.h"
#include "project/ZipArchive.h"
#include "team/GitHub.h"

namespace colorizing::app {

namespace {

// What the store itself allows for a package.
constexpr qint64 kMaxPackageBytes = qint64{200} << 20;

bool matches(const QString& text, const char* pattern)
{
    return QRegularExpression(QRegularExpression::anchoredPattern(QString::fromLatin1(pattern)))
        .match(text)
        .hasMatch();
}

// One name of a path: no separators, no "..", nothing Windows reads as a drive or a stream.
bool isPlainName(const QString& name)
{
    return matches(name, "[A-Za-z0-9_][A-Za-z0-9._ +-]*") && !name.endsWith(QLatin1Char('.')) &&
           !name.endsWith(QLatin1Char(' '));
}

HttpRequest getRequest(const QString& url)
{
    HttpRequest request;
    request.method = "GET";
    request.url = QUrl(url);
    request.headers = {{"User-Agent", "PPUC-Colorizing-DMD"}};
    return request;
}

QString errorOf(const HttpReply& reply)
{
    return reply.status == 0
               ? reply.networkError
               : QCoreApplication::translate("PluginStore", "GitHub answered %1")
                     .arg(reply.status);
}

// plugin.cfg's name of this platform's library.
QString libraryKey()
{
    QString key = PluginStore::platform();
    return QStringLiteral("libraries/") + key.replace(QLatin1Char('-'), QLatin1Char('.'));
}

}  // namespace

PluginStore::PluginStore(HttpTransport& transport)
    : m_transport(transport)
{
}

QString PluginStore::platform()
{
#if defined(Q_OS_WIN) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("windows-x64");
#elif defined(Q_OS_LINUX) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("linux-x64");
#elif defined(Q_OS_LINUX) && defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("linux-aarch64");
#elif defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("macos-arm64");
#else
    return {};
#endif
}

std::vector<StorePlugin> PluginStore::parseIndex(const QByteArray& json,
                                                 const QString& platform,
                                                 QString& error)
{
    std::vector<StorePlugin> plugins;
    const QJsonObject index = QJsonDocument::fromJson(json).object();
    if (!index.value(QStringLiteral("plugins")).isArray()) {
        error = tr("The store's list cannot be read.");
        return plugins;
    }
    if (index.value(QStringLiteral("format")).toInt() != 1) {
        error = tr("The store's list needs a newer version of the editor.");
        return plugins;
    }
    for (const QJsonValue& value : index.value(QStringLiteral("plugins")).toArray()) {
        const QJsonObject entry = value.toObject();
        const auto text = [&entry](const char* key) {
            return entry.value(QLatin1String(key)).toString();
        };
        StorePlugin plugin{text("id"),      text("name"),    text("description"),
                           text("author"),  text("version"), text("license"),
                           text("repository"), text("updated"),
                           entry.value(QStringLiteral("api")).toInt(),
                           text("release"), std::nullopt};
        if (!matches(plugin.id, "[A-Za-z][A-Za-z0-9]*") || !isPlainName(plugin.release) ||
            !matches(plugin.repository, "[A-Za-z0-9-]+/[A-Za-z0-9._-]+")) {
            continue;
        }
        const QJsonObject package = entry.value(QStringLiteral("packages")).toObject()
                                        .value(platform).toObject();
        StorePlugin::Package file{package.value(QStringLiteral("file")).toString(),
                                  package.value(QStringLiteral("size")).toInteger(),
                                  package.value(QStringLiteral("sha256")).toString().toLatin1()};
        if (isPlainName(file.file) && file.size > 0 && file.size <= kMaxPackageBytes &&
            file.sha256.size() == 64) {
            plugin.package = std::move(file);
        }
        plugins.push_back(std::move(plugin));
    }
    return plugins;
}

void PluginStore::fetch(std::function<void(std::vector<StorePlugin>, QString error)> done)
{
    m_transport.send(getRequest(kPluginStoreIndexUrl),
                     [done = std::move(done)](const HttpReply& reply) {
                         if (reply.status != 200) {
                             done({}, errorOf(reply));
                             return;
                         }
                         QString error;
                         std::vector<StorePlugin> plugins =
                             parseIndex(reply.body, platform(), error);
                         done(std::move(plugins), error);
                     });
}

void PluginStore::download(const StorePlugin& plugin,
                           std::function<void(QByteArray zip, QString error)> done)
{
    if (!plugin.package) {
        done({}, tr("The plugin is not built for this platform."));
        return;
    }
    const QString url = QStringLiteral("%1/releases/download/%2/%3")
                            .arg(kPluginStoreUrl, plugin.release, plugin.package->file);
    m_transport.send(
        getRequest(url),
        [package = *plugin.package, done = std::move(done)](const HttpReply& reply) {
            if (reply.status != 200) {
                done({}, errorOf(reply));
                return;
            }
            const QByteArray hash =
                QCryptographicHash::hash(reply.body, QCryptographicHash::Sha256).toHex();
            if (reply.body.size() != package.size || hash != package.sha256.toLower()) {
                done({}, tr("The download is not the package the store lists. Try again in a few "
                            "minutes."));
                return;
            }
            done(reply.body, {});
        });
}

std::optional<PluginFolder> findPluginFolder(const QString& folder, const QString& id)
{
    if (folder.isEmpty()) {
        return std::nullopt;
    }
    for (const QFileInfo& entry :
         QDir(folder).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        const QString config = QDir(entry.filePath()).filePath(QStringLiteral("plugin.cfg"));
        if (!QFileInfo(config).isFile()) {
            continue;
        }
        const QSettings settings(config, QSettings::IniFormat);
        if (settings.value(QStringLiteral("configuration/id")).toString() == id) {
            return PluginFolder{entry.filePath(),
                                settings.value(QStringLiteral("configuration/version")).toString(),
                                settings.value(libraryKey()).toString()};
        }
    }
    return std::nullopt;
}

QString installPluginPackage(const QByteArray& zip, const QString& id, const QString& folder)
{
    const auto failed = [](const char* text) {
        return QCoreApplication::translate("PluginStore", text);
    };
    const char* const unwritable =
        QT_TRANSLATE_NOOP("PluginStore", "The plugin folder cannot be written.");
    const char* const damaged =
        QT_TRANSLATE_NOOP("PluginStore", "The package is damaged or not one of this plugin.");
    // On the plugins' own disk, so that the finished folder only has to be renamed; the plugin
    // host looks one folder down and so finds nothing in it.
    if (!QDir().mkpath(folder)) {
        return failed(unwritable);
    }
    QTemporaryDir work(QDir(folder).filePath(QStringLiteral(".install-XXXXXX")));
    if (!work.isValid()) {
        return failed(unwritable);
    }
    const QString archive = work.filePath(QStringLiteral("package.zip"));
    {
        QFile file(archive);
        if (!file.open(QIODevice::WriteOnly) || file.write(zip) != zip.size()) {
            return failed(unwritable);
        }
    }
    const QString unpacked = work.filePath(QStringLiteral("new"));
    {
        project::ZipReader reader(archive.toStdString());
        if (!reader.isOpen()) {
            return failed(damaged);
        }
        qint64 left = 4 * kMaxPackageBytes;
        for (const std::string& name : reader.entryNames()) {
            const QStringList parts = QString::fromStdString(name).split(QLatin1Char('/'));
            if (parts.size() < 2 || parts.front() != id) {
                return failed(damaged);
            }
            for (const QString& part : parts) {
                if (!isPlainName(part)) {
                    return failed(damaged);
                }
            }
            const std::optional<std::string> bytes =
                reader.read(name, static_cast<std::size_t>(left));
            if (!bytes) {
                return failed(damaged);
            }
            left -= static_cast<qint64>(bytes->size());
            const QString target = QDir(unpacked).filePath(parts.mid(1).join(QLatin1Char('/')));
            QFile file(target);
            if (!QDir().mkpath(QFileInfo(target).path()) || !file.open(QIODevice::WriteOnly) ||
                file.write(bytes->data(), static_cast<qint64>(bytes->size())) !=
                    static_cast<qint64>(bytes->size())) {
                return failed(unwritable);
            }
        }
    }
    const std::optional<PluginFolder> fresh = findPluginFolder(work.path(), id);
    if (!fresh || !isPlainName(fresh->library) ||
        !QFileInfo(QDir(unpacked).filePath(fresh->library)).isFile()) {
        return failed(damaged);
    }
    const std::optional<PluginFolder> present = findPluginFolder(folder, id);
    const QString target = present ? present->path : QDir(folder).filePath(id);
    if (!present && QFileInfo::exists(target)) {
        return QCoreApplication::translate("PluginStore",
                                           "There is a folder %1 already that is not this plugin.")
            .arg(QDir::toNativeSeparators(target));
    }
    // The present folder goes aside, and back if the new one does not get its place. It is
    // deleted with the working folder; one that is a link only loses the link.
    const QString old = work.filePath(QStringLiteral("old"));
    if (present && !QDir().rename(target, old)) {
        return QCoreApplication::translate(
            "PluginStore", "The plugin's present folder is in use. Uncheck the plugin in the "
                           "settings, restart the editor and try again.");
    }
    if (!QDir().rename(unpacked, target)) {
        if (present) {
            QDir().rename(old, target);
        }
        return failed(unwritable);
    }
    if (QFileInfo(old).isSymLink()) {
        QFile::remove(old);
    }
    return {};
}

}  // namespace colorizing::app
