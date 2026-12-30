#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "document/ProjectDocument.h"

namespace colorizing::edit {

// What the suggested version of an exported cROMc goes by: how much of the project is
// colorized, and what changed since the last export (document::ExportRecord). The time spent is
// no measure of either: it is shown to the author, not counted.
struct ExportState {
    // The frames there is something to colorize on: without the signing notice, the frames
    // libserum skips and those whose original is one plain shade (a blank screen).
    std::size_t frames = 0;
    std::size_t colorized = 0;
    // The frames changed since the last export, themselves or in the comparison mask, the
    // background or a sprite they use.
    std::size_t changed = 0;
    // Whether anything of the project changed since, a deleted frame or a setting included.
    bool anyChange = true;
};

// The change information of the components must be up to date (project::forEachProjectEntry()
// with a stamp, as a save does it): unsaved changes do not count otherwise.
[[nodiscard]] ExportState exportState(const document::ProjectDocument& document);

// A hash over the revisions of all components, the order of the frames and the project's
// settings, for ExportRecord::contentHash.
[[nodiscard]] uint64_t exportContentHash(const document::ProjectDocument& document);

// The version to suggest after `previous` (empty for a first export):
// - a first export gets 0.01 to 0.95 by the share of colorized frames. 1.0 is never suggested:
//   that a colorization is finished is for its author to say.
// - without a change the version stays.
// - below 1.0 it rises by 0.01, or to the version of the share when that is higher.
// - from 1.0 on, changes to a tenth of the frames or more raise the second number (1.2 to
//   1.3), fewer the third (1.2 to 1.2.1).
// - a version of another form ("final") comes back as it is.
[[nodiscard]] std::string suggestedExportVersion(const ExportState& state,
                                                 const std::string& previous);

// The version as the cROMc's text can hold it: one line without control characters or spaces
// around it, at most 32 characters (whole UTF-8 characters).
[[nodiscard]] std::string cleanExportVersion(const std::string& text);

}  // namespace colorizing::edit
