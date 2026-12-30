#include "edit/ExportVersion.h"

#include <algorithm>
#include <cstdio>
#include <regex>
#include <string_view>
#include <vector>

#include "document/ComponentId.h"
#include "document/ProjectSnapshot.h"
#include "legacy/LegacyProjectSerializer.h"
#include "team/TeamChanges.h"

namespace colorizing::edit {

namespace {

constexpr unsigned long kFullyColorized = 95;
constexpr std::size_t kMaxVersionCharacters = 32;

bool isPlain(const document::IndexedFrame& frame)
{
    return std::all_of(frame.pixels.begin(), frame.pixels.end(),
                       [&frame](uint8_t pixel) { return pixel == *frame.pixels.begin(); });
}

std::string hundredths(unsigned long value)
{
    char text[16];
    std::snprintf(text, sizeof text, "0.%02lu", value);
    return text;
}

}  // namespace

ExportState exportState(const document::ProjectDocument& document)
{
    const document::ProjectSnapshot snapshot = document.toSnapshot();
    const std::optional<document::ExportRecord>& last = document.editorMetadata().lastExport;
    const auto newer = [&last](const document::ComponentMeta& meta) {
        return last && meta.modifiedMs > last->exportedMs;
    };
    ExportState state;
    for (std::size_t i = 0; i < snapshot.frames.size(); ++i) {
        const document::ProjectFrameSnapshot& frame = snapshot.frames[i];
        if (frame.signingNotice) {
            continue;
        }
        const std::size_t backgroundId =
            frame.backgroundData ? frame.backgroundData->backgroundId : snapshot.backgrounds.size();
        const bool background = backgroundId < snapshot.backgrounds.size() &&
                                newer(snapshot.backgrounds[backgroundId].meta);
        const bool mask = frame.comparisonMaskId < snapshot.comparisonMaskMeta.size() &&
                          newer(snapshot.comparisonMaskMeta[frame.comparisonMaskId]);
        const bool sprite = std::any_of(
            frame.spriteReferences.begin(), frame.spriteReferences.end(),
            [&](const document::FrameSpriteReference& reference) {
                return reference.spriteId < snapshot.sprites.size() &&
                       newer(snapshot.sprites[reference.spriteId].meta);
            });
        state.changed += newer(frame.meta) || background || mask || sprite ? 1 : 0;
        const bool colorized = legacy::isFrameColorized(document, i);
        if (colorized ||
            (!isPlain(frame.originalSd) && !legacy::isFrameSkippedAtRuntime(document, i))) {
            ++state.frames;
            state.colorized += colorized ? 1 : 0;
        }
    }
    state.anyChange = !last || last->contentHash != exportContentHash(document);
    return state;
}

uint64_t exportContentHash(const document::ProjectDocument& document)
{
    const document::ProjectSnapshot snapshot = document.toSnapshot();
    std::string text = std::to_string(team::settingsHash(document));
    const auto add = [&text](const document::ComponentMeta& meta) {
        text += meta.id.toString() + meta.revision.toString();
    };
    for (const document::ProjectFrameSnapshot& frame : snapshot.frames) {
        add(frame.meta);
    }
    for (const document::ComponentMeta& mask : snapshot.comparisonMaskMeta) {
        add(mask);
    }
    for (const document::BackgroundRecord& background : snapshot.backgrounds) {
        add(background.meta);
    }
    for (const document::SpriteRecord& sprite : snapshot.sprites) {
        add(sprite.meta);
    }
    return document::contentHash(text);
}

std::string suggestedExportVersion(const ExportState& state, const std::string& previous)
{
    const unsigned long share =
        state.frames == 0
            ? 1
            : std::max<unsigned long>(
                  1, static_cast<unsigned long>(state.colorized * kFullyColorized / state.frames));
    if (previous.empty()) {
        return hundredths(share);
    }
    // Up to six digits each, so that the numbers fit.
    static const std::regex form("([vV]?)([0-9]{1,6})(?:\\.([0-9]{1,6}))?(?:\\.([0-9]{1,6}))?");
    std::smatch parts;
    if (!state.anyChange || !std::regex_match(previous, parts, form)) {
        return previous;
    }
    const std::string prefix = parts[1];
    const unsigned long major = std::stoul(parts[2]);
    const std::string minorText = parts[3].matched ? parts[3].str() : "0";
    const unsigned long minor = std::stoul(minorText);
    const std::string nextPatch =
        prefix + parts[2].str() + "." + minorText + "." +
        std::to_string(parts[4].matched ? std::stoul(parts[4]) + 1 : 1);
    if (major == 0) {
        // 0.9 is 0.90. Three numbers, or more digits, are the author's own way of counting, and
        // after 0.99 there is no hundredth left below 1.0.
        const unsigned long value = minorText.size() == 1 ? minor * 10 : minor;
        if (parts[4].matched || minorText.size() > 2 || value >= 99) {
            return nextPatch;
        }
        return prefix + hundredths(std::max(value + 1, share));
    }
    if (state.changed > 0 && state.changed * 10 >= state.frames) {
        return prefix + parts[2].str() + "." + std::to_string(minor + 1);
    }
    return nextPatch;
}

std::string cleanExportVersion(const std::string& text)
{
    std::string clean;
    std::size_t characters = 0;
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte < 0x20 || byte == 0x7f) {
            continue;
        }
        const bool starts = (byte & 0xc0) != 0x80;
        if (starts && (characters == kMaxVersionCharacters || (clean.empty() && c == ' '))) {
            if (characters == kMaxVersionCharacters) {
                break;
            }
            continue;
        }
        characters += starts ? 1 : 0;
        clean.push_back(c);
    }
    while (!clean.empty() && clean.back() == ' ') {
        clean.pop_back();
    }
    return clean;
}

}  // namespace colorizing::edit
