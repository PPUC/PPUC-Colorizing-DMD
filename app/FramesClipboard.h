#pragma once

#include <QByteArray>
#include <QString>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "document/ComponentId.h"
#include "document/ProjectSnapshot.h"

namespace colorizing::document {
class ProjectDocument;
}

namespace colorizing::app {

// Frames on the clipboard, for another editor window (Edit -> Copy Frames, Paste Frames): a
// package (edit/PackageImport.h) as the bytes of its file, under a type of its own, so that
// another program and the pixel Copy do not mix with it.
inline const QString kPackageMimeType =
    QStringLiteral("application/x-ppuc-colorizing-dmd-package");

// Puts the package on the clipboard; false with errorMessage when it could not be written.
[[nodiscard]] bool copyPackageToClipboard(const document::ProjectSnapshot& package,
                                          std::string& errorMessage);
// The package file's bytes on the clipboard, if there are any.
[[nodiscard]] std::optional<QByteArray> packageOnClipboard();
// The package on the clipboard, read; nothing (with errorMessage) when there is none or it is
// damaged.
[[nodiscard]] std::optional<document::ProjectSnapshot> readPackageFromClipboard(
    std::string& errorMessage);

// The frames copied last in this window (Edit -> Copy Frames, or Copy with several frames
// selected and no pixels), for Edit -> Paste Frames Onto Selected Frames. They are kept by
// their component IDs: frames added, moved or deleted since do not change which they are.
class CopiedFrames {
public:
    void remember(const document::ProjectDocument& document,
                  const std::vector<std::size_t>& frames);
    void clear();
    [[nodiscard]] bool isEmpty() const;
    [[nodiscard]] std::size_t count() const;
    // The copied frames the document still has, in the order they were copied.
    [[nodiscard]] std::vector<std::size_t> frames(const document::ProjectDocument& document) const;

private:
    std::vector<document::ComponentId> m_ids;
};

}  // namespace colorizing::app
