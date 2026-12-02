#include "edit/SpriteAssignment.h"

#include <algorithm>

#include "edit/StateCommands.h"

namespace colorizing::edit {

namespace {

// The used slots of a frame: they come first, up to the first empty one.
std::size_t usedSlots(const std::vector<document::FrameSpriteReference>& references)
{
    std::size_t used = 0;
    while (used < references.size() && references[used].spriteId != document::kNoSpriteId) {
        ++used;
    }
    return used;
}

// Whether the frame needs no new slot for the sprite: it has it with these bounds and this
// offset, or in any slot when none are given.
bool hasSprite(const std::vector<document::FrameSpriteReference>& references,
               std::size_t sprite,
               const std::optional<document::FrameSpriteReference>& bounds)
{
    return std::any_of(references.begin(), references.end(),
                       [sprite, &bounds](const document::FrameSpriteReference& reference) {
                           return reference.spriteId == sprite &&
                                  (!bounds || (reference.minX == bounds->minX &&
                                               reference.minY == bounds->minY &&
                                               reference.maxX == bounds->maxX &&
                                               reference.maxY == bounds->maxY &&
                                               reference.offsetX == bounds->offsetX &&
                                               reference.offsetY == bounds->offsetY));
                       });
}

}  // namespace

SpritesAdded addSpritesToFrames(document::ProjectDocument& document,
                                const std::vector<std::size_t>& frames,
                                const std::vector<std::size_t>& sprites,
                                const std::optional<document::FrameSpriteReference>& bounds)
{
    SpritesAdded result;
    const document::Size size = document.originalFrameSize();
    for (const std::size_t frame : frames) {
        if (document.sceneFrame(frame)) {
            ++result.sceneFrames;
            continue;
        }
        const std::vector<document::FrameSpriteReference> before =
            document.frameSpriteReferences(frame);
        bool changed = false;
        for (const std::size_t sprite : sprites) {
            const std::vector<document::FrameSpriteReference>& references =
                document.frameSpriteReferences(frame);
            if (hasSprite(references, sprite, bounds)) {
                ++result.kept;
                continue;
            }
            const std::size_t slot = usedSlots(references);
            if (slot >= document::kSpritesPerFrame) {
                ++result.full;
                continue;
            }
            document::FrameSpriteReference reference;
            if (bounds) {
                reference = *bounds;
            } else {
                reference.maxX = static_cast<uint16_t>(size.width - 1);
                reference.maxY = static_cast<uint16_t>(size.height - 1);
            }
            reference.spriteId = static_cast<uint16_t>(sprite);
            document.setFrameSpriteReference(frame, slot, reference);
            ++result.added;
            changed = true;
        }
        if (changed) {
            if (auto command = frameSpriteSlotsCommand(document, frame, before)) {
                result.commands.push_back(std::move(command));
            }
        }
    }
    return result;
}

std::size_t framesPassingSpriteWarning(const document::ProjectDocument& document,
                                       const std::vector<std::size_t>& frames,
                                       const std::vector<std::size_t>& sprites,
                                       const std::optional<document::FrameSpriteReference>& bounds)
{
    std::size_t passing = 0;
    for (const std::size_t frame : frames) {
        const std::vector<document::FrameSpriteReference>& references =
            document.frameSpriteReferences(frame);
        const std::size_t used = usedSlots(references);
        std::size_t added = 0;
        for (const std::size_t sprite : sprites) {
            added += hasSprite(references, sprite, bounds) ? 0 : 1;
        }
        const std::size_t after = std::min(used + added, document::kSpritesPerFrame);
        passing += used <= document::kSpritesPerFrameWarning &&
                           after > document::kSpritesPerFrameWarning
                       ? 1
                       : 0;
    }
    return passing;
}

SlotBoundsSet setBoundsOfAllSlots(document::ProjectDocument& document,
                                  const std::vector<std::size_t>& frames,
                                  const document::FrameSpriteReference& bounds)
{
    SlotBoundsSet result;
    for (const std::size_t frame : frames) {
        if (document.sceneFrame(frame)) {
            continue;
        }
        const std::vector<document::FrameSpriteReference> before =
            document.frameSpriteReferences(frame);
        for (std::size_t slot = 0; slot < before.size(); ++slot) {
            document::FrameSpriteReference reference = before[slot];
            // Bounds belong to an assigned sprite; an empty slot keeps none.
            if (reference.spriteId == document::kNoSpriteId ||
                (reference.minX == bounds.minX && reference.minY == bounds.minY &&
                 reference.maxX == bounds.maxX && reference.maxY == bounds.maxY)) {
                continue;
            }
            reference.minX = bounds.minX;
            reference.minY = bounds.minY;
            reference.maxX = bounds.maxX;
            reference.maxY = bounds.maxY;
            document.setFrameSpriteReference(frame, slot, reference);
            ++result.slots;
        }
        if (auto command = frameSpriteSlotsCommand(document, frame, before)) {
            result.commands.push_back(std::move(command));
        }
    }
    return result;
}

}  // namespace colorizing::edit
