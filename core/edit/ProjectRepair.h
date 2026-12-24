#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "document/ProjectCheck.h"
#include "document/ProjectDocument.h"
#include "edit/EditCommand.h"

namespace colorizing::edit {

// Whether repairFindings() can do something about it. Only errors, and not the shades of a
// sprite: the sprite is found by them, so it has to be captured anew.
[[nodiscard]] bool canRepair(const document::ProjectFinding& finding);

// What repairFindings() did: of each repaired frame and sprite the parts it replaced, before and
// after. One step of the structure history. Whenever it runs it drops the other histories of
// these frames and sprites, whose edits no longer find the state they were made for.
class ProjectRepairCommand final : public EditCommand {
public:
    struct FrameState {
        document::IndexedFrame original;
        // Of the dynamic plane; empty for a frame without dynamic data.
        document::IndexedFrame dynamicMask;
        uint8_t comparisonMaskId = document::kNoComparisonMaskId;
        uint16_t backgroundId = document::kNoBackgroundId;
        std::vector<document::FrameSpriteReference> sprites;
    };
    struct FrameRepair {
        std::size_t frame = 0;
        FrameState before;
        FrameState after;
    };

    // At least one of the two is not empty.
    ProjectRepairCommand(std::vector<FrameRepair> frames,
                         std::vector<std::unique_ptr<EditCommand>> sprites);

    void apply(document::ProjectDocument& document) const override;
    void revert(document::ProjectDocument& document) const override;
    // Names the frames; the sprites are in spriteIndices().
    [[nodiscard]] EditTarget target() const override;
    [[nodiscard]] std::vector<ReplacedData> replacedData() const override;
    [[nodiscard]] std::vector<RecordReference> recordReferences() const override;
    [[nodiscard]] std::vector<std::size_t> spriteIndices() const;

private:
    std::vector<FrameRepair> m_frames;
    std::vector<std::unique_ptr<EditCommand>> m_sprites;
};

// Takes the damage out of the project, as document::checkProject() found it in this state of the
// document. What was meant cannot be known, so nothing is guessed:
// - a pixel of an original with a shade the ROM does not have becomes shade 0;
// - a dynamic pixel of a set that does not exist becomes not dynamic;
// - a comparison mask, background or sprite that does not exist is not named any more, which is
//   how the runtime takes it. The sprites behind such a sprite move up, as Remove does.
// Applied when it returns, as one step of the structure history; nullptr when there was nothing
// to repair.
[[nodiscard]] std::unique_ptr<ProjectRepairCommand> repairFindings(
    document::ProjectDocument& document,
    const std::vector<document::ProjectFinding>& findings);

}  // namespace colorizing::edit
