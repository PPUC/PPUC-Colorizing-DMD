#pragma once

#include <cstddef>
#include <cstdint>
#include <set>
#include <tuple>
#include <vector>

#include "document/ProjectDocument.h"

namespace colorizing::document {

// What checkProject() finds: data the editor opens and keeps, but the runtime cannot use as it
// is. (Data the document cannot hold at all, such as pictures of a wrong size, is refused when a
// project is opened.)
struct ProjectFinding {
    enum class Kind {
        // Pixels of the original with a shade the ROM does not have: at or above colorCount().
        // In a sprite 255 is a transparent pixel.
        ShadeBeyondColors,
        // Dynamic pixels of a set at or above kMaxDynamicSetsPerFrame (of a sprite:
        // kMaxDynamicSetsPerSprite). libserum reads the colors of a set without checking it.
        DynamicSetBeyondLimit,
        // See ProjectDocument::frameReferenceProblems().
        References,
        // See ProjectDocument::frameHdGaps().
        HdGaps,
        // More sprites than kSpritesPerFrameWarning.
        ManySprites,
        // Not of checkProject(): the runtime never identifies the frame, because otherIndex looks
        // the same to it. See runtime::framesNeverIdentified().
        NeverIdentified,
    };
    enum class Severity {
        // Damaged: it can show wrong on a machine or worse.
        Error,
        // Sound, but perhaps not what the author means, or not finished yet.
        Note,
    };

    Kind kind = Kind::ShadeBeyondColors;
    Severity severity = Severity::Error;
    // Of a sprite; of a frame otherwise. index is the sprite's or the frame's.
    bool ofSprite = false;
    std::size_t index = 0;
    // The pixels concerned and the highest value among them, for the first two kinds; the number
    // of sprites for ManySprites.
    std::size_t count = 0;
    uint8_t highestValue = 0;
    // The frame identified instead, for NeverIdentified.
    std::size_t otherIndex = 0;
};

// Looks through all frames, then all sprites, and changes nothing. In that order.
[[nodiscard]] std::vector<ProjectFinding> checkProject(const ProjectDocument& document);

[[nodiscard]] std::size_t errorCount(const std::vector<ProjectFinding>& findings);

// Tells errors the editor made itself from those a project came with. A project without errors
// when it was opened that has one when it is saved was damaged in between, by the editor or a
// plugin; the author is asked to report that. Errors a package or a team member's changes bring
// along do not count: beforeImport() and afterImport() stand around such an import.
class KnownErrors {
public:
    // The project as it was opened or made: all it has is known.
    void reset(const ProjectDocument& document);
    void beforeImport(const ProjectDocument& document);
    void afterImport(const ProjectDocument& document);
    // The errors among the findings of the document that are not known yet. They are from now
    // on: each is reported once.
    [[nodiscard]] std::vector<ProjectFinding> takeNew(const ProjectDocument& document,
                                                      const std::vector<ProjectFinding>& findings);

private:
    // By ID, as frames and sprites move.
    using Key = std::tuple<ProjectFinding::Kind, bool, ComponentId>;
    [[nodiscard]] static std::set<Key> errorsOf(const ProjectDocument& document);
    [[nodiscard]] static Key keyOf(const ProjectDocument& document, const ProjectFinding& finding);

    std::set<Key> m_known;
    std::set<Key> m_beforeImport;
};

}  // namespace colorizing::document
