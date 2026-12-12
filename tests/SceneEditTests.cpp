#include "edit/SceneEdits.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <optional>
#include <thread>
#include <chrono>
#include <iostream>
#include <map>
#include <regex>
#include <stdexcept>
#include <set>
#include <string>
#include <vector>

#include "RuntimeFixtures.h"
#include "edit/AssetUse.h"
#include "edit/EditBatch.h"
#include "edit/FrameSettingsCopy.h"
#include "edit/SpriteAssignment.h"
#include "edit/StructureCommand.h"
#include "legacy/LegacyProjectSerializer.h"
#include "platform/Utf8Path.h"
#include "project/ProjectFile.h"
#include "runtime/RuntimePreview.h"
#include "runtime/Scenes.h"
#include "document/Upscale.h"

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: scene edits: " << message << '\n';
        std::exit(1);
    }
}

bool sameFrame(const document::IndexedFrame& a, const document::IndexedFrame& b)
{
    if (a.size.width != b.size.width || a.size.height != b.size.height ||
        a.pixels.size() != b.pixels.size()) {
        return false;
    }
    for (std::size_t index = 0; index < a.pixels.size(); ++index) {
        if (a.pixels[index] != b.pixels[index]) {
            return false;
        }
    }
    return true;
}

// Every frame linked to the scene has its marker as the original.
bool markersMatch(const document::ProjectDocument& document, uint16_t sceneId)
{
    const document::SceneDefinition* scene =
        document.colorizationSettings() ? document.colorizationSettings()->scene(sceneId)
                                        : nullptr;
    for (std::size_t frame : edit::sceneFrames(document, sceneId)) {
        if (!scene || !sameFrame(document.originalFrame(frame),
                                 runtime::sceneMarkerFrame(*scene, *document.sceneFrame(frame),
                                                           document.colorCount()))) {
            return false;
        }
    }
    return true;
}

document::SceneDefinition makeScene(uint16_t id, uint16_t frames, uint8_t groups)
{
    document::SceneDefinition scene;
    scene.sceneId = id;
    scene.frameCount = frames;
    scene.frameGroups = groups;
    scene.durationMs = 30;
    return scene;
}

void testAddAndUndo()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    const auto command = edit::addScene(document, makeScene(50500, 2, 2));
    expect(command && command->changesFrames(), "adding a scene adds frames");
    expect(document.frameCount() == 7, "one frame per frame of each group, behind the others");
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 50500);
    expect(frames == std::vector<std::size_t>{3, 4, 5, 6} &&
               document.sceneFrame(3) == document::SceneFrameRef{50500, 1, 0} &&
               document.sceneFrame(6) == document::SceneFrameRef{50500, 2, 1} &&
               document.frameDurationMs(4) == 30,
           "in group and frame order, lasting the scene's frame duration");
    expect(markersMatch(document, 50500), "with the scene markers as originals");
    expect(document.colorizationSettings() &&
               document.colorizationSettings()->scenes.size() == 1,
           "the project has the scene");
    command->revert(document);
    expect(document.frameCount() == 3 && !document.colorizationSettings(),
           "undo takes both back");
    command->apply(document);
    expect(document.frameCount() == 7 && markersMatch(document, 50500), "redo puts them back");

    bool refused = false;
    try {
        (void)edit::addScene(document, makeScene(50500, 1, 1));
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused && document.frameCount() == 7, "a second scene 50500 is refused");
    expect(!edit::sceneProblem(document, makeScene(50501, 0, 1)).empty() &&
               !edit::sceneProblem(document, makeScene(50501, 1, 0)).empty() &&
               edit::sceneProblem(document, makeScene(50501, 1, 1)).empty() &&
               edit::sceneProblem(document, makeScene(50500, 1, 1), 50500).empty(),
           "a scene needs a frame, a group and its own ID");
}

void testChange()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    auto added = edit::addScene(document, makeScene(50010, 2, 1));
    auto other = edit::addScene(document, makeScene(50020, 1, 1));
    expect(document.frameCount() == 5, "two scenes added");

    // More frames: behind the scene's last frame, before the next scene.
    document::SceneDefinition longer = makeScene(50010, 4, 1);
    longer.durationMs = 70;
    const auto grow = edit::changeScene(document, 50010, longer);
    expect(grow && document.frameCount() == 7 &&
               edit::sceneFrames(document, 50010) == std::vector<std::size_t>{2, 3, 4, 5} &&
               document.sceneFrame(5) == document::SceneFrameRef{50010, 1, 3} &&
               edit::sceneFrames(document, 50020) == std::vector<std::size_t>{6},
           "frames a scene gains go behind its last frame");
    expect(document.frameDurationMs(2) == 70 && document.frameDurationMs(5) == 70,
           "and all of them get the new duration");
    expect(markersMatch(document, 50010), "with their markers");

    // Fewer frames, another ID: frames go, the others get the new markers.
    const document::IndexedFrame before = document.originalFrame(2);
    const auto shrink = edit::changeScene(document, 50010, makeScene(50011, 1, 1));
    expect(shrink && document.frameCount() == 4 &&
               edit::sceneFrames(document, 50011) == std::vector<std::size_t>{2} &&
               edit::sceneFrames(document, 50010).empty() && markersMatch(document, 50011) &&
               !sameFrame(document.originalFrame(2), before),
           "frames a scene loses are deleted, the others follow its new ID");
    shrink->revert(document);
    expect(document.frameCount() == 7 && markersMatch(document, 50010) &&
               sameFrame(document.originalFrame(2), before),
           "undo puts the frames and their originals back");
    grow->revert(document);
    expect(document.frameCount() == 5 && edit::sceneFrames(document, 50010).size() == 2,
           "and the frames it gained go again");

    // A frame deleted from the strip comes back when the scene is applied again.
    auto deleted = edit::deleteFrames(document, std::vector<std::size_t>{3});
    expect(document.frameCount() == 4, "a scene frame is deleted");
    const auto again = edit::changeScene(document, 50010, makeScene(50010, 2, 1));
    expect(again && document.frameCount() == 5 &&
               document.sceneFrame(3) == document::SceneFrameRef{50010, 1, 1},
           "and made again, in its place behind the scene's frames");
    expect(!edit::changeScene(document, 50010, makeScene(50010, 2, 1)),
           "an unchanged scene with all its frames changes nothing");
    (void)added;
    (void)other;
    (void)deleted;
}

// Frames deleted from the strip: the scene shrinks, the frames behind them are renumbered.
void testDeleteSceneFrames()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    auto added = edit::addScene(document, makeScene(50030, 5, 1));
    expect(document.frameCount() == 7, "a scene of 5 frames behind 2 frames");
    // Colorization follows the frame, not its number.
    document.setColorizedPixel(4, render::Resolution::Sd, 0, 0, 0x1234);

    // Frames 2 and 4 of the scene (strip 3 and 5) and an ordinary frame go.
    const auto command = edit::deleteFramesOfScenes(document, {3, 5, 0});
    const document::SceneDefinition* scene =
        document.colorizationSettings()->scene(50030);
    expect(command && document.frameCount() == 4 && scene && scene->frameCount == 3,
           "the scene has two frames less");
    expect(edit::sceneFrames(document, 50030) == std::vector<std::size_t>{1, 2, 3} &&
               document.sceneFrame(1) == document::SceneFrameRef{50030, 1, 0} &&
               document.sceneFrame(2) == document::SceneFrameRef{50030, 1, 1} &&
               document.sceneFrame(3) == document::SceneFrameRef{50030, 1, 2},
           "its frames are numbered 1 to 3 without a gap");
    expect(markersMatch(document, 50030), "with their new markers as originals");
    expect(document.colorizedPixel(2, render::Resolution::Sd, 0, 0) == 0x1234,
           "a renumbered frame keeps its colorization");
    command->revert(document);
    expect(document.frameCount() == 7 && document.colorizationSettings()->scene(50030)->frameCount == 5 &&
               document.sceneFrame(5) == document::SceneFrameRef{50030, 1, 3} &&
               markersMatch(document, 50030),
           "undo brings back the frames, the numbers and the markers");

    // Several groups: the same numbers in each group, or whole groups.
    document::ProjectDocument grouped = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 1));
    auto addedGroups = edit::addScene(grouped, makeScene(50040, 3, 3));
    // Strip: 0 ordinary; group 1: 1-3, group 2: 4-6, group 3: 7-9.
    bool refused = false;
    try {
        (void)edit::deleteFramesOfScenes(grouped, {2});
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused && grouped.frameCount() == 10,
           "one group alone cannot lose a frame; nothing changes");
    const auto column = edit::deleteFramesOfScenes(grouped, {2, 5, 8});
    expect(column && grouped.colorizationSettings()->scene(50040)->frameCount == 2 &&
               grouped.sceneFrame(4) == document::SceneFrameRef{50040, 2, 1} &&
               markersMatch(grouped, 50040),
           "the same frame in each group goes");
    const auto group = edit::deleteFramesOfScenes(grouped, {3, 4});
    const document::SceneDefinition* left = grouped.colorizationSettings()->scene(50040);
    expect(group && left->frameGroups == 2 && left->frameCount == 2 &&
               grouped.sceneFrame(3) == document::SceneFrameRef{50040, 2, 0} &&
               markersMatch(grouped, 50040),
           "a whole group goes, the groups behind it are renumbered");
    refused = false;
    try {
        (void)edit::deleteFramesOfScenes(grouped, {1, 2, 3, 4});
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused, "a scene keeps a frame (the scene is deleted in the Scenes section)");
    (void)added;
    (void)addedGroups;
}

void testRemove()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    auto added = edit::addScene(document, makeScene(50007, 3, 1));
    const auto keep = edit::removeScene(document, 50007, false);
    expect(keep && document.frameCount() == 5 && edit::sceneFrames(document, 50007).empty() &&
               document.colorizationSettings()->scenes.empty(),
           "a scene removed without its frames leaves them as ordinary frames");
    keep->revert(document);
    expect(edit::sceneFrames(document, 50007).size() == 3, "undo links them again");
    const auto drop = edit::removeScene(document, 50007, true);
    expect(drop && document.frameCount() == 2, "with its frames, they go too");
    drop->revert(document);
    expect(document.frameCount() == 5 && markersMatch(document, 50007), "and come back");
    bool missing = false;
    try {
        (void)edit::removeScene(document, 50008, true);
    } catch (const std::out_of_range&) {
        missing = true;
    }
    expect(missing, "a scene the project has not is refused");

    document::ColorizationSettings settings = *document.colorizationSettings();
    settings.scalingAlgorithm = document::kScalingLineDoubling;
    const auto scaling = edit::setColorizationSettings(document, settings);
    expect(scaling && !scaling->changesFrames() &&
               document.colorizationSettings()->scalingAlgorithm ==
                   document::kScalingLineDoubling,
           "the scaling settings change alone");
    expect(!edit::setColorizationSettings(document, settings), "and not twice");
    (void)added;
}

void testSceneIds()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    expect(edit::nextFreeSceneId(document) == document::kFirstSceneId,
           "the first free ID is the first of the range");
    expect(!edit::sceneProblem(document, makeScene(49999, 1, 1)).empty() &&
               !edit::sceneProblem(document, makeScene(62000, 1, 1)).empty() &&
               edit::sceneProblem(document, makeScene(61999, 1, 1)).empty(),
           "a new scene's ID is one of 50000 to 61999");
    auto first = edit::addScene(document, makeScene(50000, 1, 1));
    auto third = edit::addScene(document, makeScene(50002, 1, 1));
    expect(edit::nextFreeSceneId(document) == 50001, "the next free ID fills a gap");
    // A scene of an imported pup.csv keeps its ID, and gets no other outside the range.
    document::ColorizationSettings settings = *document.colorizationSettings();
    settings.scenes.push_back(makeScene(1001, 1, 1));
    document.setColorizationSettings(settings);
    expect(edit::sceneProblem(document, makeScene(1001, 2, 1), 1001).empty() &&
               !edit::sceneProblem(document, makeScene(1002, 1, 1), 1001).empty() &&
               edit::sceneProblem(document, makeScene(50003, 1, 1), 1001).empty(),
           "an imported scene keeps its ID or takes one of the range");
    (void)first;
    (void)third;
}

// "Using the selected asset" with a scene: the game's frames that start it, not its own.
void testFramesStartingScene()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    const auto command = edit::addScene(document, makeScene(50500, 2, 1));
    document.setSceneTriggerId(1, 50500);
    expect(edit::startsScene(document, 1, 50500) && !edit::startsScene(document, 0, 50500) &&
               !edit::startsScene(document, 1, 50501),
           "frame 1 starts scene 50500 by its trigger");
    for (std::size_t frame : edit::sceneFrames(document, 50500)) {
        expect(!edit::startsScene(document, frame, 50500), "the scene's own frames do not");
        expect(edit::sceneUsedByFrame(document, frame) == uint16_t{50500},
               "a scene's frame uses its scene");
    }
    // "Used by the current frame" lists the scene a frame starts too.
    expect(edit::sceneUsedByFrame(document, 1) == uint16_t{50500} &&
               !edit::sceneUsedByFrame(document, 0),
           "the frame that starts the scene uses it, the others none");
    document.setSceneTriggerId(0, 50501);
    expect(!edit::sceneUsedByFrame(document, 0), "a trigger of no scene of the project is none");
}

void testOtherLayouts()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::NativeOriginal, 2));
    expect(!edit::sceneProblem(document, makeScene(50001, 1, 1)).empty(),
           "a project with 256x64 ROM frames has no scenes");
}

// A project of libserum 2.8 or the Win32 editor (32 sprite slots per frame) gets the slots of
// libserum 2.9 when it is opened: the new ones empty and searching the whole frame.
void testLegacySlotsFilledUp()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2);
    runtime_fixtures::addSprite(snapshot);
    runtime_fixtures::setSpriteSlot(snapshot, 0, 0, 0, 1, 2, 30, 20);
    snapshot.frames[0].spriteReferences.resize(document::kLegacySpritesPerFrame);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    const auto& references = document.frameSpriteReferences(0);
    expect(references.size() == document::kSpritesPerFrame && references[0].spriteId == 0 &&
               references[0].maxX == 30 && references[100].spriteId == document::kNoSpriteId &&
               references[100].maxX == 127 && references[100].maxY == 31 &&
               document.frameSpriteReferences(1).empty(),
           "128 slots, the new ones empty and searching the whole frame");

    // The warning past 32 sprites on a frame.
    document::FrameSpriteReference reference;
    reference.spriteId = 0;
    reference.maxX = 127;
    reference.maxY = 31;
    for (std::size_t slot = 1; slot < 32; ++slot) {
        document.setFrameSpriteReference(0, slot, reference);
    }
    expect(document.assignmentPassesSpriteWarning(0, 32) &&
               document.assignmentPassesSpriteWarning(0, 40) &&
               !document.assignmentPassesSpriteWarning(0, 5),
           "a 33rd sprite passes the warning, also asked for a later empty slot; replacing "
           "one does not");
    for (std::size_t slot = 32; slot <= 40; ++slot) {
        document.setFrameSpriteReference(0, slot, reference);
    }
    expect(!document.assignmentPassesSpriteWarning(0, 41),
           "past it already: the author was asked for the 33rd");
}

}  // namespace

// The canvas plays a background scene in a loop, back and forth with kSceneBackAndForth: to
// the last frame and back, the first frame starting each run.
static void testBackgroundSceneBackAndForth()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 1));
    document::SceneDefinition scene = makeScene(50610, 4, 1);
    scene.options = document::kSceneAsBackground;
    const auto added = edit::addScene(document, scene);
    document.setSceneTriggerId(0, 50610);
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 50610);
    const auto shown = [&document, &frames]() {
        std::vector<std::size_t> steps;
        for (uint32_t step = 0; step < 9; ++step) {
            const std::optional<std::size_t> frame = document.backgroundSceneFrame(0, step * 30);
            steps.push_back(frame ? static_cast<std::size_t>(std::find(frames.begin(),
                                                                       frames.end(), *frame) -
                                                             frames.begin())
                                  : 99);
        }
        return steps;
    };
    expect(shown() == std::vector<std::size_t>{0, 1, 2, 3, 0, 1, 2, 3, 0},
           "the scene loops from its first frame");
    document::ColorizationSettings settings = *document.colorizationSettings();
    for (document::SceneDefinition& defined : settings.scenes) {
        defined.options |= document::kSceneBackAndForth;
    }
    document.setColorizationSettings(settings);
    expect(shown() == std::vector<std::size_t>{0, 1, 2, 3, 2, 1, 0, 1, 2},
           "back and forth: to the last frame and back, each frame once");
}

// A frame that starts a background scene shows the scene's first frame through its
// background mask, also without a background of its own: libserum is given a black
// placeholder background for it.
void testBackgroundSceneWithoutBackground()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    runtime_fixtures::assignBackground(snapshot, 0, document::kNoBackgroundId);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document::SceneDefinition scene = makeScene(50600, 2, 1);
    scene.options = document::kSceneAsBackground;
    const auto added = edit::addScene(document, scene);
    const auto plain = edit::addScene(document, makeScene(50601, 1, 1));
    const std::size_t first = edit::sceneFrames(document, 50600).front();
    expect(!document.hasBackgroundSource(0), "no background and no scene: nothing shows");

    document.setSceneTriggerId(0, 50601);
    expect(!document.backgroundScene(0) && !document.hasBackgroundSource(0),
           "a scene that is not a background scene shows nothing either");
    document.setSceneTriggerId(0, 50600);
    expect(document.backgroundScene(0) && document.backgroundScene(0)->sceneId == 50600 &&
               document.backgroundSceneFrame(0) == first && document.hasBackgroundSource(0) &&
               !document.hasBackgroundSource(1),
           "the frame shows its background scene without a background");
    expect(document.backgroundPicture(0, render::Resolution::Sd) ==
               &document.colorizedFrame(first, render::Resolution::Sd),
           "SD shows the scene's first frame");
    const document::Rgb565Frame* hd = document.backgroundPicture(0, render::Resolution::Hd);
    const document::Rgb565Frame upscaled =
        document::upscale2x(document.colorizedFrame(first, render::Resolution::Sd),
                            document::UpscaleFilter::Scale2x);
    expect(hd && hd->size.width == upscaled.size.width &&
               std::equal(hd->pixels.begin(), hd->pixels.end(), upscaled.pixels.begin()),
           "HD shows it upscaled as libserum does, the scene frame having no HD");

    document::ProjectSnapshot given = document.toSnapshot();
    const std::size_t backgrounds = given.backgrounds.size();
    expect(runtime::addSceneBackgroundPlaceholders(given) == 1 &&
               given.backgrounds.size() == backgrounds + 1 &&
               given.frames[0].backgroundData->backgroundId == backgrounds &&
               std::all_of(given.backgrounds.back().colorizedSd.pixels.begin(),
                           given.backgrounds.back().colorizedSd.pixels.end(),
                           [](uint16_t pixel) { return pixel == 0; }),
           "libserum is given a black placeholder background for the frame");

    // libserum shows the scene through the mask where the frame is unlit.
    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openProject(document, runtime::PlaneRequest::Rows32, &error),
           "libserum loads the project: " + error);
    const document::IndexedFrame& original = document.originalFrame(0);
    std::size_t unlit = 0;
    while (unlit < original.pixels.size() && original.pixels[unlit] != 0) {
        ++unlit;
    }
    const runtime::RuntimeFrame result = preview.colorize(original);
    preview.close();
    const uint16_t sceneColor =
        document.colorizedFrame(first, render::Resolution::Sd).pixels[unlit];
    expect(unlit < original.pixels.size() && result.ok() && result.rows32 &&
               result.rows32->image.pixels[unlit] == sceneColor &&
               sceneColor != document.colorizedFrame(0, render::Resolution::Sd).pixels[unlit],
           "libserum shows the scene there");
}

// Opening a project takes the placeholder background off the frames that start a background
// scene; other frames keep theirs.
void testPlaceholderBackgroundsRemoved()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    const std::size_t background = runtime_fixtures::addBackground(snapshot);
    runtime_fixtures::assignBackground(snapshot, 0, background);
    runtime_fixtures::assignBackground(snapshot, 1, background);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document::SceneDefinition scene = makeScene(50800, 2, 1);
    scene.options = document::kSceneAsBackground;
    const auto added = edit::addScene(document, scene);
    const auto plain = edit::addScene(document, makeScene(50801, 1, 1));
    document.setSceneTriggerId(0, 50800);
    document.setSceneTriggerId(1, 50801);
    expect(runtime::removeSceneBackgroundPlaceholders(document) == 1 &&
               document.backgroundId(0) == document::kNoBackgroundId &&
               document.backgroundId(1) == background && document.hasBackgroundSource(0),
           "the frame that starts the background scene loses its placeholder, the other not");
    expect(runtime::removeSceneBackgroundPlaceholders(document) == 0, "once only");

    // A scene played once that ends black: libserum shows the background after it.
    document::SceneDefinition once = makeScene(50802, 2, 1);
    once.options = document::kSceneAsBackground | document::kSceneBlackWhenFinished;
    once.repeat = 0;
    const auto onceAdded = edit::addScene(document, once);
    document.setSceneTriggerId(1, 50802);
    expect(runtime::removeSceneBackgroundPlaceholders(document) == 0 &&
               document.backgroundId(1) == background,
           "a background shown after the scene has ended stays");
    once.options = document::kSceneAsBackground;
    const auto changed = edit::changeScene(document, 50802, once);
    expect(runtime::removeSceneBackgroundPlaceholders(document) == 1,
           "one that keeps its last frame as the background is removed");
}

// "Not used by any frame": what the frames name, and the scenes a frame of the game starts.
void testAssetUse()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    snapshot.comparisonMasks.assign(
        2, document::makeIndexedFrame(snapshot.geometry.romFrameSize(), 0));
    snapshot.frames[1].comparisonMaskId = 1;
    runtime_fixtures::addBackground(snapshot);
    const std::size_t used = runtime_fixtures::addBackground(snapshot);
    runtime_fixtures::assignBackground(snapshot, 2, used);
    runtime_fixtures::addSprite(snapshot);
    runtime_fixtures::addSprite(snapshot);
    snapshot.frames[0].spriteReferences.assign(document::kSpritesPerFrame,
                                               document::FrameSpriteReference{});
    snapshot.frames[0].spriteReferences[0].spriteId = 1;
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    const auto started = edit::addScene(document, makeScene(50900, 2, 1));
    const auto alone = edit::addScene(document, makeScene(50901, 2, 1));
    document.setSceneTriggerId(0, 50900);
    const edit::AssetUse use = edit::assetUse(document);
    expect(use.comparisonMasks == std::vector<bool>{false, true} &&
               use.backgrounds == std::vector<bool>{false, true} &&
               use.sprites == std::vector<bool>{false, true},
           "masks, backgrounds and sprites a frame names are used, the others not");
    expect(use.scenes == std::set<uint16_t>{50900},
           "a scene is used when a frame of the game starts it, not by its own frames");
}

// The export leaves out what no frame names and renumbers the rest, in its order.
void testDropUnusedAssets()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    snapshot.comparisonMasks.assign(
        3, document::makeIndexedFrame(snapshot.geometry.romFrameSize(), 0));
    snapshot.comparisonMasks[2].pixels[0] = 1;
    snapshot.frames[0].comparisonMaskId = document::kNoComparisonMaskId;
    snapshot.frames[1].comparisonMaskId = 2;
    snapshot.frames[2].comparisonMaskId = 2;
    for (int count = 0; count < 3; ++count) {
        (void)runtime_fixtures::addBackground(snapshot);
        (void)runtime_fixtures::addSprite(snapshot);
    }
    snapshot.backgrounds[1].colorizedSd.pixels[0] = 0x1234;
    runtime_fixtures::assignBackground(snapshot, 2, 1);
    snapshot.frames[0].spriteReferences.assign(document::kSpritesPerFrame,
                                               document::FrameSpriteReference{});
    snapshot.frames[0].spriteReferences[0].spriteId = 2;
    snapshot.frames[0].spriteReferences[1].spriteId = 2;
    snapshot.frames[1].spriteReferences.assign(document::kSpritesPerFrame,
                                               document::FrameSpriteReference{});
    snapshot.frames[1].spriteReferences[0].spriteId = 0;
    snapshot.frames[1].spriteReferences[1].spriteId = 7;
    const document::SpriteRecord third = snapshot.sprites[2];

    const edit::DroppedAssets dropped = edit::dropUnusedAssets(snapshot);
    expect(dropped.comparisonMasks == 2 && dropped.backgrounds == 2 && dropped.sprites == 1 &&
               dropped.total() == 5,
           "what no frame names is counted as left out");
    expect(snapshot.comparisonMasks.size() == 1 && snapshot.comparisonMasks[0].pixels[0] == 1 &&
               snapshot.frames[0].comparisonMaskId == document::kNoComparisonMaskId &&
               snapshot.frames[1].comparisonMaskId == 0 &&
               snapshot.frames[2].comparisonMaskId == 0,
           "the used mask stays, renumbered; no mask stays none");
    expect(snapshot.backgrounds.size() == 1 &&
               snapshot.backgrounds[0].colorizedSd.pixels[0] == 0x1234 &&
               snapshot.frames[2].backgroundData->backgroundId == 0,
           "the used background stays, renumbered");
    expect(snapshot.sprites.size() == 2 &&
               snapshot.sprites[1].originalSd.pixels == third.originalSd.pixels &&
               snapshot.frames[0].spriteReferences[0].spriteId == 1 &&
               snapshot.frames[0].spriteReferences[1].spriteId == 1 &&
               snapshot.frames[1].spriteReferences[0].spriteId == 0,
           "the used sprites stay in their order, every slot renumbered");
    expect(snapshot.frames[1].spriteReferences[1].spriteId == document::kNoSpriteId &&
               snapshot.frames[1].spriteReferences[2].spriteId == document::kNoSpriteId,
           "a reference to a sprite the project does not have becomes none");
    expect(edit::dropUnusedAssets(snapshot).total() == 0, "then nothing is left to drop");
}

// Playing frames in the Runtime view loads windows of frames: one with a frame that starts a
// scene holds the scene's frames, so that libserum plays it, and the frame counts as identified
// (its search goes on from it), the scene's frame as the one shown.
void testSceneInPlaybackWindow()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    runtime_fixtures::assignBackground(snapshot, 1, document::kNoBackgroundId);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document::SceneDefinition scene = makeScene(51000, 3, 1);
    scene.options = document::kSceneAsBackground;
    scene.repeat = 1;
    const auto added = edit::addScene(document, scene);
    document.setSceneTriggerId(1, 51000);
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 51000);

    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openSequence(document, {1}, runtime::PlaneRequest::Rows32, &error),
           "the window loads: " + error);
    const runtime::RuntimeFrame fed = preview.renderSequenceFrame(1);
    expect(fed.ok() && fed.frameIndex == std::optional<std::size_t>{1} &&
               fed.shownFrameIndex == std::optional<std::size_t>{frames[0]},
           "the frame is identified, the scene's first frame shown");
    std::vector<std::size_t> shown;
    for (int step = 0; step < 4; ++step) {
        std::this_thread::sleep_for(std::chrono::milliseconds(scene.durationMs + 5));
        const runtime::RuntimeFrame rotated = preview.rotate();
        if (rotated.shownFrameIndex) {
            shown.push_back(*rotated.shownFrameIndex);
        }
    }
    preview.close();
    expect(std::find(shown.begin(), shown.end(), frames[1]) != shown.end() &&
               std::find(shown.begin(), shown.end(), frames[2]) != shown.end(),
           "the scene plays from the window");
}

// A still of a frame (the Runtime view while not playing, File -> Export Current Frame PNG)
// shows the frame as playing it does, also when the frame starts a scene behind it: the
// scene's frames are loaded with it, so libserum identifies the frame and draws the scene's
// first frame behind it. A still of one of the scene's own frames shows that frame.
void testStillOfFrameStartingScene()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    runtime_fixtures::assignBackground(snapshot, 1, document::kNoBackgroundId);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document::SceneDefinition scene = makeScene(51000, 3, 1);
    scene.options = document::kSceneAsBackground;
    scene.repeat = 1;
    const auto added = edit::addScene(document, scene);
    (void)added;
    document.setSceneTriggerId(1, 51000);
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 51000);

    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    for (const runtime::PlaneRequest rows :
         {runtime::PlaneRequest::Rows32, runtime::PlaneRequest::Rows64}) {
        std::string error;
        expect(preview.openSequence(document, {1}, rows, &error), "the window loads: " + error);
        const runtime::RuntimeFrame played = preview.renderSequenceFrame(1);
        preview.close();
        const runtime::RuntimeFrame still = preview.renderFrame(document, 1, rows);
        const runtime::RuntimePlane* playedPlane = played.ok() ? played.plane(rows) : nullptr;
        const runtime::RuntimePlane* stillPlane = still.ok() ? still.plane(rows) : nullptr;
        expect(still.identified && still.frameIndex == std::optional<std::size_t>{1},
               "the frame that starts the scene is identified in its still");
        expect(stillPlane && playedPlane &&
                   std::equal(stillPlane->image.pixels.begin(), stillPlane->image.pixels.end(),
                              playedPlane->image.pixels.begin(), playedPlane->image.pixels.end()),
               "its still is the picture playing shows, the scene behind it");

        const runtime::RuntimeFrame sceneStill = preview.renderFrame(document, frames[1], rows);
        expect(sceneStill.ok() && sceneStill.identified &&
                   sceneStill.frameIndex == std::optional<std::size_t>{frames[1]} &&
                   sceneStill.plane(rows),
               "a frame of the scene shows in its own still");
    }
}

// A frame of a scene is the scene's picture: it takes no sprites, dynamic zones, comparison
// mask, shape mode or trigger; opening a project strips them, the setters refuse them, and
// assigning sprites to a selection leaves such frames out. Background, rotations and lights
// stay.
void testSceneFramesTakeNoGameSettings()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2);
    runtime_fixtures::addSprite(snapshot);
    runtime_fixtures::addDynamicData(snapshot, 1);
    snapshot.comparisonMasks.assign(
        1, document::makeIndexedFrame(snapshot.geometry.romFrameSize(), 0));
    document::ProjectFrameSnapshot& frame = snapshot.frames[1];
    frame.spriteReferences.assign(document::kSpritesPerFrame, document::FrameSpriteReference{});
    frame.spriteReferences[0].spriteId = 0;
    frame.dynamicData->maskSd.pixels[3] = 2;
    frame.comparisonMaskId = 0;
    frame.shapeComparisonMode = 1;
    frame.pupTriggerId = 1234;
    frame.durationMs = 40;
    frame.scene = document::SceneFrameRef{51200, 1, 0};
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document.markClean();

    expect(document::stripSceneFrames(document) == 1 && document.isDirty(),
           "the frame of a scene is stripped");
    expect(document.frameSpriteReferences(1)[0].spriteId == document::kNoSpriteId &&
               !document.hasDynamicPixels(1) &&
               document.comparisonMaskId(1) == document::kNoComparisonMaskId &&
               document.shapeComparisonMode(1) == 0 &&
               !document.hasTrigger(1) && document.frameDurationMs(1) == 40,
           "of sprites, dynamic zones, mask, shape mode and trigger; its duration stays");
    expect(document::stripSceneFrames(document) == 0, "once only");

    const auto refused = [&](const std::function<void()>& set) {
        try {
            set();
        } catch (const std::logic_error&) {
            return true;
        }
        return false;
    };
    document::FrameSpriteReference sprite;
    sprite.spriteId = 0;
    expect(refused([&] { document.setFrameSpriteReference(1, 0, sprite); }) &&
               refused([&] { document.setDynamicMaskPixel(1, render::Resolution::Sd, 0, 0, 1); }) &&
               refused([&] { document.setComparisonMaskId(1, 0); }) &&
               refused([&] { document.setShapeComparisonMode(1, 1); }) &&
               refused([&] { document.setPupTriggerId(1, 1234); }) &&
               refused([&] { document.setSceneTriggerId(1, 50001); }) &&
               refused([&] { document.setMonochromeTriggerId(1, 65432); }),
           "the setters refuse them for a frame of a scene");
    document.setPupTriggerId(1, document::kNoTriggerId);
    document.setComparisonMaskId(1, document::kNoComparisonMaskId);
    document.setFrameSpriteReference(0, 0, sprite);
    document.setPupTriggerId(0, 1234);
    expect(document.pupTriggerId(0) == 1234, "none is taken, and a frame of the game takes them");

    const edit::SpritesAdded added = edit::addSpritesToFrames(document, {0, 1}, {0});
    expect(added.sceneFrames == 1 && added.kept == 1 && added.added == 0,
           "assigning sprites leaves the frame of a scene out");
}

// A variant plays the frames of its base scene with its own settings: no frames of its own,
// the base's frame count, and it follows its base.
void testVariants()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 1));
    document::SceneDefinition base = makeScene(50700, 3, 1);
    base.name = "Jackpot";
    const auto addedBase = edit::addScene(document, base);
    const std::vector<std::size_t> baseFrames = edit::sceneFrames(document, 50700);
    const std::size_t frames = document.frameCount();

    document::SceneDefinition variant = makeScene(50701, 1, 1);
    variant.baseSceneId = 50700;
    // Half the speed: the base's 30 ms become 60.
    variant.speedPercent = 50;
    variant.durationMs = 5;
    variant.options = document::kSceneAsBackground;
    const auto addedVariant = edit::addScene(document, variant);
    const document::SceneDefinition* added = document.colorizationSettings()->scene(50701);
    expect(addedVariant && document.frameCount() == frames && added &&
               added->frameCount == 3 && added->durationMs == 60 &&
               edit::sceneFrames(document, 50701).empty() &&
               edit::playedFrames(document, 50701) == baseFrames,
           "a variant gets no frames and plays its base's");

    document::SceneDefinition ofVariant = makeScene(50702, 1, 1);
    ofVariant.baseSceneId = 50701;
    document::SceneDefinition ofNothing = makeScene(50702, 1, 1);
    ofNothing.baseSceneId = 50799;
    document::SceneDefinition baseAsVariant = base;
    baseAsVariant.baseSceneId = 50701;
    document::SceneDefinition variantOwnFrames = *added;
    variantOwnFrames.baseSceneId.reset();
    expect(!edit::sceneProblem(document, ofVariant).empty() &&
               !edit::sceneProblem(document, ofNothing).empty() &&
               !edit::sceneProblem(document, baseAsVariant, 50700).empty() &&
               !edit::sceneProblem(document, variantOwnFrames, 50701).empty(),
           "no variant of a variant or of nothing; frames of its own are neither added nor "
           "taken away");

    // The base gets a frame less: the variant too.
    const auto deleted = edit::deleteFramesOfScenes(document, {baseFrames.back()});
    expect(document.colorizationSettings()->scene(50701)->frameCount == 2,
           "the variant has its base's frame count");
    // Another ID for the base: the variant follows.
    document::SceneDefinition renamed = *document.colorizationSettings()->scene(50700);
    renamed.sceneId = 50710;
    const auto changed = edit::changeScene(document, 50700, renamed);
    expect(document.colorizationSettings()->scene(50701)->baseSceneId ==
               std::optional<uint16_t>(50710),
           "the variant follows its base to another ID");
    // The canvas plays the variant behind a frame that starts it, with its duration.
    document.setSceneTriggerId(0, 50701);
    const std::vector<std::size_t> nowBase = edit::sceneFrames(document, 50710);
    expect(document.backgroundSceneFrame(0, 0) == nowBase[0] &&
               document.backgroundSceneFrame(0, 60) == nowBase[1] &&
               document.backgroundSceneFrame(0, 59) == nowBase[0],
           "a frame that starts the variant shows its base's frames at its speed");
    const edit::AssetUse use = edit::assetUse(document);
    expect(use.scenes.count(50701) && use.scenes.count(50710), "the base is used through it");

    const auto removed = edit::removeScene(document, 50710, false);
    expect(!document.colorizationSettings()->scene(50701) &&
               !document.colorizationSettings()->scene(50710),
           "removing the base removes its variants");
}

// The project file keeps a scene's name and base; libserum plays a variant's base frames.
void testVariantsInFileAndLibserum()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::SceneDefinition base = makeScene(50720, 2, 1);
    base.name = "Multiball";
    const auto addedBase = edit::addScene(document, base);
    document::SceneDefinition variant = makeScene(50721, 2, 1);
    variant.baseSceneId = 50720;
    variant.name = "Multiball, at once";
    variant.interruptable = true;
    variant.startMode = document::kSceneStartImmediately;
    const auto addedVariant = edit::addScene(document, variant);
    document.setSceneTriggerId(0, 50721);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("colorizing_variants_" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cdmd");
    expect(project::saveProjectFile(platform::utf8FromPath(path), document.toSnapshot(),
                                    {"test"})
               .ok,
           "the project is saved");
    const legacy::LegacyLoadResult loaded =
        project::loadProjectFile(platform::utf8FromPath(path));
    std::filesystem::remove(path);
    expect(loaded.ok && loaded.snapshot.colorizationSettings &&
               loaded.snapshot.colorizationSettings->scenes ==
                   document.colorizationSettings()->scenes,
           "the project file keeps names and bases");

    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openProject(document, runtime::PlaneRequest::Both, &error),
           "the project loads: " + error);
    const runtime::RuntimeFrame started = preview.colorize(document.originalFrame(0));
    expect(started.shownFrameIndex == std::optional<std::size_t>(
                                          edit::sceneFrames(document, 50720).front()),
           "the variant starts at once with its base's first frame");
    preview.close();
}

// A scene can name the scene that starts when it has played: the follow-up must be another
// scene of the project, follows it to another ID and is dropped with it; the project file
// keeps it, and libserum plays the second scene after the first.
void testFollowUpScenes()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::SceneDefinition first = makeScene(50730, 2, 1);
    first.startMode = document::kSceneStartImmediately;
    const auto addedFirst = edit::addScene(document, first);
    document::SceneDefinition second = makeScene(50731, 2, 1);
    second.durationMs = 20;
    const auto addedSecond = edit::addScene(document, second);

    document::SceneDefinition itself = first;
    itself.nextSceneId = 50730;
    document::SceneDefinition missing = first;
    missing.nextSceneId = 50799;
    document::SceneDefinition followed = first;
    followed.nextSceneId = 50731;
    expect(!edit::sceneProblem(document, itself, 50730).empty() &&
               !edit::sceneProblem(document, missing, 50730).empty() &&
               edit::sceneProblem(document, followed, 50730).empty(),
           "the follow-up is another scene of the project");
    const auto changed = edit::changeScene(document, 50730, followed);
    expect(changed && document.colorizationSettings()->scene(50730)->nextSceneId ==
                          std::optional<uint16_t>(50731),
           "the scene names its follow-up");

    // Another ID for the follow-up: the scene follows it.
    document::SceneDefinition renamed = *document.colorizationSettings()->scene(50731);
    renamed.sceneId = 50741;
    const auto renamedCommand = edit::changeScene(document, 50731, renamed);
    expect(document.colorizationSettings()->scene(50730)->nextSceneId ==
               std::optional<uint16_t>(50741),
           "the scene follows its follow-up to another ID");

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("colorizing_follow_ups_" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cdmd");
    expect(project::saveProjectFile(platform::utf8FromPath(path), document.toSnapshot(),
                                    {"test"})
               .ok,
           "the project is saved");
    const legacy::LegacyLoadResult loaded =
        project::loadProjectFile(platform::utf8FromPath(path));
    std::filesystem::remove(path);
    expect(loaded.ok && loaded.snapshot.colorizationSettings &&
               loaded.snapshot.colorizationSettings->scenes ==
                   document.colorizationSettings()->scenes,
           "the project file keeps the follow-up");

    // libserum: the first scene's two frames, then the second scene's.
    document.setSceneTriggerId(0, 50730);
    const std::vector<std::size_t> firstFrames = edit::sceneFrames(document, 50730);
    const std::vector<std::size_t> secondFrames = edit::sceneFrames(document, 50741);
    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openProject(document, runtime::PlaneRequest::Both, &error),
           "the project loads: " + error);
    std::vector<std::size_t> shown;
    const runtime::RuntimeFrame started = preview.colorize(document.originalFrame(0));
    if (started.shownFrameIndex) {
        shown.push_back(*started.shownFrameIndex);
    }
    for (int step = 0; step < 8; ++step) {
        std::this_thread::sleep_for(std::chrono::milliseconds(first.durationMs + 5));
        const runtime::RuntimeFrame rotated = preview.rotate();
        if (rotated.shownFrameIndex &&
            (shown.empty() || shown.back() != *rotated.shownFrameIndex)) {
            shown.push_back(*rotated.shownFrameIndex);
        }
    }
    preview.close();
    const std::vector<std::size_t> expected{firstFrames[0], firstFrames[1], secondFrames[0],
                                            secondFrames[1]};
    expect(shown.size() >= 4 && std::equal(expected.begin(), expected.end(), shown.begin()),
           "libserum plays the follow-up after the scene");

    // Removing the follow-up: the scene ends as scenes end.
    const auto removed = edit::removeScene(document, 50741, false);
    expect(document.colorizationSettings()->scene(50730) &&
               !document.colorizationSettings()->scene(50730)->nextSceneId,
           "a removed follow-up is no longer named");
}

// The entries of the settings block part kCromSettingsSceneFrameDurations: scene, group, frame
// index and duration; nothing without that part. It is the block's last part here.
std::vector<std::array<uint32_t, 4>> frameDurationEntries(const std::vector<uint8_t>& block)
{
    std::vector<std::array<uint32_t, 4>> entries;
    const auto u32 = [&](std::size_t at) {
        return static_cast<uint32_t>(block[at]) | static_cast<uint32_t>(block[at + 1]) << 8 |
               static_cast<uint32_t>(block[at + 2]) << 16 |
               static_cast<uint32_t>(block[at + 3]) << 24;
    };
    const auto u16 = [&](std::size_t at) {
        return static_cast<uint32_t>(block[at]) | static_cast<uint32_t>(block[at + 1]) << 8;
    };
    if (block.size() < 12 || (u32(8) & legacy::kCromSettingsSceneFrameDurations) == 0) {
        return entries;
    }
    // Count the entries back from the end: each is 8 bytes after a count.
    for (std::size_t count = 0; 12 + 4 + 8 * count <= block.size(); ++count) {
        const std::size_t at = block.size() - 8 * count - 4;
        if (u32(at) == count) {
            for (std::size_t entry = 0; entry < count; ++entry) {
                const std::size_t e = at + 4 + 8 * entry;
                entries.push_back({u16(e), block[e + 2], u16(e + 4), u16(e + 6)});
            }
            break;
        }
    }
    return entries;
}

// A frame of a scene shows for its own duration: it starts with the scene's, keeps its own
// when the scene's changes, takes the times of a dump in one step, goes to libserum (for each
// variant at the variant's speed) and stays in the project file. A project file from before
// gives the frames their scene's duration and a variant the speed of its duration.
void testSceneFrameDurations()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::SceneDefinition base = makeScene(50750, 3, 2);
    base.startMode = document::kSceneStartImmediately;
    const auto addedBase = edit::addScene(document, base);
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 50750);
    expect(frames.size() == 6 && document.frameDurationMs(frames[0]) == 30,
           "a new frame of a scene shows for the scene's duration");

    // The times of a dump for group 1: one too many, one too short, one too long.
    std::size_t applied = 0;
    auto timed = edit::setSceneFrameDurations(document, 50750, 1, {100, 0, 70000, 5}, &applied);
    const auto frameOf = [&](uint8_t group, uint16_t index) {
        for (const std::size_t frame : edit::sceneFrames(document, 50750)) {
            if (*document.sceneFrame(frame) == document::SceneFrameRef{50750, group, index}) {
                return frame;
            }
        }
        return document.frameCount();
    };
    expect(timed && applied == 3 && document.frameDurationMs(frameOf(1, 0)) == 100 &&
               document.frameDurationMs(frameOf(1, 1)) == 1 &&
               document.frameDurationMs(frameOf(1, 2)) == 65535 &&
               document.frameDurationMs(frameOf(2, 0)) == 30,
           "the frames of the group take the times in their order, within what libserum holds");
    timed->revert(document);
    expect(document.frameDurationMs(frameOf(1, 0)) == 30, "one step takes them back");
    timed->apply(document);
    const auto refused = [&](const std::function<void()>& run) {
        try {
            run();
        } catch (const std::exception&) {
            return true;
        }
        return false;
    };
    expect(refused([&] { (void)edit::setSceneFrameDurations(document, 50750, 3, {10}); }) &&
               refused([&] { (void)edit::setSceneFrameDurations(document, 50799, 1, {10}); }),
           "a group or scene the project does not have is refused");

    // A new scene duration goes to the frames that showed for the old one.
    document::SceneDefinition slower = *document.colorizationSettings()->scene(50750);
    slower.durationMs = 40;
    const auto changed = edit::changeScene(document, 50750, slower);
    expect(document.frameDurationMs(frameOf(1, 0)) == 100 &&
               document.frameDurationMs(frameOf(2, 0)) == 40,
           "a frame with a duration of its own keeps it when the scene's changes");
    const auto reset = edit::setSceneFrameDurations(document, 50750, 1, {100, 40, 40});

    // A variant at twice the speed shows each frame for half its time.
    document::SceneDefinition variant = makeScene(50751, 1, 1);
    variant.baseSceneId = 50750;
    variant.speedPercent = 200;
    const auto addedVariant = edit::addScene(document, variant);
    expect(addedVariant && document.colorizationSettings()->scene(50751)->durationMs == 20,
           "a variant's frame duration is its base's at its speed");
    expect(refused([&] { (void)edit::setSceneFrameDurations(document, 50751, 1, {10}); }),
           "a variant takes no times of its own");
    const std::vector<std::array<uint32_t, 4>> entries =
        frameDurationEntries(legacy::cromSettingsBlock(document.toSnapshot()));
    const std::vector<std::array<uint32_t, 4>> expected{{50750, 1, 0, 100},
                                                        {50751, 1, 0, 50}};
    expect(entries == expected,
           "libserum gets the frames that show for a time of their own, for the scene and at "
           "the variant's speed");

    // The canvas plays a background scene with the frames' times.
    document.setSceneTriggerId(0, 50750);
    document::SceneDefinition background = *document.colorizationSettings()->scene(50750);
    background.options = document::kSceneAsBackground;
    background.startMode = document::kSceneStartAfterFirstFrame;
    const auto behind = edit::changeScene(document, 50750, background);
    expect(document.backgroundSceneFrame(0, 99) == frameOf(1, 0) &&
               document.backgroundSceneFrame(0, 100) == frameOf(1, 1) &&
               document.backgroundSceneFrame(0, 139) == frameOf(1, 1) &&
               document.backgroundSceneFrame(0, 140) == frameOf(1, 2) &&
               document.backgroundSceneFrame(0, 180) == frameOf(1, 0),
           "the canvas shows each frame of a background scene for its own time");
    // libserum shows the first frame for its own 100 ms.
    const auto inFront = edit::changeScene(document, 50750, slower);
    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openProject(document, runtime::PlaneRequest::Both, &error),
           "the project loads: " + error);
    const runtime::RuntimeFrame started = preview.colorize(document.originalFrame(0));
    preview.close();
    expect(started.shownFrameIndex == std::optional<std::size_t>(frameOf(1, 0)) &&
               started.nextRotationMs > 40 && started.nextRotationMs <= 100,
           "libserum shows the frame for its own time");
    document.setSceneTriggerId(0, document::kNoTriggerId);

    // The project file keeps the durations and the speed.
    std::map<std::string, std::string> entriesOfFile;
    project::forEachProjectEntry(document.toSnapshot(), {"test"},
                                 [&](const std::string& name, const std::string& bytes) {
                                     entriesOfFile[name] = bytes;
                                 });
    const auto read = [&](const std::map<std::string, std::string>& files) {
        std::string message;
        return project::readProjectEntries(
            [&](const std::string& name) -> std::optional<std::string> {
                const auto found = files.find(name);
                return found == files.end() ? std::nullopt
                                            : std::optional<std::string>(found->second);
            },
            message);
    };
    const std::optional<document::ProjectSnapshot> kept = read(entriesOfFile);
    expect(kept && kept->colorizationSettings->scenes ==
                       document.colorizationSettings()->scenes &&
               kept->frames[frameOf(1, 0)].durationMs == 100,
           "the project file keeps the frames' durations and the variant's speed");

    // A file from before: the frames play at their scene's duration, the variant at the speed
    // of its duration (40 ms against 40: 1x).
    std::string manifest = entriesOfFile["manifest.json"];
    manifest = std::regex_replace(manifest, std::regex(R"(,\s*"sceneFrameDurations"\s*:\s*true)"),
                                  "");
    manifest = std::regex_replace(manifest, std::regex(R"(,\s*"speed"\s*:\s*\d+)"), "");
    manifest = std::regex_replace(manifest,
                                  std::regex(R"("durationMs"\s*:\s*20\b)"), "\"durationMs\": 40");
    std::map<std::string, std::string> older = entriesOfFile;
    older["manifest.json"] = manifest;
    const std::optional<document::ProjectSnapshot> before = read(older);
    expect(before && before->frames[frameOf(1, 0)].durationMs == 40 &&
               before->colorizationSettings->scene(50751)->speedPercent == 100,
           "a file from before gives the frames their scene's duration and a variant its speed");
}

// A scene that starts with the next frame: libserum gets the start mode, shows the frame that
// fires the trigger as itself and the scene's first frame for the next frame, unless the scene
// can be interrupted and that frame is a frame of the project. The project file keeps the
// mode; a reader that does not know it starts the scene after its first frame.
void testSceneStartsWithNextFrame()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    document::SceneDefinition scene = makeScene(50770, 2, 1);
    scene.startMode = document::kSceneStartWithNextFrame;
    const auto added = edit::addScene(document, scene);
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 50770);
    document.setSceneTriggerId(1, 50770);
    const std::vector<uint8_t> block = legacy::cromSettingsBlock(document.toSnapshot());
    // magic, size, contents, scene count, then scene ID, frames, duration, interruptable and
    // the start mode.
    expect(added && frames.size() == 2 && block.size() > 23 && block[23] == 2,
           "libserum gets the start mode");

    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    for (const bool interruptable : {false, true}) {
        const std::string which = interruptable ? "interruptable: " : "not interruptable: ";
        document::SceneDefinition changed = *document.colorizationSettings()->scene(50770);
        changed.interruptable = interruptable;
        const auto change = edit::changeScene(document, 50770, changed);
        std::string error;
        expect(preview.openProject(document, runtime::PlaneRequest::Both, &error),
               which + "the project loads: " + error);
        const runtime::RuntimeFrame trigger = preview.colorize(document.originalFrame(1));
        const runtime::RuntimeFrame next = preview.colorize(document.originalFrame(2));
        preview.close();
        expect(trigger.shownFrameIndex == std::optional<std::size_t>(1) &&
                   trigger.nextRotationMs == 0,
               which + "the frame that fires the trigger shows, and no scene step is due");
        expect(next.shownFrameIndex ==
                   std::optional<std::size_t>(interruptable ? 2 : frames.front()),
               which + (interruptable ? "a frame of the project drops the scene"
                                      : "the next frame starts the scene"));
    }

    std::map<std::string, std::string> entriesOfFile;
    project::forEachProjectEntry(document.toSnapshot(), {"test"},
                                 [&](const std::string& name, const std::string& bytes) {
                                     entriesOfFile[name] = bytes;
                                 });
    const auto read = [&](const std::map<std::string, std::string>& files) {
        std::string message;
        return project::readProjectEntries(
            [&](const std::string& name) -> std::optional<std::string> {
                const auto found = files.find(name);
                return found == files.end() ? std::nullopt
                                            : std::optional<std::string>(found->second);
            },
            message);
    };
    const std::optional<document::ProjectSnapshot> kept = read(entriesOfFile);
    expect(kept && kept->colorizationSettings->scene(50770)->startMode ==
                       document::kSceneStartWithNextFrame,
           "the project file keeps the start mode");
    std::map<std::string, std::string> older = entriesOfFile;
    older["manifest.json"] = std::regex_replace(
        older["manifest.json"], std::regex(R"(,\s*"startWithNextFrame"\s*:\s*true)"), "");
    const std::optional<document::ProjectSnapshot> before = read(older);
    expect(older["manifest.json"] != entriesOfFile["manifest.json"] && before &&
               before->colorizationSettings->scene(50770)->startMode ==
                   document::kSceneStartAfterFirstFrame,
           "without it, the scene starts after its first frame");
}

// A scene made from frames (the editor API's CreateScene): its frames are made like them.
void testAddSceneLike()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    runtime_fixtures::addDynamicData(snapshot, 1);
    snapshot.frames[1].dynamicData->maskSd.pixels[3] = 2;
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document.setColorizedPixel(2, render::Resolution::Sd, 5, 2, 0xf800);
    document.setColorizedPixel(1, render::Resolution::Sd, 6, 3, 0x07e0);
    const document::IndexedFrame original = document.originalFrame(2);

    document::SceneDefinition scene = makeScene(50600, 1, 2);
    scene.durationMs = 50;
    std::size_t first = 0;
    // Group 1 like frames 2 and 0, group 2 like frames 1 and 0.
    const auto command = edit::addSceneLike(document, scene, {2, 0, 1, 0}, &first);
    const document::SceneDefinition* added =
        document.colorizationSettings() ? document.colorizationSettings()->scene(50600)
                                        : nullptr;
    expect(command && added && added->frameCount == 2 && added->frameGroups == 2 &&
               document.frameCount() == 7 && first == 3 &&
               edit::sceneFrames(document, 50600) == std::vector<std::size_t>{3, 4, 5, 6},
           "a scene of two groups of two frames, behind the last frame");
    expect(markersMatch(document, 50600) && document.frameDurationMs(4) == 50,
           "its frames have the markers as originals and the scene's duration");
    expect(document.colorizedPixel(3, render::Resolution::Sd, 5, 2) == 0xf800 &&
               document.colorizedPixel(5, render::Resolution::Sd, 6, 3) == 0x07e0 &&
               document.colorizedPixel(4, render::Resolution::Sd, 5, 2) ==
                   document.colorizedPixel(0, render::Resolution::Sd, 5, 2),
           "each with the picture of the frame given for it, group by group");
    expect(document.hasDynamicPixels(1) && !document.hasDynamicPixels(5),
           "without what a frame of a scene cannot have (dynamic zones)");
    expect(sameFrame(document.originalFrame(2), original) && !document.sceneFrame(2),
           "the frames given stay as they are");
    command->revert(document);
    expect(document.frameCount() == 3 && !document.colorizationSettings(),
           "one undo takes it all back");

    const auto refused = [&](const document::SceneDefinition& candidate,
                             const std::vector<std::size_t>& like) {
        try {
            (void)edit::addSceneLike(document, candidate, like, nullptr);
        } catch (const std::invalid_argument&) {
            return document.frameCount() == 3;
        } catch (const std::out_of_range&) {
            return document.frameCount() == 3;
        }
        return false;
    };
    document::SceneDefinition variant = makeScene(50601, 1, 1);
    variant.baseSceneId = 50600;
    expect(refused(scene, {0, 1, 2}) && refused(scene, {}) &&
               refused(makeScene(50601, 1, 1), {7}) && refused(makeScene(40000, 1, 1), {0}) &&
               refused(variant, {0}),
           "refused for groups the frames do not fill, no frames, a frame that does not exist, "
           "an ID outside the scenes' range and a variant");
}

// Edit -> Paste Frames Onto Selected Frames: copied frames put onto a scene's frames and onto
// frames of the game, in order, as one step.
void testPasteFramesOnto()
{
    using render::Resolution;
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 4);
    runtime_fixtures::addDynamicData(snapshot, 1).maskSd.pixels[3] = 2;
    runtime_fixtures::addDynamicData(snapshot, 3);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document.setColorizedPixel(0, Resolution::Sd, 5, 2, 0xf800);
    document.setColorizedPixel(1, Resolution::Sd, 6, 3, 0x07e0);
    (void)edit::createFrameHd(document, 0, {});
    document.setColorizedPixel(0, Resolution::Hd, 11, 5, 0x001f);
    (void)edit::createFrameHd(document, 3, {});
    (void)edit::addScene(document, makeScene(50700, 3, 1));
    const std::vector<std::size_t> scene = edit::sceneFrames(document, 50700);
    expect(scene == std::vector<std::size_t>{4, 5, 6} && !document.hasHdFrame(4),
           "a scene of three frames, behind the last frame");
    const document::IndexedFrame marker = document.originalFrame(5);
    const uint16_t sceneDuration = document.frameDurationMs(5);
    // What the editor offers: the settings but those that belong to the target alone.
    std::vector<edit::FrameSettingsPart> parts;
    for (const edit::FrameSettingsPart part : edit::kFrameSettingsParts) {
        if (part != edit::FrameSettingsPart::Trigger &&
            part != edit::FrameSettingsPart::DofEvents &&
            part != edit::FrameSettingsPart::Duration) {
            parts.push_back(part);
        }
    }

    // Three copied frames onto the scene's three frames, whose originals are its markers.
    auto command = edit::pasteFramesOnto(document, {0, 1, 2}, scene, parts);
    expect(command != nullptr, "pasting changes the scene's frames");
    expect(document.colorizedPixel(4, Resolution::Sd, 5, 2) == 0xf800 &&
               document.colorizedPixel(5, Resolution::Sd, 6, 3) == 0x07e0 &&
               document.colorizedFrame(6, Resolution::Sd).pixels ==
                   document.colorizedFrame(2, Resolution::Sd).pixels,
           "each scene frame takes the picture of its copied frame, in order");
    expect(document.hasHdFrame(4) &&
               document.colorizedPixel(4, Resolution::Hd, 11, 5) == 0x001f &&
               !document.hasHdFrame(5),
           "with its HD picture");
    expect(sameFrame(document.originalFrame(5), marker) && markersMatch(document, 50700) &&
               !document.hasDynamicPixels(5) && document.frameDurationMs(5) == sceneDuration,
           "the scene frames keep their markers and duration and take no dynamic zones");
    command->revert(document);
    expect(document.colorizedPixel(4, Resolution::Sd, 5, 2) !=
                   document.colorizedPixel(0, Resolution::Sd, 5, 2) &&
               !document.hasHdFrame(4),
           "one undo takes it all back");

    // One copied frame onto several frames: each takes it, on SD and HD (issue #87).
    const document::Rgb565Frame untouched = document.colorizedFrame(2, Resolution::Sd);
    const document::Rgb565Frame sceneFrame = document.colorizedFrame(6, Resolution::Sd);
    expect(edit::pastedFramePairs({0}, {2, 3}) ==
                   std::vector<std::pair<std::size_t, std::size_t>>{{0, 2}, {0, 3}} &&
               edit::pastedFramePairs({0, 1}, {2, 3, 4}) ==
                   std::vector<std::pair<std::size_t, std::size_t>>{{0, 2}, {1, 3}},
           "one copied frame onto every target, several in order");
    command = edit::pasteFramesOnto(document, {0}, {2, 3}, parts);
    expect(command && document.colorizedPixel(2, Resolution::Sd, 5, 2) == 0xf800 &&
               document.colorizedPixel(3, Resolution::Sd, 5, 2) == 0xf800 &&
               document.hasHdFrame(2) &&
               document.colorizedPixel(2, Resolution::Hd, 11, 5) == 0x001f &&
               document.colorizedPixel(3, Resolution::Hd, 11, 5) == 0x001f,
           "one copied frame goes onto every selected frame, with its HD picture");
    command->revert(document);
    expect(document.colorizedFrame(2, Resolution::Sd).pixels == untouched.pixels &&
               !document.hasHdFrame(2) && document.hasHdFrame(3),
           "undone in one step");

    // More targets than copied frames: the targets beyond are left alone.
    command = edit::pasteFramesOnto(document, {1, 0}, {3, 2, 6}, parts);
    expect(command && document.colorizedPixel(3, Resolution::Sd, 6, 3) == 0x07e0 &&
               document.hasDynamicPixels(3) && !document.hasHdFrame(3),
           "a frame of the game takes the picture and dynamic zones and loses the HD its copy "
           "has not");
    expect(document.colorizedFrame(6, Resolution::Sd).pixels == sceneFrame.pixels,
           "a target without a copied frame stays as it was");
    command->revert(document);
    expect(document.hasHdFrame(3) && !document.hasDynamicPixels(3), "undone in one step");

    expect(edit::pasteFramesOnto(document, {0, 1}, {0, 1}, parts) == nullptr,
           "frames pasted onto themselves change nothing");
    bool refused = false;
    try {
        (void)edit::pasteFramesOnto(document, {0, 1}, {1, 2}, parts);
    } catch (const std::invalid_argument&) {
        refused = document.colorizedFrame(2, Resolution::Sd).pixels == untouched.pixels;
    }
    expect(refused, "a copied frame is no target of another, the document unchanged");
}

void runSceneEditTests()
{
    testAddAndUndo();
    testChange();
    testDeleteSceneFrames();
    testRemove();
    testSceneIds();
    testOtherLayouts();
    testFramesStartingScene();
    testLegacySlotsFilledUp();
    testBackgroundSceneWithoutBackground();
    testBackgroundSceneBackAndForth();
    testPlaceholderBackgroundsRemoved();
    testAssetUse();
    testDropUnusedAssets();
    testSceneInPlaybackWindow();
    testStillOfFrameStartingScene();
    testSceneFramesTakeNoGameSettings();
    testVariants();
    testVariantsInFileAndLibserum();
    testFollowUpScenes();
    testSceneFrameDurations();
    testSceneStartsWithNextFrame();
    testAddSceneLike();
    testPasteFramesOnto();
}
