#include "CanvasEditController.h"

#include <algorithm>
#include <exception>
#include <set>
#include <tuple>

#include <QScopeGuard>

#include "Appearance.h"
#include "FrameImageUtils.h"
#include "render/ProjectGeometry.h"

namespace colorizing::app {

namespace {

using edit::DrawingTool;
using edit::PaletteGradientDirection;

constexpr int kShortStatusMs = 2000;
constexpr int kStatusMs = 2500;
constexpr int kLongStatusMs = 3000;
constexpr int kErrorStatusMs = 4000;

// The shape a drawing tool paints, for the status texts; empty for the other tools.
QString strokeShapeName(DrawingTool tool)
{
    switch (tool) {
        case DrawingTool::Line:
            //: Status text: "Painted line", "Painted comparison mask line", ...
            return QCoreApplication::translate("CanvasEditController", "line");
        case DrawingTool::Rectangle:
            return QCoreApplication::translate("CanvasEditController", "rectangle");
        case DrawingTool::FilledRectangle:
            return QCoreApplication::translate("CanvasEditController", "filled rectangle");
        case DrawingTool::Circle:
            return QCoreApplication::translate("CanvasEditController", "circle");
        case DrawingTool::FilledCircle:
            return QCoreApplication::translate("CanvasEditController", "filled circle");
        case DrawingTool::Ellipse:
            return QCoreApplication::translate("CanvasEditController", "ellipse");
        case DrawingTool::FilledEllipse:
            return QCoreApplication::translate("CanvasEditController", "filled ellipse");
        case DrawingTool::Point:
            return QCoreApplication::translate("CanvasEditController", "pixels");
        case DrawingTool::Selection:
        case DrawingTool::PaletteGradient:
        case DrawingTool::ColorPicker:
        case DrawingTool::FloodFill:
            break;
    }
    return QString();
}

// The template ("Painted comparison mask %1") with the tool's shape; empty for a tool without.
QString shapeStatusText(DrawingTool tool, const QString& textTemplate)
{
    const QString shape = strokeShapeName(tool);
    return shape.isEmpty() ? QString() : textTemplate.arg(shape);
}

QString strokeStatusText(DrawingTool tool)
{
    switch (tool) {
        case DrawingTool::Selection:
            return QCoreApplication::translate("CanvasEditController", "Selected canvas area");
        case DrawingTool::PaletteGradient:
            return QCoreApplication::translate("CanvasEditController", "Filled palette gradient");
        default:
            break;
    }
    return shapeStatusText(
        tool, QCoreApplication::translate("CanvasEditController", "Painted %1"));
}

render::ProjectGeometry projectGeometry(const CanvasEditContext& context)
{
    return context.document ? context.document->geometry() : render::ProjectGeometry();
}

bool isOnOriginal(const render::ProjectGeometry& geometry, const render::CanvasHit& hit)
{
    return hit.region == render::CanvasRegion::OriginalFrame &&
           hit.resolution == geometry.nativePlane();
}

// A rectangle on the original frame that sets the sprite slot bounds (context.spriteBounds).
bool drawsSpriteBounds(const CanvasEditContext& context,
                       const render::ProjectGeometry& geometry,
                       const render::CanvasHit& start)
{
    return context.spriteBounds && context.layer == CanvasEditLayer::FramePixels &&
           (context.tool == DrawingTool::Rectangle ||
            context.tool == DrawingTool::FilledRectangle) &&
           isOnOriginal(geometry, start);
}

// The smallest rectangle around the pixels, filled.
std::vector<render::Point> filledBox(const std::vector<render::Point>& pixels,
                                     render::Point& min,
                                     render::Point& max)
{
    std::vector<render::Point> box;
    if (pixels.empty()) {
        return box;
    }
    min = max = pixels.front();
    for (const render::Point& pixel : pixels) {
        min.x = std::min(min.x, pixel.x);
        min.y = std::min(min.y, pixel.y);
        max.x = std::max(max.x, pixel.x);
        max.y = std::max(max.y, pixel.y);
    }
    for (int y = min.y; y <= max.y; ++y) {
        for (int x = min.x; x <= max.x; ++x) {
            box.push_back(render::Point{x, y});
        }
    }
    return box;
}

QString onFramesText(const QString& statusText, std::size_t frameCount)
{
    if (frameCount <= 1) {
        return statusText;
    }
    return QCoreApplication::translate("CanvasEditController", "%1 on %2 frame(s)")
        .arg(statusText)
        .arg(static_cast<int>(frameCount));
}

QColor translucentDrawColor(const CanvasEditContext& context, int alpha)
{
    QColor color = rgb565ToColor(context.drawColor);
    color.setAlpha(alpha);
    return color;
}

std::vector<render::Point> withLine(std::vector<render::Point> pixels,
                                    const render::CanvasHit& start,
                                    const render::CanvasHit& end)
{
    const std::vector<render::Point> linePixels =
        edit::makeLinePixels(render::Point{start.x, start.y}, render::Point{end.x, end.y});
    pixels.insert(pixels.end(), linePixels.begin(), linePixels.end());
    return pixels;
}

// The area a flood fill of a mask (dynamic zones, background mask) covers: the pixels
// connected to the clicked one that have its color in the frame's colorized picture, or its
// shade when clicked on the original frame. Not the mask's own values, which are mostly all
// alike.
std::vector<render::Point> frameFloodArea(const document::ProjectDocument& document,
                                          std::size_t frameIndex,
                                          const render::CanvasHit& hit)
{
    if (hit.region == render::CanvasRegion::OriginalFrame) {
        const document::IndexedFrame& original = document.originalFrame(frameIndex);
        return edit::floodFillMatching(
            original.pixels, original.size, render::Point{hit.x, hit.y},
            original.pixels[static_cast<std::size_t>(hit.y) * original.size.width + hit.x]);
    }
    const document::Rgb565Frame& frame = document.colorizedFrame(frameIndex, hit.resolution);
    return edit::floodFillMatching(frame.pixels, frame.size, render::Point{hit.x, hit.y},
                                   document.colorizedPixel(frameIndex, hit.resolution, hit.x,
                                                           hit.y));
}

// The area a flood fill of the dynamic zones covers (issue #78). Clicked into a zone, the
// zone's own area: the pixels of its set connected to the clicked one, so one of two separate
// boxes of a set is refilled alone. Clicked outside the zones, the pixels connected to it that
// have its color (on the original: its shade) and belong to no zone: a fill never runs over
// another zone. The other tools paint over zones as before.
std::vector<render::Point> dynamicFloodArea(const document::ProjectDocument& document,
                                            std::size_t frameIndex,
                                            const render::CanvasHit& hit)
{
    const std::optional<document::FrameDynamicData>& dynamicData =
        document.dynamicData(frameIndex);
    const bool onOriginal = hit.region == render::CanvasRegion::OriginalFrame;
    const render::Size planeSize =
        onOriginal ? document.originalFrame(frameIndex).size
                   : document.colorizedFrame(frameIndex, hit.resolution).size;
    if (!dynamicData) {
        return frameFloodArea(document, frameIndex, hit);
    }
    const document::IndexedFrame& mask =
        hit.resolution == render::Resolution::Hd ? dynamicData->maskHd : dynamicData->maskSd;
    if (mask.size != planeSize) {
        return frameFloodArea(document, frameIndex, hit);
    }
    const render::Point seed{hit.x, hit.y};
    const auto index = [&mask](render::Point point) {
        return static_cast<std::size_t>(point.y) * static_cast<std::size_t>(mask.size.width) +
               static_cast<std::size_t>(point.x);
    };
    const uint8_t seedSet = mask.pixels[index(seed)];
    if (seedSet != 255) {
        return edit::floodFillMatching(mask.pixels, mask.size, seed, seedSet);
    }
    if (onOriginal) {
        const document::IndexedFrame& original = document.originalFrame(frameIndex);
        const uint8_t shade = original.pixels[index(seed)];
        return edit::floodFillRegion(mask.size, seed, [&](render::Point point) {
            return mask.pixels[index(point)] == 255 && original.pixels[index(point)] == shade;
        });
    }
    const document::Rgb565Frame& frame = document.colorizedFrame(frameIndex, hit.resolution);
    const uint16_t color = frame.pixels[index(seed)];
    return edit::floodFillRegion(mask.size, seed, [&](render::Point point) {
        return mask.pixels[index(point)] == 255 && frame.pixels[index(point)] == color;
    });
}

}  // namespace

CanvasEditController::CanvasEditController(CanvasEditOutputs outputs)
    : m_outputs(std::move(outputs))
{
}

void CanvasEditController::colorizedPressed(const CanvasEditContext& context,
                                            const render::CanvasHit& hit,
                                            bool erase)
{
    if (context.tool == DrawingTool::Point && !isSelectionDirectionModeActive()) {
        beginFreehandStroke(context, hit, erase);
        return;
    }
    colorizedPixelClicked(context, hit, erase);
}

void CanvasEditController::originalPressed(const CanvasEditContext& context,
                                           const render::CanvasHit& hit,
                                           bool erase)
{
    if (context.tool == DrawingTool::Point && !isSelectionDirectionModeActive()) {
        beginFreehandStroke(context, hit, erase);
        return;
    }
    originalPixelClicked(context, hit, erase);
}

void CanvasEditController::beginFreehandStroke(const CanvasEditContext& context,
                                               const render::CanvasHit& hit,
                                               bool erase)
{
    m_freehandStroke = FreehandStroke{{render::Point{hit.x, hit.y}},
                                      render::Point{hit.x, hit.y}};
    strokePreviewed(context, hit, hit, erase);
}

void CanvasEditController::colorizedPixelClicked(const CanvasEditContext& context,
                                                 const render::CanvasHit& hit,
                                                 bool erase)
{
    const DrawingTool tool = context.tool;
    if (tool != DrawingTool::Selection && isSelectionDirectionModeActive()) {
        showSelection();
        return;
    }
    if (tool == DrawingTool::PaletteGradient) {
        if (context.gradientDirection == PaletteGradientDirection::Free &&
            isFreeGradientPending()) {
            showPendingFreeGradient(context);
        }
        return;
    }
    const render::Point point{hit.x, hit.y};
    switch (context.layer) {
        case CanvasEditLayer::ComparisonMask:
            return;
        case CanvasEditLayer::BackgroundMask:
            if (tool == DrawingTool::FloodFill) {
                floodFillBackgroundMask(context, hit, erase);
            } else if (tool == DrawingTool::Point && context.document) {
                commitFrameMaskPixels(context,
                                      edit::EditKind::BackgroundMask,
                                      hit.resolution,
                                      {point},
                                      erase ? uint8_t{0} : uint8_t{1},
                                      erase ? tr("Erased background mask pixel")
                                            : tr("Painted background mask pixel"));
            }
            return;
        case CanvasEditLayer::DynamicMask:
            if (tool == DrawingTool::ColorPicker) {
                pickDynamicSet(context, hit);
            } else if (tool == DrawingTool::FloodFill) {
                floodFillDynamicMask(context, hit, erase);
            } else if (tool == DrawingTool::Point && context.document) {
                commitFrameMaskPixels(context,
                                      edit::EditKind::DynamicMask,
                                      hit.resolution,
                                      {point},
                                      erase ? uint8_t{255} : context.dynamicSet,
                                      erase ? tr("Erased dynamic mask pixel")
                                            : tr("Painted dynamic mask pixel"));
            }
            return;
        case CanvasEditLayer::BackgroundImage:
            if (tool == DrawingTool::ColorPicker) {
                pickBackgroundImageColor(context, hit, erase);
            } else if (tool == DrawingTool::FloodFill) {
                floodFillBackgroundImage(context, hit);
            } else if (tool == DrawingTool::Point && context.document) {
                commitBackgroundImagePixels(context,
                                            hit.resolution,
                                            {point},
                                            tr("Painted background pixel at %1,%2")
                                                .arg(hit.x)
                                                .arg(hit.y));
            }
            return;
        case CanvasEditLayer::FramePixels:
            break;
    }
    if (tool == DrawingTool::ColorPicker) {
        pickFrameColor(context, hit, erase);
    } else if (tool == DrawingTool::FloodFill) {
        floodFillFrame(context, hit, erase);
    } else if (tool == DrawingTool::Point) {
        commitFramePixels(context,
                          hit.resolution,
                          {point},
                          erase ? tr("Restored the original color at %1,%2").arg(hit.x).arg(hit.y)
                                : tr("Painted pixel at %1,%2").arg(hit.x).arg(hit.y),
                          erase);
    }
}

void CanvasEditController::originalPixelClicked(const CanvasEditContext& context,
                                                const render::CanvasHit& hit,
                                                bool erase)
{
    if (context.spriteCaptureSelection) {
        if (context.tool != DrawingTool::Point ||
            !isOnOriginal(projectGeometry(context), hit)) {
            return;
        }
        paintCaptureSelection(context, {render::Point{hit.x, hit.y}}, erase);
        return;
    }
    // Dynamic zones and the background mask are on the original's plane too: they are
    // painted, filled (and dynamic sets picked) on the original as on the colorized picture.
    if (context.layer == CanvasEditLayer::DynamicMask ||
        context.layer == CanvasEditLayer::BackgroundMask) {
        if (isOnOriginal(projectGeometry(context), hit) &&
            (context.layer != CanvasEditLayer::DynamicMask || context.dynamicZonesOnOriginal)) {
            colorizedPixelClicked(context, hit, erase);
        }
        return;
    }
    paintComparisonMaskPixel(context, hit, erase);
}

void CanvasEditController::pointerMoved(const CanvasEditContext& context,
                                        std::optional<render::CanvasHit> hit,
                                        bool erase)
{
    switch (context.tool) {
        case DrawingTool::FloodFill:
        case DrawingTool::ColorPicker:
        case DrawingTool::PaletteGradient:
            hit.reset();
            break;
        default:
            break;
    }
    if (!hit || isSelectionDirectionModeActive() || isFreeGradientPending()) {
        if (m_pointerPreviewShown) {
            m_pointerPreviewShown = false;
            clearPreview();
        }
        return;
    }
    // The pixel under the mouse is where a click (or a stroke) starts: a line of one pixel
    // previews it as every tool's stroke preview would, on the frame and layer it paints.
    CanvasEditContext onePixel = context;
    onePixel.tool = DrawingTool::Line;
    clearPreview();
    strokePreviewed(onePixel, *hit, *hit, erase);
    m_pointerPreviewShown = true;
}

void CanvasEditController::strokePreviewed(const CanvasEditContext& context,
                                           const render::CanvasHit& start,
                                           const render::CanvasHit& end,
                                           bool erase)
{
    const DrawingTool tool = context.tool;
    if ((tool == DrawingTool::Point && !m_freehandStroke) || tool == DrawingTool::FloodFill ||
        start.region != end.region || start.resolution != end.resolution) {
        return;
    }
    const bool onColorized = start.region == render::CanvasRegion::ColorizedFrame;
    const bool onOriginal = start.region == render::CanvasRegion::OriginalFrame;
    const render::ProjectGeometry geometry = projectGeometry(context);
    const QColor eraseColor(0, 0, 0, 150);
    if (tool == DrawingTool::Selection) {
        if (onColorized) {
            showPreview(render::CanvasRegion::ColorizedFrame,
                        start.resolution,
                        strokePixels(context, start, end),
                        QColor(0, 220, 180, 130));
        }
        return;
    }
    if (isSelectionDirectionModeActive()) {
        previewSelectionDirection(start, end);
        return;
    }
    if (context.spriteCaptureSelection && !onColorized) {
        if (isOnOriginal(geometry, start)) {
            showPreview(render::CanvasRegion::OriginalFrame,
                        geometry.nativePlane(),
                        strokePixels(context, start, end),
                        erase ? eraseColor : QColor(255, 0, 255, 150));
        }
        return;
    }
    switch (context.layer) {
        case CanvasEditLayer::ComparisonMask:
            if (onOriginal) {
                showPreview(render::CanvasRegion::OriginalFrame,
                            geometry.nativePlane(),
                            strokePixels(context, start, end),
                            erase ? eraseColor : comparisonMaskColor(150));
            }
            return;
        case CanvasEditLayer::DynamicMask:
            if (onColorized || (context.dynamicZonesOnOriginal && isOnOriginal(geometry, start))) {
                showPreview(start.region,
                            start.resolution,
                            strokePixels(context, start, end),
                            erase ? eraseColor : QColor(0, 180, 255, 150));
            }
            return;
        case CanvasEditLayer::BackgroundMask:
            if (onColorized || isOnOriginal(geometry, start)) {
                showPreview(start.region,
                            start.resolution,
                            strokePixels(context, start, end),
                            erase ? eraseColor : QColor(255, 200, 0, 150));
            }
            return;
        case CanvasEditLayer::BackgroundImage:
        case CanvasEditLayer::FramePixels:
            break;
    }
    if (drawsSpriteBounds(context, geometry, start)) {
        render::Point min;
        render::Point max;
        showPreview(render::CanvasRegion::OriginalFrame,
                    geometry.nativePlane(),
                    filledBox(strokePixels(context, start, end), min, max),
                    QColor(255, 140, 0, 120));
        return;
    }
    if (!onColorized) {
        return;
    }
    if (gradientFillsSelection(context, start)) {
        // The drag that fills the selection: its line, or the circle or ellipse it reaches.
        const edit::PaletteGradient gradient = dragGradient(context, start, end);
        showPreview(render::CanvasRegion::ColorizedFrame,
                    start.resolution,
                    gradient.pattern == edit::PaletteGradientPattern::Linear
                        ? edit::makeLinePixels(gradient.directionStart, gradient.directionEnd)
                        : edit::makeEllipsePixels(gradient.shapeStart, gradient.shapeEnd),
                    translucentDrawColor(context, 170));
        return;
    }
    if (tool == DrawingTool::PaletteGradient &&
        context.gradientDirection == PaletteGradientDirection::Free && isFreeGradientPending()) {
        previewFreeGradientDirection(context, start, end);
        return;
    }
    // With Shift the frame's pixels get their original color back: shown in amber.
    showPreview(render::CanvasRegion::ColorizedFrame,
                start.resolution,
                strokePixels(context, start, end),
                erase && context.layer == CanvasEditLayer::FramePixels
                    ? QColor(255, 190, 40, 150)
                    : translucentDrawColor(context, 150));
}

void CanvasEditController::strokeFinished(const CanvasEditContext& context,
                                          const render::CanvasHit& start,
                                          const render::CanvasHit& end,
                                          bool erase)
{
    const auto strokeDone = qScopeGuard([this]() { m_freehandStroke.reset(); });
    const DrawingTool tool = context.tool;
    if ((tool == DrawingTool::Point && !m_freehandStroke) || tool == DrawingTool::FloodFill ||
        start.region != end.region || start.resolution != end.resolution) {
        return;
    }
    if (tool == DrawingTool::Point && strokePixels(context, start, end).size() <= 1 &&
        start.x == end.x && start.y == end.y) {
        // A click, which paints as it always did.
        if (start.region == render::CanvasRegion::OriginalFrame) {
            originalPixelClicked(context, start, erase);
        } else {
            colorizedPixelClicked(context, start, erase);
        }
        return;
    }

    const QString statusText = strokeStatusText(tool);
    if (tool != DrawingTool::Selection && isSelectionDirectionModeActive()) {
        setSelectionDirection(start, end);
        return;
    }

    const bool onColorized = start.region == render::CanvasRegion::ColorizedFrame;
    if (tool == DrawingTool::Selection) {
        // Selects in every edit mode, as its preview shows; it never paints a mask.
        if (onColorized) {
            setSelectionFromStroke(context, start, end);
        }
        return;
    }
    if (context.spriteCaptureSelection && !onColorized) {
        if (!isOnOriginal(projectGeometry(context), start)) {
            return;
        }
        paintCaptureSelection(context, strokePixels(context, start, end), erase);
        return;
    }
    const QString rgbOnly = tr("Palette gradients edit RGB pixels only");
    switch (context.layer) {
        case CanvasEditLayer::ComparisonMask:
            if (start.region != render::CanvasRegion::OriginalFrame) {
                return;
            }
            if (tool == DrawingTool::PaletteGradient) {
                showStatus(rgbOnly, kStatusMs);
                return;
            }
            commitComparisonMaskPixels(
                context,
                strokePixels(context, start, end),
                erase ? uint8_t{0} : uint8_t{1},
                shapeStatusText(tool,
                                erase ? tr("Erased comparison mask %1")
                                      : tr("Painted comparison mask %1")));
            return;
        case CanvasEditLayer::DynamicMask:
            if (!onColorized && (!context.dynamicZonesOnOriginal ||
                                 !isOnOriginal(projectGeometry(context), start))) {
                return;
            }
            if (tool == DrawingTool::PaletteGradient) {
                showStatus(rgbOnly, kStatusMs);
                return;
            }
            commitFrameMaskPixels(
                context,
                edit::EditKind::DynamicMask,
                start.resolution,
                strokePixels(context, start, end),
                erase ? uint8_t{255} : context.dynamicSet,
                shapeStatusText(tool,
                                erase ? tr("Erased dynamic mask %1")
                                      : tr("Painted dynamic mask %1")));
            return;
        case CanvasEditLayer::BackgroundMask:
            if (!onColorized && !isOnOriginal(projectGeometry(context), start)) {
                return;
            }
            if (tool == DrawingTool::PaletteGradient) {
                showStatus(rgbOnly, kStatusMs);
                return;
            }
            commitFrameMaskPixels(
                context,
                edit::EditKind::BackgroundMask,
                start.resolution,
                strokePixels(context, start, end),
                erase ? uint8_t{0} : uint8_t{1},
                shapeStatusText(tool,
                                erase ? tr("Erased background mask %1")
                                      : tr("Painted background mask %1")));
            return;
        case CanvasEditLayer::BackgroundImage:
        case CanvasEditLayer::FramePixels:
            break;
    }

    if (drawsSpriteBounds(context, projectGeometry(context), start)) {
        // A click draws no bounds: only a dragged rectangle replaces them.
        if (start.x == end.x && start.y == end.y) {
            return;
        }
        render::Point min;
        render::Point max;
        if (!filledBox(strokePixels(context, start, end), min, max).empty() &&
            m_outputs.spriteBoundsDrawn) {
            m_outputs.spriteBoundsDrawn(min, max);
        }
        return;
    }
    if (!onColorized) {
        return;
    }
    const bool onBackground = context.layer == CanvasEditLayer::BackgroundImage;
    if (tool != DrawingTool::PaletteGradient) {
        if (onBackground) {
            commitBackgroundImagePixels(
                context,
                start.resolution,
                strokePixels(context, start, end),
                shapeStatusText(tool, tr("Painted background %1")));
        } else {
            commitFramePixels(context,
                              start.resolution,
                              strokePixels(context, start, end),
                              erase ? shapeStatusText(tool, tr("Restored the original colors of %1"))
                                    : statusText,
                              erase);
        }
        return;
    }

    if (gradientFillsSelection(context, start)) {
        if (!context.selectedPalette) {
            showStatus(tr("No palette selected"), kStatusMs);
            return;
        }
        cancelFreeGradient();
        fillSelection(context,
                      edit::paletteGradientColorSource(*context.document,
                                                       *context.selectedPalette,
                                                       dragGradient(context, start, end)),
                      tr("Filled the selection with a gradient"));
        return;
    }
    auto [shapeStart, shapeEnd] = shapeCorners(context, start, end);
    const bool isFree = context.gradientDirection == PaletteGradientDirection::Free;
    if (isFree) {
        if (!isFreeGradientPending()) {
            beginFreeGradient(context, start, end);
            return;
        }
        const PendingFreeGradient& pending = *m_pendingFreeGradient;
        const bool sameTarget =
            onBackground ? pending.target == PaintTarget::Background &&
                               pending.backgroundIndex == context.selectedBackground
                         : pending.target == PaintTarget::Frame;
        if (!sameTarget || pending.shapeStart.region != start.region ||
            pending.shapeStart.resolution != start.resolution) {
            cancelFreeGradient();
            showStatus(tr("Free gradient selection cancelled"), kStatusMs);
            return;
        }
        shapeStart = pending.shapeStart;
        shapeEnd = pending.shapeEnd;
    }
    if (onBackground) {
        commitBackgroundImageGradient(context,
                                      shapeStart.resolution,
                                      shapeStart,
                                      shapeEnd,
                                      start,
                                      end,
                                      statusText);
    } else {
        commitFrameGradient(context,
                            shapeStart.resolution,
                            shapeStart,
                            shapeEnd,
                            start,
                            end,
                            statusText);
    }
    if (isFree) {
        cancelFreeGradient();
    }
}

void CanvasEditController::pickDynamicSet(const CanvasEditContext& context,
                                          const render::CanvasHit& hit)
{
    if (!context.document || !context.currentFrame ||
        !isDynamicPlane(context, hit.resolution)) {
        return;
    }
    try {
        const uint8_t dynamicSet = context.document->dynamicMaskPixel(*context.currentFrame,
                                                                      hit.resolution,
                                                                      hit.x,
                                                                      hit.y);
        if (dynamicSet == 255 || dynamicSet >= document::kMaxDynamicSetsPerFrame) {
            showStatus(tr("No dynamic set at %1,%2").arg(hit.x).arg(hit.y),
                       kStatusMs);
            return;
        }
        if (m_outputs.pickDynamicSet) {
            m_outputs.pickDynamicSet(dynamicSet);
        }
        showStatus(tr("Picked dynamic set %1 at %2,%3")
                       .arg(static_cast<int>(dynamicSet))
                       .arg(hit.x)
                       .arg(hit.y),
                   kStatusMs);
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::pickFrameColor(const CanvasEditContext& context,
                                          const render::CanvasHit& hit,
                                          bool selectEditColorSlot)
{
    if (!context.document || !context.currentFrame) {
        return;
    }
    try {
        const uint16_t color = context.document->colorizedPixel(*context.currentFrame,
                                                                hit.resolution,
                                                                hit.x,
                                                                hit.y);
        pickedColor(color,
                    selectEditColorSlot,
                    tr("Picked color 0x%1").arg(color, 4, 16, QLatin1Char('0')));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::pickedColor(uint16_t color,
                                       bool selectEditColorSlot,
                                       const QString& statusText)
{
    if (selectEditColorSlot) {
        // The owner says in the status line which slot it selected, if any.
        if (m_outputs.pickEditColorSlot) {
            m_outputs.pickEditColorSlot(color);
        }
        return;
    }
    if (m_outputs.pickColor) {
        m_outputs.pickColor(color);
    }
    showStatus(statusText, kStatusMs);
}

void CanvasEditController::floodFillFrame(const CanvasEditContext& context,
                                          const render::CanvasHit& hit,
                                          bool restore)
{
    if (!context.document || !context.currentFrame) {
        return;
    }
    const std::size_t frameIndex = *context.currentFrame;
    try {
        const document::Rgb565Frame& frame =
            context.document->colorizedFrame(frameIndex, hit.resolution);
        const uint16_t targetColor =
            context.document->colorizedPixel(frameIndex, hit.resolution, hit.x, hit.y);
        if (!restore && targetColor == context.drawColor &&
            context.drawColorMode == edit::DrawColorMode::SingleColor) {
            return;
        }
        // The region does not depend on the color mode: the pixels of the current frame
        // connected to the clicked one that have its color, as in the Win32 editor, whose
        // drawfill ignores the mode too. Color set replace then colors each selected
        // frame's pixels of that region by their own original shades.
        commitFramePixels(context,
                          hit.resolution,
                          edit::floodFillMatching(frame.pixels,
                                                  frame.size,
                                                  render::Point{hit.x, hit.y},
                                                  targetColor),
                          restore ? tr("Restored the original colors of the area")
                                  : tr("Flood filled area"),
                          restore);
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::pickBackgroundImageColor(const CanvasEditContext& context,
                                                    const render::CanvasHit& hit,
                                                    bool selectEditColorSlot)
{
    if (!context.document || !context.selectedBackground) {
        return;
    }
    try {
        const uint16_t color = context.document->backgroundPixel(*context.selectedBackground,
                                                                 hit.resolution,
                                                                 hit.x,
                                                                 hit.y);
        pickedColor(
            color,
            selectEditColorSlot,
            tr("Picked background color 0x%1").arg(color, 4, 16, QLatin1Char('0')));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::floodFillBackgroundImage(const CanvasEditContext& context,
                                                    const render::CanvasHit& hit)
{
    if (!context.document || !context.selectedBackground) {
        return;
    }
    const std::size_t backgroundIndex = *context.selectedBackground;
    try {
        const document::Rgb565Frame& frame =
            context.document->backgroundFrame(backgroundIndex, hit.resolution);
        const uint16_t targetColor =
            context.document->backgroundPixel(backgroundIndex, hit.resolution, hit.x, hit.y);
        if (targetColor == context.drawColor &&
            context.drawColorMode == edit::DrawColorMode::SingleColor) {
            return;
        }
        commitBackgroundImagePixels(context,
                                    hit.resolution,
                                    edit::floodFillMatching(frame.pixels,
                                                            frame.size,
                                                            render::Point{hit.x, hit.y},
                                                            targetColor),
                                    tr("Flood filled background"));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::paintComparisonMaskPixel(const CanvasEditContext& context,
                                                    const render::CanvasHit& hit,
                                                    bool erase)
{
    if (!context.document || context.layer != CanvasEditLayer::ComparisonMask) {
        return;
    }
    if (context.tool == DrawingTool::FloodFill) {
        floodFillComparisonMask(context, hit, erase);
        return;
    }
    if (context.tool != DrawingTool::Point) {
        return;
    }
    commitComparisonMaskPixels(context,
                               {render::Point{hit.x, hit.y}},
                               erase ? uint8_t{0} : uint8_t{1},
                               erase ? tr("Erased comparison mask pixel")
                                     : tr("Painted comparison mask pixel"));
}

void CanvasEditController::floodFillComparisonMask(const CanvasEditContext& context,
                                                   const render::CanvasHit& hit,
                                                   bool erase)
{
    const document::ProjectDocument& document = *context.document;
    std::optional<std::size_t> maskIndex;
    if (context.currentFrame) {
        const uint8_t maskId = document.comparisonMaskId(*context.currentFrame);
        if (maskId < document.comparisonMaskCount()) {
            maskIndex = static_cast<std::size_t>(maskId);
        }
    }
    if (!maskIndex) {
        showStatus(tr("No comparison mask assigned"), kStatusMs);
        return;
    }

    try {
        const document::IndexedFrame& mask = document.comparisonMask(*maskIndex);
        const uint8_t targetValue = document.comparisonMaskPixel(*maskIndex, hit.x, hit.y);
        const uint8_t newValue = erase ? uint8_t{0} : uint8_t{1};
        if (targetValue == newValue) {
            return;
        }
        commitComparisonMaskPixels(context,
                                   edit::floodFillMatching(mask.pixels,
                                                           mask.size,
                                                           render::Point{hit.x, hit.y},
                                                           targetValue),
                                   newValue,
                                   erase ? tr("Flood erased comparison mask")
                                         : tr("Flood filled comparison mask"));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::floodFillDynamicMask(const CanvasEditContext& context,
                                                const render::CanvasHit& hit,
                                                bool erase)
{
    if (!context.document || !context.currentFrame) {
        return;
    }
    const document::ProjectDocument& document = *context.document;
    const std::size_t frameIndex = *context.currentFrame;
    if (!isDynamicPlane(context, hit.resolution)) {
        return;
    }
    try {
        const uint8_t newValue = erase ? uint8_t{255} : context.dynamicSet;
        commitFrameMaskPixels(context,
                              edit::EditKind::DynamicMask,
                              hit.resolution,
                              dynamicFloodArea(document, frameIndex, hit),
                              newValue,
                              erase ? tr("Flood erased dynamic mask")
                                    : tr("Flood filled dynamic mask"));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::floodFillBackgroundMask(const CanvasEditContext& context,
                                                   const render::CanvasHit& hit,
                                                   bool erase)
{
    if (!context.document || !context.currentFrame) {
        return;
    }
    const document::ProjectDocument& document = *context.document;
    const std::size_t frameIndex = *context.currentFrame;
    try {
        const uint8_t newValue = erase ? uint8_t{0} : uint8_t{1};
        const std::optional<document::FrameBackgroundData>& backgroundData =
            document.backgroundData(frameIndex);
        if (!backgroundData || !document.hasBackgroundSource(frameIndex)) {
            showStatus(tr("No background assigned"), kStatusMs);
            return;
        }
        commitFrameMaskPixels(context,
                              edit::EditKind::BackgroundMask,
                              hit.resolution,
                              frameFloodArea(document, frameIndex, hit),
                              newValue,
                              erase ? tr("Flood erased background mask")
                                    : tr("Flood filled background mask"));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::paintCaptureSelection(const CanvasEditContext& context,
                                                 const std::vector<render::Point>& pixels,
                                                 bool erase)
{
    if (!context.document || !context.currentFrame || pixels.empty()) {
        return;
    }
    const render::ProjectGeometry& geometry = context.document->geometry();
    if (geometry != m_captureGeometry) {
        m_captureSelection = edit::FramePixelSelection(geometry.romFrameSize());
        m_captureGeometry = geometry;
    }
    if (!m_captureSelection.paint(*context.currentFrame, pixels, erase)) {
        return;
    }
    showCaptureSelection(context.currentFrame);
    if (m_outputs.captureSelectionChanged) {
        m_outputs.captureSelectionChanged();
    }
}

bool CanvasEditController::isFreeGradientPending() const
{
    return m_pendingFreeGradient.has_value();
}

void CanvasEditController::cancelFreeGradient()
{
    m_pendingFreeGradient.reset();
    clearPreview();
}

void CanvasEditController::beginFreeGradient(const CanvasEditContext& context,
                                             const render::CanvasHit& start,
                                             const render::CanvasHit& end)
{
    const auto [shapeStart, shapeEnd] = shapeCorners(context, start, end);
    m_pendingFreeGradient =
        PendingFreeGradient{shapeStart, shapeEnd, context.paintTarget, context.selectedBackground};
    showPendingFreeGradient(context);
    showStatus(tr("Draw gradient direction line"), kStatusMs);
}

void CanvasEditController::previewFreeGradientDirection(const CanvasEditContext& context,
                                                        const render::CanvasHit& start,
                                                        const render::CanvasHit& end)
{
    if (!m_pendingFreeGradient) {
        return;
    }
    const PendingFreeGradient& pending = *m_pendingFreeGradient;
    showPreview(pending.shapeStart.region,
                pending.shapeStart.resolution,
                withLine(strokePixels(context, pending.shapeStart, pending.shapeEnd, false), start,
                         end),
                translucentDrawColor(context, 145));
}

void CanvasEditController::showPendingFreeGradient(const CanvasEditContext& context)
{
    if (!m_pendingFreeGradient) {
        return;
    }
    const PendingFreeGradient& pending = *m_pendingFreeGradient;
    showPreview(pending.shapeStart.region,
                pending.shapeStart.resolution,
                strokePixels(context, pending.shapeStart, pending.shapeEnd, false),
                translucentDrawColor(context, 120));
}

bool CanvasEditController::hasSelection() const
{
    return m_selection.has_value();
}

bool CanvasEditController::isSelectionDirectionMode() const
{
    return m_selectionDirectionMode;
}

bool CanvasEditController::isSelectionDirectionModeActive() const
{
    return m_selectionDirectionMode && m_selection.has_value();
}

void CanvasEditController::setSelectionFromStroke(const CanvasEditContext& context,
                                                  const render::CanvasHit& start,
                                                  const render::CanvasHit& end)
{
    m_selectionDirectionMode = false;
    selectionDirectionModeChanged();
    if (start.region != render::CanvasRegion::ColorizedFrame ||
        start.resolution != end.resolution) {
        return;
    }
    edit::PlaneSelection pixels(start.resolution,
                                projectGeometry(context).planeSize(start.resolution));
    pixels.add(strokePixels(context, start, end));
    if (pixels.isEmpty()) {
        clearSelection(context);
        return;
    }
    m_selection = Selection{
        start,
        end,
        context.paintTarget,
        context.selectedBackground,
        std::move(pixels),
        std::nullopt,
        std::nullopt,
    };
    showSelection();
    selectionChanged();
    showStatus(tr("Selected canvas area"), kShortStatusMs);
}

void CanvasEditController::toggleSelectionDirectionMode()
{
    if (!m_selection) {
        m_selectionDirectionMode = false;
        selectionDirectionModeChanged();
        selectionChanged();
        return;
    }
    m_selectionDirectionMode = !m_selectionDirectionMode;
    selectionDirectionModeChanged();
    if (m_selectionDirectionMode) {
        cancelFreeGradient();
        showStatus(tr("Draw selection gradient direction line"), kStatusMs);
    } else {
        showSelection();
    }
}

void CanvasEditController::leaveSelectionDirectionMode()
{
    m_selectionDirectionMode = false;
}

void CanvasEditController::clearSelection(const CanvasEditContext& context)
{
    m_selection.reset();
    m_selectionDirectionMode = false;
    selectionDirectionModeChanged();
    // The overlay is shared: while the capture selection is painted it shows that again.
    if (context.spriteCaptureSelection) {
        showCaptureSelection(context.currentFrame);
    } else {
        clearSelectionOverlay();
    }
    selectionChanged();
}

void CanvasEditController::showSelection()
{
    if (!m_selection) {
        return;
    }
    std::vector<render::Point> pixels = m_selection->pixels.pixels();
    if (m_selection->gradientStart && m_selection->gradientEnd) {
        pixels =
            withLine(std::move(pixels), *m_selection->gradientStart, *m_selection->gradientEnd);
    }
    showSelectionOverlay(m_selection->shapeStart.region,
                         m_selection->shapeStart.resolution,
                         std::move(pixels),
                         QColor(0, 220, 180, 95));
}

void CanvasEditController::setSelectionDirection(const render::CanvasHit& start,
                                                 const render::CanvasHit& end)
{
    if (!m_selection || start.region != m_selection->shapeStart.region ||
        end.region != m_selection->shapeStart.region ||
        start.resolution != m_selection->shapeStart.resolution ||
        end.resolution != m_selection->shapeStart.resolution) {
        return;
    }
    m_selection->gradientStart = start;
    m_selection->gradientEnd = end;
    m_selectionDirectionMode = false;
    selectionDirectionModeChanged();
    showSelection();
    showStatus(tr("Set selection gradient direction"), kShortStatusMs);
}

void CanvasEditController::previewSelectionDirection(const render::CanvasHit& start,
                                                     const render::CanvasHit& end)
{
    if (!m_selection || start.region != m_selection->shapeStart.region ||
        start.resolution != m_selection->shapeStart.resolution ||
        end.region != m_selection->shapeStart.region ||
        end.resolution != m_selection->shapeStart.resolution) {
        return;
    }
    showSelectionOverlay(m_selection->shapeStart.region,
                         m_selection->shapeStart.resolution,
                         withLine(m_selection->pixels.pixels(), start, end),
                         QColor(0, 220, 180, 120));
}

void CanvasEditController::fillSelectionWithPaletteGradient(const CanvasEditContext& context)
{
    if (!context.document || !m_selection || m_selection->pixels.isEmpty()) {
        showStatus(tr("No canvas selection"), kStatusMs);
        return;
    }
    if (context.gradientDirection == PaletteGradientDirection::Free &&
        (!m_selection->gradientStart || !m_selection->gradientEnd)) {
        showStatus(tr("Set a selection direction line first"), kLongStatusMs);
        return;
    }
    if (!context.selectedPalette) {
        showStatus(tr("No palette selected"), kStatusMs);
        return;
    }
    if (m_selection->target == PaintTarget::Background &&
        m_selection->backgroundIndex != context.selectedBackground) {
        clearSelection(context);
        showStatus(tr("Canvas selection cleared"), kStatusMs);
        return;
    }

    const render::CanvasHit shapeStart = m_selection->shapeStart;
    const render::CanvasHit shapeEnd = m_selection->shapeEnd;
    fillSelection(context,
                  gradientColorSource(context,
                                      *context.selectedPalette,
                                      shapeStart,
                                      shapeEnd,
                                      m_selection->gradientStart.value_or(shapeStart),
                                      m_selection->gradientEnd.value_or(shapeEnd)),
                  tr("Filled selection gradient"));
}

void CanvasEditController::fillSelection(const CanvasEditContext& context,
                                         const edit::PixelColorSource& colors,
                                         const QString& statusText)
{
    const document::ProjectDocument& document = *context.document;
    const render::Resolution plane = m_selection->pixels.plane();
    try {
        if (m_selection->target == PaintTarget::Background) {
            if (!context.selectedBackground) {
                return;
            }
            const edit::EditLayer layer{edit::EditKind::BackgroundImage,
                                        *context.selectedBackground,
                                        plane};
            if (!commitPixelChanges(layer,
                                    edit::makePixelChanges(document,
                                                           layer,
                                                           m_selection->pixels.pixels(),
                                                           colors))) {
                return;
            }
        } else {
            const std::vector<render::Point> pixels = m_selection->pixels.pixels();
            bool changed = false;
            for (std::size_t frameIndex : context.selectedFrames) {
                if (plane == render::Resolution::Hd && !document.hasHdFrame(frameIndex)) {
                    continue;
                }
                const edit::EditLayer layer{edit::EditKind::FramePixels, frameIndex, plane};
                if (commitPixelChanges(layer,
                                       edit::makePixelChanges(document, layer, pixels, colors))) {
                    changed = true;
                }
            }
            if (!changed) {
                return;
            }
        }
        commitsFinished();
        showStatus(statusText, kStatusMs);
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

bool CanvasEditController::gradientFillsSelection(const CanvasEditContext& context,
                                                  const render::CanvasHit& start) const
{
    if (context.tool != DrawingTool::PaletteGradient || !m_selection ||
        m_selection->pixels.isEmpty() || m_selection->pixels.plane() != start.resolution ||
        start.region != render::CanvasRegion::ColorizedFrame) {
        return false;
    }
    if (context.layer == CanvasEditLayer::BackgroundImage) {
        return m_selection->target == PaintTarget::Background &&
               m_selection->backgroundIndex == context.selectedBackground;
    }
    return context.layer == CanvasEditLayer::FramePixels &&
           m_selection->target == PaintTarget::Frame;
}

edit::PaletteGradient CanvasEditController::dragGradient(const CanvasEditContext& context,
                                                         const render::CanvasHit& start,
                                                         const render::CanvasHit& end) const
{
    const std::pair<int, int> endpoints =
        context.gradientEndpoints ? context.gradientEndpoints() : std::pair<int, int>{0, 0};
    const render::Point from{start.x, start.y};
    const render::Point to{end.x, end.y};
    edit::PaletteGradient gradient;
    gradient.pattern = context.gradientPattern;
    gradient.startColorIndex = endpoints.first;
    gradient.endColorIndex = endpoints.second;
    if (gradient.pattern == edit::PaletteGradientPattern::Linear) {
        gradient.direction = PaletteGradientDirection::Free;
        gradient.shapeStart = gradient.directionStart = from;
        gradient.shapeEnd = gradient.directionEnd = to;
        return gradient;
    }
    // Around the drag's start, as far out as the drag reaches.
    int radiusX = std::abs(to.x - from.x);
    int radiusY = std::abs(to.y - from.y);
    if (gradient.pattern == edit::PaletteGradientPattern::Circle) {
        radiusX = radiusY =
            static_cast<int>(std::lround(std::hypot(static_cast<double>(radiusX),
                                                    static_cast<double>(radiusY))));
    }
    gradient.shapeStart = {from.x - radiusX, from.y - radiusY};
    gradient.shapeEnd = {from.x + radiusX, from.y + radiusY};
    gradient.direction = context.gradientDirection == PaletteGradientDirection::EdgeToCenter
                             ? PaletteGradientDirection::EdgeToCenter
                             : PaletteGradientDirection::CenterToEdge;
    return gradient;
}

const edit::PlaneSelection* CanvasEditController::selection() const
{
    return m_selection && !m_selection->pixels.isEmpty() ? &m_selection->pixels : nullptr;
}

bool CanvasEditController::canEditSelection(const CanvasEditContext& context)
{
    return context.document != nullptr;
}

bool CanvasEditController::pressEditsSelection(const CanvasEditContext& context,
                                               render::CanvasRegion region)
{
    const bool originalIsPainted = context.spriteCaptureSelection ||
                                   context.layer == CanvasEditLayer::ComparisonMask;
    return canEditSelection(context) &&
           (region == render::CanvasRegion::ColorizedFrame || !originalIsPainted);
}

bool CanvasEditController::selectsOnBackground(const CanvasEditContext& context)
{
    return context.layer == CanvasEditLayer::BackgroundImage ||
           (context.layer == CanvasEditLayer::ComparisonMask &&
            context.paintTarget == PaintTarget::Background && context.selectedBackground);
}

CanvasEditController::Selection CanvasEditController::selectionFor(
    const CanvasEditContext& context,
    render::Resolution plane) const
{
    const bool onBackground = selectsOnBackground(context);
    const PaintTarget target = onBackground ? PaintTarget::Background : PaintTarget::Frame;
    const std::optional<std::size_t> backgroundIndex =
        onBackground ? context.selectedBackground : std::nullopt;
    if (m_selection && m_selection->pixels.plane() == plane && m_selection->target == target &&
        (!onBackground || m_selection->backgroundIndex == backgroundIndex)) {
        return *m_selection;
    }
    const render::CanvasHit corner{render::CanvasRegion::ColorizedFrame, plane, 0, 0};
    return Selection{corner,
                     corner,
                     target,
                     backgroundIndex,
                     edit::PlaneSelection(plane, projectGeometry(context).planeSize(plane)),
                     std::nullopt,
                     std::nullopt};
}

void CanvasEditController::setSelection(const CanvasEditContext& context,
                                        Selection selection,
                                        const QString& status)
{
    m_selectionDirectionMode = false;
    selectionDirectionModeChanged();
    const std::optional<render::Rect> bounds = selection.pixels.bounds();
    if (!bounds) {
        clearSelection(context);
        if (!status.isEmpty()) {
            showStatus(status, kShortStatusMs);
        }
        return;
    }
    const render::Resolution plane = selection.pixels.plane();
    selection.shapeStart = render::CanvasHit{render::CanvasRegion::ColorizedFrame,
                                             plane,
                                             bounds->x,
                                             bounds->y};
    selection.shapeEnd = render::CanvasHit{render::CanvasRegion::ColorizedFrame,
                                           plane,
                                           bounds->x + bounds->width - 1,
                                           bounds->y + bounds->height - 1};
    selection.gradientStart.reset();
    selection.gradientEnd.reset();
    m_selection = std::move(selection);
    showSelection();
    selectionChanged();
    if (!status.isEmpty()) {
        showStatus(tr("%1 (%2 pixels selected)")
                       .arg(status)
                       .arg(static_cast<qulonglong>(m_selection->pixels.count())),
                   kShortStatusMs);
    }
}

const document::Rgb565Frame* CanvasEditController::selectionPicture(
    const CanvasEditContext& context,
    render::Resolution plane) const
{
    if (!context.document) {
        return nullptr;
    }
    const document::ProjectDocument& document = *context.document;
    if (!document.geometry().isEditable(plane)) {
        return nullptr;
    }
    if (selectsOnBackground(context)) {
        if (!context.selectedBackground ||
            *context.selectedBackground >= document.backgroundCount()) {
            return nullptr;
        }
        const document::BackgroundRecord& background =
            document.background(*context.selectedBackground);
        if (plane == render::Resolution::Hd && !background.colorizedHd) {
            return nullptr;
        }
        return &document.backgroundFrame(*context.selectedBackground, plane);
    }
    if (!context.currentFrame ||
        (plane == render::Resolution::Hd && !document.hasHdFrame(*context.currentFrame))) {
        return nullptr;
    }
    return &document.colorizedFrame(*context.currentFrame, plane);
}

void CanvasEditController::editSelectionAtPoint(const CanvasEditContext& context,
                                                const render::CanvasHit& hit,
                                                bool remove,
                                                bool nonBlackOnly)
{
    if (!canEditSelection(context) || hit.region != render::CanvasRegion::ColorizedFrame) {
        return;
    }
    const document::Rgb565Frame* picture = selectionPicture(context, hit.resolution);
    if (!picture) {
        showStatus(tr("Nothing to select on this plane"), kStatusMs);
        return;
    }
    const render::Point point{hit.x, hit.y};
    std::vector<render::Point> pixels;
    if (context.tool == DrawingTool::FloodFill) {
        const uint16_t color = picture->pixels[static_cast<std::size_t>(hit.y) *
                                                   static_cast<std::size_t>(picture->size.width) +
                                               static_cast<std::size_t>(hit.x)];
        pixels = edit::floodFillMatching(picture->pixels, picture->size, point, color);
    } else if (context.tool == DrawingTool::Point) {
        pixels = {point};
        m_freehandStroke = FreehandStroke{pixels, point};
    } else {
        // The other tools select by dragging; their click is the first point of the drag.
        return;
    }
    if (nonBlackOnly && !remove) {
        pixels = edit::nonBlackPixels(*picture, pixels);
    }
    Selection selection = selectionFor(context, hit.resolution);
    if (!selection.pixels.paint(pixels, remove)) {
        return;
    }
    setSelection(context,
                 std::move(selection),
                 remove ? tr("Removed from the selection")
                        : tr("Added to the selection"));
}

void CanvasEditController::previewSelectionStroke(const CanvasEditContext& context,
                                                  const render::CanvasHit& start,
                                                  const render::CanvasHit& end,
                                                  bool remove)
{
    if (!canEditSelection(context) || start.region != render::CanvasRegion::ColorizedFrame ||
        start.region != end.region || start.resolution != end.resolution) {
        return;
    }
    showPreview(render::CanvasRegion::ColorizedFrame,
                start.resolution,
                strokePixels(context, start, end),
                remove ? QColor(0, 0, 0, 150) : QColor(0, 220, 180, 130));
}

void CanvasEditController::editSelectionWithStroke(const CanvasEditContext& context,
                                                   const render::CanvasHit& start,
                                                   const render::CanvasHit& end,
                                                   bool remove,
                                                   bool nonBlackOnly)
{
    const auto strokeDone = qScopeGuard([this]() { m_freehandStroke.reset(); });
    clearPreview();
    if (!canEditSelection(context) || start.region != render::CanvasRegion::ColorizedFrame ||
        start.region != end.region || start.resolution != end.resolution) {
        return;
    }
    const DrawingTool tool = context.tool;
    if ((tool == DrawingTool::Point && !m_freehandStroke) || tool == DrawingTool::FloodFill ||
        tool == DrawingTool::ColorPicker) {
        return;
    }
    const document::Rgb565Frame* picture = selectionPicture(context, start.resolution);
    if (!picture) {
        showStatus(tr("Nothing to select on this plane"), kStatusMs);
        return;
    }
    std::vector<render::Point> pixels = strokePixels(context, start, end);
    if (nonBlackOnly && !remove) {
        pixels = edit::nonBlackPixels(*picture, pixels);
    }
    Selection selection = selectionFor(context, start.resolution);
    if (!selection.pixels.paint(pixels, remove)) {
        return;
    }
    setSelection(context,
                 std::move(selection),
                 remove ? tr("Removed from the selection")
                        : tr("Added to the selection"));
}

void CanvasEditController::selectAll(const CanvasEditContext& context)
{
    if (!canEditSelection(context) || !selectionPicture(context, context.activePlane)) {
        showStatus(tr("Nothing to select"), kStatusMs);
        return;
    }
    Selection selection = selectionFor(context, context.activePlane);
    selection.pixels.selectAll();
    setSelection(context, std::move(selection), tr("Selected all"));
}

void CanvasEditController::invertSelection(const CanvasEditContext& context)
{
    // In the Mask mode the comparison mask is what is inverted, as the Win32 editor's "Invert
    // the mask selection" did (issue #27).
    if (context.document && context.layer == CanvasEditLayer::ComparisonMask &&
        !context.spriteCaptureSelection) {
        invertComparisonMasks(context);
        return;
    }
    if (!canEditSelection(context) || !selectionPicture(context, context.activePlane)) {
        showStatus(tr("Nothing to select"), kStatusMs);
        return;
    }
    Selection selection = selectionFor(context, context.activePlane);
    selection.pixels.invert();
    setSelection(context, std::move(selection), tr("Inverted the selection"));
}

void CanvasEditController::invertComparisonMasks(const CanvasEditContext& context)
{
    const document::ProjectDocument& document = *context.document;
    std::set<std::size_t> maskIndices;
    for (std::size_t frameIndex : context.selectedFrames) {
        const uint8_t maskId = document.comparisonMaskId(frameIndex);
        if (maskId < document.comparisonMaskCount()) {
            maskIndices.insert(static_cast<std::size_t>(maskId));
        }
    }
    if (maskIndices.empty()) {
        showStatus(tr("No comparison mask assigned"), kStatusMs);
        return;
    }
    try {
        for (const std::size_t maskIndex : maskIndices) {
            const document::IndexedFrame& mask = document.comparisonMask(maskIndex);
            std::vector<edit::MaskPixelChange> changes;
            changes.reserve(mask.pixelCount());
            for (int y = 0; y < mask.size.height; ++y) {
                for (int x = 0; x < mask.size.width; ++x) {
                    const uint8_t value = document.comparisonMaskPixel(maskIndex, x, y);
                    changes.push_back({x, y, value, static_cast<uint8_t>(value == 0 ? 1 : 0)});
                }
            }
            (void)commitMaskChanges(
                {edit::EditKind::ComparisonMask, maskIndex, render::Resolution::Sd},
                std::move(changes));
        }
        commitsFinished();
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }
    showStatus(maskIndices.size() > 1
                   ? tr("Inverted %1 comparison masks").arg(maskIndices.size())
                   : tr("Inverted the comparison mask"),
               kStatusMs);
}

void CanvasEditController::growSelection(const CanvasEditContext& context,
                                         edit::SelectionDirection direction)
{
    if (!m_selection || m_selection->pixels.isEmpty()) {
        showStatus(tr("No canvas selection"), kStatusMs);
        return;
    }
    Selection selection = *m_selection;
    selection.pixels = edit::grownSelection(selection.pixels, direction);
    setSelection(context, std::move(selection), tr("Grew the selection"));
}

void CanvasEditController::mirrorSelection(const CanvasEditContext& context,
                                           bool horizontally,
                                           bool vertically)
{
    if (!m_selection || m_selection->pixels.isEmpty()) {
        showStatus(tr("No canvas selection"), kStatusMs);
        return;
    }
    Selection selection = *m_selection;
    selection.pixels.mirror(horizontally, vertically);
    setSelection(context,
                 std::move(selection),
                 horizontally ? tr("Mirrored the selection horizontally")
                              : tr("Mirrored the selection vertically"));
}

void CanvasEditController::selectByColor(const CanvasEditContext& context,
                                         const render::CanvasHit& hit,
                                         bool remove)
{
    if (!canEditSelection(context) || hit.region != render::CanvasRegion::ColorizedFrame) {
        return;
    }
    const document::Rgb565Frame* stored = selectionPicture(context, hit.resolution);
    if (!stored) {
        showStatus(tr("Nothing to select on this plane"), kStatusMs);
        return;
    }
    try {
        document::Rgb565Frame shown = *stored;
        if (context.layer == CanvasEditLayer::FramePixels ||
            (context.layer == CanvasEditLayer::ComparisonMask && !selectsOnBackground(context))) {
            shown = composeResolvedFrame(*context.document,
                                         *context.currentFrame,
                                         hit.resolution,
                                         context.includeBackgroundLayer);
        }
        const uint16_t color = shown.pixels[static_cast<std::size_t>(hit.y) *
                                                static_cast<std::size_t>(shown.size.width) +
                                            static_cast<std::size_t>(hit.x)];
        Selection selection = selectionFor(context, hit.resolution);
        selection.pixels.paint(edit::pixelsOfColor(shown, color), remove);
        setSelection(context,
                     std::move(selection),
                     (remove ? tr("Unselected the pixels of color 0x%1")
                             : tr("Selected the pixels of color 0x%1"))
                         .arg(color, 4, 16, QLatin1Char('0')));
    } catch (const std::exception& ex) {
        showError(ex);
    }
}

void CanvasEditController::selectBackgroundMask(const CanvasEditContext& context)
{
    if (!canEditSelection(context) || selectsOnBackground(context) ||
        !context.currentFrame || !selectionPicture(context, context.activePlane)) {
        showStatus(tr("The selection from the background mask needs a frame"),
                   kStatusMs);
        return;
    }
    const document::ProjectDocument& document = *context.document;
    const std::optional<document::FrameBackgroundData>& backgroundData =
        document.backgroundData(*context.currentFrame);
    if (!backgroundData || !document.hasBackgroundSource(*context.currentFrame)) {
        showStatus(tr("The frame has no background"), kStatusMs);
        return;
    }
    const document::IndexedFrame& mask = context.activePlane == render::Resolution::Hd
                                             ? backgroundData->maskHd
                                             : backgroundData->maskSd;
    Selection selection = selectionFor(context, context.activePlane);
    try {
        selection.pixels.assignMask(mask.pixels);
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }
    setSelection(context, std::move(selection), tr("Selected the background mask"));
}

void CanvasEditController::selectStripes(const CanvasEditContext& context,
                                         const edit::StripePattern& pattern)
{
    if (!canEditSelection(context) || !selectionPicture(context, context.activePlane)) {
        showStatus(tr("Nothing to select"), kStatusMs);
        return;
    }
    Selection selection = selectionFor(context, context.activePlane);
    try {
        selection.pixels.assignMask(edit::stripeMask(selection.pixels.size(), pattern));
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }
    setSelection(context,
                 std::move(selection),
                 pattern.columns ? tr("Selected columns")
                                 : tr("Selected rows"));
}

std::optional<std::size_t> CanvasEditController::captureSelectionFrame() const
{
    return m_captureSelection.frameIndex();
}

std::vector<render::Point> CanvasEditController::captureSelectionPixels(
    std::optional<std::size_t> frameIndex) const
{
    return m_captureSelection.pixels(frameIndex);
}

void CanvasEditController::showCaptureSelection(std::optional<std::size_t> frameIndex)
{
    std::vector<render::Point> pixels = m_captureSelection.pixels(frameIndex);
    if (pixels.empty()) {
        // The overlay is shared: the canvas selection, which may stay on another frame
        // (issue #31), shows again (clearing it hid a selection a Ctrl+click then added to,
        // issue #17).
        if (m_selection) {
            showSelection();
        } else {
            clearSelectionOverlay();
        }
        return;
    }
    showSelectionOverlay(render::CanvasRegion::OriginalFrame,
                         m_captureGeometry.nativePlane(),
                         std::move(pixels),
                         QColor(255, 0, 255, 110));
}

void CanvasEditController::clearCaptureSelection()
{
    m_captureSelection.clear();
    if (m_selection) {
        showSelection();
    } else {
        clearSelectionOverlay();
    }
    if (m_outputs.captureSelectionChanged) {
        m_outputs.captureSelectionChanged();
    }
}

void CanvasEditController::resetCaptureSelection()
{
    m_captureSelection.clear();
}

std::pair<render::CanvasHit, render::CanvasHit> CanvasEditController::shapeCorners(
    const CanvasEditContext& context,
    const render::CanvasHit& start,
    const render::CanvasHit& end)
{
    if (!context.fromCentre || !edit::isBoundedShape(context.tool, context.gradientShape)) {
        return {start, end};
    }
    const auto [first, second] = edit::centredShapeCorners(
        render::Point{start.x, start.y}, render::Point{end.x, end.y},
        edit::isCircleShape(context.tool, context.gradientShape));
    render::CanvasHit from = start;
    render::CanvasHit to = end;
    from.x = first.x;
    from.y = first.y;
    to.x = second.x;
    to.y = second.y;
    return {from, to};
}

std::vector<render::Point> CanvasEditController::strokePixels(const CanvasEditContext& context,
                                                              const render::CanvasHit& start,
                                                              const render::CanvasHit& end,
                                                              bool asDragged)
{
    const auto [from, to] =
        asDragged ? shapeCorners(context, start, end) : std::pair{start, end};
    // The end may lie outside the frame (a shape larger than it); its pixels outside are
    // dropped.
    std::vector<render::Point> pixels;
    if (context.tool == DrawingTool::Point) {
        if (m_freehandStroke) {
            pixels = extendedFreehandStroke(render::Point{end.x, end.y});
        }
    } else {
        pixels = edit::makeStrokePixels(context.tool, context.gradientShape,
                                        render::Point{from.x, from.y},
                                        render::Point{to.x, to.y});
    }
    if (context.document) {
        const render::Size plane = context.document->geometry().planeSize(start.resolution);
        pixels.erase(std::remove_if(pixels.begin(), pixels.end(),
                                    [&plane](const render::Point& point) {
                                        return point.x < 0 || point.y < 0 ||
                                               point.x >= plane.width || point.y >= plane.height;
                                    }),
                     pixels.end());
    }
    return pixels;
}

const std::vector<render::Point>& CanvasEditController::extendedFreehandStroke(render::Point end)
{
    FreehandStroke& stroke = *m_freehandStroke;
    if (end.x == stroke.last.x && end.y == stroke.last.y) {
        return stroke.pixels;
    }
    // The mouse skips pixels when it moves fast: a line closes the gap. Every pixel once, as
    // a change must find the old value the pixel had before the stroke.
    for (const render::Point& pixel : edit::makeLinePixels(stroke.last, end)) {
        const bool known = std::any_of(stroke.pixels.begin(), stroke.pixels.end(),
                                       [&pixel](const render::Point& other) {
                                           return other.x == pixel.x && other.y == pixel.y;
                                       });
        if (!known) {
            stroke.pixels.push_back(pixel);
        }
    }
    stroke.last = end;
    return stroke.pixels;
}

edit::PixelColorSource CanvasEditController::gradientColorSource(
    const CanvasEditContext& context,
    std::size_t paletteIndex,
    const render::CanvasHit& shapeStart,
    const render::CanvasHit& shapeEnd,
    const render::CanvasHit& gradientStart,
    const render::CanvasHit& gradientEnd)
{
    const std::pair<int, int> endpoints =
        context.gradientEndpoints ? context.gradientEndpoints() : std::pair<int, int>{0, 0};
    return edit::paletteGradientColorSource(*context.document,
                                            paletteIndex,
                                            edit::PaletteGradient{
                                                render::Point{shapeStart.x, shapeStart.y},
                                                render::Point{shapeEnd.x, shapeEnd.y},
                                                render::Point{gradientStart.x, gradientStart.y},
                                                render::Point{gradientEnd.x, gradientEnd.y},
                                                context.gradientDirection,
                                                context.gradientPattern,
                                                endpoints.first,
                                                endpoints.second,
                                            });
}

void CanvasEditController::commitFramePixels(const CanvasEditContext& context,
                                             render::Resolution resolution,
                                             const std::vector<render::Point>& pixels,
                                             const QString& statusText,
                                             bool restore)
{
    if (restore && context.document) {
        const document::ProjectDocument& document = *context.document;
        commitFramePixelColors(
            context,
            resolution,
            pixels,
            [&document, resolution](std::size_t frameIndex) {
                return edit::originalColorSource(document, frameIndex, resolution);
            },
            statusText);
        return;
    }
    if (context.drawColorMode == edit::DrawColorMode::ColorSetReplace && context.document) {
        const document::ProjectDocument& document = *context.document;
        commitFramePixelColors(
            context,
            resolution,
            pixels,
            [&document, resolution](std::size_t frameIndex) {
                return edit::colorSetReplaceColorSource(document, frameIndex, resolution);
            },
            statusText);
        return;
    }
    const uint16_t drawColor = context.drawColor;
    commitFramePixelColors(context,
                           resolution,
                           pixels,
                           [drawColor](render::Point) { return drawColor; },
                           statusText);
}

void CanvasEditController::commitFrameGradient(const CanvasEditContext& context,
                                               render::Resolution resolution,
                                               const render::CanvasHit& start,
                                               const render::CanvasHit& end,
                                               const render::CanvasHit& gradientStart,
                                               const render::CanvasHit& gradientEnd,
                                               const QString& statusText)
{
    const std::vector<render::Point> pixels = strokePixels(context, start, end);
    if (!context.document || context.selectedFrames.empty() || pixels.empty() ||
        !context.selectedPalette) {
        showStatus(tr("No palette gradient source selected"), kStatusMs);
        return;
    }
    commitFramePixelColors(context,
                           resolution,
                           pixels,
                           gradientColorSource(context,
                                               *context.selectedPalette,
                                               start,
                                               end,
                                               gradientStart,
                                               gradientEnd),
                           statusText);
}

void CanvasEditController::commitFramePixelColors(const CanvasEditContext& context,
                                                  render::Resolution resolution,
                                                  const std::vector<render::Point>& pixels,
                                                  const edit::PixelColorSource& colorForPoint,
                                                  const QString& statusText)
{
    commitFramePixelColors(
        context,
        resolution,
        pixels,
        [&colorForPoint](std::size_t) { return colorForPoint; },
        statusText);
}

void CanvasEditController::commitFramePixelColors(
    const CanvasEditContext& context,
    render::Resolution resolution,
    const std::vector<render::Point>& pixels,
    const std::function<edit::PixelColorSource(std::size_t frameIndex)>& sourceForFrame,
    const QString& statusText)
{
    const std::vector<std::size_t>& frameIndices = context.selectedFrames;
    if (!context.document || frameIndices.empty() || pixels.empty()) {
        return;
    }
    const document::ProjectDocument& document = *context.document;

    try {
        bool changed = false;
        for (std::size_t frameIndex : frameIndices) {
            if (resolution == render::Resolution::Hd && !document.hasHdFrame(frameIndex)) {
                continue;
            }
            const edit::EditLayer layer{edit::EditKind::FramePixels, frameIndex, resolution};
            if (commitPixelChanges(layer,
                                   edit::makePixelChanges(document,
                                                          layer,
                                                          pixels,
                                                          sourceForFrame(frameIndex)))) {
                changed = true;
            }
        }
        if (!changed) {
            return;
        }
        commitsFinished();
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }

    showStatus(onFramesText(statusText, frameIndices.size()), kStatusMs);
}

void CanvasEditController::commitComparisonMaskPixels(const CanvasEditContext& context,
                                                      const std::vector<render::Point>& pixels,
                                                      uint8_t value,
                                                      const QString& statusText)
{
    if (!context.document || pixels.empty()) {
        return;
    }
    const document::ProjectDocument& document = *context.document;
    std::set<std::size_t> maskIndices;
    for (std::size_t frameIndex : context.selectedFrames) {
        const uint8_t maskId = document.comparisonMaskId(frameIndex);
        if (maskId < document.comparisonMaskCount()) {
            maskIndices.insert(static_cast<std::size_t>(maskId));
        }
    }
    if (maskIndices.empty()) {
        showStatus(tr("No comparison mask assigned"), kStatusMs);
        return;
    }

    try {
        bool changed = false;
        for (std::size_t maskIndex : maskIndices) {
            const edit::EditLayer layer{edit::EditKind::ComparisonMask,
                                        maskIndex,
                                        render::Resolution::Sd};
            if (commitMaskChanges(layer, edit::makeMaskChanges(document, layer, pixels, value))) {
                changed = true;
            }
        }
        if (!changed) {
            return;
        }
        commitsFinished();
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }

    showStatus(maskIndices.size() > 1 ? tr("%1 on %2 mask(s)")
                                            .arg(statusText)
                                            .arg(static_cast<int>(maskIndices.size()))
                                      : statusText,
               kStatusMs);
}

bool CanvasEditController::isDynamicPlane(const CanvasEditContext& context,
                                          render::Resolution resolution)
{
    if (!context.document || resolution == context.document->dynamicPlane()) {
        return true;
    }
    const render::Size size =
        context.document->geometry().planeSize(context.document->dynamicPlane());
    showStatus(tr("Dynamic zones are defined on the %1x%2 plane and cannot be "
                  "picked or painted on this one")
                   .arg(size.width)
                   .arg(size.height),
               kStatusMs);
    return false;
}

void CanvasEditController::commitFrameMaskPixels(const CanvasEditContext& context,
                                                 edit::EditKind kind,
                                                 render::Resolution resolution,
                                                 const std::vector<render::Point>& pixels,
                                                 uint8_t value,
                                                 const QString& statusText)
{
    const std::vector<std::size_t>& frameIndices = context.selectedFrames;
    if (!context.document || frameIndices.empty() || pixels.empty()) {
        return;
    }
    const document::ProjectDocument& document = *context.document;
    const bool isBackgroundMask = kind == edit::EditKind::BackgroundMask;
    if (kind == edit::EditKind::DynamicMask && !isDynamicPlane(context, resolution)) {
        return;
    }

    try {
        bool changed = false;
        bool hasAssignedBackground = false;
        bool sceneFrameLeftOut = false;
        for (std::size_t frameIndex : frameIndices) {
            if (!isBackgroundMask && value != 255 && document.sceneFrame(frameIndex)) {
                // A frame of a scene is the scene's picture (ProjectDocument::stripSceneFrame()).
                sceneFrameLeftOut = true;
                continue;
            }
            if (isBackgroundMask) {
                const std::optional<document::FrameBackgroundData>& backgroundData =
                    document.backgroundData(frameIndex);
                if (!backgroundData || !document.hasBackgroundSource(frameIndex)) {
                    continue;
                }
                hasAssignedBackground = true;
            } else if (!document.dynamicData(frameIndex)) {
                continue;
            }
            const edit::EditLayer layer{kind, frameIndex, resolution};
            if (commitMaskChanges(layer, edit::makeMaskChanges(document, layer, pixels, value))) {
                changed = true;
            }
        }
        if (!changed) {
            if (isBackgroundMask && !hasAssignedBackground) {
                showStatus(tr("No selected frame has an assigned background"),
                           kStatusMs);
            } else if (sceneFrameLeftOut) {
                showStatus(tr("A frame of a scene has no dynamic zones: it is the scene's picture"),
                           kStatusMs);
            }
            return;
        }
        commitsFinished();
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }

    showStatus(onFramesText(statusText, frameIndices.size()), kStatusMs);
}

void CanvasEditController::commitBackgroundImagePixels(const CanvasEditContext& context,
                                                       render::Resolution resolution,
                                                       const std::vector<render::Point>& pixels,
                                                       const QString& statusText)
{
    if (!context.document || pixels.empty()) {
        return;
    }
    const uint16_t drawColor = context.drawColor;
    if (!context.selectedBackground) {
        showStatus(tr("No background selected"), kStatusMs);
        return;
    }
    // A background has no original frame; color set replace takes the shades of the frame it
    // is painted over.
    if (context.drawColorMode == edit::DrawColorMode::ColorSetReplace && context.currentFrame) {
        try {
            commitBackgroundImageColors(context,
                                        *context.selectedBackground,
                                        resolution,
                                        pixels,
                                        edit::colorSetReplaceColorSource(*context.document,
                                                                         *context.currentFrame,
                                                                         resolution),
                                        statusText);
        } catch (const std::exception& ex) {
            showError(ex);
        }
        return;
    }
    commitBackgroundImageColors(context,
                                *context.selectedBackground,
                                resolution,
                                pixels,
                                [drawColor](render::Point) { return drawColor; },
                                statusText);
}

void CanvasEditController::commitBackgroundImageGradient(const CanvasEditContext& context,
                                                         render::Resolution resolution,
                                                         const render::CanvasHit& start,
                                                         const render::CanvasHit& end,
                                                         const render::CanvasHit& gradientStart,
                                                         const render::CanvasHit& gradientEnd,
                                                         const QString& statusText)
{
    if (!context.document) {
        return;
    }
    const std::vector<render::Point> pixels = strokePixels(context, start, end);
    if (!context.selectedBackground || !context.selectedPalette || pixels.empty()) {
        showStatus(tr("No background or palette selected"), kStatusMs);
        return;
    }
    commitBackgroundImageColors(context,
                                *context.selectedBackground,
                                resolution,
                                pixels,
                                gradientColorSource(context,
                                                    *context.selectedPalette,
                                                    start,
                                                    end,
                                                    gradientStart,
                                                    gradientEnd),
                                statusText);
}

void CanvasEditController::commitBackgroundImageColors(const CanvasEditContext& context,
                                                       std::size_t backgroundIndex,
                                                       render::Resolution resolution,
                                                       const std::vector<render::Point>& pixels,
                                                       const edit::PixelColorSource& colorForPoint,
                                                       const QString& statusText)
{
    try {
        const edit::EditLayer layer{edit::EditKind::BackgroundImage, backgroundIndex, resolution};
        if (!commitPixelChanges(layer,
                                edit::makePixelChanges(*context.document,
                                                       layer,
                                                       pixels,
                                                       colorForPoint))) {
            return;
        }
        commitsFinished();
    } catch (const std::exception& ex) {
        showError(ex);
        return;
    }

    showStatus(statusText, kStatusMs);
}

bool CanvasEditController::commitPixelChanges(const edit::EditLayer& layer,
                                              std::vector<edit::PixelChange> changes)
{
    if (changes.empty()) {
        return false;
    }
    if (m_outputs.commit) {
        m_outputs.commit(std::make_unique<edit::PixelEditCommand>(layer.kind,
                                                                  layer.index,
                                                                  layer.resolution,
                                                                  std::move(changes)));
    }
    return true;
}

bool CanvasEditController::commitMaskChanges(const edit::EditLayer& layer,
                                             std::vector<edit::MaskPixelChange> changes)
{
    if (changes.empty()) {
        return false;
    }
    if (m_outputs.commit) {
        m_outputs.commit(std::make_unique<edit::MaskEditCommand>(layer.kind,
                                                                 layer.index,
                                                                 layer.resolution,
                                                                 std::move(changes)));
    }
    return true;
}

void CanvasEditController::showStatus(const QString& text, int timeoutMs) const
{
    if (m_outputs.showStatus) {
        m_outputs.showStatus(text, timeoutMs);
    }
}

void CanvasEditController::showError(const std::exception& error) const
{
    showStatus(QString::fromUtf8(error.what()), kErrorStatusMs);
}

void CanvasEditController::showPreview(render::CanvasRegion region,
                                       render::Resolution resolution,
                                       std::vector<render::Point> pixels,
                                       QColor color) const
{
    // Any preview replaces the pointer's; pointerMoved() sets it again after its own.
    m_pointerPreviewShown = false;
    if (m_outputs.showPreview) {
        m_outputs.showPreview(CanvasPixelOverlay{region, resolution, std::move(pixels), color});
    }
}

void CanvasEditController::clearPreview() const
{
    if (m_outputs.clearPreview) {
        m_outputs.clearPreview();
    }
}

void CanvasEditController::showSelectionOverlay(render::CanvasRegion region,
                                                render::Resolution resolution,
                                                std::vector<render::Point> pixels,
                                                QColor color) const
{
    if (m_outputs.showSelectionOverlay) {
        m_outputs.showSelectionOverlay(
            CanvasPixelOverlay{region, resolution, std::move(pixels), color});
    }
}

void CanvasEditController::clearSelectionOverlay() const
{
    if (m_outputs.clearSelectionOverlay) {
        m_outputs.clearSelectionOverlay();
    }
}

void CanvasEditController::commitsFinished() const
{
    if (m_outputs.commitsFinished) {
        m_outputs.commitsFinished();
    }
}

void CanvasEditController::selectionChanged()
{
    const auto sameHit = [](const std::optional<render::CanvasHit>& a,
                            const std::optional<render::CanvasHit>& b) {
        if (!a || !b) {
            return !a && !b;
        }
        return a->region == b->region && a->resolution == b->resolution && a->x == b->x &&
               a->y == b->y;
    };
    const auto same = [&](const std::optional<Selection>& a, const std::optional<Selection>& b) {
        if (!a || !b) {
            return !a && !b;
        }
        return a->pixels == b->pixels && a->target == b->target &&
               a->backgroundIndex == b->backgroundIndex &&
               sameHit(a->gradientStart, b->gradientStart) &&
               sameHit(a->gradientEnd, b->gradientEnd);
    };
    if (!same(m_recordedSelection, m_selection)) {
        m_selectionUndo.push_back(std::move(m_recordedSelection));
        if (m_selectionUndo.size() > kMaxSelectionSteps) {
            m_selectionUndo.erase(m_selectionUndo.begin());
        }
        m_selectionRedo.clear();
        m_recordedSelection = m_selection;
    }
    if (m_outputs.selectionChanged) {
        m_outputs.selectionChanged();
    }
}

void CanvasEditController::restoreSelection(std::optional<Selection> selection)
{
    m_selection = std::move(selection);
    m_recordedSelection = m_selection;
    m_selectionDirectionMode = false;
    selectionDirectionModeChanged();
    if (m_selection) {
        showSelection();
    } else {
        clearSelectionOverlay();
    }
    if (m_outputs.selectionChanged) {
        m_outputs.selectionChanged();
    }
}

bool CanvasEditController::undoSelection()
{
    if (m_selectionUndo.empty()) {
        return false;
    }
    m_selectionRedo.push_back(m_selection);
    std::optional<Selection> previous = std::move(m_selectionUndo.back());
    m_selectionUndo.pop_back();
    restoreSelection(std::move(previous));
    showStatus(m_selection ? tr("Selection undone (%1 pixels selected)")
                                 .arg(static_cast<qulonglong>(m_selection->pixels.count()))
                           : tr("Selection undone: nothing selected"),
               kShortStatusMs);
    return true;
}

bool CanvasEditController::redoSelection()
{
    if (m_selectionRedo.empty()) {
        return false;
    }
    m_selectionUndo.push_back(m_selection);
    std::optional<Selection> next = std::move(m_selectionRedo.back());
    m_selectionRedo.pop_back();
    restoreSelection(std::move(next));
    showStatus(m_selection ? tr("Selection redone (%1 pixels selected)")
                                 .arg(static_cast<qulonglong>(m_selection->pixels.count()))
                           : tr("Selection redone: nothing selected"),
               kShortStatusMs);
    return true;
}

bool CanvasEditController::canUndoSelection() const
{
    return !m_selectionUndo.empty();
}

bool CanvasEditController::canRedoSelection() const
{
    return !m_selectionRedo.empty();
}

void CanvasEditController::clearSelectionHistory()
{
    m_selectionUndo.clear();
    m_selectionRedo.clear();
    m_recordedSelection = m_selection;
}

void CanvasEditController::selectionDirectionModeChanged() const
{
    if (m_outputs.selectionDirectionModeChanged) {
        m_outputs.selectionDirectionModeChanged(m_selectionDirectionMode);
    }
}

}  // namespace colorizing::app
