#include "edit/ProjectRepair.h"

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <utility>

#include "edit/StateCommands.h"

namespace colorizing::edit {

namespace {

using document::ProjectDocument;
using document::ProjectFinding;
using Kind = ProjectFinding::Kind;

constexpr uint8_t kNotDynamic = 255;

ProjectRepairCommand::FrameState frameState(const ProjectDocument& document, std::size_t frame)
{
    ProjectRepairCommand::FrameState state;
    state.original = document.originalFrame(frame);
    if (const auto& dynamic = document.dynamicData(frame)) {
        state.dynamicMask = document.dynamicPlane() == render::Resolution::Hd ? dynamic->maskHd
                                                                              : dynamic->maskSd;
    }
    state.comparisonMaskId = document.comparisonMaskId(frame);
    if (document.backgroundData(frame)) {
        state.backgroundId = document.backgroundId(frame);
    }
    state.sprites = document.frameSpriteReferences(frame);
    return state;
}

void writeFrameState(ProjectDocument& document,
                     std::size_t frame,
                     const ProjectRepairCommand::FrameState& state)
{
    document.setOriginalFrame(frame, state.original);
    const render::Resolution plane = document.dynamicPlane();
    const document::Size size = state.dynamicMask.size;
    for (int y = 0; y < size.height; ++y) {
        for (int x = 0; x < size.width; ++x) {
            document.setDynamicMaskPixel(
                frame, plane, x, y,
                state.dynamicMask.pixels[static_cast<std::size_t>(y) *
                                             static_cast<std::size_t>(size.width) +
                                         static_cast<std::size_t>(x)]);
        }
    }
    document.restoreComparisonMaskId(frame, state.comparisonMaskId);
    if (document.backgroundData(frame)) {
        document.restoreBackgroundId(frame, state.backgroundId);
    }
    document.restoreFrameSpriteReferences(frame, state.sprites);
}

// The state without the damage of that kind.
void repair(const ProjectDocument& document,
            std::size_t frame,
            Kind kind,
            ProjectRepairCommand::FrameState& state)
{
    if (kind == Kind::ShadeBeyondColors) {
        for (uint8_t& shade : state.original.pixels) {
            if (shade >= document.colorCount()) {
                shade = 0;
            }
        }
        return;
    }
    if (kind == Kind::DynamicSetBeyondLimit) {
        for (uint8_t& set : state.dynamicMask.pixels) {
            if (set >= document::kMaxDynamicSetsPerFrame) {
                set = kNotDynamic;
            }
        }
        return;
    }
    const document::FrameReferenceProblems problems = document.frameReferenceProblems(frame);
    if (problems.comparisonMask) {
        state.comparisonMaskId = document::kNoComparisonMaskId;
    }
    if (problems.background) {
        state.backgroundId = document::kNoBackgroundId;
    }
    if (problems.sprite) {
        const std::size_t count = state.sprites.size();
        std::erase_if(state.sprites, [&document](const document::FrameSpriteReference& slot) {
            return slot.spriteId != document::kNoSpriteId &&
                   slot.spriteId >= document.spriteCount();
        });
        state.sprites.resize(count);
    }
}

std::unique_ptr<EditCommand> repairSpriteSets(ProjectDocument& document, std::size_t index)
{
    SpriteState before = spriteState(document, index);
    document::SpriteRecord sprite = before.sprite;
    document::IndexedFrame& mask = document.dynamicPlane() == render::Resolution::Hd
                                       ? sprite.dynamicMaskHd
                                       : sprite.dynamicMaskSd;
    for (uint8_t& set : mask.pixels) {
        if (set >= document::kMaxDynamicSetsPerSprite) {
            set = kNotDynamic;
        }
    }
    document.restoreSprite(index, std::move(sprite));
    return spriteStateCommand(document, index, std::move(before));
}

}  // namespace

ProjectRepairCommand::ProjectRepairCommand(std::vector<FrameRepair> frames,
                                           std::vector<std::unique_ptr<EditCommand>> sprites)
    : m_frames(std::move(frames))
    , m_sprites(std::move(sprites))
{
}

void ProjectRepairCommand::apply(ProjectDocument& document) const
{
    for (const FrameRepair& repaired : m_frames) {
        writeFrameState(document, repaired.frame, repaired.after);
    }
    for (const std::unique_ptr<EditCommand>& sprite : m_sprites) {
        sprite->apply(document);
    }
}

void ProjectRepairCommand::revert(ProjectDocument& document) const
{
    for (const FrameRepair& repaired : m_frames) {
        writeFrameState(document, repaired.frame, repaired.before);
    }
    for (const std::unique_ptr<EditCommand>& sprite : m_sprites) {
        sprite->revert(document);
    }
}

EditTarget ProjectRepairCommand::target() const
{
    EditTarget target{EditKind::ProjectStructure, 0, render::Resolution::Sd, {}};
    for (const FrameRepair& repaired : m_frames) {
        target.frameIndices.push_back(repaired.frame);
    }
    return target;
}

std::vector<ReplacedData> ProjectRepairCommand::replacedData() const
{
    std::vector<ReplacedData> replaced;
    const auto add = [&replaced](std::initializer_list<EditKind> kinds, std::size_t index) {
        for (const EditKind kind : kinds) {
            replaced.push_back({kind, index, render::Resolution::Sd});
            replaced.push_back({kind, index, render::Resolution::Hd});
        }
    };
    for (const FrameRepair& repaired : m_frames) {
        add({EditKind::FramePixels, EditKind::DynamicMask, EditKind::DynamicColor,
             EditKind::DynamicShadow, EditKind::BackgroundMask, EditKind::FrameAttributes},
            repaired.frame);
    }
    for (const std::size_t sprite : spriteIndices()) {
        add({EditKind::SpriteImage, EditKind::SpriteAttributes}, sprite);
    }
    return replaced;
}

std::vector<RecordReference> ProjectRepairCommand::recordReferences() const
{
    // As the structure commands: it is undone in strict order with them.
    return {};
}

std::vector<std::size_t> ProjectRepairCommand::spriteIndices() const
{
    std::vector<std::size_t> indices;
    for (const std::unique_ptr<EditCommand>& sprite : m_sprites) {
        indices.push_back(sprite->target().index);
    }
    return indices;
}

bool canRepair(const ProjectFinding& finding)
{
    return finding.severity == ProjectFinding::Severity::Error &&
           !(finding.ofSprite && finding.kind == Kind::ShadeBeyondColors);
}

std::unique_ptr<ProjectRepairCommand> repairFindings(ProjectDocument& document,
                                                     const std::vector<ProjectFinding>& findings)
{
    std::vector<ProjectRepairCommand::FrameRepair> frames;
    std::vector<std::unique_ptr<EditCommand>> sprites;
    for (const ProjectFinding& finding : findings) {
        if (!canRepair(finding)) {
            continue;
        }
        if (finding.ofSprite) {
            if (auto command = repairSpriteSets(document, finding.index)) {
                sprites.push_back(std::move(command));
            }
            continue;
        }
        auto repaired = std::find_if(
            frames.begin(), frames.end(),
            [&finding](const auto& frame) { return frame.frame == finding.index; });
        if (repaired == frames.end()) {
            const auto state = frameState(document, finding.index);
            repaired = frames.insert(frames.end(), {finding.index, state, state});
        }
        repair(document, finding.index, finding.kind, repaired->after);
    }
    if (frames.empty() && sprites.empty()) {
        return nullptr;
    }
    for (const ProjectRepairCommand::FrameRepair& repaired : frames) {
        writeFrameState(document, repaired.frame, repaired.after);
    }
    return std::make_unique<ProjectRepairCommand>(std::move(frames), std::move(sprites));
}

}  // namespace colorizing::edit
