#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "document/ProjectDocument.h"
#include "import/ColoredDumpReader.h"
#include "legacy/LegacyProjectIo.h"
#include "runtime/FrameTester.h"
#include "runtime/RuntimePreview.h"

namespace colorizing::runtime {

// A recording: the dump of the ROM frames and, when there is one, its colored dump.
struct TesterRecording {
    TesterDump dump;
    // No frames without one; its error when it is there but cannot be read.
    importing::ColoredDump played;
};

// Reads the dump and the colored dump in its zip or beside it. `path` may name the colored dump
// as well. Cancelled by the progress, dump.cancelled is set.
[[nodiscard]] TesterRecording readTesterRecording(const std::string& path,
                                                  const document::ProjectDocument& document,
                                                  legacy::LegacyIoProgress& progress);

// Looks for colorization errors in a dump: feeds its frames to libserum with the whole project
// loaded and looks at what libserum makes of them. Measured with recordings of two games
// (docs/status.md, "Checking a dump").
enum class DumpFindingKind {
    // libserum identifies no frame: the display keeps its picture.
    NotIdentified,
    // The ROM switched pixels on or off compared with the original of the identified frame, and
    // the picture does not follow: text of the ROM is missing, or the text of the original
    // stands there instead. Such content needs a dynamic zone, or the frame was identified
    // wrongly.
    ContentMissing,
    // A hint, not an error: the picture the machine showed (the colored dump) is not the one the
    // project gives now. The project changed since the recording, or the display got something
    // else than libserum's picture.
    PlayedDiffers,
    // A hint: the frame has no HD in a project that has HD frames.
    NoHd,
};

[[nodiscard]] constexpr bool isHint(DumpFindingKind kind)
{
    return kind == DumpFindingKind::PlayedDiffers || kind == DumpFindingKind::NoHd;
}

// Fewer pixels than this are no finding of ContentMissing: single pixels at the edge of a zone
// that nobody sees.
constexpr std::size_t kMissingContentPixels = 10;

struct DumpFinding {
    DumpFindingKind kind = DumpFindingKind::NotIdentified;
    // Nothing for NotIdentified.
    std::optional<std::size_t> projectFrame;
    // The dump frames it was found at, ascending. Those of one project frame are one finding, as
    // are those with one unidentified ROM picture.
    std::vector<std::size_t> positions;
    // Of them, the one with the most pixels, and how many: ROM pixels for ContentMissing, pixels
    // of the display for PlayedDiffers, 0 for the others.
    std::size_t worstPosition = 0;
    std::size_t pixels = 0;
};

// What became of one frame of the dump.
struct CheckedFrame {
    // The project frame libserum identified.
    std::optional<std::size_t> projectFrame;
    // How many pixels the machine's picture differs in; nothing where the two were not compared.
    std::optional<std::size_t> playedPixels;
};

struct DumpCheck {
    // One for each frame of the dump.
    std::vector<CheckedFrame> frames;
    // By kind, those with the most pixels first.
    std::vector<DumpFinding> findings;
    // The identified frames the colored dump has a picture of, and how many of them the project
    // gives exactly so. All of them: the recording was made with this state of the project.
    std::size_t playedCompared = 0;
    std::size_t playedSame = 0;
    std::string error;
    bool cancelled = false;
};

// How many pixels of the picture a machine showed differ from the plane of libserum's result
// that has its size; nothing when it has no such plane.
[[nodiscard]] std::optional<std::size_t> playedDifference(const RuntimeFrame& result,
                                                          const document::Rgb565Frame& played);

// `frames` are those of a dump (readTesterDump()), `played` its colored dump or nullptr. Scenes
// do not play: the frames of the game are checked, and one that starts a scene only for being
// identified, as the scene covers its picture. Uses RuntimePreview, which is closed
// afterwards. `progress` is called with the steps done and their number, which grows while
// suspicious frames are found; returning false stops.
[[nodiscard]] DumpCheck checkDump(
    const document::ProjectDocument& document,
    const std::vector<TesterFrame>& frames,
    const importing::ColoredDump* played,
    const std::function<bool(std::size_t, std::size_t)>& progress = {});

}  // namespace colorizing::runtime
