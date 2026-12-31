#include "FrameImageUtils.h"

#include "edit/ColorModel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <QPainter>

#include "edit/ColorModel.h"
#include "edit/SpeakerLightEdits.h"
#include "render/ProjectGeometry.h"

namespace colorizing::app {

namespace {

std::size_t rgb565PixelIndex(const document::Rgb565Frame& frame, int x, int y)
{
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.size.width) +
           static_cast<std::size_t>(x);
}

std::size_t indexedPixelIndex(const document::IndexedFrame& frame, int x, int y)
{
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.size.width) +
           static_cast<std::size_t>(x);
}

struct ShadowDirection {
    uint8_t mask = 0;
    int dx = 0;
    int dy = 0;
};

constexpr std::array<ShadowDirection, 8> kShadowDirections{{
    {0x01, -1, -1},
    {0x02, 0, -1},
    {0x04, 1, -1},
    {0x08, 1, 0},
    {0x10, 1, 1},
    {0x20, 0, 1},
    {0x40, -1, 1},
    {0x80, -1, 0},
}};

double clampedPixelCoverage(DmdRenderOptions options)
{
    return std::clamp(options.pixelCoverage, 0.1, 1.0);
}

render::Size spriteVisibleSize(const document::SpriteRecord& sprite)
{
    render::Size size{0, 0};
    for (int y = 0; y < sprite.originalSd.size.height; ++y) {
        for (int x = 0; x < sprite.originalSd.size.width; ++x) {
            if (sprite.originalSd.pixels[indexedPixelIndex(sprite.originalSd, x, y)] < 255) {
                size.width = std::max(size.width, x + 1);
                size.height = std::max(size.height, y + 1);
            }
        }
    }
    return size;
}

// The value libserum compares for a pixel of the ROM frame or of a sprite's original: the shade,
// or lit/unlit for a sprite in shape mode.
uint8_t comparedValue(uint8_t value, bool shapeMode)
{
    return shapeMode && value > 0 ? uint8_t{1} : value;
}

uint32_t originalDwordAt(const document::IndexedFrame& original, int x, int y, bool shapeMode)
{
    uint32_t dword = 0;
    for (int i = 0; i < 4; ++i) {
        dword |= static_cast<uint32_t>(comparedValue(
                     original.pixels[indexedPixelIndex(original, x + i, y)], shapeMode))
                 << (8 * i);
    }
    return dword;
}

// libserum's loader does this to the detection words of a shape-mode sprite.
uint32_t comparedDetectionWord(uint32_t dword, bool shapeMode)
{
    if (!shapeMode) {
        return dword;
    }
    uint32_t compared = 0;
    for (int i = 0; i < 4; ++i) {
        if ((dword >> (8 * i)) & 0xff) {
            compared |= uint32_t{1} << (8 * i);
        }
    }
    return compared;
}

// Only the opaque pixels of the area count, as in libserum's SpriteAreaMatches().
bool spriteDetectionAreaMatches(const document::IndexedFrame& original,
                                const document::SpriteRecord& sprite,
                                const document::SpriteDetectionArea& area,
                                int frameX,
                                int frameY,
                                bool shapeMode)
{
    for (int y = 0; y < static_cast<int>(area.height); ++y) {
        for (int x = 0; x < static_cast<int>(area.width); ++x) {
            const int spriteX = static_cast<int>(area.x) + x;
            const int spriteY = static_cast<int>(area.y) + y;
            const uint8_t spriteValue =
                sprite.originalSd.pixels[indexedPixelIndex(sprite.originalSd, spriteX, spriteY)];
            if (spriteValue == 255) {
                continue;
            }
            const int originalX = frameX + x;
            const int originalY = frameY + y;
            if (originalX < 0 || originalY < 0 ||
                originalX >= original.size.width || originalY >= original.size.height ||
                comparedValue(spriteValue, shapeMode) !=
                    comparedValue(
                        original.pixels[indexedPixelIndex(original, originalX, originalY)],
                        shapeMode)) {
                return false;
            }
        }
    }
    return true;
}

// The detection areas libserum keeps for a sprite (SerumData::BuildSpriteRuntimeSidecars()):
// set, not empty, inside the sprite, with at least one opaque pixel.
bool isUsableDetectionArea(const document::SpriteRecord& sprite,
                           const document::SpriteDetectionArea& area)
{
    if (area.x == 0xffff || area.width == 0 || area.height == 0 ||
        static_cast<std::size_t>(area.x) + area.width > document::kMaxSpriteWidth ||
        static_cast<std::size_t>(area.y) + area.height > document::kMaxSpriteHeight) {
        return false;
    }
    for (int y = 0; y < static_cast<int>(area.height); ++y) {
        for (int x = 0; x < static_cast<int>(area.width); ++x) {
            if (sprite.originalSd.pixels[indexedPixelIndex(sprite.originalSd,
                                                           static_cast<int>(area.x) + x,
                                                           static_cast<int>(area.y) + y)] != 255) {
                return true;
            }
        }
    }
    return false;
}

bool hasEquivalentSpriteMatch(const std::vector<SpriteMatch>& matches, const SpriteMatch& match)
{
    return std::any_of(matches.begin(), matches.end(), [&](const SpriteMatch& existing) {
        return existing.spriteIndex == match.spriteIndex &&
               existing.frameX == match.frameX &&
               existing.frameY == match.frameY &&
               existing.width == match.width &&
               existing.height == match.height;
    });
}

}  // namespace

std::vector<SpriteMatch> matchFrameSprites(const document::ProjectDocument& document,
                                           std::size_t frameIndex)
{
    std::vector<SpriteMatch> matches;
    if (document.sceneFrame(frameIndex)) {
        return matches;
    }
    const std::vector<document::FrameSpriteReference>& references =
        document.frameSpriteReferences(frameIndex);
    // Sprites are detected on the original frame at its own resolution, as libserum does.
    const document::IndexedFrame& original = document.originalFrame(frameIndex);
    for (const document::FrameSpriteReference& reference : references) {
        // The frame's sprite list ends at its first empty slot.
        if (reference.spriteId == document::kNoSpriteId ||
            reference.spriteId >= document.spriteCount()) {
            break;
        }
        // A sprite in several slots is looked for in the search area of each.
        const document::SpriteRecord& sprite = document.sprite(reference.spriteId);
        const render::Size visibleSize = spriteVisibleSize(sprite);
        // libserum stores a sprite original without any shade above 0 as "no data".
        const bool hasLitPixel =
            std::any_of(sprite.originalSd.pixels.begin(),
                        sprite.originalSd.pixels.end(),
                        [](uint8_t value) { return value != 0 && value != 255; });
        const bool hasDetectionArea =
            std::any_of(sprite.detectionAreas.begin(),
                        sprite.detectionAreas.end(),
                        [&](const document::SpriteDetectionArea& area) {
                            return isUsableDetectionArea(sprite, area);
                        });
        if (visibleSize.width <= 0 || visibleSize.height <= 0 || !hasLitPixel ||
            !hasDetectionArea) {
            continue;
        }

        const int minX = static_cast<int16_t>(reference.minX);
        const int minY = static_cast<int16_t>(reference.minY);
        const int maxX = static_cast<int16_t>(reference.maxX);
        const int maxY = static_cast<int16_t>(reference.maxY);
        if (minX > maxX || minY > maxY || maxX - minX < 3) {
            continue;
        }
        const bool shapeMode = sprite.shapeMode > 0;
        // libserum scans the search area as it is stored; here it is cut to the frame.
        const int scanMinX = std::max(minX, 0);
        const int scanMinY = std::max(minY, 0);
        const int scanMaxX = std::min(maxX, original.size.width - 1);
        const int scanMaxY = std::min(maxY, original.size.height - 1);

        for (std::size_t areaIndex = 0; areaIndex < sprite.detectionAreas.size(); ++areaIndex) {
            const document::SpriteDetectionArea& area = sprite.detectionAreas[areaIndex];
            if (!isUsableDetectionArea(sprite, area) ||
                areaIndex >= sprite.detectionDwords.size() ||
                areaIndex >= sprite.detectionDwordPositions.size()) {
                continue;
            }
            const uint32_t detectionWord =
                comparedDetectionWord(sprite.detectionDwords[areaIndex], shapeMode);
            for (int y = scanMinY; y <= scanMaxY; ++y) {
                for (int x = scanMinX; x <= scanMaxX - 3; ++x) {
                    if (originalDwordAt(original, x, y, shapeMode) != detectionWord) {
                        continue;
                    }

                    const int spriteDwordPosition =
                        static_cast<int>(sprite.detectionDwordPositions[areaIndex]);
                    const int spriteDwordX =
                        spriteDwordPosition % static_cast<int>(document::kMaxSpriteWidth);
                    const int spriteDwordY =
                        spriteDwordPosition / static_cast<int>(document::kMaxSpriteWidth);
                    const int areaX = static_cast<int>(area.x);
                    const int areaY = static_cast<int>(area.y);
                    const int areaWidth = static_cast<int>(area.width);
                    const int areaHeight = static_cast<int>(area.height);
                    if ((x - minX < spriteDwordX - areaX) ||
                        (y - minY < spriteDwordY - areaY)) {
                        continue;
                    }

                    // The area may end on the last column and row of the search area.
                    const int areaFrameX = x - spriteDwordX + areaX;
                    const int areaFrameY = y - spriteDwordY + areaY;
                    if (areaFrameX + areaWidth > maxX + 1 ||
                        areaFrameY + areaHeight > maxY + 1 ||
                        !spriteDetectionAreaMatches(original,
                                                    sprite,
                                                    area,
                                                    areaFrameX,
                                                    areaFrameY,
                                                    shapeMode)) {
                        continue;
                    }

                    SpriteMatch match;
                    match.spriteIndex = reference.spriteId;
                    if (x - minX < spriteDwordX) {
                        match.spriteX = spriteDwordX - (x - minX);
                        match.frameX = minX;
                        match.width = std::min(maxX - minX + 1,
                                               visibleSize.width - match.spriteX);
                    } else {
                        match.spriteX = 0;
                        match.frameX = x - spriteDwordX;
                        match.width = std::min(maxX + 1 - match.frameX,
                                               visibleSize.width);
                    }
                    if (y - minY < spriteDwordY) {
                        match.spriteY = spriteDwordY - (y - minY);
                        match.frameY = minY;
                        match.height = std::min(maxY - minY + 1,
                                                visibleSize.height - match.spriteY);
                    } else {
                        match.spriteY = 0;
                        match.frameY = y - spriteDwordY;
                        match.height = std::min(maxY + 1 - match.frameY,
                                                visibleSize.height);
                    }
                    // The slot's offset moves it, cut to the frame (libserum's sprite offsets).
                    if (reference.offsetX != 0 || reference.offsetY != 0) {
                        match.offsetX = reference.offsetX;
                        match.offsetY = reference.offsetY;
                        match.frameX += match.offsetX;
                        match.frameY += match.offsetY;
                        if (match.frameX < 0) {
                            match.spriteX -= match.frameX;
                            match.width += match.frameX;
                            match.frameX = 0;
                        }
                        if (match.frameY < 0) {
                            match.spriteY -= match.frameY;
                            match.height += match.frameY;
                            match.frameY = 0;
                        }
                        match.width = std::min(match.width, original.size.width - match.frameX);
                        match.height =
                            std::min(match.height, original.size.height - match.frameY);
                        if (match.width <= 0 || match.height <= 0) {
                            continue;
                        }
                    }

                    if (!hasEquivalentSpriteMatch(matches, match)) {
                        matches.push_back(match);
                        if (matches.size() == document::kSpritesPerFrame) {
                            return matches;
                        }
                    }
                }
            }
        }
    }
    return matches;
}

namespace {

// Draws a found sprite onto a plane the way libserum's Colorize_Spritev2() does.
//
// On a plane with the ROM frame's size the sprite's own arrays of that plane are used one to
// one: opacity, color, and a dynamic pixel takes its set's color for the ROM frame's shade
// there. On the 256x64 plane of a 128x32 project libserum draws the 128x32 sprite first and
// upscales it, and then puts the sprite's HD art on top except where the 128x32 sprite is
// dynamic. The upscale is done here by doubling pixels; libserum rounds edges, see the
// Handbook.
void applySpriteMatch(document::Rgb565Frame& frame,
                      const document::IndexedFrame& original,
                      const document::SpriteRecord& sprite,
                      const SpriteMatch& match,
                      render::Resolution resolution,
                      const render::ProjectGeometry& geometry,
                      uint32_t colorCount,
                      bool extraDynamicsLoaded,
                      std::vector<uint8_t>* notRotating,
                      std::vector<uint8_t>* covered = nullptr)
{
    // A sprite pixel takes part in the frame's color rotations whatever it covers, its
    // dynamic pixels too (Colorize_Spritev2 looks every sprite pixel's color up).
    const auto painted = [&](int frameX, int frameY) {
        if (notRotating) {
            (*notRotating)[rgb565PixelIndex(frame, frameX, frameY)] = 0;
        }
        if (covered) {
            (*covered)[rgb565PixelIndex(frame, frameX, frameY)] = 1;
        }
    };
    const bool hdOnly = geometry.layout() == render::PlaneLayout::NativeExtra;
    // The SD sprite of an HD-only project is never drawn; the runtime shows nothing for a
    // frame with such a sprite.
    if (hdOnly && !sprite.hasHd) {
        return;
    }
    const auto spriteIndexAt = [](int x, int y) {
        return static_cast<std::size_t>(y) * document::kMaxSpriteWidth +
               static_cast<std::size_t>(x);
    };
    const auto insideSprite = [](int x, int y) {
        return x >= 0 && y >= 0 && x < static_cast<int>(document::kMaxSpriteWidth) &&
               y < static_cast<int>(document::kMaxSpriteHeight);
    };
    // The color of a dynamic sprite pixel for the ROM frame pixel it lies on.
    const auto dynamicColor = [&](const document::CompactArray<uint16_t>& colors, uint8_t set, int romX,
                                  int romY) -> uint16_t {
        const std::size_t index =
            static_cast<std::size_t>(set) * colorCount +
            original.pixels[indexedPixelIndex(original, romX, romY)];
        return index < colors.size() ? colors[index] : uint16_t{0};
    };
    const auto isDynamic = [](const document::IndexedFrame& mask, std::size_t index) {
        return index < mask.pixels.size() && mask.pixels[index] != 255;
    };
    const auto insideOriginal = [&](int x, int y) {
        return x >= 0 && y >= 0 && x < original.size.width && y < original.size.height;
    };

    if (geometry.planeScale(resolution) == 1) {
        const bool extra = resolution == render::Resolution::Hd;
        const document::IndexedFrame& opacity = extra ? sprite.maskHd : sprite.originalSd;
        const document::Rgb565Frame& colors = extra ? sprite.colorizedHd : sprite.colorizedSd;
        const document::IndexedFrame& dynamicMask =
            extra ? sprite.dynamicMaskHd : sprite.dynamicMaskSd;
        const document::CompactArray<uint16_t>& dynamicColors =
            extra ? sprite.dynamicColorsHd : sprite.dynamicColorsSd;
        for (int y = 0; y < match.height; ++y) {
            for (int x = 0; x < match.width; ++x) {
                const int frameX = match.frameX + x;
                const int frameY = match.frameY + y;
                const int spriteX = match.spriteX + x;
                const int spriteY = match.spriteY + y;
                if (!insideOriginal(frameX, frameY) || !insideSprite(spriteX, spriteY)) {
                    continue;
                }
                const std::size_t index = spriteIndexAt(spriteX, spriteY);
                if (opacity.pixels[index] == 255) {
                    continue;
                }
                frame.pixels[rgb565PixelIndex(frame, frameX, frameY)] =
                    (!extra || extraDynamicsLoaded) && isDynamic(dynamicMask, index)
                        ? dynamicColor(dynamicColors, dynamicMask.pixels[index],
                                       frameX - match.offsetX, frameY - match.offsetY)
                        : colors.pixels[index];
                painted(frameX, frameY);
            }
        }
        return;
    }

    // The 256x64 plane of a 128x32 project.
    for (int y = 0; y < match.height * 2; ++y) {
        for (int x = 0; x < match.width * 2; ++x) {
            const int frameX = match.frameX * 2 + x;
            const int frameY = match.frameY * 2 + y;
            const int romX = match.frameX + x / 2;
            const int romY = match.frameY + y / 2;
            const int sdSpriteX = match.spriteX + x / 2;
            const int sdSpriteY = match.spriteY + y / 2;
            if (frameX >= frame.size.width || frameY >= frame.size.height ||
                !insideOriginal(romX, romY) || !insideSprite(sdSpriteX, sdSpriteY)) {
                continue;
            }
            const std::size_t sdIndex = spriteIndexAt(sdSpriteX, sdSpriteY);
            const bool sdOpaque = sprite.originalSd.pixels[sdIndex] != 255;
            const bool sdDynamic = sdOpaque && isDynamic(sprite.dynamicMaskSd, sdIndex);
            uint16_t& target = frame.pixels[rgb565PixelIndex(frame, frameX, frameY)];
            // The upscaled 128x32 sprite: all of it without HD art, its dynamic pixels with.
            if (sdOpaque && (sdDynamic || !sprite.hasHd)) {
                target = sdDynamic ? dynamicColor(sprite.dynamicColorsSd,
                                                  sprite.dynamicMaskSd.pixels[sdIndex],
                                                  romX - match.offsetX,
                                                  romY - match.offsetY)
                                   : sprite.colorizedSd.pixels[sdIndex];
                painted(frameX, frameY);
            }
            const int hdSpriteX = match.spriteX * 2 + x;
            const int hdSpriteY = match.spriteY * 2 + y;
            if (!sprite.hasHd || sdDynamic || !insideSprite(hdSpriteX, hdSpriteY)) {
                continue;
            }
            const std::size_t hdIndex = spriteIndexAt(hdSpriteX, hdSpriteY);
            if (sprite.maskHd.pixels[hdIndex] != 255) {
                target = sprite.colorizedHd.pixels[hdIndex];
                painted(frameX, frameY);
            }
        }
    }
}

}  // namespace

QColor rgb565ToColor(uint16_t value)
{
    const int r5 = (value >> 11) & 0x1f;
    const int g6 = (value >> 5) & 0x3f;
    const int b5 = value & 0x1f;
    return QColor((r5 * 255) / 31, (g6 * 255) / 63, (b5 * 255) / 31);
}

QString colorValueText(uint16_t rgb565)
{
    const edit::Rgb888 color = edit::rgb565ToRgb888(rgb565);
    const QString rgb888 = QStringLiteral("%1%2%3")
                               .arg(color.red, 2, 16, QLatin1Char('0'))
                               .arg(color.green, 2, 16, QLatin1Char('0'))
                               .arg(color.blue, 2, 16, QLatin1Char('0'))
                               .toUpper();
    return QStringLiteral("0x%1 (RGB888 %2)").arg(rgb565, 4, 16, QLatin1Char('0')).arg(rgb888);
}

QColor defaultOffPixelColor()
{
    return QColor(20, 20, 20);
}

namespace {

QColor& offPixelColorSetting()
{
    static QColor color = defaultOffPixelColor();
    return color;
}

}  // namespace

void setOffPixelColor(const QColor& color)
{
    offPixelColorSetting() = color;
}

QColor originalIndexToColor(uint8_t value, uint32_t colorCount)
{
    // Index 0 is unused: shade 0 is an off pixel, without the amber of the lit shades.
    static const QColor kRamp[4] = {QColor(), QColor(110, 54, 8), QColor(210, 112, 16),
                                    QColor(255, 184, 48)};
    // The lowest lit shade of 16: mixed from the off color it would look like that color.
    static const QColor kLowestLit(58, 28, 6);
    if (colorCount <= 4) {
        const int shade = value & 0x03;
        return shade == 0 ? offPixelColorSetting() : kRamp[shade];
    }
    // 16 shades along the same ramp: 5, 10 and 15 are its colors, the others lie between them,
    // those below 5 between the lowest lit shade and 5.
    const int shade = std::min<int>(value, 15);
    if (shade == 0) {
        return offPixelColorSetting();
    }
    const int segment = std::min(shade / 5, 2);
    const QColor& from = segment == 0 ? kLowestLit : kRamp[segment];
    const QColor& to = kRamp[segment + 1];
    const int step = segment == 0 ? shade - 1 : shade - segment * 5;
    const int steps = segment == 0 ? 4 : 5;
    const auto mix = [step, steps](int a, int b) { return a + (b - a) * step / steps; };
    return QColor(mix(from.red(), to.red()), mix(from.green(), to.green()),
                  mix(from.blue(), to.blue()));
}

namespace {

// The background scene that plays behind the frame, whose options decide more of the picture
// (Colorize_Framev2 with applySceneBackground): with kSceneOnlyDynamicContent the lit static
// pixels under the background mask show the scene too (blackOutStaticContent); with
// kSceneReplaceDynamicBlack a lit dynamic pixel whose set color is black shows it there and
// casts no shadow, and an unlit one whose set has a color for shade 0 keeps that color
// (replaceDynamicBlackContent). Nothing when no scene plays behind the frame.
const document::SceneDefinition* sceneBehind(const document::ProjectDocument& document,
                                             std::size_t frameIndex,
                                             bool includeBackgroundLayer)
{
    if (!includeBackgroundLayer || !document.backgroundData(frameIndex) ||
        !document.backgroundSceneFrame(frameIndex)) {
        return nullptr;
    }
    return document.backgroundScene(frameIndex);
}

// resolvedFramePixel(), and whether the pixel is taken from a dynamic zone's color set.
uint16_t resolveFramePixel(const document::ProjectDocument& document,
                           std::size_t frameIndex,
                           render::Resolution resolution,
                           int x,
                           int y,
                           bool includeBackgroundLayer,
                           bool& fromDynamicZone,
                           uint32_t sceneElapsedMs = 0,
                           bool* fromBackground = nullptr)
{
    fromDynamicZone = false;
    if (fromBackground) {
        *fromBackground = false;
    }
    const document::Rgb565Frame& colorized = document.colorizedFrame(frameIndex, resolution);
    const uint16_t color = colorized.pixels[rgb565PixelIndex(colorized, x, y)];

    const document::IndexedFrame& original = document.originalFrame(frameIndex);
    const render::Point originalPoint =
        document.geometry().toRomFrame(resolution, render::Point{x, y});
    const std::size_t originalIndex =
        indexedPixelIndex(original, originalPoint.x, originalPoint.y);
    const uint8_t originalValue = original.pixels[originalIndex];

    // Dynamic zones are those of the plane with the ROM frame's size, read at the ROM frame
    // pixel. On the 256x64 plane of an ordinary project that is the 128x32 zone the pixel
    // lies in: libserum renders dynamic content at 128x32 and upscales it, and does not read
    // the 256x64 dynamic mask and colors (Colorize_Framev2, layer mode).
    const render::Resolution dynamicPlane = document.dynamicPlane();
    const bool scaledDynamics = resolution != dynamicPlane;
    const bool extraDynamics = dynamicPlane == render::Resolution::Hd;
    const std::optional<document::FrameDynamicData>& dynamicData =
        document.dynamicData(frameIndex);
    std::optional<uint16_t> dynamicColor;
    bool dynamicZone = false;
    if (dynamicData) {
        const document::IndexedFrame& dynamicMask =
            extraDynamics ? dynamicData->maskHd : dynamicData->maskSd;
        const uint8_t dynamicSet = originalIndex < dynamicMask.pixels.size()
                                       ? dynamicMask.pixels[originalIndex]
                                       : uint8_t{255};
        // A set that colors the SD picture only is not on the scaled layer: the HD picture
        // shows there as everywhere else (libserum's original-only sets).
        dynamicZone = dynamicSet != 255 &&
                      !(scaledDynamics && dynamicSet < document::kMaxDynamicSetsPerFrame &&
                        ((document.effectiveOriginalOnlyDynamicSets(frameIndex) >> dynamicSet) &
                         1u) != 0);
        const document::CompactArray<uint16_t>& dynamicColors =
            extraDynamics ? dynamicData->colorsHd : dynamicData->colorsSd;
        const std::size_t colorCount = dynamicColors.size() / document::kMaxDynamicSetsPerFrame;
        if (dynamicSet < document::kMaxDynamicSetsPerFrame && originalValue < colorCount) {
            dynamicColor = dynamicColors[static_cast<std::size_t>(dynamicSet) * colorCount +
                                         static_cast<std::size_t>(originalValue)];
        }
    }

    const std::optional<document::FrameBackgroundData>& backgroundData =
        document.backgroundData(frameIndex);
    const bool hasBackground =
        includeBackgroundLayer && backgroundData && document.hasBackgroundSource(frameIndex);
    // The background shows through an unlit pixel where the plane's background mask is set:
    // the assigned background's image, or the first frame of the background scene the frame
    // starts.
    const auto backgroundPixel = [&]() -> std::optional<uint16_t> {
        if (!hasBackground || originalValue != 0) {
            return std::nullopt;
        }
        const document::IndexedFrame& mask = resolution == render::Resolution::Hd
                                                  ? backgroundData->maskHd
                                                  : backgroundData->maskSd;
        if (mask.pixels[indexedPixelIndex(mask, x, y)] == 0) {
            return std::nullopt;
        }
        const document::Rgb565Frame* picture =
            document.backgroundPicture(frameIndex, resolution, sceneElapsedMs);
        if (!picture) {
            return std::nullopt;
        }
        if (fromBackground) {
            *fromBackground = true;
        }
        return picture->pixels[rgb565PixelIndex(*picture, x, y)];
    };

    // The options of a background scene playing behind the frame, see sceneBehind().
    const document::SceneDefinition* scene =
        hasBackground ? sceneBehind(document, frameIndex, includeBackgroundLayer) : nullptr;
    const bool staticShowsScene =
        scene && (scene->options & document::kSceneOnlyDynamicContent) != 0;
    const bool blackShowsScene =
        scene && (scene->options & document::kSceneReplaceDynamicBlack) != 0;
    // Whether the background mask is set at the ROM pixel on the dynamic plane, and at this
    // pixel on this plane.
    bool maskedOnDynamicPlane = false;
    bool maskedOnPlane = false;
    if (scene) {
        const document::IndexedFrame& dynamicPlaneMask =
            extraDynamics ? backgroundData->maskHd : backgroundData->maskSd;
        maskedOnDynamicPlane = originalIndex < dynamicPlaneMask.pixels.size() &&
                               dynamicPlaneMask.pixels[originalIndex] != 0;
        const document::IndexedFrame& planeMask = resolution == render::Resolution::Hd
                                                       ? backgroundData->maskHd
                                                       : backgroundData->maskSd;
        maskedOnPlane = planeMask.pixels[indexedPixelIndex(planeMask, x, y)] != 0;
    }
    const auto scenePixel = [&]() -> uint16_t {
        const document::Rgb565Frame* picture =
            document.backgroundPicture(frameIndex, resolution, sceneElapsedMs);
        if (!picture) {
            return color;
        }
        if (fromBackground) {
            *fromBackground = true;
        }
        return picture->pixels[rgb565PixelIndex(*picture, x, y)];
    };
    const bool unlitKeepsColor = blackShowsScene && dynamicZone && originalValue == 0 &&
                                 dynamicColor && *dynamicColor != 0;
    const bool blackShowsThrough = blackShowsScene && dynamicZone && originalValue != 0 &&
                                   dynamicColor && *dynamicColor == 0 && maskedOnDynamicPlane;
    if (unlitKeepsColor) {
        fromDynamicZone = true;
        return *dynamicColor;
    }

    if (scaledDynamics) {
        // The upscaled 128x32 layer lies on top of the 256x64 frame and background. It holds
        // the dynamic zones, except where the 128x32 pass drew the 128x32 background instead
        // (unlit, 128x32 background mask set, or black under a scene that lets it through):
        // there the 256x64 picture stays, the background where the 256x64 mask is set.
        const bool originalPlaneShowsBackground =
            hasBackground && originalValue == 0 && originalIndex <
                                                       backgroundData->maskSd.pixels.size() &&
            backgroundData->maskSd.pixels[originalIndex] != 0;
        if (blackShowsThrough) {
            return maskedOnPlane ? scenePixel() : color;
        }
        if (dynamicZone && !originalPlaneShowsBackground) {
            fromDynamicZone = true;
            return dynamicColor.value_or(color);
        }
        if (const std::optional<uint16_t> background = backgroundPixel()) {
            return *background;
        }
        return staticShowsScene && !dynamicZone && originalValue != 0 && maskedOnPlane
                   ? scenePixel()
                   : color;
    }

    if (blackShowsThrough ||
        (staticShowsScene && !dynamicZone && originalValue != 0 && maskedOnPlane)) {
        return scenePixel();
    }
    if (const std::optional<uint16_t> background = backgroundPixel()) {
        return *background;
    }
    fromDynamicZone = dynamicZone;
    return dynamicColor.value_or(color);
}

}  // namespace

uint16_t resolvedFramePixel(const document::ProjectDocument& document,
                            std::size_t frameIndex,
                            render::Resolution resolution,
                            int x,
                            int y,
                            bool includeBackgroundLayer)
{
    bool fromDynamicZone = false;
    return resolveFramePixel(document, frameIndex, resolution, x, y, includeBackgroundLayer,
                             fromDynamicZone);
}

namespace {

// Dynamic shadows as libserum draws them. On the plane with the ROM frame's size a lit dynamic
// pixel shades its neighbors in its set's directions (CheckDynaShadow). On the 256x64 plane
// of an ordinary project the shadows are generated on that plane from the upscaled 128x32
// zones with the 128x32 shadow tables, one 256x64 pixel wide (GenerateExtraPlaneShadows,
// default offset).
// A pixel that takes a shadow is marked in notRotating, if that is given, and no longer shows
// the background (fromBackground, if given).
void applyDynamicShadows(const document::ProjectDocument& document,
                         std::size_t frameIndex,
                         render::Resolution resolution,
                         document::Rgb565Frame& frame,
                         std::vector<uint8_t>* notRotating,
                         bool includeBackgroundLayer,
                         std::vector<uint8_t>* fromBackground = nullptr)
{
    const std::optional<document::FrameDynamicData>& dynamicData =
        document.dynamicData(frameIndex);
    if (!dynamicData) {
        return;
    }

    const render::Resolution dynamicPlane = document.dynamicPlane();
    const bool scaledDynamics = resolution != dynamicPlane;
    const bool extraDynamics = dynamicPlane == render::Resolution::Hd;
    const document::IndexedFrame& dynamicMask =
        extraDynamics ? dynamicData->maskHd : dynamicData->maskSd;
    const document::CompactArray<uint8_t>& directions =
        extraDynamics ? dynamicData->shadowDirectionsHd : dynamicData->shadowDirectionsSd;
    const document::CompactArray<uint16_t>& colors =
        extraDynamics ? dynamicData->shadowColorsHd : dynamicData->shadowColorsSd;
    // Per set: the tables of the dynamic plane.
    const auto shadowOf = [&](uint8_t set, uint8_t& direction, uint16_t& color) {
        direction = set < directions.size() ? directions[set] : uint8_t{0};
        color = set < colors.size() ? colors[set] : uint16_t{0};
    };

    const document::IndexedFrame& original = document.originalFrame(frameIndex);
    const render::ProjectGeometry& geometry = document.geometry();
    const document::SceneDefinition* scene =
        sceneBehind(document, frameIndex, includeBackgroundLayer);
    const bool blackShowsScene =
        scene && (scene->options & document::kSceneReplaceDynamicBlack) != 0;
    const document::CompactArray<uint16_t>& setColors =
        extraDynamics ? dynamicData->colorsHd : dynamicData->colorsSd;
    const std::size_t setColorCount = setColors.size() / document::kMaxDynamicSetsPerFrame;
    const document::IndexedFrame* sceneMask =
        blackShowsScene ? &(extraDynamics ? document.backgroundData(frameIndex)->maskHd
                                          : document.backgroundData(frameIndex)->maskSd)
                        : nullptr;
    // Sets that color the SD picture only have neither content nor a shadow on the scaled one.
    const uint32_t offScaledLayer =
        scaledDynamics ? document.effectiveOriginalOnlyDynamicSets(frameIndex) : 0;
    // The set of a pixel that shows lit dynamic content; 255 for every other pixel.
    const auto litDynamicSet = [&](int x, int y) -> uint8_t {
        const render::Point originalPoint = geometry.toRomFrame(resolution, render::Point{x, y});
        const std::size_t originalIndex =
            indexedPixelIndex(original, originalPoint.x, originalPoint.y);
        const uint8_t dynamicSet = originalIndex < dynamicMask.pixels.size()
                                       ? dynamicMask.pixels[originalIndex]
                                       : uint8_t{255};
        if (dynamicSet >= document::kMaxDynamicSetsPerFrame ||
            ((offScaledLayer >> dynamicSet) & 1u) != 0) {
            return 255;
        }
        const uint8_t shade = original.pixels[originalIndex];
        if (blackShowsScene) {
            // Under a background scene that lets black dynamic content through: a pixel that
            // shows the scene casts no shadow, an unlit one that keeps its color casts one.
            const std::size_t colorIndex =
                static_cast<std::size_t>(dynamicSet) * setColorCount + shade;
            const uint16_t setColor =
                colorIndex < setColors.size() ? setColors[colorIndex] : uint16_t{0};
            if (shade == 0) {
                return setColor != 0 ? dynamicSet : uint8_t{255};
            }
            if (setColor == 0 && originalIndex < sceneMask->pixels.size() &&
                sceneMask->pixels[originalIndex] != 0) {
                return 255;
            }
            return dynamicSet;
        }
        return shade == 0 ? uint8_t{255} : dynamicSet;
    };

    std::vector<uint8_t> occupied(frame.pixels.size(), 0);
    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            if (litDynamicSet(x, y) != 255) {
                occupied[rgb565PixelIndex(frame, x, y)] = 1;
            }
        }
    }

    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            const uint8_t dynamicSet = litDynamicSet(x, y);
            if (dynamicSet == 255) {
                continue;
            }
            uint8_t directionMask = 0;
            uint16_t shadowColor = 0;
            shadowOf(dynamicSet, directionMask, shadowColor);
            if (directionMask == 0) {
                continue;
            }
            for (const ShadowDirection& direction : kShadowDirections) {
                if ((directionMask & direction.mask) == 0) {
                    continue;
                }
                const int shadowX = x + direction.dx;
                const int shadowY = y + direction.dy;
                if (shadowX < 0 || shadowY < 0 ||
                    shadowX >= frame.size.width || shadowY >= frame.size.height) {
                    continue;
                }
                const std::size_t shadowIndex = rgb565PixelIndex(frame, shadowX, shadowY);
                if (occupied[shadowIndex]) {
                    continue;
                }
                frame.pixels[shadowIndex] = shadowColor;
                occupied[shadowIndex] = 1;
                if (notRotating) {
                    (*notRotating)[shadowIndex] = 1;
                }
                if (fromBackground) {
                    (*fromBackground)[shadowIndex] = 0;
                }
            }
        }
    }
}

// composeResolvedFrame(); fromBackground, if given, gets one entry per pixel: 1 for a pixel
// that shows the background (the assigned background's image or the background scene's frame)
// and not the frame's own picture. A sprite drawn over such a pixel does not clear it.
document::Rgb565Frame composeFrame(const document::ProjectDocument& document,
                                   std::size_t frameIndex,
                                   render::Resolution resolution,
                                   bool includeBackgroundLayer,
                                   std::vector<uint8_t>* notRotating,
                                   bool includeSprites,
                                   uint32_t sceneElapsedMs,
                                   std::vector<uint8_t>* fromBackground)
{
    if (document.rendersHdPlaneOnly() && !document.hasHdFrame(frameIndex)) {
        document::Rgb565Frame empty =
            document::makeRgb565Frame(document.geometry().planeSize(resolution));
        if (notRotating) {
            notRotating->assign(empty.pixels.size(), 1);
        }
        if (fromBackground) {
            fromBackground->assign(empty.pixels.size(), 0);
        }
        return empty;
    }
    const document::Rgb565Frame& source = document.colorizedFrame(frameIndex, resolution);
    document::Rgb565Frame frame = document::makeRgb565Frame(source.size);
    if (notRotating) {
        notRotating->assign(frame.pixels.size(), 0);
    }
    if (fromBackground) {
        fromBackground->assign(frame.pixels.size(), 0);
    }
    for (int y = 0; y < source.size.height; ++y) {
        for (int x = 0; x < source.size.width; ++x) {
            bool fromDynamicZone = false;
            bool showsBackground = false;
            const std::size_t index = rgb565PixelIndex(frame, x, y);
            frame.pixels[index] = resolveFramePixel(document,
                                                    frameIndex,
                                                    resolution,
                                                    x,
                                                    y,
                                                    includeBackgroundLayer,
                                                    fromDynamicZone,
                                                    sceneElapsedMs,
                                                    &showsBackground);
            if (notRotating && fromDynamicZone) {
                (*notRotating)[index] = 1;
            }
            if (fromBackground && showsBackground) {
                (*fromBackground)[index] = 1;
            }
        }
    }

    applyDynamicShadows(document, frameIndex, resolution, frame, notRotating,
                        includeBackgroundLayer, fromBackground);

    const std::vector<SpriteMatch> matches =
        includeSprites ? matchFrameSprites(document, frameIndex) : std::vector<SpriteMatch>{};
    for (const SpriteMatch& match : matches) {
        if (match.spriteIndex < document.spriteCount()) {
            // libserum loads the extra-plane dynamic data of sprite N only if frame N has
            // extra-plane content (Serum_LoadFilev2Stream reads it with the frame flags as
            // parent).
            const bool extraDynamicsLoaded = match.spriteIndex < document.frameCount() &&
                                             document.hasHdFrame(match.spriteIndex);
            applySpriteMatch(frame,
                             document.originalFrame(frameIndex),
                             document.sprite(match.spriteIndex),
                             match,
                             resolution,
                             document.geometry(),
                             document.colorCount(),
                             extraDynamicsLoaded,
                             notRotating);
        }
    }
    return frame;
}

}  // namespace

document::Rgb565Frame composeResolvedFrame(const document::ProjectDocument& document,
                                           std::size_t frameIndex,
                                           render::Resolution resolution,
                                           bool includeBackgroundLayer,
                                           std::vector<uint8_t>* notRotating,
                                           bool includeSprites,
                                           uint32_t sceneElapsedMs)
{
    return composeFrame(document, frameIndex, resolution, includeBackgroundLayer, notRotating,
                        includeSprites, sceneElapsedMs, nullptr);
}

document::Rgb565Frame ambientLightingPicture(const document::ProjectDocument& document,
                                             std::size_t frameIndex)
{
    return composeResolvedFrame(document, frameIndex,
                                edit::ambientLightingPlane(document, frameIndex), true);
}

QImage renderFrameContentImage(const document::ProjectDocument& document,
                               std::size_t frameIndex,
                               render::Resolution resolution)
{
    std::vector<uint8_t> fromBackground;
    const document::Rgb565Frame frame =
        composeFrame(document, frameIndex, resolution, true, nullptr, false, 0, &fromBackground);
    QImage image(frame.size.width, frame.size.height, QImage::Format_ARGB32);
    for (int y = 0; y < frame.size.height; ++y) {
        auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < frame.size.width; ++x) {
            const std::size_t index = rgb565PixelIndex(frame, x, y);
            line[x] = fromBackground[index] != 0 ? qRgba(0, 0, 0, 0)
                                                 : rgb565ToColor(frame.pixels[index]).rgb();
        }
    }
    return image;
}

std::vector<uint8_t> spriteCoverage(const document::ProjectDocument& document,
                                    std::size_t frameIndex,
                                    render::Resolution resolution)
{
    const render::Size size = document.geometry().planeSize(resolution);
    std::vector<uint8_t> covered(static_cast<std::size_t>(size.width) *
                                     static_cast<std::size_t>(size.height),
                                 0);
    if (frameIndex >= document.frameCount() ||
        (document.rendersHdPlaneOnly() && !document.hasHdFrame(frameIndex))) {
        return covered;
    }
    // The sprites drawn on a scratch frame, as composeResolvedFrame() draws them.
    document::Rgb565Frame scratch = document::makeRgb565Frame(size);
    for (const SpriteMatch& match : matchFrameSprites(document, frameIndex)) {
        if (match.spriteIndex < document.spriteCount()) {
            const bool extraDynamicsLoaded = match.spriteIndex < document.frameCount() &&
                                             document.hasHdFrame(match.spriteIndex);
            applySpriteMatch(scratch, document.originalFrame(frameIndex),
                             document.sprite(match.spriteIndex), match, resolution,
                             document.geometry(), document.colorCount(), extraDynamicsLoaded,
                             nullptr, &covered);
        }
    }
    return covered;
}

RotationSlotUse rotationSlotUse(const document::ProjectDocument& document,
                                std::size_t frameIndex,
                                render::Resolution resolution,
                                std::size_t slotIndex)
{
    RotationSlotUse use;
    if (slotIndex >= document::kMaxColorRotations ||
        document.colorRotationLength(frameIndex, resolution, slotIndex) == 0) {
        return use;
    }
    // The colors this slot owns: listed in it and in no slot before it.
    std::vector<uint16_t> owned;
    std::vector<uint16_t> earlier;
    for (std::size_t slot = 0; slot <= slotIndex; ++slot) {
        const uint16_t length = document.colorRotationLength(frameIndex, resolution, slot);
        for (std::size_t colorIndex = 0; colorIndex < length; ++colorIndex) {
            const uint16_t color =
                document.colorRotationColor(frameIndex, resolution, slot, colorIndex);
            if (slot < slotIndex) {
                earlier.push_back(color);
            } else if (std::find(earlier.begin(), earlier.end(), color) == earlier.end()) {
                owned.push_back(color);
            }
        }
    }
    std::vector<uint8_t> notRotating;
    const document::Rgb565Frame picture =
        composeResolvedFrame(document, frameIndex, resolution, true, &notRotating);
    for (std::size_t index = 0; index < picture.pixels.size(); ++index) {
        const uint16_t color = picture.pixels[index];
        if (color == 0) {
            continue;
        }
        ++use.colored;
        if (notRotating[index] == 0 &&
            std::find(owned.begin(), owned.end(), color) != owned.end()) {
            ++use.rotating;
        }
    }
    return use;
}

void applyColorRotations(const document::ProjectDocument& document,
                         std::size_t frameIndex,
                         render::Resolution resolution,
                         int elapsedMs,
                         document::Rgb565Frame& frame,
                         const std::vector<uint8_t>* notRotating)
{
    if (elapsedMs <= 0) {
        return;
    }

    // libserum's rule (SerumData::BuildColorRotationLookup, Serum_Rotate): a color belongs to
    // the first slot, and the first place in it, that lists it, whether that slot runs or
    // not; a slot runs if it has a length and a delay.
    struct Place {
        uint16_t color = 0;
        std::size_t slot = 0;
        std::size_t position = 0;
    };
    std::vector<Place> places;
    places.reserve(document::kMaxColorRotations * document::kMaxColorRotationColors);
    std::array<std::vector<uint16_t>, document::kMaxColorRotations> slotColors;
    std::array<std::size_t, document::kMaxColorRotations> slotSteps{};
    bool anyStep = false;
    for (std::size_t slotIndex = 0; slotIndex < document::kMaxColorRotations; ++slotIndex) {
        const uint16_t length = document.colorRotationLength(frameIndex, resolution, slotIndex);
        const uint16_t delayMs = document.colorRotationDelayMs(frameIndex, resolution, slotIndex);
        std::vector<uint16_t>& colors = slotColors[slotIndex];
        colors.resize(length);
        for (std::size_t colorIndex = 0; colorIndex < colors.size(); ++colorIndex) {
            colors[colorIndex] =
                document.colorRotationColor(frameIndex, resolution, slotIndex, colorIndex);
            const bool listed =
                std::any_of(places.begin(), places.end(), [&](const Place& place) {
                    return place.color == colors[colorIndex];
                });
            if (!listed) {
                places.push_back({colors[colorIndex], slotIndex, colorIndex});
            }
        }
        if (length > 0 && delayMs > 0) {
            slotSteps[slotIndex] =
                static_cast<std::size_t>(elapsedMs / delayMs) % static_cast<std::size_t>(length);
            anyStep = anyStep || slotSteps[slotIndex] != 0;
        }
    }
    if (!anyStep) {
        return;
    }

    const bool masked = notRotating && notRotating->size() == frame.pixels.size();
    for (std::size_t index = 0; index < frame.pixels.size(); ++index) {
        if (masked && (*notRotating)[index] != 0) {
            continue;
        }
        uint16_t& pixel = frame.pixels[index];
        for (const Place& place : places) {
            if (pixel == place.color) {
                const std::vector<uint16_t>& colors = slotColors[place.slot];
                pixel = colors[(place.position + slotSteps[place.slot]) % colors.size()];
                break;
            }
        }
    }
}

void paintDmdPixel(QPainter& painter,
                   double x,
                   double y,
                   double cellSize,
                   const QColor& color,
                   const DmdRenderOptions& options)
{
    const QRectF cellRect =
        painter.transform().mapRect(QRectF(x, y, cellSize, cellSize));
    const double coverage = clampedPixelCoverage(options);

    painter.save();
    painter.resetTransform();
    if (options.pixelShape == DmdPixelShape::Dot) {
        const double pixelSize = std::max(1.0, cellRect.width() * coverage);
        const QPointF center = cellRect.center();
        const QRectF pixelRect(center.x() - pixelSize / 2.0,
                               center.y() - pixelSize / 2.0,
                               pixelSize,
                               pixelSize);
        // No outline: a painter on a widget starts with the palette's text color as its pen,
        // light in a dark theme, which would ring every dot.
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(pixelRect);
        painter.restore();
        return;
    }

    const double pixelSize = std::max(1.0, cellRect.width() * coverage);
    const QPointF center = cellRect.center();
    const QRectF pixelRect(center.x() - pixelSize / 2.0,
                           center.y() - pixelSize / 2.0,
                           pixelSize,
                           pixelSize);
    painter.fillRect(pixelRect, color);
    painter.restore();
}

QImage renderRgb565FrameImage(const document::Rgb565Frame& frame,
                              int pixelScale,
                              DmdRenderOptions options)
{
    const int scale = std::max(1, pixelScale);
    QImage image(frame.size.width * scale, frame.size.height * scale, QImage::Format_ARGB32);
    image.fill(Qt::black);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, options.pixelShape == DmdPixelShape::Dot);
    painter.setPen(Qt::NoPen);
    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            const std::size_t index =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.size.width) +
                static_cast<std::size_t>(x);
            paintDmdPixel(painter,
                          x * scale,
                          y * scale,
                          scale,
                          rgb565ToColor(frame.pixels[index]),
                          options);
        }
    }
    return image;
}

QImage renderResolvedFrameImage(const document::ProjectDocument& document,
                                std::size_t frameIndex,
                                render::Resolution resolution,
                                int pixelScale,
                                bool includeBackgroundLayer,
                                DmdRenderOptions options)
{
    const document::Rgb565Frame frame =
        composeResolvedFrame(document, frameIndex, resolution, includeBackgroundLayer);
    const int scale = std::max(1, pixelScale);
    QImage image(frame.size.width * scale, frame.size.height * scale, QImage::Format_ARGB32);
    image.fill(Qt::black);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, options.pixelShape == DmdPixelShape::Dot);
    painter.setPen(Qt::NoPen);
    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            const std::size_t index =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.size.width) +
                static_cast<std::size_t>(x);
            paintDmdPixel(painter,
                          x * scale,
                          y * scale,
                          scale,
                          rgb565ToColor(frame.pixels[index]),
                          options);
        }
    }
    return image;
}

QImage renderIndexedFrameImage(const document::IndexedFrame& frame,
                               int pixelScale,
                               DmdRenderOptions options,
                               uint32_t colorCount)
{
    const int scale = std::max(1, pixelScale);
    QImage image(frame.size.width * scale, frame.size.height * scale, QImage::Format_ARGB32);
    image.fill(Qt::black);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, options.pixelShape == DmdPixelShape::Dot);
    painter.setPen(Qt::NoPen);
    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            const std::size_t index =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.size.width) +
                static_cast<std::size_t>(x);
            paintDmdPixel(painter,
                          x * scale,
                          y * scale,
                          scale,
                          originalIndexToColor(frame.pixels[index], colorCount),
                          options);
        }
    }
    return image;
}

QImage renderSpriteColorizedPreviewImage(const document::SpriteRecord& sprite,
                                         render::Resolution resolution,
                                         bool hdOnly)
{
    const bool useHd = resolution == render::Resolution::Hd && sprite.hasHd;
    const document::IndexedFrame& mask = useHd ? sprite.maskHd : sprite.originalSd;
    const document::Rgb565Frame& colorized = useHd ? sprite.colorizedHd : sprite.colorizedSd;
    QImage image(static_cast<int>(document::kMaxSpriteWidth),
                 static_cast<int>(document::kMaxSpriteHeight),
                 QImage::Format_ARGB32);
    image.fill(Qt::black);
    if (hdOnly && !useHd) {
        return image;
    }
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const std::size_t index =
                static_cast<std::size_t>(y) * document::kMaxSpriteWidth +
                static_cast<std::size_t>(x);
            if (mask.pixels[index] == 255) {
                continue;
            }
            image.setPixelColor(x, y, rgb565ToColor(colorized.pixels[index]));
        }
    }
    return image;
}

QImage renderSpriteZoomedThumbnail(const document::SpriteRecord& sprite,
                                    render::Resolution resolution,
                                    bool hdOnly,
                                    QSize size)
{
    QImage thumbnail(size, QImage::Format_ARGB32);
    thumbnail.fill(Qt::black);
    const bool useHd = resolution == render::Resolution::Hd && sprite.hasHd;
    if (hdOnly && !useHd) {
        return thumbnail;
    }
    const document::IndexedFrame& mask = useHd ? sprite.maskHd : sprite.originalSd;
    const int width = static_cast<int>(document::kMaxSpriteWidth);
    const int height = static_cast<int>(document::kMaxSpriteHeight);
    QRect pixels;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (mask.pixels[static_cast<std::size_t>(y) * document::kMaxSpriteWidth +
                            static_cast<std::size_t>(x)] != 255) {
                pixels |= QRect(x, y, 1, 1);
            }
        }
    }
    if (pixels.isEmpty()) {
        return thumbnail;
    }
    // Whole image pixels per sprite pixel where they fit, as on the canvas; a sprite wider than
    // the thumbnail is scaled down.
    const QRect shown = pixels.adjusted(-1, -1, 1, 1).intersected(QRect(0, 0, width, height));
    const QImage picture =
        renderSpriteColorizedPreviewImage(sprite, resolution, hdOnly).copy(shown);
    const int scale = std::min(size.width() / shown.width(), size.height() / shown.height());
    const QImage zoomed =
        scale >= 1 ? picture.scaled(picture.size() * scale, Qt::IgnoreAspectRatio,
                                    Qt::FastTransformation)
                   : picture.scaled(size, Qt::KeepAspectRatio, Qt::FastTransformation);
    QPainter painter(&thumbnail);
    painter.drawImage((size.width() - zoomed.width()) / 2, (size.height() - zoomed.height()) / 2,
                      zoomed);
    return thumbnail;
}

QImage renderBackgroundPreviewImage(const document::BackgroundRecord& background,
                                    render::Resolution resolution,
                                    const render::ProjectGeometry& geometry)
{
    const bool useHd = resolution == render::Resolution::Hd && background.colorizedHd;
    if (geometry.layout() == render::PlaneLayout::NativeExtra && !useHd) {
        const render::Size size = geometry.planeSize(render::Resolution::Hd);
        QImage image(size.width, size.height, QImage::Format_ARGB32);
        image.fill(Qt::black);
        return image;
    }
    const document::Rgb565Frame& frame =
        useHd ? *background.colorizedHd : background.colorizedSd;
    QImage image(frame.size.width, frame.size.height, QImage::Format_ARGB32);
    image.fill(Qt::black);
    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            const std::size_t index =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.size.width) +
                static_cast<std::size_t>(x);
            image.setPixelColor(x, y, rgb565ToColor(frame.pixels[index]));
        }
    }
    return image;
}

}  // namespace colorizing::app
