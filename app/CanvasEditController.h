#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <QColor>
#include <QCoreApplication>
#include <QString>

#include "document/ProjectDocument.h"
#include "edit/ColorSetEdits.h"
#include "edit/DrawingGeometry.h"
#include "edit/DrawingTools.h"
#include "edit/EditCommand.h"
#include "edit/FramePixelSelection.h"
#include "edit/PlaneSelection.h"
#include "edit/RecolorHelpers.h"
#include "PaintTarget.h"
#include "render/CanvasLayout.h"
#include "render/CanvasTypes.h"

namespace colorizing::app {

// The data the frame canvas edits. An active mask mode wins over the paint target.
enum class CanvasEditLayer {
    FramePixels,
    BackgroundImage,
    ComparisonMask,
    DynamicMask,
    BackgroundMask,
};

// The state of the window a canvas event is handled in. The controller keeps none of it.
struct CanvasEditContext {
    const document::ProjectDocument* document = nullptr;
    std::optional<std::size_t> currentFrame;
    // Sorted and unique; the current frame if no other frame is selected.
    std::vector<std::size_t> selectedFrames;
    CanvasEditLayer layer = CanvasEditLayer::FramePixels;
    // Clicks and strokes on the original frame mark the sprite capture selection instead of
    // editing the layer. On the colorized frame they edit it as always.
    bool spriteCaptureSelection = false;
    // Show Bounds is on: while the frame's pixels are edited, a rectangle drawn on the original
    // frame (Rectangle or Filled Rectangle) gives the selected sprite slot its bounds.
    bool spriteBounds = false;
    // The chosen target, which stays Background while no background is selected; layer is
    // FramePixels then.
    PaintTarget paintTarget = PaintTarget::Frame;
    std::optional<std::size_t> selectedBackground;
    std::optional<std::size_t> selectedPalette;
    edit::DrawingTool tool = edit::DrawingTool::Point;
    // Shapes (rectangles, circles, ellipses, also of gradients and selections) are drawn from
    // the centre where the drag started (Alt held), not from corner to corner.
    bool fromCentre = false;
    uint16_t drawColor = 0xffff;
    // Points, shapes and flood fills of frame and background pixels; the edit colors come
    // from the document. Gradients ignore it.
    edit::DrawColorMode drawColorMode = edit::DrawColorMode::SingleColor;
    uint8_t dynamicSet = 0;
    // Dynamic zones are shown, and so painted, on the original too, not only on the colorized
    // picture (DynamicZoneOptions::onOriginal).
    bool dynamicZonesOnOriginal = true;
    edit::PaletteGradientShape gradientShape = edit::PaletteGradientShape::Rectangle;
    edit::PaletteGradientDirection gradientDirection = edit::PaletteGradientDirection::LeftToRight;
    edit::PaletteGradientPattern gradientPattern = edit::PaletteGradientPattern::Linear;
    // The plane being edited, for the selection commands that have no canvas hit.
    render::Resolution activePlane = render::Resolution::Sd;
    // Whether the canvas shows the background layer, for the colors "select by color" sees.
    bool includeBackgroundLayer = false;
    // Zero-based palette color indices. Asked only when a gradient is filled, because reading
    // them makes the inspector interpret a half-typed number.
    std::function<std::pair<int, int>()> gradientEndpoints;
};

struct CanvasPixelOverlay {
    render::CanvasRegion region = render::CanvasRegion::ColorizedFrame;
    render::Resolution resolution = render::Resolution::Sd;
    std::vector<render::Point> pixels;
    QColor color;
};

// Everything the controller asks of its owner. Unset callbacks are skipped.
struct CanvasEditOutputs {
    // Apply the command to the document and record it. Called once per edited frame, mask or
    // background, before the next command is built.
    std::function<void(std::unique_ptr<edit::EditCommand> command)> commit;
    // After the last commit of one user action.
    std::function<void()> commitsFinished;
    std::function<void(const QString& text, int timeoutMs)> showStatus;
    std::function<void(uint16_t rgb565)> pickColor;
    // The pipette with Shift: select the edit color slot of this color instead.
    std::function<void(uint16_t rgb565)> pickEditColorSlot;
    std::function<void(uint8_t dynamicSet)> pickDynamicSet;
    std::function<void(CanvasPixelOverlay overlay)> showPreview;
    std::function<void()> clearPreview;
    std::function<void(CanvasPixelOverlay overlay)> showSelectionOverlay;
    std::function<void()> clearSelectionOverlay;
    // The canvas selection was set or cleared.
    std::function<void()> selectionChanged;
    std::function<void(bool active)> selectionDirectionModeChanged;
    std::function<void()> captureSelectionChanged;
    // A rectangle drawn for the sprite slot bounds, inclusive, in original frame pixels.
    std::function<void(render::Point min, render::Point max)> spriteBoundsDrawn;
};

// Turns clicks and strokes on the frame canvas into undoable commands for the layer being
// edited, and owns the editing state that lives between two canvas events: the canvas
// selection, a pending free palette gradient and the sprite capture selection. It never edits
// the document or a widget itself; see CanvasEditOutputs.
class CanvasEditController {
    Q_DECLARE_TR_FUNCTIONS(CanvasEditController)

public:
    explicit CanvasEditController(CanvasEditOutputs outputs = {});

    // The mouse button went down on the colorized frame or the original frame. With the Point
    // tool that starts a freehand stroke: strokePreviewed() shows it while it grows and
    // strokeFinished() commits it as one undoable edit, a click as its one pixel. The other
    // tools act on the click.
    void colorizedPressed(const CanvasEditContext& context,
                          const render::CanvasHit& hit,
                          bool erase);
    void originalPressed(const CanvasEditContext& context,
                         const render::CanvasHit& hit,
                         bool erase);
    void colorizedPixelClicked(const CanvasEditContext& context,
                               const render::CanvasHit& hit,
                               bool erase);
    void originalPixelClicked(const CanvasEditContext& context,
                              const render::CanvasHit& hit,
                              bool erase);
    // The mouse is over the canvas without a button (no hit: off the frames): previews the
    // pixel a click of the tool would paint there, in the color of the layer it paints, so
    // that the right pixel is easy to hit. Tools that do not paint one pixel show nothing.
    void pointerMoved(const CanvasEditContext& context,
                      std::optional<render::CanvasHit> hit,
                      bool erase);
    void strokePreviewed(const CanvasEditContext& context,
                         const render::CanvasHit& start,
                         const render::CanvasHit& end,
                         bool erase);
    void strokeFinished(const CanvasEditContext& context,
                        const render::CanvasHit& start,
                        const render::CanvasHit& end,
                        bool erase);

    // The first of the two strokes of a free palette gradient has been drawn.
    [[nodiscard]] bool isFreeGradientPending() const;
    void cancelFreeGradient();

    [[nodiscard]] bool hasSelection() const;
    // Whether the next stroke draws the direction line of the selection. Can still be set
    // after the selection is gone, see isSelectionDirectionModeActive().
    [[nodiscard]] bool isSelectionDirectionMode() const;
    [[nodiscard]] bool isSelectionDirectionModeActive() const;
    void toggleSelectionDirectionMode();
    // Without telling the owner.
    void leaveSelectionDirectionMode();
    void clearSelection(const CanvasEditContext& context);
    void fillSelectionWithPaletteGradient(const CanvasEditContext& context);
    // The Win32 editor's gradient draw: with a canvas selection on the plane (and target)
    // dragged on, a Grad drag fills the selection at once, on every selected frame. The
    // pattern decides how: Linear along the drag, Circle around its start out to its length,
    // Ellipse around its start with the drag's width and height as radii.
    [[nodiscard]] bool gradientFillsSelection(const CanvasEditContext& context,
                                              const render::CanvasHit& start) const;

    // The selection, or null when nothing is selected. It is on the plane of the frame or
    // background it was made on and is dropped when the frame, plane or target changes.
    [[nodiscard]] const edit::PlaneSelection* selection() const;
    // Whether there is a picture to select on: in every mode, also while comparison masks or
    // the sprite capture selection are painted, since those are painted on the original.
    [[nodiscard]] static bool canEditSelection(const CanvasEditContext& context);
    // Whether a press with Ctrl edits the selection instead of the layer. Not on the original
    // frame while a comparison mask or the sprite capture selection is painted there.
    [[nodiscard]] static bool pressEditsSelection(const CanvasEditContext& context,
                                                  render::CanvasRegion region);
    // Whether the canvas edits the selected background's picture, not the frame's: also in the
    // Mask mode while the background is the paint target.
    [[nodiscard]] static bool selectsOnBackground(const CanvasEditContext& context);
    // Ctrl+click and Ctrl+drag (the Win32 Copy_Mask editing): the tool's pixels join the
    // selection, or leave it with remove; the fill tool takes the connected pixels of the
    // clicked color. nonBlackOnly keeps black pixels out (Win32: W held). A selection of another
    // plane or target is replaced.
    void editSelectionAtPoint(const CanvasEditContext& context,
                              const render::CanvasHit& hit,
                              bool remove,
                              bool nonBlackOnly);
    void editSelectionWithStroke(const CanvasEditContext& context,
                                 const render::CanvasHit& start,
                                 const render::CanvasHit& end,
                                 bool remove,
                                 bool nonBlackOnly);
    void previewSelectionStroke(const CanvasEditContext& context,
                                const render::CanvasHit& start,
                                const render::CanvasHit& end,
                                bool remove);
    void selectAll(const CanvasEditContext& context);
    // In the Mask mode it inverts the comparison masks of the selected frames instead.
    void invertSelection(const CanvasEditContext& context);
    // Adds the pixels next to the selection in the direction (Win32 Ctrl+shadow buttons).
    void growSelection(const CanvasEditContext& context, edit::SelectionDirection direction);
    void mirrorSelection(const CanvasEditContext& context, bool horizontally, bool vertically);
    // Every pixel of the clicked pixel's color as the canvas shows it (with dynamic content,
    // sprites and, when shown, the background layer); remove takes them out instead.
    void selectByColor(const CanvasEditContext& context, const render::CanvasHit& hit, bool remove);
    // The current frame's background mask on the plane (Win32 Ctrl+B).
    void selectBackgroundMask(const CanvasEditContext& context);
    void selectStripes(const CanvasEditContext& context, const edit::StripePattern& pattern);

    [[nodiscard]] std::optional<std::size_t> captureSelectionFrame() const;
    // Pixels of the original frame, which is the grid sprites are detected on.
    [[nodiscard]] std::vector<render::Point> captureSelectionPixels(
        std::optional<std::size_t> frameIndex) const;
    // Shows the capture selection of the frame as the selection overlay, or no overlay.
    void showCaptureSelection(std::optional<std::size_t> frameIndex);
    void clearCaptureSelection();
    // Without telling the owner.
    void resetCaptureSelection();

    // The selection's own history, apart from the project's Undo: every change of the canvas
    // selection (made, edited, cleared) is a step, the last kMaxSelectionSteps of them.
    // undoSelection() brings back the selection before the last change, redoSelection() the
    // one undone last; both return false when there is none.
    static constexpr std::size_t kMaxSelectionSteps = 50;
    bool undoSelection();
    bool redoSelection();
    [[nodiscard]] bool canUndoSelection() const;
    [[nodiscard]] bool canRedoSelection() const;
    // For another project, whose planes a kept selection may not fit.
    void clearSelectionHistory();

private:
    struct PendingFreeGradient {
        render::CanvasHit shapeStart;
        render::CanvasHit shapeEnd;
        PaintTarget target = PaintTarget::Frame;
        std::optional<std::size_t> backgroundIndex;
    };

    struct Selection {
        // The box the gradient fill spreads over: the drawn shape, or the selection's bounds
        // once it was edited in another way.
        render::CanvasHit shapeStart;
        render::CanvasHit shapeEnd;
        PaintTarget target = PaintTarget::Frame;
        std::optional<std::size_t> backgroundIndex;
        edit::PlaneSelection pixels;
        std::optional<render::CanvasHit> gradientStart;
        std::optional<render::CanvasHit> gradientEnd;
    };

    // The selection to edit for the context on the plane: the current one if it belongs to
    // the same target and plane, otherwise a new empty one.
    [[nodiscard]] Selection selectionFor(const CanvasEditContext& context,
                                         render::Resolution plane) const;
    // Makes the selection current (or clears it when empty), shows it and tells the owner.
    void setSelection(const CanvasEditContext& context, Selection selection, const QString& status);
    // The colorized picture the selection is made on: the current frame's or the selected
    // background's, on the plane; null when there is none.
    [[nodiscard]] const document::Rgb565Frame* selectionPicture(const CanvasEditContext& context,
                                                                render::Resolution plane) const;

    void pickDynamicSet(const CanvasEditContext& context, const render::CanvasHit& hit);
    void pickFrameColor(const CanvasEditContext& context,
                        const render::CanvasHit& hit,
                        bool selectEditColorSlot);
    void floodFillFrame(const CanvasEditContext& context, const render::CanvasHit& hit,
                        bool restore = false);
    void pickBackgroundImageColor(const CanvasEditContext& context,
                                  const render::CanvasHit& hit,
                                  bool selectEditColorSlot);
    void pickedColor(uint16_t color, bool selectEditColorSlot, const QString& statusText);
    void floodFillBackgroundImage(const CanvasEditContext& context,
                                  const render::CanvasHit& hit);
    void beginFreehandStroke(const CanvasEditContext& context,
                             const render::CanvasHit& hit,
                             bool erase);
    // The stroke's pixels with those up to end added.
    const std::vector<render::Point>& extendedFreehandStroke(render::Point end);
    void paintComparisonMaskPixel(const CanvasEditContext& context,
                                  const render::CanvasHit& hit,
                                  bool erase);
    void floodFillComparisonMask(const CanvasEditContext& context,
                                 const render::CanvasHit& hit,
                                 bool erase);
    void floodFillDynamicMask(const CanvasEditContext& context,
                              const render::CanvasHit& hit,
                              bool erase);
    void floodFillBackgroundMask(const CanvasEditContext& context,
                                 const render::CanvasHit& hit,
                                 bool erase);
    // pixels are coordinates of the original frame.
    void paintCaptureSelection(const CanvasEditContext& context,
                               const std::vector<render::Point>& pixels,
                               bool erase);

    void beginFreeGradient(const CanvasEditContext& context,
                           const render::CanvasHit& start,
                           const render::CanvasHit& end);
    [[nodiscard]] edit::PaletteGradient dragGradient(const CanvasEditContext& context,
                                                     const render::CanvasHit& start,
                                                     const render::CanvasHit& end) const;
    // The selected pixels of every selected frame (or of the selected background) in the
    // colors of the source.
    void fillSelection(const CanvasEditContext& context,
                       const edit::PixelColorSource& colors,
                       const QString& statusText);
    void previewFreeGradientDirection(const CanvasEditContext& context,
                                      const render::CanvasHit& start,
                                      const render::CanvasHit& end);
    void showPendingFreeGradient(const CanvasEditContext& context);
    void setSelectionFromStroke(const CanvasEditContext& context,
                                const render::CanvasHit& start,
                                const render::CanvasHit& end);
    void showSelection();
    void setSelectionDirection(const render::CanvasHit& start, const render::CanvasHit& end);
    void previewSelectionDirection(const render::CanvasHit& start, const render::CanvasHit& end);

    // The corners of the shape of a drag: start and end, or with context.fromCentre those of
    // the shape drawn from start as its centre (edit::centredShapeCorners()).
    [[nodiscard]] static std::pair<render::CanvasHit, render::CanvasHit> shapeCorners(
        const CanvasEditContext& context,
        const render::CanvasHit& start,
        const render::CanvasHit& end);
    // asDragged: start and end are those of the drag (see shapeCorners()); otherwise the
    // shape's corners already.
    [[nodiscard]] std::vector<render::Point> strokePixels(const CanvasEditContext& context,
                                                                 const render::CanvasHit& start,
                                                                 const render::CanvasHit& end,
                                                                 bool asDragged = true);
    [[nodiscard]] static edit::PixelColorSource gradientColorSource(
        const CanvasEditContext& context,
        std::size_t paletteIndex,
        const render::CanvasHit& shapeStart,
        const render::CanvasHit& shapeEnd,
        const render::CanvasHit& gradientStart,
        const render::CanvasHit& gradientEnd);

    // restore: the pixels get the plain original color of their shade instead (Shift).
    void commitFramePixels(const CanvasEditContext& context,
                           render::Resolution resolution,
                           const std::vector<render::Point>& pixels,
                           const QString& statusText,
                           bool restore = false);
    void commitFrameGradient(const CanvasEditContext& context,
                             render::Resolution resolution,
                             const render::CanvasHit& start,
                             const render::CanvasHit& end,
                             const render::CanvasHit& gradientStart,
                             const render::CanvasHit& gradientEnd,
                             const QString& statusText);
    void commitFramePixelColors(const CanvasEditContext& context,
                                render::Resolution resolution,
                                const std::vector<render::Point>& pixels,
                                const edit::PixelColorSource& colorForPoint,
                                const QString& statusText);
    // With a color source per frame, for color set replace: each frame's own original shades.
    void commitFramePixelColors(
        const CanvasEditContext& context,
        render::Resolution resolution,
        const std::vector<render::Point>& pixels,
        const std::function<edit::PixelColorSource(std::size_t frameIndex)>& sourceForFrame,
        const QString& statusText);
    void commitComparisonMaskPixels(const CanvasEditContext& context,
                                    const std::vector<render::Point>& pixels,
                                    uint8_t value,
                                    const QString& statusText);
    // Dynamic zones exist on ProjectDocument::dynamicPlane() alone. Says so in the status
    // line and returns false for the other plane.
    [[nodiscard]] bool isDynamicPlane(const CanvasEditContext& context,
                                      render::Resolution resolution);
    // kind is DynamicMask or BackgroundMask.
    void commitFrameMaskPixels(const CanvasEditContext& context,
                               edit::EditKind kind,
                               render::Resolution resolution,
                               const std::vector<render::Point>& pixels,
                               uint8_t value,
                               const QString& statusText);
    void commitBackgroundImagePixels(const CanvasEditContext& context,
                                     render::Resolution resolution,
                                     const std::vector<render::Point>& pixels,
                                     const QString& statusText);
    void commitBackgroundImageGradient(const CanvasEditContext& context,
                                       render::Resolution resolution,
                                       const render::CanvasHit& start,
                                       const render::CanvasHit& end,
                                       const render::CanvasHit& gradientStart,
                                       const render::CanvasHit& gradientEnd,
                                       const QString& statusText);
    void commitBackgroundImageColors(const CanvasEditContext& context,
                                     std::size_t backgroundIndex,
                                     render::Resolution resolution,
                                     const std::vector<render::Point>& pixels,
                                     const edit::PixelColorSource& colorForPoint,
                                     const QString& statusText);
    // Both return false, without committing, when there is nothing to change.
    bool commitPixelChanges(const edit::EditLayer& layer, std::vector<edit::PixelChange> changes);
    void invertComparisonMasks(const CanvasEditContext& context);
    bool commitMaskChanges(const edit::EditLayer& layer,
                           std::vector<edit::MaskPixelChange> changes);

    void showStatus(const QString& text, int timeoutMs) const;
    void showError(const std::exception& error) const;
    void showPreview(render::CanvasRegion region,
                     render::Resolution resolution,
                     std::vector<render::Point> pixels,
                     QColor color) const;
    void clearPreview() const;
    void showSelectionOverlay(render::CanvasRegion region,
                              render::Resolution resolution,
                              std::vector<render::Point> pixels,
                              QColor color) const;
    void clearSelectionOverlay() const;
    void commitsFinished() const;
    // Records the change in the selection history and tells the owner.
    void selectionChanged();
    // Makes the selection the current one, as a step of the history moves.
    void restoreSelection(std::optional<Selection> selection);
    void selectionDirectionModeChanged() const;

    CanvasEditOutputs m_outputs;
    std::optional<PendingFreeGradient> m_pendingFreeGradient;
    std::optional<Selection> m_selection;
    // The selection as the history last saw it, and the steps before and after it.
    std::optional<Selection> m_recordedSelection;
    std::vector<std::optional<Selection>> m_selectionUndo;
    std::vector<std::optional<Selection>> m_selectionRedo;
    bool m_selectionDirectionMode = false;
    // The preview shows pointerMoved()'s pixel, which it may clear (and only then: other
    // previews, of a pending gradient for one, stay while the mouse moves).
    mutable bool m_pointerPreviewShown = false;
    // The pixels of the Point tool's stroke under way and where the mouse was last.
    struct FreehandStroke {
        std::vector<render::Point> pixels;
        render::Point last;
    };
    std::optional<FreehandStroke> m_freehandStroke;
    // Sized like the original frames of the document it was painted on last.
    edit::FramePixelSelection m_captureSelection{render::ProjectGeometry().romFrameSize()};
    render::ProjectGeometry m_captureGeometry;
};

}  // namespace colorizing::app
