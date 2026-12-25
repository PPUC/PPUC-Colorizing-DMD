#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <QCoreApplication>
#include <QMainWindow>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <QString>
#include <QStringList>

#include "ActionUndoGroups.h"
#include "ActivityClock.h"
#include "PickToolReturn.h"
#include "ProjectCheckWindow.h"
#include "document/ProjectTime.h"
#include "Autosave.h"
#include "DmdOutput.h"
#include "EditorPlugins.h"
#include "dialogs/CromcHeaderDialog.h"
#include "dialogs/SettingsDialog.h"
#include "CanvasEditController.h"
#include "DynamicZoneMode.h"
#include "EditHelpersController.h"
#include "FramesClipboard.h"
#include "PasteModeController.h"
#include "document/ProjectDocument.h"
#include "edit/AssetUse.h"
#include "edit/DrawingTools.h"
#include "edit/FrameMove.h"
#include "edit/FrameMoveMarks.h"
#include "edit/FrameSettingsCopy.h"
#include "edit/SameFrames.h"
#include "edit/SceneEdits.h"
#include "edit/SpeakerLightEdits.h"
#include "edit/StructureCommand.h"
#include "edit/UndoHistories.h"
#include "legacy/LegacyProjectFileReader.h"
#include "team/GitHubSave.h"
#include "team/GitPush.h"
#include "team/TeamController.h"
#include "FrameImageUtils.h"
#include "RuntimeView.h"
#include "CanvasHistory.h"
#include "PaintTarget.h"
#include "SectionBoard.h"
#include "SectionStack.h"
#include "UnsavedChanges.h"
#include "panels/FramePanel.h"
#include "panels/SpritePanel.h"

namespace colorizing::app {
class BackgroundPanel;
class SigningSettingsPage;
struct PendingCertificateRequest;
class ColorRotationPanel;
class ColorSetPanel;
class DrawColorButton;
class DynamicPanel;
class EditColorBar;
class EditMenuActions;
class FrameListWidget;
class HandbookWindow;
class PluginLogWindow;
class VideoClip;
class ImageImportDialog;
class PupTesterWindow;
class FramePanel;
class SectionBar;
class HelperLinesPanel;
class ScenesPanel;
class SceneSettingsPanel;
class FrameLightsPanel;
class LightEffectPanel;
class LightEffectsPanel;
class SpeakerLightPair;
class FramePreviewWidget;
class LazyListIcons;
class MaskPanel;
class PalettePanel;
class QuickActionsPanel;
class RecordListPage;
class SameFramesPanel;
class SpritePanel;
class SpriteEditorWidget;
}

class QLabel;
class QListWidget;
class QStackedWidget;
class QTabWidget;
class QToolButton;
class QAction;
class QCloseEvent;
class QListWidgetItem;
class QMenu;
class QComboBox;
class QDialog;
class QVBoxLayout;
class QCheckBox;
class QSpinBox;
class QTimer;

namespace colorizing::app {

class MainWindow final : public QMainWindow {
    Q_DECLARE_TR_FUNCTIONS(MainWindow)

public:
    explicit MainWindow(QWidget* parent = nullptr);
    // Closes the Images window first; defined where VideoClip is complete (m_importClip).
    ~MainWindow() override;
    // At start: offers the newest autosave of a project that was never saved, if there is one.
    void offerUntitledAutosave();

protected:
    // Asks about unsaved changes first, see confirmClosingProject().
    void closeEvent(QCloseEvent* event) override;
    // The edit color keys while the frame canvas has the focus, see EditColorKeys.h.
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    using DrawingTool = edit::DrawingTool;

    enum class FrameFilter {
        All,
        // Offered where HD is an extra resolution only.
        Hd,
        Background,
        Dynamic,
        Sprites,
        // Frames with a color rotation (a slot of length above 0) on a plane they have.
        Rotations,
        // Frames with a trigger: PUP, scene or the monochrome fallback (issue #21).
        Triggers,
        // Offered for HD-only projects alone, as "Not rendered": frames the runtime shows
        // nothing for.
        HdIncomplete,
        // Frames a save flags inactive and the runtime skips, see
        // legacy::isFrameSkippedAtRuntime().
        Inactive,
        // Frames that use the asset selected on the left, in the section used last there: the
        // mask, background or sprite; for a scene the frames whose trigger starts it (also as
        // background), not its own frames; for a light effect the frames that start it.
        UsesSelectedAsset,
        // Frames of the project's scenes, and the others.
        SceneFrames,
        WithoutSceneFrames,
        // The frames with a bookmark.
        Bookmarked,
        // The frames with a tag; one entry per tag, the tag in kFilterTagRole.
        Tagged,
        // Frames with speaker lights the ambient lighting set, and those of them whose colors
        // give something else now (edit::updatedAmbientLighting()). Offered while a frame has
        // such lights.
        AmbientLighting,
        AmbientLightingOutOfDate,
        // The frames of the scene m_sceneTimeline (a double click on a scene); the entry is
        // there while a scene's frames have been listed.
        SceneTimeline,
        // Frames in the plain original colors without a dynamic zone,
        // legacy::isFrameColorized() (issue #83).
        Uncolored,
        // In a project with ambient lighting, the frames that do nothing to the speaker lights,
        // edit::framesMissingAmbientLighting(). Offered with AmbientLighting.
        WithoutAmbientLighting,
    };

    // The tag of a "Tag: ..." entry of the frame filter.
    static constexpr int kFilterTagRole = Qt::UserRole + 1;

    void createActions();
    // After the selected mask, background or sprite, or the tab on the left, changed: the frame
    // strip follows when it shows the frames that use the selected asset.
    void refreshSelectedAssetFilter();
    void createCentralView();
    void openProject();
    // An unpacked project: a folder (project/ProjectFolder.h).
    void openUnpackedProject();
    // File -> New Project From Dump and Add Frames From Dump, see DumpImportDialog.
    void newProjectFromDump();
    void addFramesFromDump();
    // Asks (Save / Discard / Cancel) before a project with unsaved changes is closed or
    // replaced; true if it may be. action names what is about to happen, for the question.
    // See mayCloseProject().
    [[nodiscard]] bool confirmClosingProject(const QString& action);
    [[nodiscard]] UnsavedChangesAnswer askAboutUnsavedChanges(const QString& action);
    void openRecentProject(const QString& entry);
    // A project that has no files yet (a new project) asks for them, as Save As does.
    // Both return whether the project was written.
    bool saveProject();
    // unpacked: into a project folder (project/ProjectFolder.h) instead of a project file.
    bool saveProjectAs(bool unpacked = false);
    // Whether the project has no project file yet (new, or converted).
    [[nodiscard]] bool isUntitledProject() const;
    // The folder of the project file, or of the files it was converted from; empty for a
    // new project.
    [[nodiscard]] QString projectFolder() const;
    // The name of the project file without its extension, of the files it was converted
    // from, or the ROM name.
    [[nodiscard]] QString projectBaseName() const;
    // A file in the project's folder (or the dump's, or the home folder) named after the
    // project: projectBaseName() and the suffix.
    [[nodiscard]] QString proposedFilePath(const QString& suffix) const;
    // File -> Export Selected Frames As Package and Import Package (edit/PackageImport.h).
    void exportPackage();
    void importPackageFile();
    void importPackageFrom(const QString& path);
    // Asks what to do with the frames the project has already, then imports.
    void importPackage(const document::ProjectSnapshot& package);
    // Import Package with no project open: a new, unsaved project of the package (issue #75).
    void newProjectFromPackage(const document::ProjectSnapshot& package);
    // Makes the snapshot the open project, a new one that is not saved yet.
    void startNewProject(document::ProjectSnapshot snapshot);
    // Edit -> Copy Frames and Paste Frames: a package on the clipboard (FramesClipboard.h).
    // Copy Frames also keeps the frames for Paste Frames Onto Selected Frames.
    void copyFramesToClipboard();
    void pasteFramesFromClipboard();
    // Edit -> Paste Frames Onto Selected Frames, and Paste after copying frames: the frames
    // copied last in this window onto the selected frames in order, as one step
    // (edit::pasteFramesOnto()).
    void pasteFramesOntoSelected();
    [[nodiscard]] static QString licenseText(const document::ProjectLicense& license);
    void updateWindowTitle();
    // Writes the project's .cROMc through libserum, see runtime::exportCromc().
    // modifiedForTesting: File -> Export Modified .cROMc for Testing (CromcSigning).
    void exportCromc(bool modifiedForTesting = false);
    // File -> Check Project...: checks and shows what it found (document::checkProject()).
    void showProjectCheck();
    [[nodiscard]] ProjectCheckWindow::FrameTexts projectCheckTexts() const;
    void repairProject(const std::vector<ProjectCheckWindow::Line>& lines);
    void showCheckedComponent(bool ofSprite, const document::ComponentId& id);
    // Another project is in m_document: its errors are known, see document::KnownErrors.
    void projectReplaced();
    // Before an export: asks when the project has errors. False when it does not go on.
    [[nodiscard]] bool confirmExportWithErrors();
    // After a save: errors that came up since the project was opened are the editor's (or a
    // plugin's) fault; the author is asked to report them, with the steps since the last save.
    void reportNewErrors(const std::vector<document::ProjectFinding>& findings,
                         const QStringList& steps);
    // Before an export: in a project with ambient lighting, frames without speaker lights
    // (edit::framesMissingAmbientLighting()) are offered the ambient lighting, or listed.
    // False when the export does not go on.
    [[nodiscard]] bool remindOfMissingAmbientLighting();
    // The author the exported cROMc names when the license's attribution is empty: the name in
    // Settings -> Projects, or else the GitHub account of the signing certificate; empty
    // without either.
    [[nodiscard]] QString exportAuthorName() const;
    // Who the exported cROMc names (CromcHeaderDialog::credits()).
    [[nodiscard]] CromcHeaderDialog::Credits exportCredits() const;
    // Edit -> Edit Signing Notice: goes to the signing notice, adding it first if needed.
    void editSigningNotice();
    // See FrameTesterDialog.
    void openFrameTester();
    // The selected frames as an animated GIF, see GifExport.h.
    // withOriginals: each original frame above its colorized picture; bothPlanes: the 128x32
    // and the 256x64 picture (GifExportOptions).
    void exportAnimatedGif(bool withOriginals = false, bool bothPlanes = false);
    // View -> Output To DMD, see DmdOutput.h.
    void setDmdOutputEnabled(bool enabled);
    // File -> Settings (the application menu on macOS), opened at the page.
    // Settings -> Signing's certificate request through the GitHub login (CertificateRequest).
    void connectCertificateRequest(SigningSettingsPage& page);
    void checkCertificateRequest(QPointer<SigningSettingsPage> page,
                                 const PendingCertificateRequest& pending);
    [[nodiscard]] QString waitingForCertificateText(int issue) const;
    void editSettings(SettingsDialog::Page page);
    void sendDmdPicture();
    // Copy and Paste on the sprite canvas, see edit/SpriteClipboard.h.
    [[nodiscard]] render::Resolution spriteCanvasPlane(std::size_t spriteIndex) const;
    void copySpriteToClipboard();
    // The sprite canvas in dynamic paint mode: pixels into the sprite panel's dynamic set, or
    // out of any (erase).
    // Paint Transparent: strokes make HD sprite pixels transparent, with cover (Shift) opaque
    // again where the original is.
    void paintSpriteHdTransparency(std::size_t spriteIndex,
                                   render::Resolution resolution,
                                   const std::vector<render::Point>& pixels,
                                   bool cover);
    void paintSpriteDynamic(std::size_t spriteIndex,
                            const std::vector<render::Point>& pixels,
                            bool erase);
    void pasteClipboardIntoSprite();
    // Writes libserum's output for the current frame, see RuntimeView.
    void exportCurrentFramePng();
    // File -> Export Frames PNG...: the selected frames or a range, as shown or their content
    // only.
    void exportFramesPng();
    void importImageIntoSelectedFrames();
    void importImageFromClipboard();
    // File -> Import Movie Clip Into Selected Frames: a picture of a clip per selected frame.
    void importMovieIntoSelectedFrames();
    // The Images window (ImageImportDialog) for a still picture or a clip, and its result
    // written into the selection of the selected frames or into the selected background, on
    // the chosen planes (HD created where it is missing).
    // The window stays open beside the editor (issue #66); Import writes into what is selected
    // then (importTarget()).
    void importPicture(const QImage& still, const QString& name, std::unique_ptr<VideoClip> clip,
                       bool toBackground);
    struct ImportTarget;
    [[nodiscard]] std::optional<ImportTarget> importTarget(bool toBackground) const;
    void runImport(const ImageImportDialog& dialog, const ImportTarget& target);
    // Opens a project file, offering its autosave when that is newer (see Autosave.h).
    void loadProject(const QString& projectPath);
    // Reads the project file at readPath (the project file, or an autosave): it is then the
    // project of projectPath (none when empty), with unsaved changes when recovered.
    void loadProjectFile(const QString& readPath, const QString& projectPath, bool recovered);
    // Opens the files of an earlier editor (a .cROM or .cRZ with its .cRPX or .cRP): the
    // project is converted and has no project file until it is saved.
    void loadLegacyProject(const QString& cromPath, const QString& crpPath);
    // Makes a loaded document the open project; false (with a message) when it failed.
    bool takeLoadedProject(legacy::LegacyDocumentLoadResult result,
                           const QString& projectPath,
                           const QString& sourcePath,
                           bool recovered);
    [[nodiscard]] std::optional<Autosaver::Job> autosaveJob();
    void autosaveFinished(const QString& path,
                          uint64_t revision,
                          const legacy::LegacySaveResult& result);
    // Changes were discarded: the autosave holding them is not offered again.
    void forgetAutosave();
    // A project file, or the files of an earlier editor (makeRecentProjectEntry()).
    void rememberRecentProject(const QString& entry);
    void refreshRecentProjectsMenu();
    void setStatusText(const QString& text);
    void setFrameStatusText(const QString& text);
    void refreshProjectSummary();
    void refreshFrameList(std::optional<std::size_t> selectedFrameIndex = std::nullopt);
    [[nodiscard]] QString frameListItemText(std::size_t frameIndex) const;
    // The frame list row of a frame, through m_frameRows; nullptr when it is not listed.
    [[nodiscard]] QListWidgetItem* frameListItem(std::size_t frameIndex) const;
    void rebuildFrameRows();
    // The partners' avatars on the frames they work on (FrameListWidget::setClaimBadges()).
    void updateFrameClaimBadges();
    // References of the frame the runtime cannot follow (dangling IDs, a gap in the sprite
    // slots), one line each; empty if there are none.
    [[nodiscard]] QStringList frameReferenceProblemTexts(std::size_t frameIndex) const;
    // See ProjectDocument::rendersHdPlaneOnly(): there are no SD mode and no SD fallbacks, and
    // the 256x64 data cannot be removed.
    [[nodiscard]] bool isHdOnlyProject() const;
    // See ProjectDocument::editsOriginalPlaneOnly(): there is no extra plane at all.
    [[nodiscard]] bool isOriginalPlaneOnlyProject() const;
    // Whether "HD" and "SD" are shown at all, see PlaneLabels.h.
    [[nodiscard]] bool showsHdAndSd() const;
    // "SD" or "HD"; the plane's size in a project with one plane.
    [[nodiscard]] QString planeName(render::Resolution resolution) const;
    // Why the runtime shows nothing for the frame of an HD-only project; empty otherwise.
    [[nodiscard]] QString frameHdGapsText(std::size_t frameIndex) const;
    // The gaps of frameHdGapsText() and what "inactive" means, for a frame list item.
    [[nodiscard]] QString frameListItemToolTip(std::size_t frameIndex) const;
    // A frame's "inactive" marker in the list and the status line follows an edit.
    void updateInactiveFrameMarker(std::size_t frameIndex);
    void updateFrameFilterChoices();
    [[nodiscard]] bool frameMatchesFilter(std::size_t frameIndex) const;
    // Whether an automatic speaker light of the frame is no longer what its colors give.
    [[nodiscard]] bool ambientLightingOutOfDate(std::size_t frameIndex) const;
    // After the speaker lights of these frames changed: the filter's ambient lighting entries,
    // and the strip when it is filtered by them.
    void refreshAfterLightsChanged(const std::vector<std::size_t>& frameIndices);
    [[nodiscard]] std::optional<std::size_t> currentFrameIndex() const;
    [[nodiscard]] std::vector<std::size_t> selectedFrameIndices() const;
    // The sprites selected in the sprite list, ascending; the current sprite when none is.
    [[nodiscard]] std::vector<std::size_t> selectedSpriteIndices() const;
    // Assign with several sprites selected: each onto the selected frames (issue #38).
    void assignSelectedSpritesToFrames(const std::vector<std::size_t>& sprites);
    // Delete with several sprites selected: all of them, one undo step.
    void deleteSprites(const std::vector<std::size_t>& sprites);
    void selectFrame(int frameIndex);
    void updateResolutionMode();
    // Enabled state of the SD/HD, overlay and tool buttons: off while the Runtime view is on.
    void updateCanvasModeButtons();
    void setDrawingTool(DrawingTool tool);
    // After a pick: the tool chosen before Pick is back (PickToolReturn).
    void pickDone();
    void setActiveDrawColor(uint16_t rgb565);
    void updateFrameMetadataControls();
    // The section and trigger boxes above the frame list, see SectionBar.
    void updateSectionControls();
    void recordSectionsEdit(std::unique_ptr<edit::EditCommand> command, const QString& status);
    void nameSectionAtCurrentFrame();
    void deleteCurrentSection();
    void orderSections();
    void updateMaskControls();
    // The comparison side of the Mask page, see SameFramesPanel. The same frames are worked
    // out only while the page is shown.
    void updateSameFrameControls();
    // Marks the frames' rows in the frame list (FrameListWidget::setMarkedRows()).
    void markFramesInList(const std::vector<std::size_t>& frameIndices);
    void updateSameFrameCounts();
    void updateSpotCommonOverlay();
    enum class SameFrameDeletion {
        SameAsCurrent,
        SameAsSelected,
        AllDuplicates,
    };
    void deleteSameFrames(SameFrameDeletion deletion);
    void writeCommonPixelsToNewMask();
    void writeCommonPixelsToMask();
    void showFramesUsingMask();
    void selectFramesUsingMask();
    // Makes the frame the current one if the frame filter lists it.
    void goToFrame(std::size_t frameIndex);
    // The bookmarks (edit/Bookmarks.h): of the current frame, and to the next or previous one
    // the frame filter shows.
    void toggleCurrentFrameBookmark();
    void goToBookmark(bool forward);
    void updateBookmarkActions();
    // The toolbar's tooltips name the keys of these entries, which can be changed.
    void updateShortcutToolTips();
    void updateBackgroundControls();
    void updatePaintTargetMode();
    void setPaintTarget(PaintTarget target);
    void paintTargetChanged();
    void setCurrentFrameComparisonMaskId(int maskId);
    void setCurrentFrameShapeComparisonMode(int mode);
    void setCurrentFrameBackgroundId(int backgroundId);
    // Sets the trigger of that kind on the selected frames, skipping frames that have one of
    // another kind; kNoTriggerId clears it on the frames that have one of that kind.
    void setSelectedFramesTrigger(document::TriggerKind kind, uint32_t triggerId);
    void setCurrentFrameDurationMs(int durationMs);
    struct FrameEditCount {
        int changed = 0;
        int skipped = 0;
    };
    // Sets the attribute on every selected frame, one undoable command per frame. Frames that
    // already have the value are left alone; frames the attribute cannot apply to are skipped.
    // skip: frames the edit leaves alone, counted as skipped.
    FrameEditCount editSelectedFramesAttribute(
        edit::FrameAttribute attribute,
        uint32_t value,
        const std::function<bool(std::size_t frameIndex)>& skip = {});
    void updateFrameStatusText();
    void leaveSpriteCanvas();
    void assignSelectedMaskToFrames();
    void editAssignedMask();
    void assignSelectedBackgroundToFrames();
    // Edit BG and a double click on a background: the background on the canvas. fromFrame (Edit
    // BG): the current frame's own background when it has one, else the selected one.
    void editAssignedBackground(bool fromFrame = false);
    // Ends editing a background: the current frame is edited again.
    void editFrameInsteadOfBackground();
    void copyCurrentFrameToSelectedBackground();
    void copySelectedBackgroundToFrames();
    void importImageIntoSelectedBackground();
    // The Background section's Create HD and Remove HD, for the selected background.
    void createSelectedBackgroundHd();
    // Shows only the right sidebar's sections that serve the canvas shown: the frame, a
    // background being edited, or the sprite editor.
    void updateInspectorSections();
    // The Team section: what it shows, and the bell on its header for shared changes to merge.
    void updateTeamSection();
    // The left sidebar's Scene section: shown with the scene of the frame on the canvas.
    // reload: the scene changed (unapplied changes go).
    void updateSceneSettingsSection(bool reload);
    // Edit Scene and the Scene section's Apply: the scene as given; its frames follow (after a
    // question when frames go).
    void changeScene(uint16_t sceneId, const document::SceneDefinition& scene);
    // The Frame section's Tags field changed: edit::retaggedFrame() on every selected frame,
    // a step in each frame's settings history.
    void setSelectedFramesTags(const QString& text);
    // The events replace those of the selected frames, one undo step per frame.
    void setSelectedFramesDofEvents(const document::DofEvents& events);
    // The toolbar's < and >: what the canvas showed before (frames, backgrounds, sprites).
    [[nodiscard]] CanvasPlace currentCanvasPlace() const;
    void noteCanvasPlace(bool frameRested = false);
    void goBackOrForward(bool back);
    void showCanvasPlace(const CanvasPlace& place);
    void updateHistoryButtons();
    // Leave Scene: back to the latest place whose timeline is not a scene's.
    void leaveSceneTimeline();
    // The Filter row of the Create HD windows, set to the filter used last.
    QComboBox* addUpscaleFilterRow(QDialog& dialog, QVBoxLayout& layout) const;
    // Asks for the filter; false when cancelled. The choice becomes m_createHdFilter.
    bool askUpscaleFilter(const QString& title, const QString& text);
    void removeSelectedBackgroundHd();
    void exportSelectedBackgroundPng();
    void assignSelectedSpriteToCurrentSlot();
    void captureSelectedSpriteFromCurrentFrame();
    void removeCurrentSpriteSlot();
    // The sprite of the current frame's selected slot one slot earlier (step -1) or later (+1)
    // in every selected frame that has it, changing places with the sprite there.
    void moveCurrentSpriteSlot(int step);
    // The bounds of the Min/Max fields, or drawn ones (a rectangle on the original frame while
    // Show Bounds is on), for the selected slot of all selected frames that have a sprite in it.
    void setCurrentSpriteSlotBounds(std::optional<SpriteSlotBounds> drawn = std::nullopt);
    // The sprite section's Bounds To All Slots: the selected slot's bounds for every slot with a
    // sprite of the selected frames, an undo step per frame.
    void setBoundsOfAllSpriteSlots();
    // The Sprite section's offset for the selected slot of every selected frame with a sprite
    // in it.
    void setCurrentSpriteSlotOffset();
    void setCurrentSpriteName(const QString& name);
    // False, with a message, for a name a sprite cannot take; renamedSprite as checkSpriteName.
    [[nodiscard]] bool acceptsSpriteName(const QString& name,
                                         std::optional<std::size_t> renamedSprite);
    void setCurrentSpriteDetectionArea();
    // False, with a message, for an area that holds no four pixels of the sprite in a row.
    [[nodiscard]] bool acceptsSpriteDetectionArea(std::size_t sprite,
                                                  document::SpriteDetectionArea area);
    void clearCurrentSpriteDetectionArea();
    void createCurrentSpriteHd();
    void removeCurrentSpriteHd();
    void createCurrentFrameHd();
    // HD-only project: creates what the frame lacks, without a dialog; nothing is upscaled.
    void createSelectedFramesHdFromOriginal();
    void removeCurrentFrameHd();
    void updateDynamicColorControls();
    void updateDynamicShadowControls();
    void dynamicSetChanged(int setIndex);
    // color: the new color (dropped from the palette); none asks for it.
    void editDynamicColor(std::size_t originalColorIndex,
                          std::optional<uint16_t> color = std::nullopt);
    // Issue #45: two colors dragged onto each other swap places, in each selected frame with
    // dynamic data, in the rotation of each selected frame long enough, in the palette, in the
    // sprite's set and in the edit colors; each as one step.
    void swapDynamicColors(std::size_t from, std::size_t to);
    void swapSpriteDynamicColors(std::size_t from, std::size_t to);
    void swapCurrentColorRotationColors(std::size_t slotIndex, std::size_t from, std::size_t to);
    void swapCurrentPaletteColors(std::size_t from, std::size_t to);
    void swapEditColors(std::size_t from, std::size_t to);
    // Issue #77: Shift+drag of a color onto another one blends the colors between the two,
    // from the dragged one to the other (edit::blendColorsBetween()), in the same places and
    // steps as a swap; each frame blends between its own two colors.
    void blendDynamicColors(std::size_t from, std::size_t to);
    void blendSpriteDynamicColors(std::size_t from, std::size_t to);
    void blendCurrentColorRotationColors(std::size_t slotIndex, std::size_t from, std::size_t to);
    void blendCurrentPaletteColors(std::size_t from, std::size_t to);
    void blendEditColors(std::size_t from, std::size_t to);
    void setDynamicSetOriginalOnly(bool originalOnly);
    void setDynamicShadowDirectionBit(uint8_t bit, bool enabled);
    // The shadow directions of the selected set as a whole (`Stern` of the Dynamic Sets section).
    void setDynamicShadowDirections(uint8_t direction);
    // Gives the selected set of every selected frame with dynamic data the directions newOf
    // makes of its own; one step.
    void applyDynamicShadowDirections(const std::function<uint8_t(uint8_t)>& newOf);
    void editDynamicShadowColor();
    void updateColorRotationControls();
    void setCurrentColorRotationLength(std::size_t slotIndex, int length);
    void setCurrentColorRotationDelayMs(std::size_t slotIndex, int delayMs);
    void editCurrentColorRotationColor(std::size_t slotIndex, std::size_t colorIndex);
    void clearCurrentColorRotationSlot(std::size_t slotIndex);
    void updatePaletteControls();
    void setCurrentPaletteName(const QString& paletteName);
    void pickCurrentPaletteColor(std::size_t colorIndex);
    void editCurrentPaletteColor(std::size_t colorIndex);
    void setCurrentPaletteColor(std::size_t colorIndex, uint16_t rgb565);
    void applyCurrentPaletteGradient();
    void setFavoriteDrawColor(std::size_t favoriteIndex, uint16_t rgb565);
    void editFavoriteColor(std::size_t favoriteIndex);
    // Edit colors and color sets, see EditColorBar and ColorSetPanel. A selected slot makes
    // its edit color the draw color, also after the edit color changes; any other choice of
    // draw color (favorite, palette, pipette) leaves no slot selected.
    void selectEditColorSlot(std::size_t slot);
    void editEditColor(std::size_t slot);
    void setEditColor(std::size_t slot, uint16_t rgb565);
    void setDrawColorMode(edit::DrawColorMode mode);
    // Records the change of the edit colors and color sets as one undoable step.
    void commitEditorColors(document::ColorSetTables after, const QString& statusText);
    void storeColorSet(std::size_t setIndex);
    void loadColorSet(std::size_t setIndex);
    void deactivateColorSet(std::size_t setIndex);
    void renameColorSet(std::size_t setIndex, const QString& name);
    void copyEditColorsToDynamicSet();
    void copyDynamicSetToEditColors();
    // The pipette with Shift (Win32 behaviour): selects the edit color slot of the color.
    void pickEditColorSlot(uint16_t rgb565);
    void updateEditColorControls(bool projectChanged);
    void paintSpriteColorizedPixel(std::size_t spriteIndex,
                                   render::Resolution resolution,
                                   int x,
                                   int y,
                                   bool erase);
    void paintSpriteColorizedPixels(std::size_t spriteIndex,
                                    render::Resolution resolution,
                                    const std::vector<render::Point>& pixels,
                                    bool erase);
    void pickSpriteColorizedPixel(std::size_t spriteIndex,
                                  render::Resolution resolution,
                                  int x,
                                  int y);
    void floodFillSpriteColorized(std::size_t spriteIndex,
                                  render::Resolution resolution,
                                  int x,
                                  int y);
    void setSpriteDependentViewsDirty();
    void applyPendingSpriteDependentViews();
    [[nodiscard]] uint8_t activeDynamicSet() const;
    [[nodiscard]] PaintTarget activePaintTarget() const;
    [[nodiscard]] CanvasEditContext canvasEditContext() const;
    [[nodiscard]] CanvasEditOutputs canvasEditOutputs();
    // Copy and paste and the selection helpers of the Edit menu, see EditMenuActions,
    // PasteModeController and EditHelpersController.
    [[nodiscard]] PasteModeOutputs pasteModeOutputs();
    [[nodiscard]] EditHelpersOutputs editHelpersOutputs();
    void createSelectionActions(QMenu* editMenu);
    void updateEditMenuActions();
    // The helpers work on the frame canvas only; says so in the status line otherwise.
    [[nodiscard]] bool canUseFrameCanvasHelpers();
    void startPaste(edit::PasteMode mode);
    void showAutoSelectDialog();
    void showAutoCopyDialog();
    void runScrollingAutoFill();
    // A press on the colorized frame before it becomes a click or stroke: stamps in paste mode
    // and picks the pixel of Select By Color or Recolor. True when it took the press.
    bool interceptCanvasPress(render::CanvasHit hit, Qt::KeyboardModifiers modifiers);
    // Tab on the canvas, or with the mouse over it: the original in place of the colorization
    // and back.
    bool handleOriginalToggleKey(QObject* watched, QEvent* event);
    void colorizedCanvasClicked(render::CanvasHit hit, bool erase);
    [[nodiscard]] bool selectsWithPress() const;
    [[nodiscard]] bool selectsNonBlackOnly() const;
    enum class PendingCanvasClick {
        None,
        SelectByColor,
        Recolor,
    };
    void armCanvasClick(PendingCanvasClick click);
    // Returns false, without committing, when there is nothing to change.
    bool commitPixelChanges(const edit::EditLayer& layer, std::vector<edit::PixelChange> changes);
    void commitEdit(std::unique_ptr<edit::EditCommand> command);
    // For a command that has been applied already.
    void recordEdit(std::unique_ptr<edit::EditCommand> command);
    // Applied commands of several frames, each into the history of its frame, with one refresh.
    void recordFrameEdits(std::vector<std::unique_ptr<edit::EditCommand>> commands);
    // Records a command the caller has already shown the effects of.
    void pushEdit(std::unique_ptr<edit::EditCommand> command);
    void refreshAfterEdit(const edit::EditCommand& command);
    // Adding and deleting records, see edit::StructureCommand. The delete functions ask
    // before they delete.
    void deleteSelectedFrames();
    // The project's time from its stored total on (a project was opened or created).
    void startProjectClock();
    // The zoom display and buttons follow the canvas that is shown.
    [[nodiscard]] bool spriteCanvasShown() const;
    void updateZoomButton();
    // Space over the canvas: panning with the mouse while it is held.
    bool handleSpacePanning(QEvent* event);
    // W held for selecting non-black pixels only; true when the event is the canvas'.
    bool handleNonBlackKey(QObject* watched, QEvent* event);
    void endSpacePanning();
    // A slice of packing, when the editor has been idle for a while.
    void packIdleBlocks();
    // Hands the project's <rom>.pup.csv, if it has one, to the Runtime view and frame tester.
    void updateRuntimeSceneFile();
    // The stored total and the time since the project was opened, in ms.
    [[nodiscard]] uint32_t projectTimeMs() const;
    // The time of this session counted so far, and each author's time with it.
    [[nodiscard]] uint64_t sessionTimeMs() const;
    [[nodiscard]] std::map<std::string, uint64_t> authorTimesMs() const;
    // The name a save gives the author: Settings -> Projects -> Your name, in a team project
    // without one the GitHub login.
    [[nodiscard]] QString authorName() const;
    void updateTimeLabel();
    // Edit -> New Frame From Original Colors (Win32 "To Source Frame").
    void addSourceFrame();
    // Edit -> Copy Frame Settings: the current frame's chosen settings replace those of the
    // other selected frames (edit::copyFrameSettings()), one undo step.
    // chosen: the parts the dialog starts with, see FrameSettingsDialog.
    // Edit -> Duplicate Frame (issue #69).
    void duplicateCurrentFrame();
    void copyFrameSettings(
        std::optional<std::vector<edit::FrameSettingsPart>> chosen = std::nullopt);
    // Asks for the duration and deletes the selected frames that are shorter.
    void deleteSelectedFramesShorterThan();
    // note: what chose the frames, for the question; empty for the selection itself.
    void deleteFrames(const std::vector<std::size_t>& frameIndices, const QString& note);
    // Moving the selected frames, see edit::moveFrames(): before the frame of a frame list
    // row (count() for behind the last frame), one row up or down, or before a frame number
    // the user gives.
    void moveSelectedFramesBeforeRow(int row);
    void moveSelectedFramesUp();
    void moveSelectedFramesDown();
    void moveSelectedFramesTo();
    // Returns whether the frames moved.
    bool moveFrames(const std::vector<std::size_t>& frameIndices,
                    std::size_t beforeFrame,
                    bool joinSection = true);
    // Frames marked to be moved (edit/FrameMoveMarks.h), and moving them before or behind a
    // frame. The marks end with a move that ran.
    void markSelectedFramesToMove();
    void moveMarkedFrames(std::size_t frame, bool behind);
    void clearFrameMoveMarks();
    // The strip's outlines, the count of the frame status text and the actions.
    void updateFrameMoveMarks();
    void updateFrameMoveMarkActions();
    // Goes to the frame to go on with after the latest frame move, in any way it was made.
    void goToFrameLeftBehind();
    // The frame list's menu; a frame at the position (viewport coordinates) is what the marked
    // frames can go before or behind.
    void showFrameListMenu(const QPoint& position);
    // After a frame move ran in either direction: the moved frames are selected where they
    // are now, and every view is refreshed.
    void refreshAfterFrameMove(const edit::FrameMoveCommand& command);
    void addSprite();
    // Asks for a name and adds the sprite; its index, or nothing when none was added.
    std::optional<std::size_t> addNamedSprite();
    void deleteSelectedSprite();
    void addBackgroundFromCurrentFrame();
    void deleteSelectedBackground();
    void addComparisonMask();
    void deleteSelectedComparisonMask();
    [[nodiscard]] bool confirmDeletion(const QString& title,
                                       const QString& question,
                                       const QString& consequences);
    // For a command that has been applied already.
    void recordStructureEdit(std::unique_ptr<edit::StructureCommand> command);
    // After a structure command ran in either direction: stops playback, drops the canvas
    // selections, moves the frame, mask, background or sprite selection to the added or
    // restored record or to the neighbour of a deleted one, and refreshes every view.
    // The status of a structure edit, with a note when old structure undo steps were dropped
    // to stay within the undo memory limit (edit::UndoHistories).
    void showStructureEditStatus(const QString& message, int timeoutMs);
    void refreshAfterStructureEdit(const edit::StructureCommand& command);
    // Texts and thumbnails of the frame list rows after a change that leaves the frames
    // where they are; the list is rebuilt only if other frames match the filter now.
    void refreshFrameListItems();
    // Makes the frame, or the nearest listed frame behind it, the current one.
    void selectFrameNear(std::size_t frameIndex);
    // Enabled state of the Delete Frames actions and of New and Delete on the browser pages.
    void updateStructureControls();
    [[nodiscard]] std::vector<edit::HistoryKey> currentHistoryKeys() const;
    [[nodiscard]] std::optional<std::size_t> currentComparisonMaskIndex() const;
    [[nodiscard]] bool isComparisonMaskModeActive() const;
    // The plane dynamic masks, colors and shadows are edited on, whatever the editing mode:
    // see ProjectDocument::dynamicPlane().
    [[nodiscard]] render::Resolution dynamicPlane() const;
    // False in HD mode of an ordinary project: the dynamic zones are those of the SD plane
    // and are not shown or painted over the HD frame.
    [[nodiscard]] bool isDynamicPlaneActive() const;
    // The Dynamic mode: the zones are shown and the left button paints them (not with
    // DynamicZoneOptions::leftPaintsColors, where the toggle only shows them).
    [[nodiscard]] bool isDynamicMaskModeActive() const;
    // The Dynamic toggle is on: the zones are shown.
    [[nodiscard]] bool areDynamicZonesShown() const;
    [[nodiscard]] CanvasModes canvasModes() const;
    // A right press on the canvas: whether it starts a stroke of the dynamic zones. Shows the
    // zones first when they are hidden, and says in the status bar why it does not paint.
    [[nodiscard]] bool rightPressStartsDynamicStroke(const render::CanvasHit& hit);
    // A right press on the sprite canvas: whether it starts a stroke of the sprite's dynamic
    // zones (as rightPressStartsDynamicStroke()).
    [[nodiscard]] bool rightPressStartsSpriteDynamicStroke();
    // After the Mask or Dynamic toggle or the options changed: the zones on the original, the
    // Dynamic toggle's tool tip.
    void updateDynamicZoneDisplay();
    [[nodiscard]] bool isBackgroundMaskModeActive() const;
    [[nodiscard]] std::optional<std::size_t> selectedPaletteIndex() const;
    // The color picker, with the project's palettes to pick a color from.
    [[nodiscard]] std::optional<uint16_t> pickColor(uint16_t initialRgb565, const QString& title);
    [[nodiscard]] std::optional<std::size_t> selectedBackgroundIndex() const;
    [[nodiscard]] std::optional<std::size_t> currentBackgroundIndex() const;
    [[nodiscard]] bool isBackgroundImageTargetActive() const;
    [[nodiscard]] std::optional<std::size_t> currentSpriteIndex() const;
    [[nodiscard]] bool isSpriteCanvasActive() const;
    // anywhere: the most recent step of the whole project (Edit -> Undo, Ctrl/Cmd+Z), after
    // going to its frame; otherwise the most recent of the current context's histories (Edit ->
    // Undo Here, Ctrl/Cmd+Alt+Z).
    void runUndoRedo(bool anywhere, bool undoing);
    [[nodiscard]] QString undoRedoStatusText(const edit::EditCommand& command,
                                             bool undoing) const;
    // The step as the commit message of Save to GitHub lists it ("Undo: ..." for an undo).
    [[nodiscard]] QString changeLogText(const edit::EditCommand& command) const;
    void logChange(const QString& step);
    // File -> Save to GitHub...: the dialog, then the save and the commit.
    void saveToGitHub();
    // The repository the project is saved to on GitHub ("owner/name"), kept on this computer
    // by the project's ID; empty for none. everySave: every Save commits to it too.
    [[nodiscard]] QString gitHubRepository() const;
    [[nodiscard]] bool gitHubEverySave() const;
    void setGitHubRepository(const QString& repository, bool everySave);
    // Commits the saved project (its file or folder as it is now) to the repository, with the
    // steps since the last save; after the commits still being sent.
    void commitToGitHub(const QString& repository, const QString& firstLine,
                        const QStringList& steps);
    // The commit the project was last committed to or opened from (hex), kept with the
    // repository: a push on top of another one is refused (another computer saved meanwhile).
    [[nodiscard]] static QByteArray gitHubBase(const document::ComponentId& projectId);
    static void setGitHubBase(const document::ComponentId& projectId, const QByteArray& commit);
    void pushGitHubCommit(const QString& repository,
                          std::map<QString, QByteArray> files,
                          const GitAuthor& author,
                          const QString& message,
                          const QByteArray& basedOn,
                          const document::ComponentId& projectId,
                          std::function<void()> finished);
    // File -> Open from GitHub...: a version of a repository as an unpacked project here.
    // restore: File -> Restore an Earlier Version..., the project's own repository and folder.
    void openFromGitHub(bool restore = false);
    // The version of the repository a project folder holds (opened or committed from it), so
    // that opening it again needs no download.
    [[nodiscard]] static QByteArray folderGitHubVersion(const QString& folder);
    static void setFolderGitHubVersion(const QString& folder, const QByteArray& commit);
    // After a project with a repository opened: says so when GitHub has a newer version.
    void checkGitHubVersion();
    // Every push goes through here: one user action is one undo step (UndoHistories groups).
    std::size_t pushToHistory(const edit::HistoryKey& key,
                              std::unique_ptr<edit::EditCommand> command);
    void undo(bool anywhere = false);
    void redo(bool anywhere = false);
    // Shows the frame (and plane) an undo or redo of the history changes.
    void goToHistory(const edit::HistoryKey& key);
    void updateUndoRedoActions();
    void updateProjectHeaderStatus();
    // The frame's thumbnail is out of date, see LazyListIcons::invalidate().
    void updateFrameThumbnail(std::size_t frameIndex);
    void updateFrameListItem(std::size_t frameIndex);
    // The same for several frames; the list is rebuilt once if it has to be.
    void updateFrameListItems(const std::vector<std::size_t>& frameIndices);
    void updateFrameListItemText(std::size_t frameIndex);
    void refreshComponentBrowsers();
    // The left sidebar's filter of its lists (rows stay hidden, a row carries its record in
    // Qt::UserRole): every asset, those the current frame uses, those no frame uses, or every
    // asset with those the current frame uses first (putRecordsFirst()).
    enum class AssetFilter { All = 0, CurrentFrame = 1, Unused = 2, CurrentFrameFirst = 3 };
    [[nodiscard]] AssetFilter assetFilter() const;
    void applyAssetFilter();
    // What the frames use, taken again only when the project changed. Needs a document.
    [[nodiscard]] const edit::AssetUse& currentAssetUse();
    // The rows of the masks, backgrounds and sprites no frame uses get the badge "Unused".
    void markUnusedAssets();
    // Why a frame of a scene takes no sprites (ProjectDocument::stripSceneFrame()).
    [[nodiscard]] QString sceneFrameTakesNoSpritesText() const;
    // The mask's picture in the left sidebar: the current frame's original under it.
    [[nodiscard]] QIcon maskIcon(std::size_t maskIndex) const;
    // Updates what follows the current frame in the left sidebar (see m_frameRestTimer).
    void updateFrameRestViews();
    // The mask browser icon of the mask follows its pixels; several edits before the event
    // loop runs again redraw it once.
    void scheduleMaskIconUpdate(std::size_t maskIndex);
    void updatePendingMaskIcons();
    void updateMaskBrowserSelection();
    void updateBackgroundBrowserSelection();
    void updateSpriteBrowserSelection();
    void updatePaletteBrowserSelection();
    void updatePlaybackControls();
    void setPlaybackRunning(bool running);
    void advancePlaybackFrame();
    // The Runtime view shows libserum's output for the current frame on the canvas, see
    // RuntimeView. While it is on nothing can be edited on the canvas.
    void setRuntimeViewEnabled(bool enabled);
    void setRuntimeViewRows(runtime::PlaneRequest rows);
    // Actions, tool buttons and the status line follow the view's state.
    void updateRuntimeViewControls();
    // The frames playback goes through from the current one on, in list order.
    [[nodiscard]] std::vector<std::size_t> playbackFrameOrder() const;
    // Shows the current frame through libserum now and starts its color rotations.
    void startRuntimeRotations();
    void stepRuntimeRotations();
    [[nodiscard]] int playbackIntervalForCurrentFrame() const;
    [[nodiscard]] DmdRenderOptions currentDmdRenderOptions() const;
    // How DMD pixels are drawn (Settings -> Appearance), kept for the next start.
    DmdRenderOptions m_dmdRenderOptions = loadDmdRenderOptions();
    // How dynamic zones are painted (Settings -> Appearance), kept for the next start.
    DynamicZoneOptions m_dynamicZoneOptions = loadDynamicZoneOptions();
    void updateDmdRenderOptions();
    // The off pixel color changed: everything that shows original frames in pictures it keeps.
    void refreshOriginalPictures();
    void updateSpriteControls();
    [[nodiscard]] bool isSpriteCaptureSelectionModeActive() const;

    QAction* m_undoAction = nullptr;
    QAction* m_redoAction = nullptr;
    QAction* m_undoAnywhereAction = nullptr;
    QAction* m_exportGifBothPlanesAction = nullptr;
    QAction* m_exportGifAllAction = nullptr;
    QAction* m_redoAnywhereAction = nullptr;
    QAction* m_saveAction = nullptr;
    QAction* m_addFramesFromDumpAction = nullptr;
    QAction* m_deleteFramesAction = nullptr;
    QAction* m_sourceFrameAction = nullptr;
    QAction* m_duplicateFrameAction = nullptr;
    // The Images window while it is open, and the picture or clip it imports from.
    QPointer<ImageImportDialog> m_importDialog;
    std::unique_ptr<VideoClip> m_importClip;
    QImage m_importStill;
    QAction* m_copyFrameSettingsAction = nullptr;
    QAction* m_editSigningNoticeAction = nullptr;
    QAction* m_checkProjectAction = nullptr;
    // The same in the frame list's menu, with the Delete and Backspace keys.
    QAction* m_deleteFramesListAction = nullptr;
    QAction* m_deleteShortFramesAction = nullptr;
    QAction* m_moveFramesUpAction = nullptr;
    QAction* m_moveFramesDownAction = nullptr;
    QAction* m_moveFramesToAction = nullptr;
    QAction* m_markFramesToMoveAction = nullptr;
    QAction* m_moveMarkedFramesBeforeAction = nullptr;
    QAction* m_moveMarkedFramesBehindAction = nullptr;
    QAction* m_clearFrameMoveMarksAction = nullptr;
    QAction* m_goToFrameLeftBehindAction = nullptr;
    // See edit::frameLeftBehindByMove(): of the latest frame move.
    std::optional<document::ComponentId> m_frameLeftBehind;
    edit::FrameMoveMarks m_frameMoveMarks;
    // The marked frames the project has, also those a filter hides.
    std::size_t m_frameMoveMarkCount = 0;
    QAction* m_historyBackAction = nullptr;
    QAction* m_historyForwardAction = nullptr;
    QToolButton* m_zoomOutButton = nullptr;
    QToolButton* m_zoomInButton = nullptr;
    std::unique_ptr<KeyboardShortcuts> m_shortcuts;
    QAction* m_toggleBookmarkAction = nullptr;
    QAction* m_nextBookmarkAction = nullptr;
    QAction* m_previousBookmarkAction = nullptr;
    // The canvas zoom in the toolbar; a click shows the whole frame.
    QToolButton* m_zoomButton = nullptr;
    // Help -> Handbook, created when first asked for.
    HandbookWindow* m_handbookWindow = nullptr;
    HandbookWindow* m_tutorialWindow = nullptr;
    PluginLogWindow* m_pluginLogWindow = nullptr;
    ProjectCheckWindow* m_projectCheckWindow = nullptr;
    document::KnownErrors m_knownErrors;
    PupTesterWindow* m_pupTesterWindow = nullptr;
    QAction* m_runtimeViewAction = nullptr;
    QAction* m_helperLinesShownAction = nullptr;
    // Puts the sections with a window of their own back; enabled while there are any.
    QAction* m_dockSectionsAction = nullptr;
    QAction* m_sectionsWindowAction = nullptr;
    QAction* m_originalInPlaceAction = nullptr;
    QAction* m_runtimeRows32Action = nullptr;
    QAction* m_runtimeRows64Action = nullptr;
    QMenu* m_recentProjectsMenu = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_frameStatusLabel = nullptr;
    // The assets on the left: Masks, Backgrounds, Sprites, in sections that open and close.
    // The sections window, for sections of both sidebars.
    std::unique_ptr<SectionBoard> m_sectionBoard;
    SectionStack* m_leftBrowserTabs = nullptr;
    // The right sidebar's sections.
    SectionStack* m_inspectorSections = nullptr;
    // What the drawing tools edit: the frame, or the selected background (Edit BG).
    PaintTarget m_paintTarget = PaintTarget::Frame;
    CanvasHistory m_canvasHistory;
    // While the history shows a place: nothing is noted.
    bool m_showingCanvasPlace = false;
    QToolButton* m_historyBackButton = nullptr;
    QToolButton* m_historyForwardButton = nullptr;
    QToolButton* m_leaveSceneButton = nullptr;
    // The scene whose frames the filter's SceneTimeline entry lists.
    std::optional<uint16_t> m_sceneTimeline;
    // Puts the SceneTimeline entry for the scene in the filter (or takes it out for none).
    void setSceneTimelineEntry(std::optional<uint16_t> sceneId);
    FrameListWidget* m_frameList = nullptr;
    LazyListIcons* m_frameThumbnails = nullptr;
    QListWidget* m_maskList = nullptr;
    QListWidget* m_backgroundList = nullptr;
    QListWidget* m_spriteList = nullptr;
    QComboBox* m_frameFilterComboBox = nullptr;
    RecordListPage* m_maskPage = nullptr;
    RecordListPage* m_backgroundPage = nullptr;
    RecordListPage* m_spritePage = nullptr;
    QToolButton* m_sdButton = nullptr;
    QToolButton* m_hdButton = nullptr;
    QToolButton* m_comparisonMaskOverlayButton = nullptr;
    QToolButton* m_dynamicMaskOverlayButton = nullptr;
    QToolButton* m_backgroundMaskOverlayButton = nullptr;
    QToolButton* m_playbackButton = nullptr;
    QToolButton* m_runtimeViewButton = nullptr;
    QToolButton* m_loopPlaybackButton = nullptr;
    // Play stays on the current frame: its rotations and its background scene run.
    QToolButton* m_stayPlaybackButton = nullptr;
    // Checked: every frame plays for the interval field's time, not its own duration.
    QCheckBox* m_fixedDurationCheckBox = nullptr;
    QComboBox* m_assetFilterComboBox = nullptr;
    // The frame whose assets AssetFilter::CurrentFrameFirst put first: another one scrolls the
    // lists to the top.
    std::optional<std::size_t> m_assetsFirstFrame;
    // What the frames use (currentAssetUse()), and the document revision it is of.
    std::optional<edit::AssetUse> m_assetUse;
    uint64_t m_assetUseRevision = 0;
    QSpinBox* m_playbackIntervalSpinBox = nullptr;
    QComboBox* m_backgroundComboBox = nullptr;
    std::vector<QToolButton*> m_toolButtons;
    std::vector<QToolButton*> m_colorButtons;
    std::vector<uint16_t> m_favoriteColors;
    EditColorBar* m_editColorBar = nullptr;
    ColorSetPanel* m_colorSetPanel = nullptr;
    std::optional<std::size_t> m_selectedEditColor;
    edit::DrawColorMode m_drawColorMode = edit::DrawColorMode::SingleColor;
    BackgroundPanel* m_backgroundPanel = nullptr;
    ColorRotationPanel* m_colorRotationPanel = nullptr;
    DynamicPanel* m_dynamicPanel = nullptr;
    FramePanel* m_framePanel = nullptr;
    MaskPanel* m_maskPanel = nullptr;
    SameFramesPanel* m_sameFramesPanel = nullptr;
    PalettePanel* m_palettePanel = nullptr;
    QuickActionsPanel* m_quickActionsPanel = nullptr;
    SpritePanel* m_spritePanel = nullptr;
    DrawColorButton* m_activeColorButton = nullptr;
    QStackedWidget* m_canvasStack = nullptr;
    FramePreviewWidget* m_preview = nullptr;
    SpriteEditorWidget* m_spriteEditor = nullptr;
    QTimer* m_playbackTimer = nullptr;
    QTimer* m_colorRotationPreviewTimer = nullptr;
    QTimer* m_runtimeRotationTimer = nullptr;
    QElapsedTimer m_playbackElapsedTimer;
    render::Resolution m_activeResolution = render::Resolution::Sd;
    DrawingTool m_drawingTool = edit::kDefaultDrawingTool;
    PickToolReturn m_pickToolReturn;
    // The frame shown last, by its ID: a change of frame may drop the canvas selection.
    document::ComponentId m_shownFrameId;
    uint16_t m_activeDrawColor = 0xffff;
    // Sprite shown on the Sprite page and in the sprite canvas; -1 once a project has none.
    int m_selectedSpriteIndex = 0;
    // Mask picked in the mask browser. It starts as the first frame's mask and is assigned to
    // frames only on request.
    std::optional<std::size_t> m_selectedMaskIndex;
    bool m_spriteDependentViewsDirty = false;
    CanvasEditController m_canvasEdit;
    PasteModeController m_pasteMode;
    // The frames Copy Frames copied last, and whether that was the last copy: then Paste puts
    // them onto the selected frames instead of floating copied pixels.
    CopiedFrames m_copiedFrames;
    bool m_framesCopiedLast = false;
    EditHelpersController m_editHelpers;
    EditMenuActions* m_editMenuActions = nullptr;
    PendingCanvasClick m_pendingCanvasClick = PendingCanvasClick::None;
    // W held on the canvas: selection strokes leave black pixels out (Win32).
    bool m_nonBlackKeyDown = false;
    edit::StripePattern m_autoSelectPattern;
    RuntimeView m_runtimeView;
    edit::UndoHistories m_undoHistories;
    // The steps since the last save (changeLogText()), for Save to GitHub's commit message.
    QStringList m_changeLog;
    // The next save commits to GitHub even without "every Save" (Save to GitHub...).
    bool m_commitNextSave = false;
    QString m_gitHubMessage;
    ActionUndoGroups m_actionGroups{m_undoHistories};
    edit::SameFrameFinder m_sameFrameFinder;
    // The counts of "Update Same List" and what they were made for.
    struct SameFrameCountsFor {
        std::size_t frameIndex = 0;
        uint64_t identificationRevision = 0;
        std::vector<edit::SameFrameCounts> counts;
    };
    std::optional<SameFrameCountsFor> m_sameFrameCounts;
    // Where the last dump came from: the place a new project is offered to be saved in.
    QString m_dumpDirectory;
    // Instead of the message box, when set (tests, tools/ui_dump).
    std::function<UnsavedChangesAnswer(const QString& action)> m_unsavedChangesAnswer;
    // Frame index -> row of m_frameList, -1 for a frame the filter hides; rebuilt with the list.
    std::vector<int> m_frameRows;
    std::vector<std::size_t> m_pendingMaskIcons;
    // The project file (.cdmd) a save writes; empty while the project has none (a new
    // project, or one converted from the files of an earlier editor).
    QString m_projectPath;
    // The .cROM or .cRZ of an earlier editor the project was converted from, until it has a
    // project file: its folder and name are the project's (proposed names, pup.csv).
    QString m_sourcePath;
    std::optional<document::ProjectDocument> m_document;
    // Structure undo steps the last structure edit dropped, see showStructureEditStatus().
    std::size_t m_droppedStructureSteps = 0;
    // The document revision the last finished autosave wrote.
    uint64_t m_autosavedRevision = 0;
    std::unique_ptr<Autosaver> m_autosaver;
    // The Team menu and the claims of a team project (TeamController.h).
    // Before m_team, whose requests end in it.
    GitHubCommitQueue m_gitHubCommits;
    std::unique_ptr<TeamController> m_team;
    // Edits refused for a partner's claim, kept until the event loop (pushToHistory()).
    std::vector<std::unique_ptr<edit::EditCommand>> m_refusedCommands;
    SectionBar* m_sectionBar = nullptr;
    DmdOutput m_dmdOutput;
    QAction* m_dmdOutputAction = nullptr;
    QTimer m_dmdTimer;
    // Fires once the current frame has stayed the same for a moment: what shows the current
    // frame in the left sidebar (the mask pictures, "Used by the current frame") follows it
    // then, not at every step of a quick scroll through the frames.
    QTimer m_frameRestTimer;
    // The frame the mask pictures show; they are drawn again when another frame comes to rest.
    std::optional<std::size_t> m_maskIconFrame;
    // What the display shows while a dialog has its own picture (the Frame Tester).
    std::function<std::optional<document::Rgb565Frame>()> m_dmdPictureOverride;
    struct DmdPictureKey {
        uint64_t revision = 0;
        std::size_t frame = 0;
        render::Resolution plane = render::Resolution::Sd;
        bool runtime = false;
        bool background = false;
        bool sprites = true;
        bool operator==(const DmdPictureKey& other) const
        {
            return revision == other.revision && frame == other.frame && plane == other.plane &&
                   runtime == other.runtime && background == other.background &&
                   sprites == other.sprites;
        }
    };
    std::optional<DmdPictureKey> m_dmdPictureKey;
    // Which plane goes to the display (DMD Output Settings), while the output runs.
    DmdOutputSettings::Picture m_dmdPicture = DmdOutputSettings::Picture::Canvas;
    // The rows of the Runtime view's picture the display gets; none for the shown rows.
    [[nodiscard]] std::optional<runtime::PlaneRequest> dmdRuntimeRows() const;
    // The Frame Tester's picture for the display: its 64-row plane or its 32-row one.
    [[nodiscard]] bool dmdPrefersRows64() const;
    // The last percentage given to Edit -> Brightness.
    int m_brightnessPercent = 110;
    // Edit -> Brightness also on the other picture of an ordinary project (issue #88).
    bool m_brightnessOtherPlane = false;
    // The filter last chosen for Create HD.
    document::UpscaleFilter m_createHdFilter = document::UpscaleFilter::Nearest;
    // The document revision the section bar's lists show.
    std::optional<uint64_t> m_sectionBarRevision;

    // The editor's plugins (Settings -> Plugins) and their menu. Last: they answer plugins
    // from the members above, and go first when the window does.
    QMenu* m_pluginsMenu = nullptr;
    // The status bar's pixel under the mouse on the canvas (and the dragged area).
    QLabel* m_positionLabel = nullptr;
    // The time spent on the project (the cRP's TimeElapsed) and in this session, shown in the
    // status bar. Both count working time: they stop after a minute without input
    // (ActivityClock); m_sessionClock is only its time base.
    QLabel* m_timeLabel = nullptr;
    QTimer m_clockTimer;
    QElapsedTimer m_sessionClock;
    ActivityClock m_activityClock;
    // Packing the project's blocks while the editor is idle (ProjectDocument::packBlocks):
    // the time of the last input and when the next pass may start, on m_sessionClock.
    bool m_spacePanning = false;
    QTimer m_packTimer;
    qint64 m_lastInputMs = 0;
    qint64 m_nextPackPassMs = 0;
    document::ProjectTime m_projectTime;
    // Input to any of the editor's windows: the clocks go on.
    void noteActivity();
    // The last pixel the mouse pointed at on the canvas, where a new helper line goes.
    std::optional<render::CanvasHit> m_lastCanvasHit;
    // The Helper Lines section (HelperLine.h): changed through edit::setHelperLines.
    HelperLinesPanel* m_helperLinesPanel = nullptr;
    void refreshHelperLines();
    // View -> Show Helper Lines onto the canvas and the Helper Lines section.
    void applyHelperLinesShown();
    void addHelperLine(bool vertical);
    void editHelperLine(std::size_t line);
    void changeHelperLines(std::vector<document::HelperLine> lines, const QString& status);
    // The Scenes section (Scene.h): changed through the edit::SceneEdits functions.
    ScenesPanel* m_scenesPanel = nullptr;
    SceneSettingsPanel* m_sceneSettingsPanel = nullptr;
    // The Project Settings section (the scaling settings of ColorizationSettings).
    QAction* m_projectSettingsAction = nullptr;
    void refreshScenes();
    void addScene();
    // A double click on a scene: its frames in the strip, its first frame on the canvas; the
    // timeline before it stays in the back/forward history.
    void openScene(uint16_t sceneId);
    void deleteScene(uint16_t sceneId);
    void showSceneFrames(uint16_t sceneId);
    void recordSceneEdit(std::unique_ptr<edit::SceneEditCommand> command);
    void refreshAfterSceneEdit(const edit::SceneEditCommand& command);
    // File -> Project Settings: the dialog; its libserum target and scaling settings as one
    // undo step, the speaker lights' defaults as another.
    void openProjectSettings();
    // Speaker lights (SpeakerLights.h): the Light Effects section of the left sidebar, the
    // Light Effect and Speaker Lights sections of the right one, and the preview beside the
    // canvas (Settings). Changed through the edit::SpeakerLightEdits functions.
    LightEffectsPanel* m_lightEffectsPanel = nullptr;
    LightEffectPanel* m_lightEffectPanel = nullptr;
    // The Team section, shown for a team project.
    TeamPanel* m_teamPanel = nullptr;
    FrameLightsPanel* m_frameLightsPanel = nullptr;
    SpeakerLightPair* m_speakerLights = nullptr;
    // The effects changed: every place that shows them.
    void refreshSpeakerLights();
    // The frame on the canvas changed or its lights: the Speaker Lights section and the preview.
    void updateFrameLightControls();
    void updateLightEffectSection();
    void addLightEffect();
    void deleteLightEffect(uint16_t effectId);
    void applyLightEffect(const document::LightEffect& effect);
    // The channel of every selected frame (one step in each frame's history).
    void setSelectedFramesLight(std::size_t channel, const document::LightAction& action);
    // Suggest from Frame: channels 1 and 2 of each selected frame from its own colors.
    void suggestSelectedFramesLights();
    // Before a sprite goes into the slot of the frames: asks when it would be the 33rd sprite
    // of one of them (ProjectDocument::assignmentPassesSpriteWarning()). Returns whether to go on.
    [[nodiscard]] bool confirmPassingSpriteWarning(const std::vector<std::size_t>& frameIndices,
                                                   std::size_t slotIndex);
    // Edit -> Ambient Lighting For Frames Without Speaker Lights: channels 1 and 2 from their
    // colors for every frame that does nothing to the lights, one undo step (migrating a
    // project).
    void addAmbientLightingToFramesWithoutLights();
    // Edit -> Update Ambient Lighting: every channel the ambient lighting set takes what the
    // frame's colors give now, one undo step (frames edited after it was set).
    void updateAmbientLighting();
    QAction* m_updateAmbientLightingAction = nullptr;
    // The Speaker Lights section's marks follow edits of the frame shown, a moment later.
    QTimer m_frameLightMarksTimer;
    QAction* m_ambientLightingAction = nullptr;
    // View -> Speaker Light Preview: the speakers beside the canvas and in the frame tester
    // (Settings -> Appearance has their shape, LEDs and channels).
    QAction* m_speakerPreviewAction = nullptr;
    void setSpeakerLightPreviewShown(bool shown);
    // False when nothing changed, or a team partner's claim refused the edit (the status bar
    // then keeps saying why).
    bool recordSpeakerLightsEdit(std::unique_ptr<edit::SpeakerLightsCommand> command,
                                 const QString& status);
    // In a team project a partner may be changing the settings, which hold the light effects:
    // says so in a message box and returns true; the edit is not to be made then.
    bool refuseLightEffectEdit(const QString& title);
    // A plugin's edit batch (editor API BeginEdit .. EndEdit): already applied.
    // False when the team project refused the edit and took it back.
    bool recordPluginEdit(std::unique_ptr<edit::EditCommand> command);
    // After an edit batch ran either way: it may have changed any frame and record.
    void refreshAfterEditBatch();
    // A project of the Win32 editor takes the scenes and scaling settings of the files beside
    // its cROM (runtime::importColorizationSidecars()). Returns what to tell about it, empty
    // when there was nothing to take.
    QString importColorizationSidecars();
    void showCanvasPosition(std::optional<render::CanvasHit> hit,
                            std::optional<render::CanvasHit> dragStart);
    std::unique_ptr<EditorPlugins> m_plugins;
    // Makes the frame current and selects the frames, for a plugin.
    void showFramesForPlugin(std::size_t current, const std::vector<std::size_t>& selected);
};

}  // namespace colorizing::app
