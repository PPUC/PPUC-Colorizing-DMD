#include "FramesClipboard.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QMimeData>
#include <QTemporaryDir>

#include <unordered_map>

#include "AppInfo.h"
#include "document/ProjectDocument.h"
#include "project/ProjectFile.h"

namespace colorizing::app {

// The zip code writes and reads files, so the package goes through a file of a temporary
// folder on its way to and from the clipboard.

bool copyPackageToClipboard(const document::ProjectSnapshot& package, std::string& errorMessage)
{
    QTemporaryDir directory;
    if (!directory.isValid()) {
        errorMessage = "no temporary folder for the frames";
        return false;
    }
    const QString path = directory.filePath(QStringLiteral("frames.cdmdpkg"));
    project::ProjectFileOptions options;
    options.editorVersion = kApplicationVersion.toStdString();
    options.kind = project::FileKind::Package;
    const legacy::LegacySaveResult saved =
        project::saveProjectFile(path.toStdString(), package, options);
    if (!saved.ok) {
        errorMessage = saved.error.message;
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = "the frames could not be read back";
        return false;
    }
    auto* data = new QMimeData;
    data->setData(kPackageMimeType, file.readAll());
    QGuiApplication::clipboard()->setMimeData(data);
    return true;
}

std::optional<QByteArray> packageOnClipboard()
{
    const QMimeData* data = QGuiApplication::clipboard()->mimeData();
    if (!data || !data->hasFormat(kPackageMimeType)) {
        return std::nullopt;
    }
    return data->data(kPackageMimeType);
}

std::optional<document::ProjectSnapshot> readPackageFromClipboard(std::string& errorMessage)
{
    const std::optional<QByteArray> bytes = packageOnClipboard();
    if (!bytes) {
        errorMessage = "the clipboard holds no frames";
        return std::nullopt;
    }
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("frames.cdmdpkg"));
    QFile file(path);
    if (!directory.isValid() || !file.open(QIODevice::WriteOnly) ||
        file.write(*bytes) != bytes->size()) {
        errorMessage = "no temporary folder for the frames";
        return std::nullopt;
    }
    file.close();
    legacy::LegacyLoadResult loaded = project::loadPackageFile(path.toStdString());
    if (!loaded.ok) {
        errorMessage = loaded.error.message;
        return std::nullopt;
    }
    return std::move(loaded.snapshot);
}

void CopiedFrames::remember(const document::ProjectDocument& document,
                            const std::vector<std::size_t>& frames)
{
    m_ids.clear();
    for (const std::size_t frame : frames) {
        if (frame < document.frameCount()) {
            m_ids.push_back(document.frameMeta(frame).id);
        }
    }
}

void CopiedFrames::clear()
{
    m_ids.clear();
}

bool CopiedFrames::isEmpty() const
{
    return m_ids.empty();
}

std::size_t CopiedFrames::count() const
{
    return m_ids.size();
}

std::vector<std::size_t> CopiedFrames::frames(const document::ProjectDocument& document) const
{
    std::unordered_map<document::ComponentId, std::size_t, document::ComponentIdHash> indices;
    for (std::size_t frame = 0; frame < document.frameCount(); ++frame) {
        indices.emplace(document.frameMeta(frame).id, frame);
    }
    std::vector<std::size_t> frames;
    for (const document::ComponentId& id : m_ids) {
        if (const auto found = indices.find(id); found != indices.end()) {
            frames.push_back(found->second);
        }
    }
    return frames;
}

}  // namespace colorizing::app
