// Speaker lights: the project's effects and the frames' actions, their edits, the .cRPX and
// cROM storage, libserum playing them, and the WS2812FX preview.

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "RuntimeFixtures.h"
#include "edit/SigningNotice.h"
#include "edit/SpeakerLightEdits.h"
#include "legacy/LegacyProjectFileReader.h"
#include "legacy/LegacyProjectSerializer.h"
#include "project/ProjectFile.h"
#include "platform/Utf8Path.h"
#include "runtime/RuntimePreview.h"
#include "runtime/SpeakerLightPlayer.h"
#include "ProjectTestFiles.h"

namespace {

using namespace colorizing;
using document::LightAction;
using document::LightActionKind;
using document::LightActions;
using document::LightEffect;
using document::SpeakerLightSettings;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: speaker lights: " << message << '\n';
        std::exit(1);
    }
}

LightEffect makeEffect(uint16_t id, const std::string& name, uint8_t mode)
{
    LightEffect effect;
    effect.id = id;
    effect.name = name;
    effect.mode = mode;
    effect.speed = 800;
    effect.options = document::kLightReverse;
    effect.colors = {0x00ff0000u, 0x0000ff00u, 0xff000000u};
    effect.brightness = 200;
    return effect;
}

LightAction effectAction(uint16_t id)
{
    return LightAction{LightActionKind::Effect, id, 0};
}

LightAction colorAction(uint32_t color)
{
    return LightAction{LightActionKind::Color, 0, color};
}

// A color the ambient lighting set.
LightAction autoColor(uint32_t color)
{
    return LightAction{LightActionKind::Color, 0, color, true};
}

// Three frames; effects 1 (rainbow) and 2 (larson scanner, 2 s); channel 1 defaults to 2.
// Frame 1 starts effect 1 on channel 1 and a static color on channel 2, frame 2 turns
// channel 1 off.
document::ProjectSnapshot makeProjectWithLights()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    snapshot.speakerLights.effects = {makeEffect(1, "Rainbow", 12),
                                      makeEffect(2, "Gr\xc3\xbcn scanner", 13)};
    snapshot.speakerLights.effects[1].durationMs = 2000;
    snapshot.speakerLights.defaults[0] = effectAction(2);
    snapshot.frames[1].lights[0] = effectAction(1);
    snapshot.frames[1].lights[1] = colorAction(0x00123456u);
    snapshot.frames[2].lights[0] = LightAction{LightActionKind::Off, 0, 0};
    snapshot.frames[2].lights[1] = LightAction{LightActionKind::Color, 0, 0x00445566u, true};
    return snapshot;
}

void testModelAndEdits()
{
    document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(makeProjectWithLights());
    expect(document.speakerLights().effects.size() == 2 &&
               document.frameLights(1)[0] == effectAction(1) &&
               document.framesUsingLightEffect(1) == std::vector<std::size_t>{1} &&
               document.frameUsesLightEffect(1, 1) && !document.frameUsesLightEffect(0, 1) &&
               !document.frameUsesLightEffect(1, 2),
           "the snapshot's lights are the document's");

    SpeakerLightSettings settings = document.speakerLights();
    settings.effects[0].speed = 400;
    const auto change = edit::setSpeakerLights(document, settings);
    expect(change && document.speakerLights().effects[0].speed == 400,
           "an effect is changed in one step");
    change->revert(document);
    expect(document.speakerLights().effects[0].speed == 800, "and back");
    change->apply(document);

    SpeakerLightSettings twice = document.speakerLights();
    twice.effects[1].id = 1;
    bool refused = false;
    try {
        (void)edit::setSpeakerLights(document, twice);
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused && document.speakerLights().effects[1].id == 2,
           "two effects with one ID are refused");
    SpeakerLightSettings without = document.speakerLights();
    without.effects.erase(without.effects.begin());
    refused = false;
    try {
        document.setSpeakerLights(without);
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused, "an effect a frame starts cannot simply go");
    refused = false;
    try {
        document.setFrameLights(0, LightActions{effectAction(9)});
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused, "a frame cannot start an effect the project does not have");

    const auto removal = edit::removeLightEffect(document, 2);
    expect(removal && document.speakerLights().effects.size() == 1 &&
               document.speakerLights().defaults[0].kind == LightActionKind::Unchanged,
           "removing effect 2 clears the default that names it");
    removal->revert(document);
    expect(document.speakerLights().effects.size() == 2 &&
               document.speakerLights().defaults[0] == effectAction(2),
           "undo brings it back");
    const auto removeUsed = edit::removeLightEffect(document, 1);
    expect(document.frameLights(1)[0].kind == LightActionKind::Unchanged &&
               document.frameLights(1)[1] == colorAction(0x00123456u) &&
               removeUsed->target().frameIndices == std::vector<std::size_t>{1},
           "removing effect 1 leaves frame 1's channel 1 unchanged, its other channels as "
           "they are");
    removeUsed->revert(document);
    expect(document.frameLights(1)[0] == effectAction(1), "undo starts it there again");

    edit::FrameLightsCommand frame(0, document.frameLights(0),
                                   LightActions{colorAction(0x00ff0000u)});
    frame.apply(document);
    expect(document.frameLights(0)[0] == colorAction(0x00ff0000u) &&
               frame.target().kind == edit::EditKind::FrameAttributes,
           "a frame's lights are a frame setting");
    frame.revert(document);
    expect(document::changesNothing(document.frameLights(0)), "and back");

    expect(runtime::lightsShownAt(document, 0)[0] == effectAction(2) &&
               runtime::lightsShownAt(document, 1)[0] == effectAction(1) &&
               runtime::lightsShownAt(document, 2)[0].kind == LightActionKind::Off &&
               runtime::lightsShownAt(document, 2)[1] == autoColor(0x00445566u) &&
               runtime::lightsShownAt(document, 1)[1] == colorAction(0x00123456u) &&
               runtime::lightsShownAt(document, 0)[1].kind == LightActionKind::Unchanged,
           "what the channels play at a frame: the last change up to it, else the default");
}

void testAmbientLighting()
{
    document::Rgb565Frame frame = document::makeRgb565Frame(render::Size{128, 32}, 0);
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 128; ++x) {
            const std::size_t index = static_cast<std::size_t>(y) * 128 + x;
            if (x < 8) {
                frame.pixels[index] = 0xf800;
            } else if (x >= 120 && y < 16) {
                frame.pixels[index] = 0x001f;
            }
        }
    }
    const LightActions suggested = edit::suggestedAmbientLighting(frame);
    expect(suggested[0] == autoColor(0x00ff0000u) && suggested[1] == autoColor(0x000000ffu) &&
               suggested[2].kind == LightActionKind::Unchanged,
           "left red, right blue: the lit pixels of the outer quarters");
    // A black block on the left (a single player's empty score block): the left channel takes
    // the leftmost content, here the green of columns 40 to 71, not off.
    document::Rgb565Frame block = document::makeRgb565Frame(render::Size{128, 32}, 0);
    for (int y = 0; y < 32; ++y) {
        for (int x = 40; x < 128; ++x) {
            if (x < 72 || x >= 96) {
                block.pixels[static_cast<std::size_t>(y) * 128 + x] = x < 72 ? 0x07e0 : 0x001f;
            }
        }
    }
    const LightActions skipped = edit::suggestedAmbientLighting(block);
    expect(skipped[0] == autoColor(0x0000ff00u) && skipped[1] == autoColor(0x000000ffu),
           "a black margin is skipped: green on the left, blue on the right");
    const LightActions dark =
        edit::suggestedAmbientLighting(document::makeRgb565Frame(render::Size{128, 32}, 0));
    expect(dark[0].kind == LightActionKind::Off && dark[1].kind == LightActionKind::Off &&
               dark[0].automatic && dark[1].automatic,
           "a black frame turns them off");
}

// WS2812FX scales by brightness / 256, as on the hardware: full brightness shows 0xfe of 0xff.
bool near(uint32_t shown, uint32_t color)
{
    for (int shift : {0, 8, 16}) {
        const int a = static_cast<int>((shown >> shift) & 0xff);
        const int b = static_cast<int>((color >> shift) & 0xff);
        if (std::abs(a - b) > 2) {
            return false;
        }
    }
    return true;
}

void testPlayer()
{
    expect(runtime::lightModeCount() == 80 && runtime::lightModeName(0) == "Static" &&
               runtime::lightModeName(12) == "Rainbow Cycle" && runtime::lightModeName(200).empty(),
           "the WS2812FX modes and their names");

    runtime::SpeakerLightPlayer player(8);
    LightEffect color;
    color.mode = document::kLightModeStatic;
    color.colors = {0x00ff8000u, 0, 0};
    player.play(color, 1000);
    std::vector<uint32_t> leds = player.colors();
    expect(leds.size() == 8 && near(leds[0], 0x00ff8000u) && near(leds[7], 0x00ff8000u),
           "a static color on every LED");
    color.colors[0] = 0xff000000u;
    player.play(color, 1000);
    expect(near(player.colors()[3], 0x00ffffffu), "the white of an RGBW strip shows as white");
    color.colors[0] = 0x00ff0000u;
    color.brightness = 128;
    player.play(color, 1000);
    const uint32_t dimmed = (player.colors()[0] >> 16) & 0xff;
    expect(dimmed > 100 && dimmed < 140, "the brightness scales it");

    LightEffect blue;
    blue.mode = document::kLightModeStatic;
    blue.colors = {0x000000ffu, 0, 0};
    player.setDefault(blue);
    LightEffect red;
    red.mode = document::kLightModeStatic;
    red.colors = {0x00ff0000u, 0, 0};
    red.durationMs = 500;
    player.play(red, 2000);
    player.update(2400);
    expect(near(player.colors()[0], 0x00ff0000u), "an effect plays for its duration");
    player.update(2500);
    expect(near(player.colors()[0], 0x000000ffu) && player.playing() == blue,
           "and then the default");

    LightEffect rainbow;
    rainbow.mode = document::kLightModeRainbowCycle;
    rainbow.speed = 1000;
    player.play(rainbow, 5000);
    player.update(5050);
    const std::vector<uint32_t> before = player.colors();
    player.update(5500);
    expect(before != player.colors() && before[0] != before[4],
           "a rainbow cycle moves along the strip and over time");
    player.setLedCount(24);
    expect(player.ledCount() == 24 && player.colors().size() == 24 &&
               player.playing() == rainbow,
           "the LED count changes, the effect stays");
}

// Migrating a project: ambient lighting for every frame without lights, one step.
void testAmbientLightingForAll()
{
    document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(makeProjectWithLights());
    expect(edit::framesWithoutLights(document) == std::vector<std::size_t>{0},
           "only frame 0 does nothing to the lights");
    std::vector<std::size_t> asked;
    const auto colorsOf = [&](std::size_t frameIndex) {
        asked.push_back(frameIndex);
        document::Rgb565Frame frame = document::makeRgb565Frame(render::Size{128, 32}, 0);
        for (int y = 0; y < 32; ++y) {
            frame.pixels[static_cast<std::size_t>(y) * 128] = 0x07e0;
        }
        return frame;
    };
    const LightActions frame1 = document.frameLights(1);
    const auto command = edit::addAmbientLightingToFramesWithoutLights(document, colorsOf);
    expect(command && asked == std::vector<std::size_t>{0} &&
               document.frameLights(0)[0] == autoColor(0x0000ff00u) &&
               document.frameLights(0)[1] == autoColor(0x0000ff00u) &&
               document.frameLights(0)[2].kind == LightActionKind::Unchanged &&
               document.frameLights(1) == frame1,
           "frame 0 gets its only content, green, on both sides; frame 1 keeps its lights");
    expect(!edit::addAmbientLightingToFramesWithoutLights(document, colorsOf),
           "a second run finds no frame without lights");
    command->revert(document);
    expect(document::changesNothing(document.frameLights(0)), "undo takes it back in one step");
}

// A project without speaker lights exports with the ambient lighting, the project keeping
// none; one that uses them exports as it is.
void testAmbientLightingForExport()
{
    const auto green = [](std::size_t) {
        document::Rgb565Frame frame = document::makeRgb565Frame(render::Size{128, 32}, 0);
        for (int y = 0; y < 32; ++y) {
            frame.pixels[static_cast<std::size_t>(y) * 128] = 0x07e0;
        }
        return frame;
    };
    document::ProjectDocument plain = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    expect(edit::usesNoSpeakerLights(plain), "a project without lights uses none");
    document::ProjectSnapshot snapshot = plain.toSnapshot();
    expect(edit::addAmbientLightingForExport(snapshot, plain, green) == 3,
           "every frame of the export gets the ambient lighting");
    for (const document::ProjectFrameSnapshot& frame : snapshot.frames) {
        expect(frame.lights[0] == autoColor(0x0000ff00u) &&
                   frame.lights[1] == autoColor(0x0000ff00u) &&
                   frame.lights[2].kind == LightActionKind::Unchanged,
               "channels 1 and 2 from the frame's colors");
    }
    expect(edit::framesWithoutLights(plain).size() == 3 && edit::usesNoSpeakerLights(plain),
           "the project keeps no lights");

    document::ProjectDocument effectOnly = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    SpeakerLightSettings settings;
    settings.effects = {makeEffect(1, "Rainbow", 12)};
    effectOnly.setSpeakerLights(settings);
    snapshot = effectOnly.toSnapshot();
    expect(!edit::usesNoSpeakerLights(effectOnly) &&
               edit::addAmbientLightingForExport(snapshot, effectOnly, green) == 0 &&
               document::changesNothing(snapshot.frames[0].lights),
           "a project with an effect exports as it is");

    document::ProjectDocument withLights =
        document::ProjectDocument::fromSnapshot(makeProjectWithLights());
    snapshot = withLights.toSnapshot();
    expect(edit::addAmbientLightingForExport(snapshot, withLights, green) == 0 &&
               document::changesNothing(snapshot.frames[0].lights),
           "a project with frame lights exports as it is");
}

// In a project with ambient lighting, frames without lights (a dump or scene added later) are
// the ones to remind of; without ambient lighting, frames without lights are the author's way.
void testFramesMissingAmbientLighting()
{
    document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(makeProjectWithLights());
    expect(edit::framesMissingAmbientLighting(document) == std::vector<std::size_t>{0},
           "frame 2 has ambient lighting, frame 0 none");
    (void)edit::addSigningNotice(document);
    expect(document.signingNoticeFrame() &&
               edit::framesMissingAmbientLighting(document) == std::vector<std::size_t>{0},
           "the signing notice is not one of them");
    LightActions lights = document.frameLights(2);
    lights[1].automatic = false;
    document.setFrameLights(2, lights);
    expect(edit::framesMissingAmbientLighting(document).empty(),
           "without ambient lighting no frame is reminded of");
}

// Frames edited after the ambient lighting was set: Update Ambient Lighting brings the
// channels it set up to date and leaves the author's own.
void testUpdateAmbientLighting()
{
    document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(makeProjectWithLights());
    // Frame 0: both channels automatic, red and blue. Frame 2: channel 1 automatic red,
    // channel 2 the author's red.
    document.setFrameLights(0, LightActions{autoColor(0x00ff0000u), autoColor(0x000000ffu)});
    document.setFrameLights(2, LightActions{autoColor(0x00ff0000u), colorAction(0x00ff0000u)});
    // Every frame's picture is green now.
    const auto green = [](std::size_t) {
        return document::makeRgb565Frame(render::Size{128, 32}, 0x07e0);
    };
    const LightActions frame1 = document.frameLights(1);
    const auto command = edit::updateAmbientLighting(document, green);
    expect(command && command->target().frameIndices == std::vector<std::size_t>{0, 2},
           "frames 0 and 2 have automatic lights to update, frame 1 none");
    expect(document.frameLights(0)[0] == autoColor(0x0000ff00u) &&
               document.frameLights(0)[1] == autoColor(0x0000ff00u) &&
               document.frameLights(2)[0] == autoColor(0x0000ff00u) &&
               document.frameLights(2)[1] == colorAction(0x00ff0000u) &&
               document.frameLights(1) == frame1,
           "the automatic channels take the frame's colors, the author's channel stays");
    expect(!edit::updateAmbientLighting(document, green), "up to date: nothing to do");
    command->revert(document);
    expect(document.frameLights(0)[0] == autoColor(0x00ff0000u), "undo in one step");
    const LightActions stale = edit::updatedAmbientLighting(
        document.frameLights(2), edit::suggestedAmbientLighting(green(0)));
    expect(stale[0] == autoColor(0x0000ff00u) && stale[1] == colorAction(0x00ff0000u),
           "what an update would set, for the marks in the Speaker Lights section");
}

// The ambient lighting from the HD pictures: only where libserum shows a frame's own HD picture,
// a setting with undo that is kept in the project file.
void testAmbientLightingFromHd()
{
    const render::Size hd{256, 64};
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 4);
    // Frame 0 without HD, 1 with it, 2 and 3 with it and a background, whose HD image 3 lacks.
    for (std::size_t frame = 1; frame < 4; ++frame) {
        snapshot.frames[frame].colorizedHd = document::makeRgb565Frame(hd, 0x07e0);
    }
    (void)runtime_fixtures::addBackground(snapshot);
    (void)runtime_fixtures::addBackground(snapshot);
    snapshot.backgrounds[1].colorizedHd.reset();
    for (std::size_t frame : {std::size_t{2}, std::size_t{3}}) {
        document::FrameBackgroundData data;
        data.backgroundId = static_cast<uint16_t>(frame - 2);
        data.maskSd = document::makeIndexedFrame(render::Size{128, 32}, 0);
        data.maskHd = document::makeIndexedFrame(hd, 0);
        snapshot.frames[frame].backgroundData = data;
    }
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    const auto planes = [&document]() {
        std::vector<render::Resolution> result;
        for (std::size_t frame = 0; frame < document.frameCount(); ++frame) {
            result.push_back(edit::ambientLightingPlane(document, frame));
        }
        return result;
    };
    using enum render::Resolution;
    expect(planes() == std::vector{Sd, Sd, Sd, Sd}, "the SD pictures without the setting");

    const std::string before = project::settingsContent(document.toSnapshot());
    expect(before.find("ambientFromHd") == std::string::npos,
           "a project without the setting keeps its settings hash");
    SpeakerLightSettings settings = document.speakerLights();
    settings.ambientFromHd = true;
    const auto command = edit::setSpeakerLights(document, settings);
    expect(command && planes() == std::vector{Sd, Hd, Hd, Sd},
           "with it HD, and SD without an HD frame or an HD background");
    expect(edit::usesNoSpeakerLights(document),
           "the setting alone is no speaker light: the export adds the ambient lighting");
    expect(project::settingsContent(document.toSnapshot()) != before,
           "a change of the settings for the team");

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("colorizing_ambient_hd_" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cdmd");
    const std::string file = platform::utf8FromPath(path);
    for (const bool fromHd : {true, false}) {
        expect(project::saveProjectFile(file, document.toSnapshot(), {"test"}).ok, "saves");
        const legacy::LegacyLoadResult loaded = project::loadProjectFile(file);
        expect(loaded.ok && loaded.snapshot.speakerLights.ambientFromHd == fromHd,
               "the project file keeps the setting");
        if (fromHd) {
            command->revert(document);
            expect(planes() == std::vector{Sd, Sd, Sd, Sd}, "undo goes back to SD");
        }
    }
    std::filesystem::remove(path);

    // A project of 256x64 or 192x64 frames has one plane, whatever the setting says.
    for (const render::PlaneLayout layout :
         {render::PlaneLayout::NativeExtra, render::PlaneLayout::NativeOriginal}) {
        document::ProjectDocument single = document::ProjectDocument::fromSnapshot(
            runtime_fixtures::makeProject(layout, 1));
        (void)edit::setSpeakerLights(single, settings);
        expect(edit::ambientLightingPlane(single, 0) == single.geometry().nativePlane(),
               "the ROM frame's plane in a project of one plane");
    }
}

std::vector<uint8_t> readFile(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
}

void testFiles()
{
    const document::ProjectSnapshot snapshot = makeProjectWithLights();
    // The fixed files of that project.
    const std::filesystem::path cromPath =
        colorizing::test_files::legacyFixturePath("lights.cROM");
    const std::filesystem::path crpxPath =
        colorizing::test_files::legacyFixturePath("lights.cRPX");
    const legacy::LegacyProjectPaths paths{platform::utf8FromPath(cromPath),
                                           platform::utf8FromPath(crpxPath)};
    const legacy::LegacyLoadResult loaded = legacy::LegacyProjectFileReader().load(paths);
    expect(loaded.ok, "and loads: " + loaded.error.message);
    expect(loaded.snapshot.speakerLights == snapshot.speakerLights &&
               loaded.snapshot.frames[1].lights == snapshot.frames[1].lights &&
               loaded.snapshot.frames[2].lights == snapshot.frames[2].lights &&
               document::changesNothing(loaded.snapshot.frames[0].lights),
           "with its effects, names, defaults and frames (chunk LGHT)");

    // The cROM's settings block: the lights alone, without colorization settings.
    const std::vector<uint8_t> crom = readFile(cromPath);
    const std::vector<uint8_t> block = legacy::cromSettingsBlock(snapshot);
    expect(!block.empty() && block.size() < crom.size() &&
               std::equal(block.begin(), block.end(),
                          crom.end() - static_cast<std::ptrdiff_t>(block.size())) &&
               block[8] == legacy::kCromSettingsLights,
           "the cROM ends with a settings block of the lights");
    document::ProjectSnapshot plain = runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    expect(legacy::cromSettingsBlock(plain).empty(),
           "a project without lights or settings writes no block, as before");
}

// libserum takes the lights from the cROM: the defaults, and the effects a frame starts.
void testLibserumPlaysThem()
{
    const document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(makeProjectWithLights());
    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openProject(document, runtime::PlaneRequest::Rows32, &error),
           "the project loads: " + error);
    const auto defaults = preview.defaultLights();
    expect(defaults[0] && defaults[0]->mode == 13 && defaults[0]->durationMs == 2000 &&
               defaults[1] && defaults[1]->mode == document::kLightModeStatic &&
               defaults[1]->colors[0] == 0,
           "the defaults: effect 2 on channel 1, the others off");
    runtime::RuntimeFrame frame = preview.colorize(document.originalFrame(0));
    expect(!frame.lights[0] && !frame.lights[1], "frame 0 changes nothing");
    frame = preview.colorize(document.originalFrame(1));
    expect(frame.identified && frame.lights[0] && frame.lights[0]->mode == 12 &&
               frame.lights[0]->speed == 800 &&
               frame.lights[0]->options == document::kLightReverse &&
               frame.lights[0]->brightness == 200 && frame.lights[0]->colors[2] == 0xff000000u &&
               frame.lights[1] && frame.lights[1]->colors[0] == 0x00123456u && !frame.lights[2],
           "frame 1 starts the rainbow on channel 1 and the color on channel 2");
    frame = preview.colorize(document.originalFrame(2));
    expect(frame.lights[0] && frame.lights[0]->colors[0] == 0 && frame.lights[1] &&
               frame.lights[1]->colors[0] == 0x00445566u,
           "frame 2 turns channel 1 off and channel 2 to its color");
    preview.close();
}

// Two frames with the same picture and other lights: libserum reports the second as the frame
// on display already and starts its lights all the same.
void testLightsOfAFrameWithTheSamePicture()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2);
    for (document::ProjectFrameSnapshot& frame : snapshot.frames) {
        frame.colorizedSd = document::makeRgb565Frame(render::Size{128, 32}, 0xf800);
    }
    snapshot.frames[0].lights[0] = colorAction(0x00ff0000u);
    snapshot.frames[1].lights[0] = colorAction(0x0000ff00u);
    const document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(std::move(snapshot));
    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openProject(document, runtime::PlaneRequest::Rows32, &error),
           "the project loads: " + error);
    runtime::RuntimeFrame frame = preview.colorize(document.originalFrame(0));
    expect(frame.lights[0] && frame.lights[0]->colors[0] == 0x00ff0000u, "frame 0 is red");
    frame = preview.colorize(document.originalFrame(1));
    expect(frame.unchanged && frame.lights[0] && frame.lights[0]->colors[0] == 0x0000ff00u,
           "frame 1 has the same picture and turns the light green");
    frame = preview.colorize(document.originalFrame(1));
    expect(frame.unchanged && !frame.lights[0], "shown again, it starts nothing");
    preview.close();
}

}  // namespace

void runSpeakerLightTests()
{
    testModelAndEdits();
    testAmbientLighting();
    testAmbientLightingForAll();
    testAmbientLightingForExport();
    testFramesMissingAmbientLighting();
    testUpdateAmbientLighting();
    testAmbientLightingFromHd();
    testPlayer();
    testFiles();
    testLibserumPlaysThem();
    testLightsOfAFrameWithTheSamePicture();
}
