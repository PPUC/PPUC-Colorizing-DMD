// Scenes: the inspector's Scenes and Scaling section and the scene dialog.

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QApplication>
#include <QIcon>
#include <QImage>
#include <QListWidget>
#include <QPixmap>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QPushButton>
#include <QSpinBox>

#include "FrameImageUtils.h"
#include "RuntimeFixtures.h"
#include "ThumbnailCaptions.h"
#include "dialogs/SceneDialog.h"
#include "document/ProjectDocument.h"
#include "edit/SceneEdits.h"
#include "edit/StructureCommand.h"
#include "dialogs/ProjectSettingsDialog.h"
#include "panels/ProjectSettingsPanel.h"
#include "panels/SceneSettingsForm.h"
#include "panels/SceneSettingsPanel.h"
#include "panels/ScenesPanel.h"
#include "runtime/RuntimePreview.h"

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: scenes widgets: " << message << '\n';
        std::exit(1);
    }
}

QAbstractButton* button(QWidget& parent, const QString& text)
{
    for (QAbstractButton* candidate : parent.findChildren<QAbstractButton*>()) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

void testPanel()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::SceneDefinition scene;
    scene.sceneId = 51001;
    scene.frameCount = 3;
    scene.frameGroups = 2;
    scene.durationMs = 40;
    scene.options = document::kSceneAsBackground;
    auto added = edit::addScene(document, scene);
    // One of its frames deleted from the strip.
    auto deleted = edit::deleteFrames(document, std::vector<std::size_t>{3});

    app::ScenesPanel panel;
    int selectionChanges = 0;
    panel.onSelectionChanged = [&]() { ++selectionChanges; };
    panel.setProject(&document);
    expect(selectionChanges == 0, "filling the list reports no selection");
    auto* list = panel.findChild<QListWidget*>();
    expect(list && list->count() == 1 && list->item(0)->text().contains(QStringLiteral("51001")) &&
               list->item(0)->text().contains(QStringLiteral("2 × 3")) &&
               list->item(0)->text().contains(QStringLiteral("background")) &&
               list->item(0)->text().contains(QStringLiteral("1 missing")),
           "the section lists the scene with its groups, kind and missing frames");
    QAbstractButton* add = button(panel, QStringLiteral("New"));
    QAbstractButton* deleteButton = button(panel, QStringLiteral("Delete"));
    expect(add && add->isEnabled() && deleteButton && !deleteButton->isEnabled() &&
               !button(panel, QStringLiteral("Edit")) &&
               !button(panel, QStringLiteral("Show Frames")),
           "New works in a 128x32 project, Delete needs a selected scene; no Edit or Show "
           "Frames (the Inspector's Scene section and the double click)");
    list->setCurrentRow(0);
    expect(deleteButton->isEnabled() && panel.selectedScene() == 51001,
           "a selected scene can be deleted");
    std::vector<int> opened;
    panel.onOpenRequested = [&](uint16_t id) { opened.push_back(id); };
    list->itemDoubleClicked(list->item(0));
    expect(opened == std::vector<int>{51001},
           "a double click shows the scene's frames instead of opening the window");
    expect(panel.dragSource() == list && list->dragEnabled() &&
               list->dragDropMode() == QAbstractItemView::DragOnly,
           "a scene can be dragged (onto the canvas, to become the frames' trigger)");
    expect(selectionChanges == 1, "selecting a scene reports it (the frame filter follows)");
    // "Used by the current frame": only the frame's scene.
    panel.showOnlyScene(true, uint16_t{51001});
    expect(!list->item(0)->isHidden(), "the current frame's scene stays listed");
    panel.showOnlyScene(true, std::nullopt);
    expect(list->item(0)->isHidden(), "a frame of no scene lists none");
    // "Not used by any frame": the scenes given.
    panel.showOnlyScenes(true, {uint16_t{51001}});
    expect(!list->item(0)->isHidden(), "a scene given stays listed");
    panel.showOnlyScenes(true, {});
    expect(list->item(0)->isHidden(), "none given lists none");
    panel.showOnlyScene(false, std::nullopt);
    expect(!list->item(0)->isHidden(), "unfiltered, every scene is listed");
    // The scene's thumbnail: its first frame.
    panel.buildAllThumbnails();
    expect(!list->item(0)->icon().isNull(),
           "a scene has the thumbnail of its first frame");

    // Sorted by ID, whatever order they were added in (SoyGre).
    scene.sceneId = 50002;
    scene.options = 0;
    auto second = edit::addScene(document, scene);
    scene.sceneId = 50001;
    auto third = edit::addScene(document, scene);
    panel.setProject(&document);
    expect(list->count() == 3 && list->item(0)->data(Qt::UserRole).toInt() == 50001 &&
               list->item(1)->data(Qt::UserRole).toInt() == 50002 &&
               list->item(2)->data(Qt::UserRole).toInt() == 51001,
           "the scenes are listed by their IDs");
    // "All, the current frame's first": the frame's scene on top, marked; then back in place.
    panel.putScenesFirst({uint16_t{51001}}, true);
    expect(list->count() == 3 && list->item(0)->data(Qt::UserRole).toInt() == 51001 &&
               list->item(0)->data(app::kPutFirstRole).toBool() &&
               list->item(1)->data(Qt::UserRole).toInt() == 50001 &&
               !list->item(1)->data(app::kPutFirstRole).toBool(),
           "the current frame's scene comes first and is marked");
    panel.putScenesFirst({}, false);
    expect(list->item(0)->data(Qt::UserRole).toInt() == 50001 &&
               list->item(2)->data(Qt::UserRole).toInt() == 51001 &&
               !list->item(2)->data(app::kPutFirstRole).toBool(),
           "without one the scenes are in their order again");

    document::ProjectDocument native = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::NativeOriginal, 2));
    panel.setProject(&native);
    expect(list->count() == 0 && !add->isEnabled(), "a 256x64 project offers no scenes");
    (void)added;
    (void)deleted;
}

// Issue #59: a scene's thumbnail is its first frame, wherever frames were deleted before it.
void testPanelThumbnails()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::SceneDefinition scene;
    scene.frameCount = 1;
    scene.durationMs = 40;
    scene.sceneId = 50001;
    auto first = edit::addScene(document, scene);
    scene.sceneId = 50002;
    auto second = edit::addScene(document, scene);
    const auto paint = [&document](uint16_t sceneId, uint16_t color) {
        const std::size_t frame = edit::sceneFrames(document, sceneId).front();
        const render::Size size = document.colorizedFrame(frame, render::Resolution::Sd).size;
        for (int y = 0; y < size.height; ++y) {
            for (int x = 0; x < size.width; ++x) {
                document.setColorizedPixel(frame, render::Resolution::Sd, x, y, color);
            }
        }
    };
    paint(50001, 0xf800);
    paint(50002, 0x07e0);

    app::ScenesPanel panel;
    panel.setProject(&document);
    panel.buildAllThumbnails();
    auto* list = panel.findChild<QListWidget*>();
    const auto isRed = [list](int row) {
        const QImage image = list->item(row)->icon().pixmap(list->iconSize()).toImage();
        const QColor color = image.pixelColor(image.width() / 2, image.height() / 2);
        return color.red() > 128 && color.green() < 64;
    };
    expect(isRed(0) && !isRed(1), "the thumbnails show the scenes' first frames");

    auto deleted = edit::deleteFrames(document, std::vector<std::size_t>{0});
    panel.refreshThumbnails();
    panel.buildAllThumbnails();
    expect(isRed(0) && !isRed(1), "a frame deleted before the scenes changes no thumbnail");
    (void)first;
    (void)second;
    (void)deleted;
}

// "All, the current frame's first": the records given on top, the rest by record, and the
// current and selected rows kept.
void testPutRecordsFirst()
{
    QListWidget list;
    list.setSelectionMode(QAbstractItemView::ExtendedSelection);
    app::showCaptionsBelowThumbnails(&list);
    for (int record = 0; record < 6; ++record) {
        auto* item = new QListWidgetItem(QString::number(record), &list);
        item->setData(Qt::UserRole, record);
    }
    list.setCurrentRow(4);
    list.item(1)->setSelected(true);
    int currentChanges = 0;
    QObject::connect(&list, &QListWidget::currentItemChanged,
                     [&currentChanges]() { ++currentChanges; });
    const auto order = [&list]() {
        std::vector<int> records;
        for (int row = 0; row < list.count(); ++row) {
            records.push_back(list.item(row)->data(Qt::UserRole).toInt());
        }
        return records;
    };
    expect(app::putRecordsFirst(&list, {4, 2}), "putting records first changes the list");
    expect(order() == std::vector<int>{2, 4, 0, 1, 3, 5}, "those given first, by record");
    expect(list.item(0)->data(app::kPutFirstRole).toBool() &&
               list.item(1)->data(app::kPutFirstRole).toBool() &&
               !list.item(2)->data(app::kPutFirstRole).toBool(),
           "and marked");
    expect(list.currentItem() && list.currentItem()->data(Qt::UserRole).toInt() == 4 &&
               list.item(3)->isSelected() && list.currentItem()->isSelected() &&
               currentChanges == 0,
           "the current and the selected rows stay, without a signal");
    expect(!app::putRecordsFirst(&list, {4, 2}), "the same again changes nothing");
    expect(app::putRecordsFirst(&list, {}), "none given");
    expect(order() == std::vector<int>{0, 1, 2, 3, 4, 5} &&
               !list.item(4)->data(app::kPutFirstRole).toBool(),
           "puts the records in their order again, nothing marked");
}

// The masks, backgrounds and sprites no frame uses carry the mark the delegate shows as
// "Unused", whatever order the rows are in.
void testMarkUnusedRecords()
{
    QListWidget list;
    app::showCaptionsBelowThumbnails(&list);
    for (int record : {2, 0, 1, 3}) {
        auto* item = new QListWidgetItem(QString::number(record), &list);
        item->setData(Qt::UserRole, record);
    }
    const auto marked = [&list]() {
        std::vector<int> records;
        for (int row = 0; row < list.count(); ++row) {
            if (list.item(row)->data(app::kUnusedRole).toBool()) {
                records.push_back(list.item(row)->data(Qt::UserRole).toInt());
            }
        }
        return records;
    };
    expect(app::markUnusedRecords(&list, {true, false, true}) && marked() == std::vector<int>{1},
           "a record not used is marked; one past the use list is not");
    expect(!app::markUnusedRecords(&list, {true, false, true}), "the same again changes nothing");
    expect(app::markUnusedRecords(&list, {true, true, true, true}) && marked().empty(),
           "used again, the mark goes");
}

// Issue #61: the badge is in the lower right corner of the thumbnail. A small picture usually
// lies in the upper left corner, and the HD badge in the upper right one.
void testUnusedBadgeCorner()
{
    QListWidget list;
    list.setIconSize(QSize(160, 42));
    app::showCaptionsBelowThumbnails(&list);
    list.resize(200, 100);
    QPixmap pixmap(160, 40);
    pixmap.fill(Qt::black);
    auto* item = new QListWidgetItem(QIcon(pixmap), QStringLiteral("0"), &list);
    item->setData(Qt::UserRole, 0);
    expect(app::markUnusedRecords(&list, {false}), "the record is marked");

    const QImage image = list.grab().toImage();
    const QRect row = list.visualItemRect(item);
    const QRect thumbnail((row.width() - pixmap.width()) / 2,
                          row.top() + 4 + (list.iconSize().height() - pixmap.height()) / 2,
                          pixmap.width(), pixmap.height());
    QRect badge;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y) == QColor(150, 60, 40)) {
                badge |= QRect(x, y, 1, 1);
            }
        }
    }
    expect(badge.isValid() && badge.right() <= thumbnail.right() &&
               badge.right() >= thumbnail.right() - 4 && badge.bottom() <= thumbnail.bottom() &&
               badge.bottom() >= thumbnail.bottom() - 4 && badge.top() > thumbnail.top() + 15,
           "the badge is in the lower right corner, below where the HD badge ends");
}

// The left sidebar's rows: the caption below the thumbnail, wrapped to the list's width.
void testThumbnailCaptions()
{
    QListWidget list;
    list.setIconSize(QSize(160, 42));
    app::showCaptionsBelowThumbnails(&list);
    QPixmap pixmap(160, 40);
    pixmap.fill(Qt::red);
    auto* item = new QListWidgetItem(QIcon(pixmap),
                                     QStringLiteral("50002 — 199 frames, 50 ms, background, "
                                                    "with a long caption"),
                                     &list);
    auto* plain = new QListWidgetItem(QStringLiteral("no icon"), &list);
    list.resize(400, 300);
    list.show();
    QApplication::processEvents();
    const int wide = list.visualItemRect(item).height();
    const int withoutIcon = list.visualItemRect(plain).height();
    expect(wide > 42 && withoutIcon < 42,
           "a row is the thumbnail and its caption below it; without an icon the caption");
    list.resize(140, 300);
    QApplication::processEvents();
    expect(list.visualItemRect(item).height() > wide,
           "a narrow list wraps the caption onto more lines instead of cutting it");
}

void testProjectSettings()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::ColorizationSettings settings;
    settings.shadowOffset = document::kShadowOffsetProportional;
    document.setColorizationSettings(settings);
    app::ProjectSettingsPanel panel;
    std::vector<std::pair<int, int>> scaling;
    panel.onScalingChanged = [&](uint8_t algorithm, uint8_t offset) {
        scaling.emplace_back(algorithm, offset);
    };
    panel.setProject(&document);
    const QList<QComboBox*> boxes = panel.findChildren<QComboBox*>();
    // The upscaling, the shadow offset, the speaker lights' four defaults, then the license;
    // no libserum to choose (projects are made for libserum 2.9).
    expect(boxes.size() == 7 && boxes[0]->currentData().toInt() == document::kScalingScale2x &&
               boxes[1]->currentData().toInt() == document::kShadowOffsetProportional &&
               boxes[0]->isEnabled(),
           "the project's scaling settings are shown");
    expect(scaling.empty(), "filling the section reports nothing");
    boxes[0]->setCurrentIndex(boxes[0]->findData(document::kScalingLineDoubling));
    expect(scaling.size() == 1 && scaling[0].first == document::kScalingLineDoubling &&
               scaling[0].second == document::kShadowOffsetProportional,
           "choosing another reports both scaling settings");
    panel.setProject(nullptr);
    expect(!boxes[0]->isEnabled() && !boxes[1]->isEnabled(), "without a project they are off");

    app::ProjectSettingsDialog dialog(document);
    const QList<QComboBox*> dialogBoxes = dialog.findChildren<QComboBox*>();
    expect(dialog.isModal() && dialogBoxes.size() == 7 &&
               dialog.shadowOffset() == document::kShadowOffsetProportional,
           "the dialog shows the project's settings");
    dialogBoxes[0]->setCurrentIndex(dialogBoxes[0]->findData(document::kScalingLineDoubling));
    expect(dialog.scalingAlgorithm() == document::kScalingLineDoubling &&
               document.colorizationSettings()->scalingAlgorithm == document::kScalingScale2x,
           "a choice in the dialog changes nothing until the owner applies it");
}

// The ROM name in the project settings.
void testRomName()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 1);
    snapshot.romName = "old:name";
    const document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(std::move(snapshot));
    app::ProjectSettingsDialog dialog(document);
    QLineEdit* edit = dialog.panel()->romNameEdit();
    const QPushButton* ok =
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
    expect(dialog.romName() == "old:name" && ok->isEnabled(),
           "the project's own name can stay, also one that is refused for a new one");
    edit->setText(QStringLiteral("a/b"));
    expect(!ok->isEnabled() && !dialog.panel()->romNameProblem().empty(),
           "a name no file can have cannot be chosen");
    edit->setText(QStringLiteral("afm_113b"));
    expect(ok->isEnabled() && dialog.romName() == "afm_113b" && document.romName() == "old:name",
           "another name is chosen, and changes nothing until it is applied");
}

// The license in the project settings.
void testLicense()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    document::ProjectLicense license;
    license.kind = document::LicenseKind::CcBySa;
    license.attribution = "Kraken";
    license.url = "https://example.org";
    license.customText = "Old terms";
    document.setLicense(license);
    app::ProjectSettingsDialog dialog(document);
    app::ProjectSettingsPanel* panel = dialog.panel();
    dialog.show();
    QApplication::processEvents();
    expect(dialog.license() == license && panel->attributionEdit()->text() == "Kraken" &&
               panel->licenseUrlEdit()->text() == "https://example.org",
           "the dialog shows the project's license");
    expect(panel->licenseLabel()->text().contains(
               QStringLiteral("https://creativecommons.org/licenses/by-sa/4.0/")) &&
               panel->licenseLabel()->openExternalLinks() &&
               !panel->licenseTextEdit()->isVisible(),
           "a Creative Commons license links its deed and has no text of its own");
    QComboBox* box = panel->licenseComboBox();
    box->setCurrentIndex(box->findData(static_cast<int>(document::LicenseKind::Custom)));
    expect(panel->licenseTextEdit()->isVisible() &&
               panel->licenseTextEdit()->toPlainText() == "Old terms" &&
               !panel->licenseLabel()->text().contains(QStringLiteral("href")),
           "a custom license shows its text");
    panel->licenseTextEdit()->setPlainText(QStringLiteral("Ask first."));
    panel->attributionEdit()->setText(QStringLiteral("  Kraken, Enthusiast  "));
    const document::ProjectLicense chosen = dialog.license();
    expect(chosen.kind == document::LicenseKind::Custom && chosen.customText == "Ask first." &&
               chosen.attribution == "Kraken, Enthusiast" && document.license() == license,
           "the choice is read trimmed and changes nothing until it is applied");
    panel->setProject(nullptr);
    expect(!box->isEnabled() && !panel->attributionEdit()->isEnabled(),
           "without a project the license is off");
}

// The Scene section: the scene of the frame shown, changed with Apply.
void testSettingsPanel()
{
    document::SceneDefinition scene;
    scene.sceneId = 50003;
    scene.frameCount = 68;
    scene.frameGroups = 1;
    scene.durationMs = 50;
    scene.options = document::kSceneAsBackground;
    app::SceneSettingsPanel panel;
    std::vector<document::SceneDefinition> applied;
    std::vector<uint16_t> appliedIds;
    panel.onApplyRequested = [&](uint16_t id, const document::SceneDefinition& changed) {
        appliedIds.push_back(id);
        applied.push_back(changed);
    };
    QAbstractButton* apply = button(panel, QStringLiteral("Apply"));
    QAbstractButton* revert = button(panel, QStringLiteral("Revert"));
    expect(apply && revert && !panel.form()->isEnabled() && !panel.sceneId(),
           "without a scene the section offers nothing");
    panel.setScene(scene, [](const document::SceneDefinition& candidate) {
        return candidate.sceneId == 50004 ? std::string("taken") : std::string();
    });
    expect(panel.sceneId() == 50003 && panel.form()->scene() == scene && !apply->isEnabled() &&
               !revert->isEnabled() && !panel.hasChanges(),
           "the section shows the scene's settings, nothing to apply yet");
    QSpinBox* duration = nullptr;
    QSpinBox* id = nullptr;
    for (QSpinBox* spinBox : panel.findChildren<QSpinBox*>()) {
        if (spinBox->value() == 50) {
            duration = spinBox;
        }
        if (spinBox->value() == 50003) {
            id = spinBox;
        }
    }
    expect(duration && id, "the section has the fields");
    duration->setValue(40);
    expect(apply->isEnabled() && revert->isEnabled() && panel.hasChanges(),
           "a change can be applied or reverted");
    id->setValue(50004);
    expect(!apply->isEnabled(), "a problem disables Apply");
    id->setValue(50003);
    apply->click();
    expect(appliedIds == std::vector<uint16_t>{50003} && applied.size() == 1 &&
               applied[0].durationMs == 40 && applied[0].frameCount == 68,
           "Apply asks for the scene as the fields say, by its old ID");
    revert->click();
    expect(duration->value() == 50 && !panel.hasChanges() && !apply->isEnabled(),
           "Revert shows the scene's settings again");
    panel.setScene(std::nullopt, nullptr);
    expect(!panel.form()->isEnabled() && !panel.sceneId(), "a frame of no scene: nothing");
}

void testDialog()
{
    document::SceneDefinition scene;
    scene.sceneId = 7;
    scene.frameCount = 4;
    scene.frameGroups = 1;
    scene.repeat = 3;
    scene.interruptable = false;
    scene.autoStartSeconds = 2;
    scene.options = document::kSceneShowPreviousFrameWhenFinished |
                    document::kSceneBackAndForth | 128;
    app::SceneDialog dialog(scene, [](const document::SceneDefinition& candidate) {
        return candidate.sceneId == 8 ? std::string("taken") : std::string();
    });
    expect(dialog.scene() == scene, "the dialog gives back the scene it was given");

    QList<QSpinBox*> spinBoxes = dialog.findChildren<QSpinBox*>();
    QSpinBox* id = nullptr;
    QSpinBox* groups = nullptr;
    for (QSpinBox* spinBox : spinBoxes) {
        if (spinBox->value() == 7 && spinBox->maximum() == 65535) {
            id = spinBox;
        }
        if (spinBox->maximum() == 255 && spinBox->minimum() == 1) {
            groups = spinBox;
        }
    }
    auto* buttons = dialog.findChild<QDialogButtonBox*>();
    expect(id && groups && buttons, "the dialog has the fields");
    id->setValue(8);
    expect(!buttons->button(QDialogButtonBox::Ok)->isEnabled(), "a problem disables OK");
    id->setValue(9);
    expect(buttons->button(QDialogButtonBox::Ok)->isEnabled(), "and is gone again");
    groups->setValue(3);
    bool sawTotal = false;
    for (QLabel* label : dialog.findChildren<QLabel*>()) {
        sawTotal = sawTotal || label->text() == QStringLiteral("Frames in the project: 12");
    }
    expect(sawTotal, "the dialog says how many frames the project gets");
    const document::SceneDefinition changed = dialog.scene();
    expect(changed.sceneId == 9 && changed.frameGroups == 3 && changed.repeat == 3 &&
               (changed.options & 128) && changed.autoStartSeconds == 2,
           "a change keeps the rest, flags it does not know included");
    QCheckBox* backAndForth = nullptr;
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
        if (box->text() == QStringLiteral("Black dynamic pixels show the scene")) {
            expect(!box->isEnabled(), "black dynamic pixels need a background scene");
        }
        if (box->text() == QStringLiteral("Back and forth")) {
            backAndForth = box;
        }
    }
    expect(backAndForth && backAndForth->isChecked() &&
               (changed.options & document::kSceneBackAndForth),
           "the scene plays back and forth");
    backAndForth->setChecked(false);
    expect(!(dialog.scene().options & document::kSceneBackAndForth) &&
               (dialog.scene().options & 128),
           "and no longer once unchecked, the unknown flag kept");
}

}  // namespace

// The canvas shows the first frame of the background scene a frame starts through the frame's
// background mask, in place of a background of its own, still, so that nothing moves while
// drawing; on HD upscaled, the scene frame having no HD.
void testBackgroundSceneOnTheCanvas()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    runtime_fixtures::assignBackground(snapshot, 0, document::kNoBackgroundId);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document::SceneDefinition scene;
    scene.sceneId = 50700;
    scene.frameCount = 2;
    scene.options = document::kSceneAsBackground;
    const auto added = edit::addScene(document, scene);
    document.setSceneTriggerId(0, 50700);
    const std::size_t first = edit::sceneFrames(document, 50700).front();
    const document::IndexedFrame& original = document.originalFrame(0);
    int unlitX = -1;
    int unlitY = -1;
    for (int y = 0; y < original.size.height && unlitX < 0; ++y) {
        for (int x = 0; x < original.size.width; ++x) {
            if (original.pixels[static_cast<std::size_t>(y) * original.size.width + x] == 0) {
                unlitX = x;
                unlitY = y;
                break;
            }
        }
    }
    const document::Rgb565Frame& sceneSd = document.colorizedFrame(first, render::Resolution::Sd);
    const std::size_t sdIndex = static_cast<std::size_t>(unlitY) * sceneSd.size.width + unlitX;
    expect(unlitX >= 0 &&
               app::resolvedFramePixel(document, 0, render::Resolution::Sd, unlitX, unlitY,
                                       true) == sceneSd.pixels[sdIndex] &&
               app::resolvedFramePixel(document, 0, render::Resolution::Sd, unlitX, unlitY,
                                       false) ==
                   document.colorizedFrame(0, render::Resolution::Sd).pixels[sdIndex],
           "SD: the scene's first frame shows through the mask, not without the background");
    // Played, the scene's frames follow each other, one per durationMs, in a loop.
    const std::size_t second = edit::sceneFrames(document, 50700)[1];
    document.setColorizedPixel(first, render::Resolution::Sd, unlitX, unlitY, 0x1234);
    document.setColorizedPixel(second, render::Resolution::Sd, unlitX, unlitY, 0x4321);
    const auto shownAt = [&](uint32_t elapsedMs) {
        return app::composeResolvedFrame(document, 0, render::Resolution::Sd, true, nullptr,
                                         true, elapsedMs)
            .pixels[sdIndex];
    };
    expect(shownAt(0) == 0x1234 && shownAt(scene.durationMs - 1) == 0x1234 &&
               shownAt(scene.durationMs) == 0x4321 && shownAt(2 * scene.durationMs) == 0x1234,
           "the scene plays through the mask");
    document.createHdFrame(0);
    const document::Rgb565Frame* sceneHd = document.backgroundPicture(0, render::Resolution::Hd);
    expect(sceneHd &&
               app::resolvedFramePixel(document, 0, render::Resolution::Hd, unlitX * 2,
                                       unlitY * 2, true) ==
                   sceneHd->pixels[static_cast<std::size_t>(unlitY * 2) * sceneHd->size.width +
                                   unlitX * 2],
           "HD: the scene's first frame upscaled");
}

// The options of a background scene decide more of the picture, as in libserum: with "Keep
// only dynamic content in front" lit static pixels under the background mask show the scene;
// with "Black dynamic pixels show the scene" a lit dynamic pixel whose set color is black shows
// it there, and an unlit one whose set has a color for shade 0 keeps that color. The canvas
// shows what libserum renders on the SD plane, pixel for pixel.
void testBackgroundSceneOptionsOnTheCanvas()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2);
    runtime_fixtures::assignBackground(snapshot, 0, document::kNoBackgroundId);
    document::FrameDynamicData& dynamic = runtime_fixtures::addDynamicData(snapshot, 0);
    // Zone of set 1 over the left half; its shade 1 is black, shade 0 has a color.
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 64; ++x) {
            dynamic.maskSd.pixels[static_cast<std::size_t>(y) * 128 + x] = 1;
        }
    }
    const std::size_t colors = runtime_fixtures::kColorCount;
    dynamic.colorsSd[1 * colors + 0] = 0x0841;
    dynamic.colorsSd[1 * colors + 1] = 0;
    dynamic.colorsSd[1 * colors + 2] = 0xf800;
    dynamic.colorsSd[1 * colors + 3] = 0x07e0;
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document::SceneDefinition scene;
    scene.sceneId = 51500;
    scene.frameCount = 2;
    scene.repeat = 1;
    scene.options = document::kSceneAsBackground | document::kSceneOnlyDynamicContent |
                    document::kSceneReplaceDynamicBlack;
    const auto added = edit::addScene(document, scene);
    document.setSceneTriggerId(0, 51500);
    const std::size_t first = edit::sceneFrames(document, 51500).front();

    const document::Rgb565Frame canvas =
        app::composeResolvedFrame(document, 0, render::Resolution::Sd, true);
    const document::Rgb565Frame& scenePicture =
        document.colorizedFrame(first, render::Resolution::Sd);
    const document::IndexedFrame& original = document.originalFrame(0);
    bool staticChecked = false;
    bool blackChecked = false;
    bool unlitChecked = false;
    for (std::size_t i = 0; i < original.pixels.size(); ++i) {
        const bool zone = i % 128 < 64;
        const uint8_t shade = original.pixels[i];
        if (!zone && shade != 0 && !staticChecked) {
            expect(canvas.pixels[i] == scenePicture.pixels[i],
                   "a lit static pixel under the mask shows the scene");
            staticChecked = true;
        } else if (zone && shade == 1 && !blackChecked) {
            expect(canvas.pixels[i] == scenePicture.pixels[i],
                   "a lit dynamic pixel of a black set color shows the scene");
            blackChecked = true;
        } else if (zone && shade == 0 && !unlitChecked) {
            expect(canvas.pixels[i] == 0x0841, "an unlit dynamic pixel keeps its set color");
            unlitChecked = true;
        }
    }
    expect(staticChecked && blackChecked && unlitChecked, "the fixture has every case");

    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    std::string error;
    expect(preview.openSequence(document, {0}, runtime::PlaneRequest::Rows32, &error),
           "libserum loads the frame with its scene: " + error);
    const runtime::RuntimeFrame rendered = preview.renderSequenceFrame(0);
    preview.close();
    const runtime::RuntimePlane* plane = rendered.plane(runtime::PlaneRequest::Rows32);
    std::size_t differing = 0;
    for (std::size_t i = 0; plane && i < canvas.pixels.size(); ++i) {
        differing += canvas.pixels[i] != plane->image.pixels[i] ? 1 : 0;
    }
    expect(plane && differing == 0,
           "the canvas shows what libserum renders: " + std::to_string(differing) +
               " pixels differ");
}

// The form's name and the scene whose frames a new scene plays; a variant shows its base's
// frames and groups, a scene with frames of its own cannot become one.
void testVariantFields()
{
    document::SceneDefinition base;
    base.sceneId = 50800;
    base.frameCount = 7;
    base.frameGroups = 2;
    base.name = "Jackpot";
    document::SceneDefinition scene;
    scene.sceneId = 50801;
    app::SceneDialog dialog(
        scene, [](const document::SceneDefinition&) { return std::string(); }, {base});
    QComboBox* framesOf = nullptr;
    for (QComboBox* box : dialog.findChildren<QComboBox*>()) {
        if (box->itemText(0) == QStringLiteral("Its own frames")) {
            framesOf = box;
        }
    }
    QLineEdit* name = nullptr;
    for (QLineEdit* edit : dialog.findChildren<QLineEdit*>()) {
        if (edit->placeholderText() == QStringLiteral("e.g. Jackpot")) {
            name = edit;
        }
    }
    expect(framesOf && framesOf->isEnabled() && framesOf->count() == 2 &&
               framesOf->itemText(1) == QStringLiteral("Scene 50800 Jackpot") && name,
           "a new scene can play the frames of a scene of the project");
    framesOf->setCurrentIndex(1);
    name->setText(QStringLiteral(" Jackpot, behind "));
    Q_EMIT name->textEdited(name->text());
    QSpinBox* frames = nullptr;
    for (QSpinBox* spinBox : dialog.findChildren<QSpinBox*>()) {
        if (spinBox->toolTip() == QStringLiteral("Frames of each group")) {
            frames = spinBox;
        }
    }
    const document::SceneDefinition chosen = dialog.scene();
    expect(frames && !frames->isEnabled() && frames->value() == 7 && chosen.baseSceneId &&
               *chosen.baseSceneId == 50800 && chosen.frameGroups == 2 &&
               chosen.name == "Jackpot, behind",
           "a variant has its base's frames and groups, and its name");

    app::SceneSettingsForm form;
    form.setScene(base, nullptr, {base, chosen});
    QComboBox* ownFrames = nullptr;
    for (QComboBox* box : form.findChildren<QComboBox*>()) {
        if (box->itemText(0) == QStringLiteral("Its own frames")) {
            ownFrames = box;
        }
    }
    expect(ownFrames && !ownFrames->isEnabled(), "a scene with frames of its own keeps them");

    // The scene's duration is the default of its frames: the label says so, the tooltip what
    // else it still decides.
    QSpinBox* defaultDuration = nullptr;
    for (QFormLayout* layout : form.findChildren<QFormLayout*>()) {
        for (int row = 0; row < layout->rowCount(); ++row) {
            QLayoutItem* label = layout->itemAt(row, QFormLayout::LabelRole);
            QLayoutItem* field = layout->itemAt(row, QFormLayout::FieldRole);
            const auto* text = label ? qobject_cast<QLabel*>(label->widget()) : nullptr;
            if (text && field && text->text() == QStringLiteral("Default frame duration")) {
                defaultDuration = qobject_cast<QSpinBox*>(field->widget());
            }
        }
    }
    expect(defaultDuration && defaultDuration->value() == base.durationMs &&
               defaultDuration->toolTip().contains(QStringLiteral("no duration of its own")) &&
               defaultDuration->toolTip().contains(QStringLiteral("after one frame duration")),
           "the scene's frame duration is labelled as the frames' default");

    // The scene that follows: any other scene of the project; it replaces the finish.
    QComboBox* next = nullptr;
    QComboBox* finish = nullptr;
    for (QComboBox* box : form.findChildren<QComboBox*>()) {
        if (box->itemText(0) == QStringLiteral("No other scene")) {
            next = box;
        } else if (box->itemText(0) == QStringLiteral("Keep its last frame")) {
            finish = box;
        }
    }
    expect(next && finish && next->count() == 2 && next->currentIndex() == 0 &&
               next->itemText(1) == QStringLiteral("Scene 50801 Jackpot, behind") &&
               finish->isEnabled() && !form.scene().nextSceneId,
           "no follow-up at first; the other scenes can follow");
    next->setCurrentIndex(1);
    expect(form.scene().nextSceneId == std::optional<uint16_t>(50801) && !finish->isEnabled(),
           "a follow-up replaces what shows when the scene has played");
    document::SceneDefinition followed = base;
    followed.nextSceneId = 50801;
    form.setScene(followed, nullptr, {followed, chosen});
    expect(next->currentData().toInt() == 50801, "the form shows the scene's follow-up");

    // A variant has a speed in place of a duration of its own.
    QDoubleSpinBox* speed = form.findChild<QDoubleSpinBox*>();
    QSpinBox* duration = nullptr;
    for (QSpinBox* spinBox : form.findChildren<QSpinBox*>()) {
        if (spinBox->suffix() == QStringLiteral(" ms")) {
            duration = spinBox;
        }
    }
    expect(speed && duration && !speed->isEnabled() && duration->isEnabled(),
           "a scene with frames of its own has a frame duration and no speed");
    document::SceneDefinition timedBase = base;
    timedBase.durationMs = 40;
    document::SceneDefinition faster = chosen;
    faster.speedPercent = 200;
    form.setScene(faster, nullptr, {timedBase, faster});
    expect(speed->isEnabled() && !duration->isEnabled() && speed->value() == 2.0 &&
               duration->value() == 20,
           "a variant has a speed, and shows the frame duration it gives");
    speed->setValue(0.5);
    expect(form.scene().speedPercent == 50 && duration->value() == 80,
           "half the speed shows each frame twice as long");

    // When the scene starts: after one frame duration, immediately or with the next frame;
    // a background scene starts at once.
    QComboBox* start = nullptr;
    QCheckBox* background = nullptr;
    for (QComboBox* comboBox : form.findChildren<QComboBox*>()) {
        if (comboBox->findData(document::kSceneStartWithNextFrame) >= 0 &&
            comboBox->itemText(0) == QStringLiteral("After one frame duration")) {
            start = comboBox;
        }
    }
    for (QCheckBox* checkBox : form.findChildren<QCheckBox*>()) {
        if (checkBox->text() == QStringLiteral("Play as a background")) {
            background = checkBox;
        }
    }
    document::SceneDefinition waiting = base;
    waiting.startMode = document::kSceneStartWithNextFrame;
    form.setScene(waiting, nullptr, {waiting});
    expect(start && background && start->count() == 3 && start->isEnabled() &&
               start->currentData().toInt() == document::kSceneStartWithNextFrame,
           "the form shows that the scene starts with the next frame");
    start->setCurrentIndex(start->findData(document::kSceneStartImmediately));
    expect(form.scene().startMode == document::kSceneStartImmediately,
           "the scene starts immediately when chosen");
    background->setChecked(true);
    expect(!start->isEnabled(), "a background scene has no start to choose");
}

void runScenesWidgetTests()
{
    testPanel();
    testPanelThumbnails();
    testBackgroundSceneOnTheCanvas();
    testBackgroundSceneOptionsOnTheCanvas();
    testThumbnailCaptions();
    testPutRecordsFirst();
    testMarkUnusedRecords();
    testUnusedBadgeCorner();
    testSettingsPanel();
    testProjectSettings();
    testRomName();
    testLicense();
    testDialog();
    testVariantFields();
}
