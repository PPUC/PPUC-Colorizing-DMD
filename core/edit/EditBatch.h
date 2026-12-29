#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "document/Scene.h"
#include "edit/EditCommand.h"

namespace colorizing::document {
class ProjectDocument;
}

namespace colorizing::edit {

// edit/FrameSettingsCopy.h.
enum class FrameSettingsPart;

// Edits of any number of frames and records, made one after the other and undone as one step
// under a name (the editor API's edit batch, for plugins). It lives in the history of the
// structure commands, as the steps may add or delete records, and so it is undone in strict
// order with them. Whenever it runs it drops the other histories of the data its steps edit:
// a later edit of such a frame no longer finds the state it was made for once the batch is
// undone.
class EditBatchCommand final : public EditCommand {
public:
    // Throws std::invalid_argument for an empty list or a null step.
    EditBatchCommand(std::string name, std::vector<std::unique_ptr<EditCommand>> steps);

    void apply(document::ProjectDocument& document) const override;
    void revert(document::ProjectDocument& document) const override;
    [[nodiscard]] EditTarget target() const override;
    [[nodiscard]] std::vector<ReplacedData> replacedData() const override;
    [[nodiscard]] std::vector<RecordReference> recordReferences() const override;
    [[nodiscard]] std::vector<RenumberedRecords> renumberedRecords() const override;
    [[nodiscard]] std::size_t heldBytes() const override;

    [[nodiscard]] const std::string& name() const;
    [[nodiscard]] std::size_t stepCount() const;
    // Whether a step adds, deletes or renumbers records.
    [[nodiscard]] bool changesStructure() const;

private:
    std::string m_name;
    std::vector<std::unique_ptr<EditCommand>> m_steps;
};

// Collects the steps of an edit batch while they are made: each step is applied when it is
// added, so later steps and reads see it.
class EditBatch {
public:
    explicit EditBatch(std::string name);

    // A step that has been applied; nullptr (nothing changed) is left out.
    void add(std::unique_ptr<EditCommand> step);
    [[nodiscard]] bool isEmpty() const;
    // The batch as one command, or nullptr when no step changed anything.
    [[nodiscard]] std::unique_ptr<EditBatchCommand> finish();
    // Takes the steps back, the last first.
    void cancel(document::ProjectDocument& document);

private:
    std::string m_name;
    std::vector<std::unique_ptr<EditCommand>> m_steps;
};

// Steps for an edit batch. Each runs on the document and returns its command, already
// applied, or nullptr when nothing changed. They throw std::out_of_range for a frame or record
// that does not exist and std::invalid_argument for data of the wrong size, and leave the
// document as it was then.

// The frame's colorized pixels on every plane it has get the fill color, or without one the look
// of the original in its plain colors (as a frame fresh from a dump), except where keep (ROM
// frame size, row-major) is not 0. An HD pixel follows the ROM pixel under it.
[[nodiscard]] std::unique_ptr<EditCommand> resetPixels(document::ProjectDocument& document,
                                                       std::size_t frameIndex,
                                                       const std::vector<uint8_t>& keep,
                                                       std::optional<uint16_t> fill);
// The frame's dynamic zones on the document's dynamicPlane(): the set of each pixel (0 to 31),
// 255 for none.
[[nodiscard]] std::unique_ptr<EditCommand> setDynamicZones(document::ProjectDocument& document,
                                                           std::size_t frameIndex,
                                                           const std::vector<uint8_t>& sets);
// The frame's background, document::kNoBackgroundId for none. Throws std::logic_error for a
// frame without background data.
[[nodiscard]] std::unique_ptr<EditCommand> setFrameBackground(document::ProjectDocument& document,
                                                              std::size_t frameIndex,
                                                              uint16_t backgroundId);
// The frame's background mask on the plane: the background shows through where `shown` (the
// plane's size, row-major) is not 0. A frame without background data gets it, with no
// background. Throws std::logic_error for a plane the project does not edit, and for the HD
// plane of a frame without HD, whose mask Create HD makes.
[[nodiscard]] std::unique_ptr<EditCommand> setBackgroundMask(document::ProjectDocument& document,
                                                             std::size_t frameIndex,
                                                             render::Resolution plane,
                                                             const std::vector<uint8_t>& shown);
// The frames get the tags `add` and lose the tags `remove`; their other tags stay. nullptr when
// that changes nothing. Throws std::invalid_argument for no tag at all and for one in both lists.
[[nodiscard]] std::unique_ptr<EditCommand> changeFrameTags(document::ProjectDocument& document,
                                                           const std::vector<std::size_t>& frames,
                                                           const std::vector<std::string>& add,
                                                           const std::vector<std::string>& remove);
// Removes every color rotation of the frame, on both planes.
[[nodiscard]] std::unique_ptr<EditCommand> clearColorRotations(
    document::ProjectDocument& document,
    std::size_t frameIndex);
// How the frame is identified: its comparison mask (document::kNoComparisonMaskId for none)
// and whether it is compared by shape (any shade above 0 counts as lit).
[[nodiscard]] std::unique_ptr<EditCommand> setFrameComparison(document::ProjectDocument& document,
                                                              std::size_t frameIndex,
                                                              uint8_t maskId,
                                                              bool shape);
// The comparison mask ignores the pixels where `ignored` (ROM frame size, row-major) is not 0,
// for every frame that has it.
[[nodiscard]] std::unique_ptr<EditCommand> setComparisonMask(document::ProjectDocument& document,
                                                             std::size_t maskIndex,
                                                             const std::vector<uint8_t>& ignored);
// The colors of one of the frame's dynamic sets on the document's dynamicPlane(): colors[shade]
// for each shade of the original (colorCount() of them).
[[nodiscard]] std::unique_ptr<EditCommand> setDynamicColors(document::ProjectDocument& document,
                                                            std::size_t frameIndex,
                                                            std::size_t setIndex,
                                                            const std::vector<uint16_t>& colors);
// A new frame with the original (the ROM frame's size, a shade per pixel), made like the frame
// `like`: its colorized pictures, and its settings as Edit -> Copy Frame Settings copies them,
// except the trigger and the DOF events, which belong to that frame alone. For a frame the ROM
// shows that the project lacks, such as a score with more digits. It is appended as addFrames()
// appends; *added (unless null) gets its index. Throws std::invalid_argument for an original
// of another size or with a shade the project has no color for.
// Frame -> Create HD for the frames that have no HD yet (the others are left alone), in a
// project with SD and HD planes: their pictures upscaled with the filter, with backgroundMask
// their background masks doubled, with backgroundImage their assigned backgrounds' pictures
// upscaled too, each background once. nullptr when every frame has HD. Throws std::logic_error
// in a project of one plane, std::out_of_range for a frame that does not exist.
[[nodiscard]] std::unique_ptr<EditCommand> createFramesHd(document::ProjectDocument& document,
                                                          const std::vector<std::size_t>& frames,
                                                          document::UpscaleFilter filter,
                                                          bool backgroundMask,
                                                          bool backgroundImage);
[[nodiscard]] std::unique_ptr<EditCommand> addFrameLike(document::ProjectDocument& document,
                                                        const std::vector<uint8_t>& original,
                                                        std::size_t like,
                                                        std::size_t* added);
// Edit -> Duplicate Frame: a copy of the frame right behind it, in its section, with the same
// original, duration and tags, its colorized pictures, and the parts of its settings given
// (Copy Frame Settings' parts, see usedFrameSettingsParts()). With a selection (selection:
// the selectionPlane's size, not 0 where selected; empty for none) the copy holds only the
// selected pixels: there it takes the original, the pictures and the dynamic zones;
// elsewhere its original is shade 0 and it is as a frame fresh from a dump (black, no dynamic
// zones). *added (unless null) gets its index. Throws
// std::invalid_argument for a frame of a scene or the signing notice, a selection of the wrong
// size or with nothing selected, std::out_of_range for a frame that does not exist.
[[nodiscard]] std::unique_ptr<EditCommand> duplicateFrame(
    document::ProjectDocument& document,
    std::size_t source,
    const std::vector<FrameSettingsPart>& parts,
    render::Resolution selectionPlane,
    const std::vector<uint8_t>& selection,
    std::size_t* added);
// Adds the scene (no variant) as addScene() does, with a frame for each frame of `like`: its
// frameGroups as given, its frameCount like.size() / frameGroups (the frames given group by
// group). Each of its frames is made like the frame given for it: its colorized pictures, and
// its settings as Edit -> Copy Frame Settings copies them, except the trigger, the DOF events
// and the duration (a scene frame lasts the scene's frame duration) and what a frame of a
// scene cannot have. The frames given stay as they are. *first (unless null) gets the index
// of the scene's first frame; the others follow it, group by group. Throws
// std::invalid_argument for a scene sceneProblem() objects to, a variant, no frames, or a
// count the groups do not divide or that is too many for a scene, and std::out_of_range for a
// frame that does not exist.
[[nodiscard]] std::unique_ptr<EditCommand> addSceneLike(document::ProjectDocument& document,
                                                        document::SceneDefinition scene,
                                                        const std::vector<std::size_t>& like,
                                                        std::size_t* first);
// Which copied frame (first) goes onto which selected frame (second) when frames are pasted
// onto frames: one copied frame onto every target (issue #87), else the first source onto the
// first target and so on, for as many frames as both lists have.
[[nodiscard]] std::vector<std::pair<std::size_t, std::size_t>> pastedFramePairs(
    const std::vector<std::size_t>& sources, const std::vector<std::size_t>& targets);
// Edit -> Paste Frames Onto Selected Frames: the copied frames (sources) put onto existing
// frames (targets) as pastedFramePairs() pairs them; the sources or targets beyond are left
// out. Each target takes its source's
// colorized pictures (a source with HD gives the target HD, a target with HD whose source has
// none loses it) and the parts of its settings given, as Copy Frame Settings copies them: a
// frame of a scene leaves out what it cannot have, so a scene's frames take the pictures of
// any frames. The target keeps its original, tags and whatever the parts do not name. A source
// pasted onto itself is skipped. nullptr when nothing changed. Throws std::invalid_argument
// for a target that is the source of another frame (it would be overwritten before it is
// copied), std::out_of_range for a frame that does not exist.
[[nodiscard]] std::unique_ptr<EditCommand> pasteFramesOnto(
    document::ProjectDocument& document,
    const std::vector<std::size_t>& sources,
    const std::vector<std::size_t>& targets,
    const std::vector<FrameSettingsPart>& parts);
// Whether pasteFramesOnto() refuses the frames: a target, other than its own source, is the
// source of a frame pasted.
[[nodiscard]] bool pastedFramesOverlap(const std::vector<std::size_t>& sources,
                                       const std::vector<std::size_t>& targets);

// The pictures (RGB565, the plane's or the sprite's size, row-major) written where write is
// not 0; an empty write mask writes every pixel. A frame, background or sprite without HD gets
// it first, as Create HD makes it (nearest upscaling; a frame with background data also gets
// its background mask doubled). Throws std::logic_error for a plane the project cannot edit.
//
// The frame's colorized picture; its background mask and dynamic zones stay as they are.
[[nodiscard]] std::unique_ptr<EditCommand> setFramePicture(document::ProjectDocument& document,
                                                           std::size_t frameIndex,
                                                           render::Resolution plane,
                                                           const std::vector<uint16_t>& pixels,
                                                           const std::vector<uint8_t>& write);
[[nodiscard]] std::unique_ptr<EditCommand> setBackgroundPicture(
    document::ProjectDocument& document,
    std::size_t backgroundIndex,
    render::Resolution plane,
    const std::vector<uint16_t>& pixels,
    const std::vector<uint8_t>& write);
// The sprite's colors (kMaxSpriteWidth x kMaxSpriteHeight); its shape and mask stay as they
// are.
[[nodiscard]] std::unique_ptr<EditCommand> setSpritePicture(document::ProjectDocument& document,
                                                            std::size_t spriteIndex,
                                                            render::Resolution plane,
                                                            const std::vector<uint16_t>& pixels,
                                                            const std::vector<uint8_t>& write);


// One of the pictures above, as a value: what an editor API plugin proposes.
enum class PictureKind {
    Frame,
    Background,
    Sprite,
};
struct PictureEdit {
    PictureKind kind = PictureKind::Frame;
    std::size_t index = 0;
    render::Resolution plane = render::Resolution::Sd;
    std::vector<uint16_t> pixels;
    std::vector<uint8_t> write;
};
// The size of the picture on its plane; throws as the steps do for a record that does not
// exist or a plane the project cannot edit, and std::invalid_argument for pixels or a write
// mask of another size. Changes nothing.
render::Size checkPictureEdit(const document::ProjectDocument& document,
                              const PictureEdit& picture);
// The step of the picture's kind.
[[nodiscard]] std::unique_ptr<EditCommand> setPicture(document::ProjectDocument& document,
                                                      const PictureEdit& picture);

}  // namespace colorizing::edit
