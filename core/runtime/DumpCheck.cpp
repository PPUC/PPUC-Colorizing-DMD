#include "runtime/DumpCheck.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <tuple>
#include <utility>

#include "import/DumpFile.h"
#include "runtime/RuntimePreview.h"

namespace colorizing::runtime {

namespace {

// 0 to 255, weighted as the eye sees it.
int brightness(uint16_t color)
{
    const int red = (color >> 11) * 8;
    const int green = ((color >> 5) & 0x3f) * 4;
    const int blue = (color & 0x1f) * 8;
    return (red * 2 + green * 5 + blue) / 8;
}

// Below it a pixel counts as off.
constexpr int kLitBrightness = 24;

// The plane a player of this frame looks at, in which every ROM pixel is a block of pixels.
struct CheckedPlane {
    PlaneRequest request = PlaneRequest::Rows32;
    render::Resolution resolution = render::Resolution::Sd;
    std::size_t scale = 1;
};

std::optional<CheckedPlane> checkedPlane(const document::ProjectDocument& document,
                                         std::size_t frameIndex,
                                         const RuntimeFrame& result)
{
    const int romWidth = document.originalFrameSize().width;
    const auto fits = [&](PlaneRequest request) {
        const RuntimePlane* plane = result.plane(request);
        return plane && plane->image.isValid() && plane->image.size.width >= romWidth &&
               plane->image.size.width % romWidth == 0;
    };
    const bool rows32 = fits(PlaneRequest::Rows32);
    const bool rows64 = fits(PlaneRequest::Rows64);
    if (!rows32 && !rows64) {
        return std::nullopt;
    }
    CheckedPlane checked;
    checked.request = rows64 && (!rows32 || document.hasHdFrame(frameIndex))
                          ? PlaneRequest::Rows64
                          : PlaneRequest::Rows32;
    // libserum scales the SD picture, rotating colors included, for a frame without HD.
    checked.resolution = document.hasHdFrame(frameIndex) && checked.request == PlaneRequest::Rows64
                             ? render::Resolution::Hd
                             : render::Resolution::Sd;
    checked.scale =
        static_cast<std::size_t>(result.plane(checked.request)->image.size.width / romWidth);
    return checked;
}

// The colors that change by themselves while the frame shows.
std::set<uint16_t> rotatingColors(const document::ProjectDocument& document,
                                  std::size_t frameIndex,
                                  render::Resolution plane)
{
    std::set<uint16_t> colors;
    const document::CompactArray<uint16_t>& table = document.colorRotations(frameIndex, plane);
    constexpr std::size_t kSlotSize = 64;
    for (std::size_t slot = 0; (slot + 1) * kSlotSize <= table.size(); ++slot) {
        const std::size_t begin = slot * kSlotSize;
        // The length, the delay, the colors.
        const std::size_t length = std::min<std::size_t>(table[begin], kSlotSize - 2);
        if (table[begin + 1] == 0) {
            continue;
        }
        for (std::size_t i = 0; i < length; ++i) {
            colors.insert(table[begin + 2 + i]);
        }
    }
    return colors;
}

// Whether the frame starts a scene that plays in front of it. Behind the frame, a scene leaves
// its content to see.
bool startsCoveringScene(const document::ProjectDocument& document, std::size_t frameIndex)
{
    const uint32_t trigger = document.sceneTriggerId(frameIndex);
    if (trigger == document::kNoTriggerId) {
        return false;
    }
    const document::SceneDefinition* scene =
        document.colorizationSettings()
            ? document.colorizationSettings()->scene(static_cast<uint16_t>(trigger))
            : nullptr;
    return !scene || !(scene->options & document::kSceneAsBackground);
}

// Whether a pixel went on or off between the original and the ROM frame. With 16 shades, the two
// faintest do not count: games draw soft edges around their text with them, which authors leave
// dark on purpose.
bool switched(uint8_t original, uint8_t rom, uint32_t shades)
{
    return (original > 0) != (rom > 0) && std::max(original, rom) * 8u > shades;
}

std::size_t switchedPixels(const document::IndexedFrame& original,
                           const document::IndexedFrame& rom,
                           uint32_t shades)
{
    std::size_t count = 0;
    for (std::size_t i = 0; i < rom.pixels.size(); ++i) {
        count += switched(original.pixels[i], rom.pixels[i], shades) ? 1 : 0;
    }
    return count;
}

// The ROM pixels that are on or off other than in the original, where the picture is still that
// of the original (`still`): dark where the ROM has a lit pixel, lit where it has none.
std::size_t missingPixels(const document::ProjectDocument& document,
                          std::size_t frameIndex,
                          const document::IndexedFrame& rom,
                          const RuntimeFrame& result,
                          const RuntimeFrame& still)
{
    const std::optional<CheckedPlane> checked = checkedPlane(document, frameIndex, result);
    if (!checked || !still.ok()) {
        return 0;
    }
    const document::Rgb565Frame& shown = result.plane(checked->request)->image;
    const RuntimePlane* stillPlane = still.plane(checked->request);
    if (!stillPlane || !(stillPlane->image.size == shown.size)) {
        return 0;
    }
    if (std::none_of(shown.pixels.begin(), shown.pixels.end(), [](uint16_t color) {
            return brightness(color) >= kLitBrightness;
        })) {
        // The author blanks the picture, or fades another one in by a color rotation.
        return 0;
    }
    const document::IndexedFrame& original = document.originalFrame(frameIndex);
    const std::set<uint16_t> rotating =
        rotatingColors(document, frameIndex, checked->resolution);
    const auto romWidth = static_cast<std::size_t>(rom.size.width);
    const auto width = static_cast<std::size_t>(shown.size.width);
    std::size_t count = 0;
    for (std::size_t i = 0; i < rom.pixels.size(); ++i) {
        if (!switched(original.pixels[i], rom.pixels[i], document.colorCount())) {
            continue;
        }
        const bool lit = rom.pixels[i] > 0;
        const std::size_t left = (i % romWidth) * checked->scale;
        const std::size_t top = (i / romWidth) * checked->scale;
        bool same = true;
        bool rotates = false;
        int brightest = 0;
        for (std::size_t y = top; y < top + checked->scale; ++y) {
            for (std::size_t x = left; x < left + checked->scale; ++x) {
                const uint16_t color = shown.pixels[y * width + x];
                same = same && color == stillPlane->image.pixels[y * width + x];
                rotates = rotates || rotating.count(color) != 0;
                brightest = std::max(brightest, brightness(color));
            }
        }
        if (same && !rotates && lit == (brightest < kLitBrightness)) {
            ++count;
        }
    }
    return count;
}

}  // namespace

TesterRecording readTesterRecording(const std::string& chosenPath,
                                    const document::ProjectDocument& document,
                                    legacy::LegacyIoProgress& progress)
{
    TesterRecording recording;
    const std::string path = importing::dumpOfColoredDump(chosenPath);
    const auto report = [&progress](uint64_t bytes) {
        progress.done = bytes;
        return !progress.cancel.load();
    };
    // A .gz or .zip dump is decompressed while it is read.
    importing::DumpFile file = importing::openDumpFile(path);
    if (!file.ok()) {
        recording.dump.error = file.error;
        return recording;
    }
    progress.done = 0;
    progress.total = file.sizeBytes;
    progress.setStage(legacy::LegacyIoStage::Reading);
    recording.dump = readTesterDump(*file.stream, document, report);
    if (!recording.dump.error.empty() || recording.dump.cancelled) {
        return recording;
    }
    const std::optional<importing::ColoredDumpFile> colored = importing::coloredDumpFor(path);
    if (!colored) {
        return recording;
    }
    importing::DumpFile coloredFile = importing::openDumpFile(colored->path, colored->kind);
    if (!coloredFile.ok()) {
        recording.played.error = coloredFile.error;
        return recording;
    }
    progress.done = 0;
    progress.total = coloredFile.sizeBytes;
    recording.played = importing::readColoredDump(
        *coloredFile.stream, colored->kind == importing::DumpFileKind::Colored888 ? 6 : 4,
        report);
    recording.dump.cancelled = recording.played.cancelled;
    return recording;
}

std::optional<std::size_t> playedDifference(const RuntimeFrame& result,
                                            const document::Rgb565Frame& played)
{
    for (const PlaneRequest request : {PlaneRequest::Rows64, PlaneRequest::Rows32}) {
        const RuntimePlane* plane = result.plane(request);
        if (!plane || !(plane->image.size == played.size) ||
            plane->image.pixels.size() != played.pixels.size()) {
            continue;
        }
        std::size_t count = 0;
        for (std::size_t i = 0; i < played.pixels.size(); ++i) {
            count += plane->image.pixels[i] != played.pixels[i] ? 1 : 0;
        }
        return count;
    }
    return std::nullopt;
}

DumpCheck checkDump(const document::ProjectDocument& document,
                    const std::vector<TesterFrame>& frames,
                    const importing::ColoredDump* played,
                    const std::function<bool(std::size_t, std::size_t)>& progress)
{
    DumpCheck check;
    RuntimePreview& preview = RuntimePreview::instance();
    struct Closer {
        ~Closer() { RuntimePreview::instance().close(); }
    } closer;
    if (!preview.openProject(document, PlaneRequest::Both, &check.error, false)) {
        if (check.error.empty()) {
            check.error = "libserum could not load the project";
        }
        return check;
    }
    const std::shared_ptr<const FrameIdentification> identification =
        preview.identification(document);
    bool projectHasHd = false;
    for (std::size_t i = 0; i < document.frameCount() && !projectHasHd; ++i) {
        projectHasHd = document.hasHdFrame(i);
    }

    // Kind and project frame, or the number of the unidentified picture.
    std::map<std::pair<DumpFindingKind, std::size_t>, DumpFinding> findings;
    const auto note = [&findings](DumpFindingKind kind, std::size_t key, std::size_t position,
                                  std::size_t pixels) {
        DumpFinding& finding = findings[{kind, key}];
        if (finding.positions.empty() || pixels > finding.pixels) {
            finding.worstPosition = position;
            finding.pixels = pixels;
        }
        finding.kind = kind;
        if (kind != DumpFindingKind::NotIdentified) {
            finding.projectFrame = key;
        }
        finding.positions.push_back(position);
    };
    std::map<std::vector<uint8_t>, std::size_t> unidentifiedPictures;

    // libserum holds one colorization, and the pictures of the originals need others: those are
    // rendered after the whole dump was fed. What they are compared with is kept until then,
    // packed, and the plane that is looked at alone, as a dump can have thousands of frames.
    struct Suspect {
        std::size_t position = 0;
        RuntimeFrame result;
    };
    std::map<std::size_t, std::vector<Suspect>> suspects;

    check.frames.resize(frames.size());
    // The frame libserum identified last, where its search goes on.
    std::size_t searchStart = 0;
    for (std::size_t position = 0; position < frames.size(); ++position) {
        if (progress && !progress(position, frames.size() + suspects.size())) {
            check.cancelled = true;
            return check;
        }
        const document::IndexedFrame& rom = frames[position].original;
        RuntimeFrame result = preview.colorize(rom);
        if (!result.ok()) {
            check.error = result.error;
            return check;
        }
        // libserum does not name the frame whose picture is the one on display already.
        const std::optional<std::size_t> frameIndex =
            result.unchanged ? identification->identify(rom, searchStart) : result.frameIndex;
        if (!frameIndex) {
            if (!result.identified && !result.unchanged) {
                const std::vector<uint8_t> pixels(rom.pixels.begin(), rom.pixels.end());
                const std::size_t picture =
                    unidentifiedPictures.emplace(pixels, unidentifiedPictures.size())
                        .first->second;
                note(DumpFindingKind::NotIdentified, picture, position, 0);
            }
            continue;
        }
        searchStart = *frameIndex;
        check.frames[position].projectFrame = frameIndex;
        if (startsCoveringScene(document, *frameIndex)) {
            continue;
        }
        if (projectHasHd && document.geometry().layout() == render::PlaneLayout::Ordinary &&
            !document.hasHdFrame(*frameIndex)) {
            note(DumpFindingKind::NoHd, *frameIndex, position, 0);
        }
        if (result.skipped) {
            continue;
        }
        if (played && !result.unchanged) {
            const importing::ColoredDumpFrame* shown = played->shownAt(frames[position].timecode);
            const std::optional<std::size_t> difference =
                shown ? playedDifference(result, shown->picture()) : std::nullopt;
            check.frames[position].playedPixels = difference;
            if (difference) {
                ++check.playedCompared;
                if (*difference == 0) {
                    ++check.playedSame;
                } else {
                    note(DumpFindingKind::PlayedDiffers, *frameIndex, position, *difference);
                }
            }
        }
        if (switchedPixels(document.originalFrame(*frameIndex), rom, document.colorCount()) >=
            kMissingContentPixels) {
            const std::optional<CheckedPlane> checked =
                checkedPlane(document, *frameIndex, result);
            if (!checked) {
                continue;
            }
            (checked->request == PlaneRequest::Rows64 ? result.rows32 : result.rows64).reset();
            (checked->request == PlaneRequest::Rows64 ? result.rows64 : result.rows32)
                ->image.pixels.packStorage();
            suspects[*frameIndex].push_back({position, std::move(result)});
        }
    }

    const std::size_t total = frames.size() + suspects.size();
    std::size_t done = frames.size();
    while (!suspects.empty()) {
        if (progress && !progress(done++, total)) {
            check.cancelled = true;
            return check;
        }
        const auto group = suspects.extract(suspects.begin());
        const std::size_t frameIndex = group.key();
        const RuntimeFrame still = preview.renderFrame(document, frameIndex, PlaneRequest::Both);
        for (const Suspect& suspect : group.mapped()) {
            const std::size_t pixels =
                missingPixels(document, frameIndex, frames[suspect.position].original,
                              suspect.result, still);
            if (pixels >= kMissingContentPixels) {
                note(DumpFindingKind::ContentMissing, frameIndex, suspect.position, pixels);
            }
        }
    }

    for (auto& [key, finding] : findings) {
        std::sort(finding.positions.begin(), finding.positions.end());
        check.findings.push_back(std::move(finding));
    }
    std::stable_sort(check.findings.begin(), check.findings.end(),
                     [](const DumpFinding& a, const DumpFinding& b) {
                         return std::tuple(a.kind, b.pixels, a.worstPosition) <
                                std::tuple(b.kind, a.pixels, b.worstPosition);
                     });
    return check;
}

}  // namespace colorizing::runtime
