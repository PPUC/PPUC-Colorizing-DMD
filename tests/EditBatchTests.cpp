// Edit batches: steps on many frames and records, undone as one step.

#include "edit/EditBatch.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "RuntimeFixtures.h"
#include "document/ProjectDocument.h"
#include "edit/FrameSettingsCopy.h"
#include "edit/StructureCommand.h"
#include "edit/UndoHistories.h"
#include "platform/Utf8Path.h"
#include "project/ProjectFile.h"

namespace {

using namespace colorizing;
using document::ProjectDocument;
using render::Resolution;
namespace fixtures = runtime_fixtures;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: edit batch: " << message << '\n';
        std::exit(1);
    }
}

bool samePixels(const document::Rgb565Frame& a, const document::Rgb565Frame& b)
{
    if (a.pixels.size() != b.pixels.size()) {
        return false;
    }
    for (std::size_t index = 0; index < a.pixels.size(); ++index) {
        if (a.pixels[index] != b.pixels[index]) {
            return false;
        }
    }
    return true;
}

bool hasRotations(const ProjectDocument& document, std::size_t frame)
{
    for (std::size_t slot = 0; slot < document::kMaxColorRotations; ++slot) {
        if (document.colorRotationLength(frame, Resolution::Sd, slot) > 0) {
            return true;
        }
    }
    return false;
}

// Frame 1: HD, comparison mask, background 2; frame 2: dynamic zones; frame 4: background 0;
// frame 5: color rotations (RuntimeFixtures::makeFullProject).
void testSteps()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    const ProjectDocument before = ProjectDocument::fromSnapshot(document.toSnapshot());
    const document::IndexedFrame& original = document.originalFrame(1);
    const std::vector<uint16_t> plain = document::plainOriginalColors(document.colorCount());

    edit::UndoHistories histories;
    // An earlier edit of frame 1, whose history the batch replaces.
    histories.push(edit::HistoryKey{edit::EditKind::FramePixels, 1, Resolution::Sd},
                   std::make_unique<edit::PixelEditCommand>(
                       edit::EditKind::FramePixels, 1, Resolution::Sd,
                       std::vector<edit::PixelChange>{}));

    edit::EditBatch batch("Strip");
    // Keep the first row of the ROM frame.
    std::vector<uint8_t> keep(original.pixelCount(), 0);
    for (int x = 0; x < original.size.width; ++x) {
        keep[static_cast<std::size_t>(x)] = 1;
    }
    batch.add(edit::resetPixels(document, 1, keep, std::nullopt));
    const document::Rgb565Frame& sd = document.colorizedFrame(1, Resolution::Sd);
    const document::Rgb565Frame& hd = document.colorizedFrame(1, Resolution::Hd);
    const int width = original.size.width;
    expect(sd.pixels[5] == before.colorizedFrame(1, Resolution::Sd).pixels[5],
           "a kept pixel keeps its color");
    expect(sd.pixels[static_cast<std::size_t>(3 * width + 7)] ==
               plain[original.pixels[static_cast<std::size_t>(3 * width + 7)]],
           "the others get the original's plain color");
    expect(hd.pixels[static_cast<std::size_t>(2 * width + 9)] ==
               before.colorizedFrame(1, Resolution::Hd).pixels[static_cast<std::size_t>(2 * width + 9)],
           "an HD pixel over a kept ROM pixel keeps its color");
    expect(hd.pixels[static_cast<std::size_t>(2 * (2 * width) * 3 + 14)] ==
               plain[original.pixels[static_cast<std::size_t>(3 * width + 7)]],
           "an HD pixel follows the ROM pixel under it");
    expect(!edit::resetPixels(document, 1, keep, std::nullopt), "twice changes nothing");
    batch.add(edit::resetPixels(document, 6, keep, uint16_t{0}));
    expect(document.colorizedFrame(6, Resolution::Sd).pixels[static_cast<std::size_t>(3 * width + 7)] == 0 &&
               document.colorizedFrame(6, Resolution::Hd).pixels[static_cast<std::size_t>(2 * (2 * width) * 3 + 14)] == 0 &&
               document.colorizedFrame(6, Resolution::Sd).pixels[5] ==
                   before.colorizedFrame(6, Resolution::Sd).pixels[5],
           "a fill color instead of the plain look");

    const render::Size dynamicSize = document.geometry().planeSize(document.dynamicPlane());
    batch.add(edit::setDynamicZones(
        document, 2,
        std::vector<uint8_t>(static_cast<std::size_t>(dynamicSize.width) * dynamicSize.height,
                             255)));
    expect(!document.hasDynamicPixels(2), "the dynamic zones are gone");

    batch.add(edit::setFrameBackground(document, 1, document::kNoBackgroundId));
    expect(document.backgroundId(1) == document::kNoBackgroundId, "the frame has no background");
    batch.add(edit::deleteBackground(document, 0));
    expect(document.backgroundCount() == 2 && document.backgroundId(4) == document::kNoBackgroundId,
           "a background is deleted");
    batch.add(edit::clearColorRotations(document, 5));
    expect(!hasRotations(document, 5), "the rotations are gone");
    expect(!edit::clearColorRotations(document, 5), "no rotations, nothing to clear");

    bool thrown = false;
    try {
        (void)edit::resetPixels(document, 1, std::vector<uint8_t>(3, 0), std::nullopt);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    expect(thrown, "a keep mask of the wrong size is refused");

    std::unique_ptr<edit::EditBatchCommand> command = batch.finish();
    expect(command && command->name() == "Strip" && command->stepCount() == 6 &&
               command->changesStructure(),
           "the batch is one command of six steps");
    histories.push(edit::structureHistoryKey(), std::move(command));
    expect(!histories.canUndo(edit::HistoryKey{edit::EditKind::FramePixels, 1, Resolution::Sd}),
           "the earlier history of an edited frame is dropped");

    expect(histories.undo(edit::structureHistoryKey(), document) != nullptr, "one undo");
    expect(samePixels(document.colorizedFrame(1, Resolution::Sd),
                      before.colorizedFrame(1, Resolution::Sd)) &&
               samePixels(document.colorizedFrame(1, Resolution::Hd),
                          before.colorizedFrame(1, Resolution::Hd)) &&
               document.hasDynamicPixels(2) && document.backgroundCount() == 3 &&
               document.backgroundId(1) == 2 && document.backgroundId(4) == 0 &&
               hasRotations(document, 5),
           "takes back every step");
    expect(histories.redo(edit::structureHistoryKey(), document) != nullptr &&
               document.backgroundCount() == 2 && !document.hasDynamicPixels(2) &&
               !hasRotations(document, 5),
           "one redo makes them again");
}

void testCancel()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    edit::EditBatch batch("Nothing");
    expect(batch.isEmpty() && !edit::EditBatch("Empty").finish(), "an empty batch is no command");
    batch.add(edit::clearColorRotations(document, 5));
    batch.add(edit::deleteBackground(document, 2));
    batch.cancel(document);
    expect(hasRotations(document, 5) && document.backgroundCount() == 3 &&
               document.backgroundId(1) == 2 && batch.isEmpty(),
           "cancel takes the steps back");
}

// Frame 1 has a comparison mask, frame 2 dynamic zones (RuntimeFixtures::makeFullProject).
void testIdentificationSteps()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    const uint8_t mask = document.comparisonMaskId(1);
    expect(mask != document::kNoComparisonMaskId && document.shapeComparisonMode(3) == 0,
           "the fixture: frame 1 has a mask, frame 3 none and no shape mode");
    edit::EditBatch batch("Identify");

    batch.add(edit::setFrameComparison(document, 3, mask, true));
    expect(document.comparisonMaskId(3) == mask && document.shapeComparisonMode(3) == 1,
           "frame 3 gets the mask and the shape mode");
    expect(!edit::setFrameComparison(document, 3, mask, true), "the same again changes nothing");
    bool thrown = false;
    try {
        (void)edit::setFrameComparison(document, 3, 60, false);
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    expect(thrown && document.comparisonMaskId(3) == mask, "a mask that does not exist");

    const render::Size rom = document.originalFrameSize();
    std::vector<uint8_t> ignored(static_cast<std::size_t>(rom.width) * rom.height, 0);
    ignored[5] = 1;
    batch.add(edit::setComparisonMask(document, mask, ignored));
    expect(document.comparisonMaskPixel(mask, 5, 0) == 1 &&
               document.comparisonMaskPixel(mask, 6, 0) == 0,
           "the mask ignores just the pixel given");
    thrown = false;
    try {
        (void)edit::setComparisonMask(document, mask, std::vector<uint8_t>(3, 0));
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    expect(thrown, "a mask of the wrong size");

    const Resolution plane = document.dynamicPlane();
    std::vector<uint16_t> colors(document.colorCount());
    for (std::size_t shade = 0; shade < colors.size(); ++shade) {
        colors[shade] = static_cast<uint16_t>(0xfc00 + shade);
    }
    const uint16_t otherSet = document.dynamicColor(2, plane, 4, 1);
    batch.add(edit::setDynamicColors(document, 2, 3, colors));
    expect(document.dynamicColor(2, plane, 3, 0) == 0xfc00 &&
               document.dynamicColor(2, plane, 3, colors.size() - 1) ==
                   colors.back() &&
               document.dynamicColor(2, plane, 4, 1) == otherSet,
           "one set of the frame gets the colors");
    thrown = false;
    try {
        (void)edit::setDynamicColors(document, 2, 32, colors);
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    expect(thrown, "a set out of range");

    std::unique_ptr<edit::EditBatchCommand> command = batch.finish();
    expect(command && command->stepCount() == 3, "three steps");
    edit::UndoHistories histories;
    histories.push(edit::structureHistoryKey(), std::move(command));
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.comparisonMaskId(3) == document::kNoComparisonMaskId &&
               document.shapeComparisonMode(3) == 0 &&
               document.comparisonMaskPixel(mask, 5, 0) == 0 &&
               document.dynamicColor(2, plane, 3, 0) != 0xfc00,
           "one undo takes them back");
}

// A frame the ROM shows that the project lacks, made like another: frame 2 has dynamic zones,
// frame 1 HD, a comparison mask and background 2.
void testAddFrameLike()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    const std::size_t frames = document.frameCount();
    document.setPupTriggerId(2, 1234);
    std::vector<uint8_t> original = document.originalFrame(2).pixels.toVector();
    original[70] = static_cast<uint8_t>((original[70] + 1) % document.colorCount());
    edit::EditBatch batch("Add");

    std::size_t added = 0;
    batch.add(edit::addFrameLike(document, original, 2, &added));
    expect(document.frameCount() == frames + 1 && added == frames,
           "the frame is appended behind the last one");
    expect(document.originalFrame(added).pixels.toVector() == original, "with the original");
    expect(samePixels(document.colorizedFrame(added, Resolution::Sd),
                      document.colorizedFrame(2, Resolution::Sd)),
           "the picture of frame 2");
    expect(document.hasDynamicPixels(added) &&
               document.dynamicColor(added, document.dynamicPlane(), 0, 1) ==
                   document.dynamicColor(2, document.dynamicPlane(), 0, 1) &&
               document.frameDurationMs(added) == document.frameDurationMs(2),
           "its dynamic zones, colors and duration");
    expect(document.pupTriggerId(added) == document::kNoTriggerId,
           "but not its trigger, which belongs to frame 2");

    std::size_t withHd = 0;
    batch.add(edit::addFrameLike(document, document.originalFrame(1).pixels.toVector(), 1,
                                 &withHd));
    expect(withHd == frames + 1 && document.hasHdFrame(withHd) &&
               samePixels(document.colorizedFrame(withHd, Resolution::Hd),
                          document.colorizedFrame(1, Resolution::Hd)) &&
               document.comparisonMaskId(withHd) == document.comparisonMaskId(1) &&
               document.backgroundData(withHd)->backgroundId ==
                   document.backgroundData(1)->backgroundId,
           "like frame 1: HD, its comparison mask and its background");

    bool thrown = false;
    try {
        (void)edit::addFrameLike(document, std::vector<uint8_t>(5, 0), 2, nullptr);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    expect(thrown && document.frameCount() == frames + 2, "an original of the wrong size");
    thrown = false;
    try {
        (void)edit::addFrameLike(document, original, frames + 5, nullptr);
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    expect(thrown && document.frameCount() == frames + 2, "a frame that does not exist");

    edit::UndoHistories histories;
    histories.push(edit::structureHistoryKey(), batch.finish());
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.frameCount() == frames,
           "one undo takes both frames back");
}

// Create HD for frames without HD; frame 1 of the fixture has HD already.
void testCreateFramesHd()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    expect(document.hasHdFrame(1) && !document.hasHdFrame(2) && !document.hasHdFrame(4),
           "the fixture: frame 1 has HD, frames 2 and 4 none");
    const document::Rgb565Frame frame1 = document.colorizedFrame(1, Resolution::Hd);
    edit::EditBatch batch("HD");
    batch.add(edit::createFramesHd(document, {1, 2, 4}, document::UpscaleFilter::Scale2x, true,
                                   true));
    expect(document.hasHdFrame(2) && document.hasHdFrame(4) &&
               samePixels(document.colorizedFrame(1, Resolution::Hd), frame1),
           "frames 2 and 4 get HD, frame 1 keeps its own");
    expect(!edit::createFramesHd(document, {1, 2}, document::UpscaleFilter::Nearest, false,
                                 false),
           "nothing when every frame has HD");
    bool thrown = false;
    try {
        (void)edit::createFramesHd(document, {999}, document::UpscaleFilter::Nearest, false,
                                   false);
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    expect(thrown, "a frame that does not exist");
    edit::UndoHistories histories;
    histories.push(edit::structureHistoryKey(), batch.finish());
    expect(histories.undo(edit::structureHistoryKey(), document) && !document.hasHdFrame(2) &&
               !document.hasHdFrame(4) && document.hasHdFrame(1),
           "one undo takes the HD back");

    ProjectDocument hdOnly =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::NativeExtra));
    thrown = false;
    try {
        (void)edit::createFramesHd(hdOnly, {2}, document::UpscaleFilter::Nearest, false, false);
    } catch (const std::logic_error&) {
        thrown = true;
    }
    expect(thrown, "a project of one plane is refused");
}

// A picture of the plane's size: the color of each pixel from its position.
std::vector<uint16_t> patternPicture(render::Size size)
{
    std::vector<uint16_t> pixels(static_cast<std::size_t>(size.width) *
                                 static_cast<std::size_t>(size.height));
    for (std::size_t index = 0; index < pixels.size(); ++index) {
        pixels[index] = static_cast<uint16_t>(0x1000 + index % 4000);
    }
    return pixels;
}

// Writes only the left half.
std::vector<uint8_t> leftHalf(render::Size size)
{
    std::vector<uint8_t> write(static_cast<std::size_t>(size.width) *
                               static_cast<std::size_t>(size.height));
    for (int y = 0; y < size.height; ++y) {
        for (int x = 0; x < size.width / 2; ++x) {
            write[static_cast<std::size_t>(y) * static_cast<std::size_t>(size.width) +
                  static_cast<std::size_t>(x)] = 1;
        }
    }
    return write;
}

void testPictures()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    const render::Size hd = document.geometry().planeSize(Resolution::Hd);
    const std::vector<uint16_t> picture = patternPicture(hd);
    const std::vector<uint8_t> write = leftHalf(hd);

    // A frame with background data and no HD (frame 4 has background 0).
    const std::size_t frame = 4;
    expect(!document.hasHdFrame(frame) && document.backgroundData(frame).has_value(),
           "the fixture's frame 4 has a background and no HD");
    const document::Rgb565Frame sdBefore = document.colorizedFrame(frame, Resolution::Sd);
    bool refused = false;
    try {
        static_cast<void>(edit::setFramePicture(document, frame, Resolution::Hd,
                                                std::vector<uint16_t>(10), {}));
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused && !document.hasHdFrame(frame), "a picture of another size is refused");

    std::unique_ptr<edit::EditCommand> command =
        edit::setFramePicture(document, frame, Resolution::Hd, picture, write);
    expect(command && document.hasHdFrame(frame), "the frame gets HD for the picture");
    const document::Rgb565Frame& hdFrame = document.colorizedFrame(frame, Resolution::Hd);
    const auto at = [](const document::Rgb565Frame& plane, int x, int y) {
        return plane.pixels[static_cast<std::size_t>(y) *
                                static_cast<std::size_t>(plane.size.width) +
                            static_cast<std::size_t>(x)];
    };
    expect(at(hdFrame, 3, 5) == picture[5 * 256 + 3] &&
               at(hdFrame, 200, 5) == at(sdBefore, 100, 2),
           "the picture where the mask writes, Create HD's doubling elsewhere");
    expect(document.backgroundData(frame)->maskHd.isValid() &&
               document.backgroundData(frame)->maskHd.pixels[5 * 256 + 3] ==
                   document.backgroundData(frame)->maskSd.pixels[2 * 128 + 1],
           "with its background mask doubled");
    expect(samePixels(document.colorizedFrame(frame, Resolution::Sd), sdBefore),
           "the SD picture stays");
    command->revert(document);
    expect(!document.hasHdFrame(frame), "undone, the frame has no HD again");
    command->apply(document);
    expect(document.hasHdFrame(frame) &&
               at(document.colorizedFrame(frame, Resolution::Hd), 3, 5) == picture[5 * 256 + 3],
           "and redone");
    expect(!edit::setFramePicture(document, frame, Resolution::Hd, picture, write),
           "the same picture again changes nothing");

    // A background without HD gets an HD image: the picture, black where it does not write.
    const std::size_t background = 0;
    document.removeBackgroundHdFrame(background);
    command = edit::setBackgroundPicture(document, background, Resolution::Hd, picture, write);
    expect(command && document.background(background).colorizedHd &&
               at(document.backgroundFrame(background, Resolution::Hd), 3, 5) ==
                   picture[5 * 256 + 3] &&
               at(document.backgroundFrame(background, Resolution::Hd), 200, 5) == 0,
           "a background's new HD image");
    command->revert(document);
    expect(!document.background(background).colorizedHd, "undone, it has none again");
    command = edit::setBackgroundPicture(document, background, Resolution::Sd,
                                         patternPicture(document.geometry().planeSize(
                                             Resolution::Sd)),
                                         {});
    expect(command && at(document.backgroundFrame(background, Resolution::Sd), 7, 1) ==
                          static_cast<uint16_t>(0x1000 + 1 * 128 + 7),
           "the SD picture, written everywhere");
    command->revert(document);

    // A sprite without HD gets it, its shape doubled, its colors from the picture.
    const render::Size spriteSize{static_cast<int>(document::kMaxSpriteWidth),
                                  static_cast<int>(document::kMaxSpriteHeight)};
    std::size_t sprite = document.spriteCount();
    for (std::size_t index = 0; index < document.spriteCount(); ++index) {
        if (!document.hasHdSprite(index)) {
            sprite = index;
            break;
        }
    }
    expect(sprite < document.spriteCount(), "the fixture has a sprite without HD");
    const document::SpriteRecord spriteBefore = document.sprite(sprite);
    const edit::PictureEdit spritePicture{edit::PictureKind::Sprite, sprite, Resolution::Hd,
                                          patternPicture(spriteSize), {}};
    expect(edit::checkPictureEdit(document, spritePicture).width == spriteSize.width,
           "a sprite's picture has the sprite's size");
    command = edit::setPicture(document, spritePicture);
    expect(command && document.hasHdSprite(sprite) &&
               document.spriteColorizedPixel(sprite, Resolution::Hd, 9, 3) ==
                   spritePicture.pixels[3 * 256 + 9] &&
               document.sprite(sprite).maskHd.pixels[3 * 256 + 9] ==
                   spriteBefore.originalSd.pixels[1 * 256 + 4],
           "the sprite's HD colors, with Create HD's shape");
    command->revert(document);
    expect(!document.hasHdSprite(sprite), "undone, the sprite has no HD again");

    edit::PictureEdit missing = spritePicture;
    missing.index = document.spriteCount();
    refused = false;
    try {
        static_cast<void>(edit::checkPictureEdit(document, missing));
    } catch (const std::out_of_range&) {
        refused = true;
    }
    expect(refused, "a sprite that does not exist is refused");
}

std::vector<uint8_t> maskPixels(const ProjectDocument& document, std::size_t frame,
                                Resolution plane)
{
    const document::FrameBackgroundData& data = *document.backgroundData(frame);
    return (plane == Resolution::Hd ? data.maskHd : data.maskSd).pixels.toVector();
}

template <typename Exception, typename Call>
bool refuses(Call&& call)
{
    try {
        static_cast<void>(call());
    } catch (const Exception&) {
        return true;
    }
    return false;
}

// A new background, given to frames with a mask of their own, in one batch.
void testBackgrounds()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    const render::Size sd = document.geometry().planeSize(Resolution::Sd);
    const render::Size hd = document.geometry().planeSize(Resolution::Hd);
    const std::vector<uint16_t> picture = patternPicture(sd);
    const std::size_t count = document.backgroundCount();
    // Frame 1 has HD and background 2, frame 4 background 0 and no HD, frame 2 no background
    // data at all.
    expect(document.hasHdFrame(1) && !document.hasHdFrame(4) && !document.hasHdFrame(2) &&
               !document.backgroundData(2),
           "the fixture's frames for the backgrounds");
    const std::vector<uint8_t> mask1 = maskPixels(document, 1, Resolution::Sd);
    const std::vector<uint8_t> mask1Hd = maskPixels(document, 1, Resolution::Hd);
    const std::vector<uint8_t> mask4 = maskPixels(document, 4, Resolution::Sd);

    // A mask per frame: all but the pixels of its own column.
    const auto maskOf = [](render::Size size, int column) {
        std::vector<uint8_t> mask(static_cast<std::size_t>(size.width) *
                                      static_cast<std::size_t>(size.height),
                                  1);
        for (int y = 0; y < size.height; ++y) {
            mask[static_cast<std::size_t>(y * size.width + column)] = 0;
        }
        return mask;
    };
    edit::EditBatch batch("Background");
    std::unique_ptr<edit::StructureCommand> added = edit::addBackground(document, picture, {});
    expect(added->recordIndices() == std::vector<std::size_t>{count} &&
               document.backgroundCount() == count + 1 &&
               document.backgroundFrame(count, Resolution::Sd).pixels.toVector() == picture &&
               !document.background(count).colorizedHd,
           "the background is appended, without HD");
    batch.add(std::move(added));
    const std::vector<std::size_t> frames{1, 2, 4};
    for (std::size_t frame : frames) {
        batch.add(edit::setBackgroundMask(document, frame, Resolution::Sd,
                                          maskOf(sd, static_cast<int>(frame))));
        batch.add(edit::setFrameBackground(document, frame, static_cast<uint16_t>(count)));
    }
    batch.add(edit::setBackgroundMask(document, 1, Resolution::Hd, maskOf(hd, 77)));
    expect(!edit::setBackgroundMask(document, 1, Resolution::Hd, maskOf(hd, 77)),
           "the same mask again changes nothing");
    batch.add(edit::createFramesHd(document, frames, document::UpscaleFilter::Scale2x, true,
                                   true));

    const auto expectMade = [&](const ProjectDocument& made, const std::string& when) {
        for (std::size_t frame : frames) {
            const std::vector<uint8_t> mask = maskOf(sd, static_cast<int>(frame));
            expect(made.backgroundId(frame) == count &&
                       maskPixels(made, frame, Resolution::Sd) == mask,
                   when + ", frame " + std::to_string(frame) + " has the background and its mask");
            const std::vector<uint8_t> maskHd = maskPixels(made, frame, Resolution::Hd);
            if (frame == 1) {
                expect(maskHd == maskOf(hd, 77), when + ", the frame with HD has its own HD mask");
                continue;
            }
            bool doubled = true;
            for (int y = 0; y < hd.height; ++y) {
                for (int x = 0; x < hd.width; ++x) {
                    doubled = doubled && maskHd[static_cast<std::size_t>(y * hd.width + x)] ==
                                             mask[static_cast<std::size_t>(y / 2 * sd.width +
                                                                           x / 2)];
                }
            }
            expect(made.hasHdFrame(frame) && doubled, when + ", Create HD doubled the mask");
        }
        expect(made.backgroundCount() == count + 1 &&
                   made.backgroundFrame(count, Resolution::Sd).pixels.toVector() == picture &&
                   made.background(count).colorizedHd,
               when + ", the background has its picture, and HD from Create HD");
    };
    expectMade(document, "made");

    // Saved and loaded again.
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "colorizing-edit-batch-backgrounds.cdmd";
    const std::string file = platform::utf8FromPath(path);
    expect(project::saveProjectFile(file, document.toSnapshot(), {"test"}).ok, "saved");
    legacy::LegacyLoadResult loaded = project::loadProjectFile(file);
    std::filesystem::remove(path);
    expect(loaded.ok, "and loaded");
    expectMade(ProjectDocument::fromSnapshot(std::move(loaded.snapshot)), "loaded");

    edit::UndoHistories histories;
    histories.push(edit::structureHistoryKey(), batch.finish());
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.backgroundCount() == count && document.backgroundId(1) == 2 &&
               document.backgroundId(4) == 0 && !document.backgroundData(2) &&
               !document.hasHdFrame(2) && !document.hasHdFrame(4) &&
               maskPixels(document, 1, Resolution::Sd) == mask1 &&
               maskPixels(document, 1, Resolution::Hd) == mask1Hd &&
               maskPixels(document, 4, Resolution::Sd) == mask4,
           "one undo takes it all back");
    expect(histories.redo(edit::structureHistoryKey(), document) != nullptr, "one redo");
    expectMade(document, "redone");
    histories.undo(edit::structureHistoryKey(), document);

    // What is refused, changing nothing.
    const uint64_t revision = document.revision();
    expect(refuses<std::logic_error>([&]() {
               return edit::setBackgroundMask(document, 4, Resolution::Hd, maskOf(hd, 0));
           }) &&
               refuses<std::invalid_argument>([&]() {
                   return edit::setBackgroundMask(document, 4, Resolution::Sd, maskOf(hd, 0));
               }) &&
               refuses<std::out_of_range>([&]() {
                   return edit::setBackgroundMask(document, document.frameCount(), Resolution::Sd,
                                                  maskOf(sd, 0));
               }),
           "an HD mask without HD, a mask of another size, a frame that does not exist");
    expect(refuses<std::invalid_argument>(
               [&]() { return edit::addBackground(document, {}, {}); }) &&
               refuses<std::invalid_argument>([&]() {
                   return edit::addBackground(document, picture, picture);
               }) &&
               document.revision() == revision,
           "a background without a picture, or with an HD picture of another size");
    const std::vector<uint16_t> pictureHd = patternPicture(hd);
    std::unique_ptr<edit::StructureCommand> both =
        edit::addBackground(document, picture, pictureHd);
    expect(document.backgroundFrame(count, Resolution::Hd).pixels.toVector() == pictureHd,
           "a background with an HD picture");
    both->revert(document);

    // The projects of one plane take the picture and the mask of that plane only.
    ProjectDocument hdOnly = ProjectDocument::fromSnapshot(
        fixtures::makeFullProject(render::PlaneLayout::NativeExtra));
    expect(refuses<std::invalid_argument>([&]() {
               return edit::addBackground(hdOnly, picture, pictureHd);
           }) &&
               refuses<std::logic_error>([&]() {
                   return edit::setBackgroundMask(hdOnly, 1, Resolution::Sd, maskOf(sd, 0));
               }),
           "a 256x64 project has no SD picture or mask");
    std::unique_ptr<edit::StructureCommand> native = edit::addBackground(hdOnly, {}, pictureHd);
    std::unique_ptr<edit::EditCommand> nativeMask =
        edit::setBackgroundMask(hdOnly, 1, Resolution::Hd, maskOf(hd, 9));
    expect(native && nativeMask &&
               hdOnly.backgroundFrame(native->recordIndices().front(), Resolution::Hd)
                       .pixels.toVector() == pictureHd &&
               maskPixels(hdOnly, 1, Resolution::Hd) == maskOf(hd, 9),
           "but those of its own plane");
    ProjectDocument original = ProjectDocument::fromSnapshot(
        fixtures::makeFullProject(render::PlaneLayout::NativeOriginal));
    const render::Size rom = original.geometry().planeSize(Resolution::Sd);
    expect(refuses<std::invalid_argument>([&]() {
               return edit::addBackground(original, patternPicture(rom), pictureHd);
           }) &&
               edit::addBackground(original, patternPicture(rom), {}) &&
               !original.backgroundData(2) &&
               edit::setBackgroundMask(original, 2, Resolution::Sd, maskOf(rom, 3)) &&
               maskPixels(original, 2, Resolution::Sd) == maskOf(rom, 3) &&
               maskPixels(original, 2, Resolution::Hd).empty(),
           "a 192x64 project has no HD picture or mask");
}

}  // namespace

// Edit -> Duplicate Frame (issue #69): a copy right behind the frame, with the parts of its
// settings chosen; with a selection only the selected pixels take its picture and zones.
void testDuplicateFrame()
{
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    const std::size_t frames = document.frameCount();
    document.setPupTriggerId(2, 1234);
    document.setFrameTags(2, {"Multiball"});
    document.setColorizedPixel(2, Resolution::Sd, 5, 2, 0xf800);
    document.setColorizedPixel(2, Resolution::Sd, 32, 9, 0x07e0);
    const auto has = [](const std::vector<edit::FrameSettingsPart>& parts,
                        edit::FrameSettingsPart part) {
        return std::find(parts.begin(), parts.end(), part) != parts.end();
    };

    // What the frames use: only that is offered.
    const std::vector<edit::FrameSettingsPart> used = edit::usedFrameSettingsParts(document, 2);
    expect(has(used, edit::FrameSettingsPart::DynamicZones) &&
               has(used, edit::FrameSettingsPart::DynamicShadows) &&
               has(used, edit::FrameSettingsPart::Identification) &&
               has(used, edit::FrameSettingsPart::Trigger) &&
               !has(used, edit::FrameSettingsPart::Sprites) &&
               !has(used, edit::FrameSettingsPart::ColorRotations) &&
               !has(used, edit::FrameSettingsPart::Duration),
           "frame 2 uses dynamic zones, shadows, a comparison mask and a trigger");
    const std::vector<edit::FrameSettingsPart> sprites = edit::usedFrameSettingsParts(document, 4);
    expect(has(sprites, edit::FrameSettingsPart::Sprites) &&
               has(sprites, edit::FrameSettingsPart::Background) &&
               !has(sprites, edit::FrameSettingsPart::DynamicZones) &&
               has(edit::usedFrameSettingsParts(document, 5),
                   edit::FrameSettingsPart::ColorRotations),
           "frame 4 sprites and a background, frame 5 color rotations");

    // The whole frame, without its trigger.
    std::vector<edit::FrameSettingsPart> parts = used;
    parts.erase(std::remove(parts.begin(), parts.end(), edit::FrameSettingsPart::Trigger),
                parts.end());
    const std::vector<uint8_t> nextOriginal = document.originalFrame(3).pixels.toVector();
    std::size_t copy = 0;
    std::unique_ptr<edit::EditCommand> whole =
        edit::duplicateFrame(document, 2, parts, Resolution::Sd, {}, &copy);
    expect(whole && copy == 3 && document.frameCount() == frames + 1 &&
               document.originalFrame(4).pixels.toVector() == nextOriginal,
           "the copy is right behind the frame, the others move back");
    expect(document.originalFrame(3).pixels.toVector() ==
                   document.originalFrame(2).pixels.toVector() &&
               samePixels(document.colorizedFrame(3, Resolution::Sd),
                          document.colorizedFrame(2, Resolution::Sd)) &&
               document.hasDynamicPixels(3) &&
               document.comparisonMaskId(3) == document.comparisonMaskId(2) &&
               document.frameDurationMs(3) == document.frameDurationMs(2) &&
               document.frameTags(3) == std::vector<std::string>{"Multiball"},
           "with its original, picture, dynamic zones, comparison mask, duration and tags");
    expect(document.pupTriggerId(3) == document::kNoTriggerId, "not the trigger left out");
    whole->revert(document);
    expect(document.frameCount() == frames &&
               document.originalFrame(3).pixels.toVector() == nextOriginal,
           "undone as one step");

    // A selection on the SD plane: x 30 to 39, y 8 to 11.
    const render::Size sd = document.geometry().planeSize(Resolution::Sd);
    std::vector<uint8_t> selection(static_cast<std::size_t>(sd.width) * sd.height, 0);
    for (int y = 8; y < 12; ++y) {
        for (int x = 30; x < 40; ++x) {
            selection[static_cast<std::size_t>(y) * sd.width + x] = 1;
        }
    }
    std::unique_ptr<edit::EditCommand> part =
        edit::duplicateFrame(document, 2, parts, Resolution::Sd, selection, &copy);
    document::IndexedFrame cleared = document.originalFrame(2);
    for (std::size_t pixel = 0; pixel < cleared.pixels.size(); ++pixel) {
        if (selection[pixel] == 0) {
            cleared.pixels[pixel] = 0;
        }
    }
    const document::FrameRecord fresh = document.makeUncolorizedFrame(cleared, 33);
    const Resolution dynamicPlane = document.dynamicPlane();
    const int dynamicScale = dynamicPlane == Resolution::Hd ? 2 : 1;
    const auto zone = [&](std::size_t frame, int x, int y) {
        const auto& data = *document.dynamicData(frame);
        const document::IndexedFrame& mask =
            dynamicPlane == Resolution::Hd ? data.maskHd : data.maskSd;
        return mask.pixels[static_cast<std::size_t>(y * dynamicScale) * mask.size.width +
                           static_cast<std::size_t>(x * dynamicScale)];
    };
    expect(part && document.colorizedPixel(3, Resolution::Sd, 32, 9) == 0x07e0 &&
               document.colorizedPixel(3, Resolution::Sd, 5, 2) ==
                   fresh.colorizedSd.pixels[2 * static_cast<std::size_t>(sd.width) + 5],
           "with a selection, the picture inside it; outside, the plain look of a fresh frame");
    expect(document.originalFrame(3).pixels.toVector() == cleared.pixels.toVector() &&
               document.originalFrame(2).pixels.toVector() != cleared.pixels.toVector(),
           "and the original inside it only, shade 0 outside");
    expect(zone(2, 25, 7) == 4 && zone(3, 25, 7) == 255 && zone(3, 32, 9) == 4,
           "and the dynamic zones only inside it");
    part->revert(document);

    const auto refused = [&](std::size_t frame, const std::vector<uint8_t>& area) {
        try {
            (void)edit::duplicateFrame(document, frame, {}, Resolution::Sd, area, nullptr);
        } catch (const std::invalid_argument&) {
            return document.frameCount() == frames;
        } catch (const std::out_of_range&) {
            return document.frameCount() == frames;
        }
        return false;
    };
    expect(refused(frames + 3, {}) && refused(2, std::vector<uint8_t>(5, 1)) &&
               refused(2, std::vector<uint8_t>(selection.size(), 0)),
           "refused: a frame that does not exist, a selection of the wrong size or empty");
}

// Tags given to and taken from frames in a batch; the frames' other tags stay.
void testChangeFrameTags()
{
    using Tags = std::vector<std::string>;
    ProjectDocument document =
        ProjectDocument::fromSnapshot(fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    document.setFrameTags(1, {"Bonus", "review required"});
    edit::EditBatch batch("Tags");
    batch.add(edit::changeFrameTags(document, {0, 1, 1}, {"Multiball"}, {"review required"}));
    expect(document.frameTags(0) == Tags{"Multiball"} &&
               document.frameTags(1) == Tags{"Bonus", "Multiball"} &&
               document.frameTags(2).empty(),
           "tags are added and removed, the others stay");
    expect(!edit::changeFrameTags(document, {0, 1}, {"Multiball"}, {"review required"}),
           "nothing left to change");
    const auto refused = [&document](const std::vector<std::size_t>& frames, const Tags& add,
                                     const Tags& remove) {
        try {
            (void)edit::changeFrameTags(document, frames, add, remove);
        } catch (const std::exception&) {
            return document.frameTags(0) == Tags{"Multiball"};
        }
        return false;
    };
    expect(refused({0}, {}, {}) && refused({0}, {"A"}, {"A"}) &&
               refused({0, document.frameCount()}, {"A"}, {}),
           "refused: no tag, a tag in both lists, a frame that does not exist");
    const std::unique_ptr<edit::EditCommand> command = batch.finish();
    command->revert(document);
    expect(document.frameTags(0).empty() &&
               document.frameTags(1) == Tags{"Bonus", "review required"},
           "undone as one step");
    command->apply(document);
    expect(document.frameTags(1) == Tags{"Bonus", "Multiball"}, "and made again");
}

void runEditBatchTests()
{
    testChangeFrameTags();
    testSteps();
    testCancel();
    testIdentificationSteps();
    testAddFrameLike();
    testCreateFramesHd();
    testPictures();
    testBackgrounds();
    testDuplicateFrame();
}
