// The editor API for plugins (plugin-api/ColorizingDMDPlugin.h), called as a plugin does,
// answered by EditorPlugins over a project; and EditorPlugins' menu and notifications.

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QTabWidget>
#include <QTemporaryDir>

#include "Appearance.h"
#include "EditMenuActions.h"
#include "EditorPlugins.h"
#include "Translations.h"
#include "dialogs/ProjectTaskDialog.h"
#include "dialogs/SettingsDialog.h"
#include "RuntimeFixtures.h"
#include "document/DofEvents.h"
#include "document/ProjectDocument.h"
#include "document/Scene.h"
#include "edit/EditBatch.h"
#include "edit/RecolorHelpers.h"
#include "edit/UndoHistories.h"
#include "team/GitHub.h"
#include "vpx/EditorApi.h"
#include "vpx/VpxHost.h"

#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
#include "ColorizingDMDPlugin.h"
#endif

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: editor plugins: " << message << '\n';
        std::exit(1);
    }
}

// The user's plugins are found also when the editor has no plugin folder of its own (a build
// without the DMDUtil and PUP plugins). The plugin host is one per process and opens once, so
// another run of this program looks (listFoundPlugins()).
void testUserPluginsWithoutShippedFolder()
{
    if (!vpx::Host::isBuiltIn()) {
        return;
    }
    QTemporaryDir directory;
    const QDir root(directory.path());
    const QString user = root.filePath(QStringLiteral("user"));
    expect(QDir().mkpath(user + QStringLiteral("/UserTest")), "a folder for a plugin");
    QFile config(user + QStringLiteral("/UserTest/plugin.cfg"));
    expect(config.open(QIODevice::WriteOnly), "its plugin.cfg");
    // The library is only looked for by name here, nothing loads it.
    QByteArray text = "[configuration]\nid = \"UserTest\"\nname = \"User Test\"\n"
                      "description = \"Test\"\nauthor = \"Test\"\nversion = \"1.0\"\n"
                      "link = \"\"\n\n[libraries]\n";
    for (const char* platform :
         {"windows.x64", "windows.arm64", "linux.x64", "linux.aarch64", "macos.arm64",
          "macos.x64"}) {
        text += QByteArray(platform) + " = \"plugin-usertest.lib\"\n";
    }
    config.write(text);
    config.close();
    QFile library(user + QStringLiteral("/UserTest/plugin-usertest.lib"));
    expect(library.open(QIODevice::WriteOnly), "its library");
    library.close();

    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("COLORIZINGDMD_VPX_PLUGIN_DIR"),
                       root.filePath(QStringLiteral("missing")));
    environment.insert(QStringLiteral("COLORIZINGDMD_USER_PLUGIN_DIR"), user);
    QProcess process;
    process.setProcessEnvironment(environment);
    process.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--list-plugins")});
    expect(process.waitForFinished(30000) && process.exitStatus() == QProcess::NormalExit &&
               process.exitCode() == 0,
           "the plugins are listed");
    const QByteArray found = process.readAllStandardOutput().trimmed();
    expect(found == "UserTest",
           "the user's plugin is found without the editor's folder, not: " + found.toStdString());
}

#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
struct Answers {
    int reviews = 0;
    uint32_t applied = 0;
    int forms = 0;
    int saved = -1;
};

void MSGPIAPI onReviewed(void* userData, uint32_t applied)
{
    auto* answers = static_cast<Answers*>(userData);
    ++answers->reviews;
    answers->applied = applied;
}

void MSGPIAPI onSettings(void* userData, int saved)
{
    auto* answers = static_cast<Answers*>(userData);
    ++answers->forms;
    answers->saved = saved;
}

// Version 5: libserum run over originals, and the identification of frames edited, on a
// project with comparison masks and dynamic zones (RuntimeFixtures::makeFullProject: frames 0
// and 7 are plain, frame 2 has mask 1 and dynamic zones).
void testIdentification()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    edit::UndoHistories histories;
    std::vector<std::string> recorded;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    // As a team project refuses an edit a partner's claim blocks: taken back, not recorded.
    bool refuse = false;
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        if (refuse) {
            command->revert(document);
            return false;
        }
        const auto* batch = dynamic_cast<const edit::EditBatchCommand*>(command.get());
        recorded.push_back(batch ? batch->name() : std::string());
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    const uint32_t plugin = 7;
    constexpr std::size_t kPixels = 128 * 32;

    // Frame 0, frame 0 again, frame 0 with a pixel no frame has there, frame 7.
    std::vector<uint8_t> originals;
    const auto append = [&originals](const document::IndexedFrame& frame) {
        originals.insert(originals.end(), frame.pixels.begin(), frame.pixels.end());
    };
    append(document.originalFrame(0));
    append(document.originalFrame(0));
    document::IndexedFrame changed = document.originalFrame(0);
    const std::size_t pixel = 16 * 128 + 64;
    changed.pixels[pixel] = static_cast<uint8_t>((changed.pixels[pixel] + 1) % 4);
    append(changed);
    append(document.originalFrame(7));
    std::vector<ColorizingDMDRuntimeResult> results(4);
    std::vector<uint16_t> pictures(4 * kPixels, 1);
    expect(api->RunOriginals(originals.data(), 4, 0, results.data(), pictures.data()) == 1,
           "libserum runs the originals");
    expect(results[0].outcome == CDMDPI_RUNTIME_NEW && results[0].identified == 0 &&
               results[0].shown == 0,
           "the first is frame 0");
    const document::Rgb565Frame& frame0 = document.colorizedFrame(0, render::Resolution::Sd);
    bool same = true;
    for (std::size_t index = 0; index < kPixels; ++index) {
        same = same && pictures[index] == frame0.pixels[index];
    }
    expect(same, "shown in its colors");
    expect(results[1].outcome == CDMDPI_RUNTIME_SAME && results[1].identified == CDMDPI_NONE &&
               results[1].shown == 0,
           "the same again keeps the picture");
    expect(results[2].outcome == CDMDPI_RUNTIME_UNKNOWN && results[2].shown == 0 &&
               pictures[2 * kPixels + 5] == frame0.pixels[5],
           "an unknown frame leaves the display as it is");
    expect(results[3].outcome == CDMDPI_RUNTIME_NEW && results[3].identified == 7,
           "then frame 7");
    std::vector<uint8_t> tooBright(kPixels, 4);
    expect(api->RunOriginals(tooBright.data(), 1, 0, results.data(), nullptr) == 0,
           "a shade the project's frames cannot have is refused");

    // A mask that ignores every pixel makes frame 7 catch the unknown frame.
    const std::vector<uint8_t> everything(kPixels, 1);
    const uint32_t frames[] = {7};
    const std::size_t masks = document.comparisonMaskCount();
    std::vector<uint16_t> colors(4, 0xf800);
    expect(api->SetFrameComparison(plugin, 7, 1, 0) == 0, "no change without a batch");
    expect(api->BeginEdit(plugin, "Identify") == 1, "a batch");
    expect(api->AddComparisonMask(plugin, everything.data(), kPixels, frames, 1) == 1 &&
               document.comparisonMaskCount() == masks + 1 &&
               document.comparisonMaskId(7) == masks,
           "a new mask, given to frame 7");
    expect(api->AddComparisonMask(plugin, everything.data(), 5, frames, 1) == 0 &&
               api->AddComparisonMask(plugin, everything.data(), kPixels, frames + 1, 0) == 1 &&
               document.comparisonMaskCount() == masks + 2,
           "a mask of the wrong size is refused; a mask for no frame is added");
    expect(api->SetFrameComparison(plugin, 0, 1, 1) == 1 && document.comparisonMaskId(0) == 1 &&
               document.shapeComparisonMode(0) == 1 &&
               api->SetFrameComparison(plugin, 0, CDMDPI_NONE, 0) == 1 &&
               document.comparisonMaskId(0) == document::kNoComparisonMaskId &&
               document.shapeComparisonMode(0) == 0,
           "a frame's mask and shape mode, and none again");
    expect(api->SetFrameComparison(plugin, 0, 60, 0) == 0 &&
               api->SetFrameComparison(plugin, 0, 1, 2) == 0,
           "a mask that does not exist or a shape mode other than 0 and 1 is refused");
    std::vector<uint8_t> one(kPixels, 0);
    one[3] = 1;
    expect(api->SetComparisonMask(plugin, 1, one.data(), kPixels) == 1 &&
               document.comparisonMaskPixel(1, 3, 0) == 1 &&
               document.comparisonMaskPixel(1, 4, 0) == 0,
           "a mask's pixels (mask 1 ignored the first 16 of the top row)");
    expect(api->SetDynamicColors(plugin, 2, 4, colors.data(), 4) == 1 &&
               document.dynamicColor(2, document.dynamicPlane(), 4, 3) == 0xf800 &&
               api->SetDynamicColors(plugin, 2, 32, colors.data(), 4) == 0 &&
               api->SetDynamicColors(plugin, 2, 4, colors.data(), 2) == 0,
           "a dynamic set's colors; a set out of range or too few colors is refused");
    expect(api->EndEdit(plugin, 1) == 1 && recorded == std::vector<std::string>{"Identify"},
           "one step");
    expect(api->RunOriginals(changed.pixels.data(), 1, 0, results.data(), nullptr) == 1 &&
               results[0].outcome == CDMDPI_RUNTIME_NEW && results[0].identified == 7,
           "the frame that ignores every pixel catches the unknown frame");
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.comparisonMaskCount() == masks &&
               document.comparisonMaskId(7) == document::kNoComparisonMaskId &&
               document.comparisonMaskPixel(1, 4, 0) == 1 &&
               document.dynamicColor(2, document.dynamicPlane(), 4, 3) != 0xf800,
           "one undo takes it all back");

    // Version 6: the changed frame 0 as a frame of its own, made like frame 2.
    const std::size_t frameCount = document.frameCount();
    uint32_t added = CDMDPI_NONE;
    expect(api->AddFrame(plugin, changed.pixels.data(), kPixels, 2, &added) == 0,
           "no frame without a batch");
    expect(api->BeginEdit(plugin, "Add") == 1, "a batch for the frame");
    expect(api->AddFrame(plugin, changed.pixels.data(), 5, 2, &added) == 0 &&
               api->AddFrame(plugin, changed.pixels.data(), kPixels, 999, &added) == 0 &&
               api->AddFrame(plugin, tooBright.data(), kPixels, 2, &added) == 0 &&
               added == CDMDPI_NONE && document.frameCount() == frameCount,
           "an original of the wrong size or shades, or a frame that does not exist, is refused");
    expect(api->AddFrame(plugin, changed.pixels.data(), kPixels, 2, &added) == 1 &&
               added == frameCount && document.frameCount() == frameCount + 1 &&
               document.originalFrame(added).pixels.toVector() == changed.pixels.toVector() &&
               document.hasDynamicPixels(added),
           "the frame is appended, with the original and frame 2's dynamic zones");
    expect(api->EndEdit(plugin, 1) == 1 && recorded.back() == "Add", "one step");
    expect(api->RunOriginals(changed.pixels.data(), 1, 0, results.data(), nullptr) == 1 &&
               results[0].outcome == CDMDPI_RUNTIME_NEW && results[0].identified == added,
           "libserum identifies the frame that was unknown");
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.frameCount() == frameCount,
           "undo takes the frame back");

    // Version 6: frames moved, and a batch the editor refuses.
    const document::IndexedFrame first = document.originalFrame(0);
    const document::IndexedFrame second = document.originalFrame(1);
    const uint32_t moved[] = {1};
    expect(api->BeginEdit(plugin, "Move") == 1 &&
               api->MoveFrames(plugin, moved, 1, static_cast<uint32_t>(frameCount) + 1) == 0 &&
               api->MoveFrames(plugin, moved, 1, 0) == 1,
           "a place behind the frame count is refused; frame 1 goes before frame 0");
    expect(document.originalFrame(0).pixels.toVector() == second.pixels.toVector() &&
               document.originalFrame(1).pixels.toVector() == first.pixels.toVector(),
           "frames 0 and 1 changed places");
    expect(api->EndEdit(plugin, 1) == 1 && recorded.back() == "Move", "the move is one step");
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.originalFrame(0).pixels.toVector() == first.pixels.toVector(),
           "undo moves them back");
    refuse = true;
    expect(api->BeginEdit(plugin, "Refused") == 1 &&
               api->AddFrame(plugin, changed.pixels.data(), kPixels, 2, &added) == 1 &&
               document.frameCount() == frameCount + 1,
           "the frame is there while the batch is open");
    expect(api->EndEdit(plugin, 1) == 0 && document.frameCount() == frameCount &&
               recorded.back() == "Move",
           "EndEdit tells the plugin when the editor refused the batch");
    refuse = false;

    // Version 7: Copy Frame Settings, here the shadows of frame 2 on a frame made like it.
    const render::Resolution plane = document.dynamicPlane();
    expect(api->BeginEdit(plugin, "Shadows") == 1 &&
               api->AddFrame(plugin, changed.pixels.data(), kPixels, 2, &added) == 1,
           "a frame like frame 2");
    document.setDynamicShadowDirection(2, plane, 0, 5);
    document.setDynamicShadowColor(2, plane, 0, 0x07e0);
    const uint32_t targets[] = {added};
    expect(document.dynamicShadowDirection(added, plane, 0) != 5,
           "the new frame has the shadow frame 2 had before");
    expect(api->CopyFrameSettings(plugin, 2, targets, 1, 0) == 0 &&
               api->CopyFrameSettings(plugin, 2, targets, 1, 0x1000) == 0 &&
               api->CopyFrameSettings(plugin, 999, targets, 1, CDMDPI_SETTINGS_DURATION) == 0,
           "no part, an unknown part or a frame that does not exist is refused");
    expect(api->CopyFrameSettings(plugin, 2, targets, 1, CDMDPI_SETTINGS_DYNAMIC_SHADOWS) == 1 &&
               document.dynamicShadowDirection(added, plane, 0) == 5 &&
               document.dynamicShadowColor(added, plane, 0) == 0x07e0,
           "the shadow of frame 2 is copied");
    expect(api->CopyFrameSettings(plugin, 2, targets, 1, CDMDPI_SETTINGS_DYNAMIC_SHADOWS) == 1,
           "copying what is equal already is no refusal");
    expect(api->EndEdit(plugin, 1) == 1 && recorded.back() == "Shadows", "one step");

    // Version 8: Create HD, deleting frames, sections.
    const uint32_t hdFrames[] = {2, 4};
    expect(api->BeginEdit(plugin, "Tidy") == 1 &&
               api->CreateFrameHd(plugin, hdFrames, 2, 9, 0) == 0 &&
               api->CreateFrameHd(plugin, hdFrames, 2, CDMDPI_UPSCALE_SCALE2X, 4) == 0 &&
               !document.hasHdFrame(2),
           "an unknown filter or flag is refused");
    expect(api->CreateFrameHd(plugin, hdFrames, 2, CDMDPI_UPSCALE_SCALE2X,
                              CDMDPI_HD_BACKGROUND_MASK | CDMDPI_HD_BACKGROUND_IMAGE) == 1 &&
               document.hasHdFrame(2) && document.hasHdFrame(4),
           "frames 2 and 4 get HD");
    expect(api->CreateSpriteHd(plugin, 999, CDMDPI_UPSCALE_NEAREST) == 0 &&
               api->CreateSpriteHd(plugin, 0, CDMDPI_UPSCALE_NEAREST) == 1 &&
               document.hasHdSprite(0),
           "a sprite gets HD; one that does not exist is refused");
    const std::size_t framesBefore = document.frameCount();
    const document::IndexedFrame third = document.originalFrame(3);
    const uint32_t doomed[] = {1, 2};
    expect(api->DeleteFrames(plugin, doomed, 2) == 1 &&
               document.frameCount() == framesBefore - 2 &&
               document.originalFrame(1).pixels.toVector() == third.pixels.toVector(),
           "frames 1 and 2 are deleted, the frames behind move down");
    ColorizingDMDProjectInfo info{};
    api->GetProjectInfo(&info);
    const uint32_t sectionsBefore = info.sectionCount;
    expect(api->SetSection(plugin, 2, "") == 0 && api->SetSection(plugin, 2, "Finals") == 1,
           "an empty name is refused; a section starts at frame 2");
    api->GetProjectInfo(&info);
    char name[64] = {};
    uint32_t sectionStart = CDMDPI_NONE;
    expect(info.sectionCount == sectionsBefore + 1 &&
               api->GetSection(info.sectionCount - 1, name, sizeof name, &sectionStart) == 1 &&
               std::string(name) == "Finals" && sectionStart == 2,
           "the new section is the last in the list");
    expect(api->SetSection(plugin, 2, "Final scores") == 1 &&
               api->GetSection(info.sectionCount - 1, name, sizeof name, &sectionStart) == 1 &&
               std::string(name) == "Final scores",
           "renamed");
    expect(api->DeleteSection(plugin, info.sectionCount - 1) == 1 &&
               api->DeleteSection(plugin, 999) == 0,
           "deleted; one that does not exist is refused");
    expect(api->EndEdit(plugin, 1) == 1 && recorded.back() == "Tidy", "one step");
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.frameCount() == framesBefore && !document.hasHdFrame(2) &&
               !document.hasHdSprite(0),
           "one undo takes it all back");
}

// Version 3: pictures, the review window and the settings form, on a project with
// backgrounds and sprites (RuntimeFixtures::makeFullProject).
void testPictures()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    edit::UndoHistories histories;
    std::vector<std::string> recorded;
    std::optional<std::size_t> currentSprite = 1;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        const auto* batch = dynamic_cast<const edit::EditBatchCommand*>(command.get());
        recorded.push_back(batch ? batch->name() : std::string());
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = []() { return std::optional<std::size_t>(4); };
    window.selectedFrames = []() { return std::vector<std::size_t>{4}; };
    window.currentBackground = []() { return std::optional<std::size_t>(2); };
    window.currentSprite = [&currentSprite]() { return currentSprite; };
    Answers answers;
    {
        app::EditorPlugins plugins(std::move(window));
        const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
        const uint32_t plugin = 7;

        // Frame 4 has background 0 and looks for sprites 0 and 1; it has no HD.
        uint32_t width = 0;
        uint32_t height = 0;
        std::vector<uint8_t> mask(128 * 32, 9);
        expect(api->GetBackgroundMask(4, 0, mask.data(), 128 * 32, &width, &height) == 128 * 32 &&
                   width == 128 && height == 32,
               "a frame's background mask");
        const document::IndexedFrame& sdMask = document.backgroundData(4)->maskSd;
        bool same = true;
        for (std::size_t index = 0; index < mask.size(); ++index) {
            same = same && mask[index] == (sdMask.pixels[index] != 0 ? 1 : 0);
        }
        expect(same, "1 where the background shows through");
        expect(api->GetBackgroundMask(4, 1, nullptr, 0, &width, &height) == 256 * 64 &&
                   width == 256,
               "on the HD plane as well");
        expect(api->GetBackgroundPicture(0, 0, nullptr, 0, &width, &height) == 128 * 32 &&
                   api->GetBackgroundPicture(9, 0, nullptr, 0, nullptr, nullptr) == 0,
               "a background's picture");
        std::vector<uint32_t> sprites(4, 99);
        expect(api->GetFrameSprites(4, sprites.data(), 4) == 2 && sprites[0] == 0 &&
                   sprites[1] == 1,
               "the sprites a frame looks for");
        expect(api->GetSpritePicture(1, 0, nullptr, 0, &width, &height) ==
                       CDMDPI_SPRITE_WIDTH * CDMDPI_SPRITE_HEIGHT &&
                   width == CDMDPI_SPRITE_WIDTH,
               "a sprite's picture");
        std::vector<uint8_t> shape(CDMDPI_SPRITE_WIDTH * CDMDPI_SPRITE_HEIGHT, 9);
        api->GetSpriteMask(1, 0, shape.data(), static_cast<uint32_t>(shape.size()), nullptr,
                           nullptr);
        expect(shape[0] <= 1 &&
                   shape[1 * 256 + 2] ==
                       (document.sprite(1).originalSd.pixels[1 * 256 + 2] != 255 ? 1 : 0),
               "and its shape");
        expect(api->GetCurrentBackground() == 2 && api->GetCurrentSprite() == 1,
               "the background and sprite the author works on");
        currentSprite.reset();
        expect(api->GetCurrentSprite() == CDMDPI_NONE, "none without one");

        // A picture written in a batch: the frame gets HD for it.
        std::vector<uint16_t> picture(256 * 64, 0x07e0);
        expect(api->SetFramePicture(plugin, 4, 1, picture.data(), nullptr, 256 * 64) == 0,
               "no picture without a batch");
        expect(api->BeginEdit(plugin, "Upscale") == 1 &&
                   api->SetFramePicture(plugin, 4, 1, picture.data(), nullptr, 100) == 0 &&
                   api->SetFramePicture(plugin, 4, 1, nullptr, nullptr, 256 * 64) == 0,
               "a picture of the wrong size, or none, is refused");
        expect(api->SetFramePicture(plugin, 4, 1, picture.data(), nullptr, 256 * 64) == 1 &&
                   document.hasHdFrame(4) &&
                   document.colorizedPixel(4, render::Resolution::Hd, 10, 10) == 0x07e0,
               "the frame's HD picture");
        std::vector<uint16_t> sdPicture(128 * 32, 0x001f);
        expect(api->SetBackgroundPicture(plugin, 0, 0, sdPicture.data(), nullptr, 128 * 32) == 1,
               "a background's picture");
        expect(api->EndEdit(plugin, 1) == 1 && recorded.size() == 1 &&
                   histories.undo(edit::structureHistoryKey(), document) &&
                   !document.hasHdFrame(4),
               "one undo step takes it all back");

        // The review window: the editor applies what the author picks.
        std::vector<uint8_t> write(256 * 64, 1);
        write[0] = 0;
        ColorizingDMDPicture proposals[2] = {
            {CDMDPI_PICTURE_FRAME, 4, 1, picture.data(), write.data(), 256 * 64, "Frame 4"},
            {CDMDPI_PICTURE_BACKGROUND, 0, 0, sdPicture.data(), nullptr, 128 * 32, nullptr},
        };
        ColorizingDMDPicture wrong = proposals[0];
        wrong.count = 12;
        expect(api->ReviewPictures(plugin, "Upscale", "Upscale", &wrong, 1, &onReviewed,
                                   &answers) == 0,
               "a proposal of the wrong size is refused");
        // The endpoint's plugin ID is empty without a plugin bus: the windows are kept by it.
        expect(api->ReviewPictures(plugin, "Upscale", "Upscale with SeedVR", proposals, 2,
                                   &onReviewed, &answers) == 1 &&
                   api->ReviewPictures(plugin, "Again", "Again", proposals, 2, &onReviewed,
                                       &answers) == 0,
               "one review window at a time");
        app::PictureReviewDialog* review = plugins.reviewWindow("");
        expect(review && review->chosen().size() == 2 && review->changedPixels() > 0,
               "every proposal is checked at first");
        review->setChecked(1, false);
        plugins.applyReview("");
        expect(answers.reviews == 1 && answers.applied == 1 && recorded.size() == 2 &&
                   recorded.back() == "Upscale with SeedVR" && document.hasHdFrame(4) &&
                   document.colorizedPixel(4, render::Resolution::Hd, 10, 10) == 0x07e0 &&
                   document.colorizedPixel(4, render::Resolution::Hd, 0, 0) != 0x07e0 &&
                   !plugins.reviewWindow(""),
               "Apply writes the checked pictures as one step and tells the plugin");

        expect(api->ReviewPictures(plugin, "Upscale", "Late", proposals, 2, &onReviewed,
                                   &answers) == 1,
               "a second proposal");
        document.setColorizedPixel(5, render::Resolution::Sd, 0, 0, 0x1234);
        plugins.tick();
        review = plugins.reviewWindow("");
        expect(review && review->isOutdated() && !review->canApply(),
               "an edit of the project outdates it");
        plugins.applyReview("");
        expect(recorded.size() == 2 && plugins.reviewWindow(""), "it applies nothing");
        review->reject();
        expect(answers.reviews == 2 && answers.applied == 0 && !plugins.reviewWindow(""),
               "Discard tells the plugin that nothing was applied");

        // Parts of one picture: one entry, shown whole and applied as shown. The SD picture of
        // the same frame between them is another one.
        histories.undo(edit::structureHistoryKey(), document);
        std::vector<std::vector<uint16_t>> partPixels(4, std::vector<uint16_t>(256 * 64, 0xffff));
        std::vector<std::vector<uint8_t>> partWrites(4, std::vector<uint8_t>(256 * 64, 0));
        std::vector<uint16_t> whole(256 * 64);
        for (std::size_t index = 0; index < whole.size(); ++index) {
            whole[index] = static_cast<uint16_t>(index * 3 + 1);
            const std::size_t part = (index % 256 < 128 ? 0 : 1) + (index / 256 < 32 ? 0 : 2);
            partPixels[part][index] = whole[index];
            partWrites[part][index] = 1;
        }
        // An overlap: the later part counts.
        partWrites[0][200] = 1;
        ColorizingDMDPicture parts[5] = {
            {CDMDPI_PICTURE_FRAME, 4, 1, partPixels[0].data(), partWrites[0].data(), 256 * 64, ""},
            {CDMDPI_PICTURE_FRAME, 4, 0, sdPicture.data(), nullptr, 128 * 32, nullptr},
            {CDMDPI_PICTURE_FRAME, 4, 1, partPixels[1].data(), partWrites[1].data(), 256 * 64,
             "Whole"},
            {CDMDPI_PICTURE_FRAME, 4, 1, partPixels[2].data(), partWrites[2].data(), 256 * 64,
             "Part"},
            {CDMDPI_PICTURE_FRAME, 4, 1, partPixels[3].data(), partWrites[3].data(), 256 * 64,
             nullptr},
        };
        const std::size_t before = recorded.size();
        expect(api->ReviewPictures(plugin, "Parts", "Parts", parts, 5, &onReviewed, &answers) == 1,
               "a picture in parts");
        review = plugins.reviewWindow("");
        auto* list = review ? review->findChild<QListWidget*>() : nullptr;
        expect(list && review->entryCount() == 2 && list->count() == 2 &&
                   list->item(0)->text() == "Whole" && review->chosen().size() == 5,
               "is one entry with the first label, beside the SD picture");
        expect(review->proposedPixels() == whole, "that shows all parts");
        review->setChecked(3, false);
        expect(review->chosen() == std::vector<std::size_t>{1},
               "unchecking a part unchecks the picture");
        review->setChecked(0, true);
        review->setChecked(1, false);
        review->setCurrent(1);
        expect(review->current() == 1 && review->proposedPixels() == sdPicture,
               "the SD picture is shown on its own");
        review->setCurrent(4);
        expect(review->current() == 0 && review->chosen() ==
                   std::vector<std::size_t>({0, 2, 3, 4}),
               "the parts are chosen together");
        plugins.applyReview("");
        bool asShown = document.hasHdFrame(4);
        for (std::size_t index = 0; asShown && index < whole.size(); ++index) {
            asShown = document.colorizedPixel(4, render::Resolution::Hd,
                                              static_cast<int>(index % 256),
                                              static_cast<int>(index / 256)) == whole[index];
        }
        expect(asShown && recorded.size() == before + 1 && answers.reviews == 3 &&
                   answers.applied == 4,
               "Apply writes the picture as it was shown, in one step");

        // The settings form.
        const ColorizingDMDSettingField fields[] = {
            {"url", "Service", CDMDPI_FIELD_TEXT, "http://127.0.0.1:8976", nullptr, "Where"},
            {"token", "Token", CDMDPI_FIELD_PASSWORD, nullptr, nullptr, nullptr},
            {"quantise", "Colors", CDMDPI_FIELD_CHOICE, "frame", "none=None\nframe=Frame",
             nullptr},
            {"dynamic", "Leave dynamic zones", CDMDPI_FIELD_CHECKBOX, "1", nullptr, nullptr},
        };
        ColorizingDMDSettingField noChoices = fields[2];
        noChoices.choices = "";
        expect(api->EditSettings(plugin, "SeedVR", &noChoices, 1, &onSettings, &answers) == 0,
               "a choice without choices is refused");
        plugins.setSetting("", "token", "secret");
        expect(api->EditSettings(plugin, "SeedVR", fields, 4, &onSettings, &answers) == 1,
               "the form opens");
        app::PluginSettingsDialog* form = plugins.settingsWindow("");
        auto* url = form ? qobject_cast<QLineEdit*>(form->input("url")) : nullptr;
        auto* token = form ? qobject_cast<QLineEdit*>(form->input("token")) : nullptr;
        auto* quantise = form ? qobject_cast<QComboBox*>(form->input("quantise")) : nullptr;
        auto* dynamic = form ? qobject_cast<QCheckBox*>(form->input("dynamic")) : nullptr;
        expect(url && token && quantise && dynamic && url->text() == "http://127.0.0.1:8976" &&
                   token->text() == "secret" && token->echoMode() == QLineEdit::Password &&
                   quantise->currentData().toString() == "frame" && dynamic->isChecked(),
               "with the settings, or the defaults while not set");
        url->setText("http://gpu:8976");
        quantise->setCurrentIndex(0);
        dynamic->setChecked(false);
        form->accept();
        expect(answers.forms == 1 && answers.saved == 1 &&
                   plugins.setting("", "url") == "http://gpu:8976" &&
                   plugins.setting("", "quantise") == "none" &&
                   plugins.setting("", "dynamic") == "0" && !plugins.settingsWindow(""),
               "Save keeps the values and tells the plugin");

        // A form of version 4: a note, a file and a consent box, accepted with Start.
        const ColorizingDMDSettingField runFields[] = {
            {nullptr, "What the run does.", CDMDPI_FIELD_NOTE, nullptr, nullptr, nullptr},
            {"pal", "PAL file", CDMDPI_FIELD_FILE, nullptr, "PAL files (*.pal)\nAll files (*)",
             "The colorization"},
            {"consent", "I made it", CDMDPI_FIELD_CONSENT, "1", nullptr, nullptr},
        };
        ColorizingDMDSettingField emptyNote = runFields[0];
        emptyNote.label = nullptr;
        expect(api->ShowForm(plugin, "VNI", "Start", &emptyNote, 1, &onSettings, &answers) == 0,
               "a note without text is refused");
        ColorizingDMDSettingField unknown = runFields[1];
        unknown.kind = CDMDPI_FIELD_SAVE_FILE + 1;
        expect(api->ShowForm(plugin, "VNI", "Start", &unknown, 1, &onSettings, &answers) == 0,
               "a field of an unknown kind is refused");
        plugins.setSetting("", "pal", "/colorizations/game/pin2dmd.pal");
        plugins.setSetting("", "consent", "1");
        expect(api->ShowForm(plugin, "VNI", "Start", runFields, 3, &onSettings, &answers) == 1,
               "the form opens");
        form = plugins.settingsWindow("");
        auto* pal = form ? qobject_cast<QLineEdit*>(form->input("pal")) : nullptr;
        auto* consent = form ? qobject_cast<QCheckBox*>(form->input("consent")) : nullptr;
        expect(pal && consent && pal->text() == "/colorizations/game/pin2dmd.pal" &&
                   !consent->isChecked() && form->acceptButton() &&
                   form->acceptButton()->text() == "Start" &&
                   !form->acceptButton()->isEnabled() && !form->canAccept(),
               "the file with its setting, the consent box unchecked although it was given");
        form->accept();
        expect(answers.forms == 1 && plugins.settingsWindow("") == form,
               "it is not accepted without consent");
        consent->setChecked(true);
        expect(form->acceptButton()->isEnabled(), "consent enables Start");
        pal->setText("/colorizations/other.pal");
        form->accept();
        const std::map<std::string, std::string> kept{
            {"pal", plugins.setting("", "pal")}, {"consent", plugins.setting("", "consent")}};
        expect(answers.forms == 2 && answers.saved == 1 &&
                   kept.at("pal") == "/colorizations/other.pal" && kept.at("consent") == "1" &&
                   plugins.setting("", "").empty() && !plugins.settingsWindow(""),
               "Start keeps the values, the note has none");
        expect(api->EditSettings(plugin, "VNI", runFields, 3, &onSettings, &answers) == 1,
               "EditSettings takes the fields of version 4 too");
        form = plugins.settingsWindow("");
        expect(form && form->acceptButton()->text().contains("Save"),
               "with its Save button");
        form->reject();
        expect(answers.forms == 3 && answers.saved == 0, "Cancel tells the plugin");

        // A window still open when the plugins go: closed without calling back.
        expect(api->ReviewPictures(plugin, "Upscale", "Gone", proposals, 1, &onReviewed,
                                   &answers) == 1,
               "a window left open");
    }
    expect(answers.reviews == 3, "is closed without calling back into a plugin that is gone");
}

// What a plugin with a live form sees: the fields the author changed, and how the form closed.
struct LiveForm {
    const ColorizingDMDEditorAPI* api = nullptr;
    uint32_t plugin = 0;
    std::vector<std::string> changed;
    std::vector<uint32_t> closed;
    // The value of "transition" while the plugin hears that the form closed.
    std::string closingValue;
    // Opens the form again when it closes with this result (a wizard's Back).
    uint32_t reopenOn = CDMDPI_NONE;
    const ColorizingDMDFormField* fields = nullptr;
    uint32_t fieldCount = 0;
};

void MSGPIAPI onFormChanged(void* userData, const char* key);
void MSGPIAPI onFormClosed(void* userData, uint32_t result);

int openLiveForm(LiveForm& form)
{
    const char* const buttons[] = {"Back"};
    return form.api->ShowLiveForm(form.plugin, "Transition", "Apply", buttons, 1, form.fields,
                                  form.fieldCount, &onFormChanged, &onFormClosed, &form);
}

void MSGPIAPI onFormChanged(void* userData, const char* key)
{
    auto* form = static_cast<LiveForm*>(userData);
    form->changed.emplace_back(key);
    if (std::string(key) != "transition") {
        return;
    }
    // A slide has a direction and at most 5 frames.
    char value[16] = {};
    if (form->api->GetFormValue(form->plugin, "transition", value, sizeof(value)) == 6 &&
        std::string(value) == "slide") {
        ColorizingDMDFormFieldUpdate option{};
        option.changes = CDMDPI_FORM_SET_ENABLED;
        option.enabled = 1;
        form->api->SetFormField(form->plugin, "option", &option);
        ColorizingDMDFormFieldUpdate frames{};
        frames.changes = CDMDPI_FORM_SET_CHOICES | CDMDPI_FORM_SET_HELP;
        frames.choices = "1\n2\n3\n4\n5";
        frames.help = "At most 5";
        form->api->SetFormField(form->plugin, "frames", &frames);
    }
}

void MSGPIAPI onFormClosed(void* userData, uint32_t result)
{
    auto* form = static_cast<LiveForm*>(userData);
    form->closed.push_back(result);
    char value[16] = {};
    form->api->GetFormValue(form->plugin, "transition", value, sizeof(value));
    form->closingValue = value;
    if (result == form->reopenOn) {
        form->reopenOn = CDMDPI_NONE;
        openLiveForm(*form);
    }
}

// What a plugin with a settings tab hears, and the address it read when its button was pressed.
struct TabPlugin {
    const ColorizingDMDEditorAPI* api = nullptr;
    int saved = 0;
    std::string pressed;
    std::string address;
};

void MSGPIAPI onTabSaved(void* userData)
{
    ++static_cast<TabPlugin*>(userData)->saved;
}

void MSGPIAPI onTabPressed(void* userData, const char* key)
{
    auto* plugin = static_cast<TabPlugin*>(userData);
    plugin->pressed = key;
    char address[32] = {};
    plugin->api->GetFormValue(7, "address", address, sizeof(address));
    plugin->address = address;
    ColorizingDMDFormFieldUpdate update{};
    update.changes = CDMDPI_FORM_SET_LABEL;
    update.label = "Connected";
    plugin->api->SetFormField(7, "state", &update);
}

// Version 18: a background added and shown through a mask per frame, on both planes, as
// libserum shows it (RuntimeFixtures::makeFullProject; frame 7 has no background data).
void testBackgrounds()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    edit::UndoHistories histories;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    const uint32_t plugin = 7;
    constexpr uint32_t kFrame = 7;
    constexpr uint32_t kSd = 128 * 32;
    constexpr uint32_t kHd = 256 * 64;

    const std::vector<uint16_t> sdPicture(kSd, 0x07e0);
    const std::vector<uint16_t> hdPicture(kHd, 0x001f);
    // Different masks: the left half, and on the HD plane the right half.
    std::vector<uint8_t> sdMask(kSd);
    for (uint32_t index = 0; index < kSd; ++index) {
        sdMask[index] = index % 128 < 64 ? 1 : 0;
    }
    std::vector<uint8_t> hdMask(kHd);
    for (uint32_t index = 0; index < kHd; ++index) {
        hdMask[index] = index % 256 < 128 ? 0 : 1;
    }
    const auto count = static_cast<uint32_t>(document.backgroundCount());
    expect(api->AddBackground(plugin, sdPicture.data(), kSd, nullptr, 0) == CDMDPI_NONE &&
               api->SetBackgroundMask(plugin, kFrame, 0, sdMask.data(), kSd) == 0 &&
               document.backgroundCount() == count,
           "no background and no mask without a batch");
    expect(api->BeginEdit(plugin, "Background") == 1, "a batch for the background");
    expect(api->AddBackground(plugin, sdPicture.data(), 5, nullptr, 0) == CDMDPI_NONE &&
               api->AddBackground(plugin, nullptr, kSd, nullptr, 0) == CDMDPI_NONE &&
               api->AddBackground(plugin, sdPicture.data(), kSd, hdPicture.data(), kSd) ==
                   CDMDPI_NONE &&
               api->SetBackgroundMask(plugin, kFrame, 0, sdMask.data(), 5) == 0 &&
               api->SetBackgroundMask(plugin, kFrame, 0, nullptr, kSd) == 0 &&
               api->SetBackgroundMask(plugin, kFrame, 1, hdMask.data(), kHd) == 0 &&
               api->SetBackgroundMask(plugin, 999, 0, sdMask.data(), kSd) == 0 &&
               document.backgroundCount() == count,
           "wrong sizes, an HD mask without HD and a frame that does not exist are refused");
    expect(api->AddBackground(plugin, sdPicture.data(), kSd, hdPicture.data(), kHd) == count &&
               document.backgroundCount() == count + 1,
           "the new background's index");
    const uint32_t frames[] = {kFrame};
    expect(api->SetBackgroundMask(plugin, kFrame, 0, sdMask.data(), kSd) == 1 &&
               api->SetFrameBackground(plugin, kFrame, count) == 1 &&
               api->CreateFrameHd(plugin, frames, 1, CDMDPI_UPSCALE_NEAREST,
                                  CDMDPI_HD_BACKGROUND_MASK) == 1,
           "a frame's mask and background, and its HD");
    std::vector<uint8_t> read(kHd);
    expect(api->GetBackgroundMask(kFrame, 1, read.data(), kHd, nullptr, nullptr) == kHd &&
               read[5 * 256 + 100] == 1 && read[5 * 256 + 200] == 0,
           "the HD mask is the SD mask doubled");
    expect(api->SetBackgroundMask(plugin, kFrame, 1, hdMask.data(), kHd) == 1 &&
               api->GetBackgroundMask(kFrame, 1, read.data(), kHd, nullptr, nullptr) == kHd &&
               read == hdMask,
           "then the one set");
    read.resize(kSd);
    expect(api->GetBackgroundMask(kFrame, 0, read.data(), kSd, nullptr, nullptr) == kSd &&
               read == sdMask,
           "beside the SD mask, which stays");
    expect(api->EndEdit(plugin, 1) == 1, "one step");

    const document::IndexedFrame original = document.originalFrame(kFrame);
    const std::vector<uint8_t> rom = original.pixels.toVector();
    for (const bool hd : {false, true}) {
        const uint32_t width = hd ? 256 : 128;
        const uint32_t pixels = hd ? kHd : kSd;
        const std::vector<uint8_t>& mask = hd ? hdMask : sdMask;
        const uint16_t color = hd ? hdPicture[0] : sdPicture[0];
        const document::Rgb565Frame& colorized = document.colorizedFrame(
            kFrame, hd ? render::Resolution::Hd : render::Resolution::Sd);
        ColorizingDMDRuntimeResult result{};
        std::vector<uint16_t> shown(pixels);
        expect(api->RunOriginals(rom.data(), 1, hd ? 1 : 0, &result, shown.data()) == 1 &&
                   result.identified == kFrame,
               "libserum shows the frame");
        std::size_t allowed = 0;
        std::size_t blocked = 0;
        std::size_t background = 0;
        bool same = true;
        for (uint32_t index = 0; index < pixels; ++index) {
            const uint32_t scale = width / 128;
            const bool black =
                rom[index / width / scale * 128 + index % width / scale] == 0;
            const bool shows = black && mask[index] != 0;
            allowed += shows ? 1 : 0;
            blocked += black && !shows ? 1 : 0;
            background += shown[index] == color ? 1 : 0;
            same = same && (shown[index] == color ? shows
                                                  : shown[index] == colorized.pixels[index]);
        }
        expect(same && blocked > 0,
               "the background only where the original is black and the mask lets it show");
        // On the HD plane libserum fills inner corners of the game's content.
        expect(hd ? background > allowed / 2 : background == allowed && background > 0,
               "and it shows there");
    }
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.backgroundCount() == count && !document.backgroundData(kFrame) &&
               !document.hasHdFrame(kFrame),
           "one undo takes it all back");
    expect(histories.redo(edit::structureHistoryKey(), document) &&
               document.backgroundId(kFrame) == count &&
               document.backgroundData(kFrame)->maskHd.pixels.toVector() == hdMask &&
               document.backgroundData(kFrame)->maskSd.pixels.toVector() == sdMask,
           "and redo makes it again");
}

// Version 19: the frames' tags read and changed.
struct DumpAnswers {
    std::vector<uint32_t> results;
    std::string error;
};
void MSGPIAPI dumpChecked(void* userData, uint32_t result, const char* error)
{
    auto* answers = static_cast<DumpAnswers*>(userData);
    answers->results.push_back(result);
    answers->error = error;
}

// Version 22: a dump checked for a plugin, and what it reads of it.
void testCheckDump()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    QMenu menu;
    bool open = true;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&]() { return open ? &document : nullptr; };
    window.editableDocument = [&]() { return open ? &document : nullptr; };
    window.recordEdit = [](std::unique_ptr<edit::EditCommand>) { return true; };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    auto plugins = std::make_unique<app::EditorPlugins>(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    const uint32_t plugin = 7;
    constexpr uint32_t kPixels = 128 * 32;

    // Frame 0, a picture no frame has, then one only the mask of frame 7 lets through.
    document::IndexedFrame unknown = document.originalFrame(0);
    unknown.pixels[16 * 128 + 64] =
        static_cast<uint8_t>((unknown.pixels[16 * 128 + 64] + 1) % 4);
    const std::vector<uint8_t> blank(kPixels, 0);
    std::vector<uint8_t> mask(kPixels, 1);
    mask[16 * 128 + 64] = 0;
    const uint32_t masked[] = {7};
    expect(api->BeginEdit(plugin, "Mask") == 1 &&
               api->AddComparisonMask(plugin, mask.data(), kPixels, masked, 1) == 1,
           "a mask for frame 7");
    document::IndexedFrame other = document.originalFrame(7);
    std::size_t switched = 0;
    for (std::size_t i = 0; i < kPixels; ++i) {
        if (mask[i] && other.pixels[i] > 0) {
            other.pixels[i] = 0;
            ++switched;
        }
    }
    expect(switched > 100, "the fixture's frame 7 has lit pixels");

    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("game.txt"));
    const QString coloredPath = directory.filePath(QStringLiteral("game.565.txt"));
    std::string rom;
    for (const auto& [time, pixels] :
         {std::pair{"0x00000000", document.originalFrame(0).pixels.toVector()},
          std::pair{"0x00000028", unknown.pixels.toVector()},
          std::pair{"0x00000050", other.pixels.toVector()}}) {
        rom += time;
        for (std::size_t i = 0; i < pixels.size(); ++i) {
            rom += (i % 128 == 0 ? "\n" : "") + std::string(1, static_cast<char>('0' + pixels[i]));
        }
        rom += "\n\n";
    }
    // The machine showed frame 0 with one other pixel, and nothing later.
    std::vector<uint16_t> shown =
        document.colorizedFrame(0, render::Resolution::Sd).pixels.toVector();
    shown[5] = static_cast<uint16_t>(shown[5] ^ 0xffff);
    std::string colored = "0x00000000";
    for (std::size_t i = 0; i < shown.size(); ++i) {
        char text[8];
        std::snprintf(text, sizeof text, "%04x", shown[i]);
        colored += (i % 128 == 0 ? "\n" : "") + std::string(text);
    }
    for (const auto& [name, text] :
         {std::pair{path, rom}, std::pair{coloredPath, colored + "\n\n"}}) {
        QFile file(name);
        expect(file.open(QIODevice::WriteOnly) &&
                   file.write(QByteArray::fromStdString(text)) > 0,
               "write the dumps");
    }
    const std::string file = path.toStdString();

    DumpAnswers answers;
    ColorizingDMDDumpInfo info{};
    ColorizingDMDDumpFinding finding{};
    ColorizingDMDDumpFrame frame{};
    expect(api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers) == 0,
           "not inside an edit batch");
    expect(api->EndEdit(plugin, 1) == 1, "the mask stays");
    expect(api->CheckDump(plugin, "", &dumpChecked, &answers) == 0 &&
               api->CheckDump(plugin, file.c_str(), nullptr, nullptr) == 0 &&
               api->GetDumpInfo(plugin, &info) == 0 && api->GetDumpFrame(plugin, 0, &frame) == 0 &&
               api->GetDumpOriginal(plugin, 0, nullptr, 0, nullptr, nullptr) == 0,
           "no file, nobody to tell, and nothing to read before a check");
    expect(api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers) == 1 &&
               api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers) == 0 &&
               answers.results.empty(),
           "the call returns first; one check at a time");
    QCoreApplication::processEvents();
    expect(answers.results == std::vector<uint32_t>{CDMDPI_DUMP_OK} && answers.error.empty(),
           "the dump is checked: " + answers.error);
    expect(api->GetDumpInfo(plugin, &info) == 1 && info.frameCount == 3 && info.hasPlayed == 1 &&
               info.playedCompared == 1 && info.playedSame == 0 && info.damagedLine == 0 &&
               info.revision == document.revision(),
           "what was checked");
    const auto findingOf = [&](uint32_t kind) {
        for (uint32_t index = 0; index < info.findingCount; ++index) {
            if (api->GetDumpFinding(plugin, index, &finding) == 1 && finding.kind == kind) {
                return index;
            }
        }
        return CDMDPI_NONE;
    };
    uint32_t position = CDMDPI_NONE;
    const uint32_t unidentified = findingOf(CDMDPI_FINDING_NOT_IDENTIFIED);
    expect(unidentified != CDMDPI_NONE && finding.frame == CDMDPI_NONE &&
               finding.positionCount == 1 && finding.worstPosition == 1 &&
               api->GetDumpFindingPositions(plugin, unidentified, &position, 1) == 1 &&
               position == 1,
           "the unknown picture");
    expect(findingOf(CDMDPI_FINDING_CONTENT_MISSING) != CDMDPI_NONE && finding.frame == 7 &&
               finding.worstPosition == 2 && finding.pixels >= 10,
           "the frame that does not follow the ROM");
    expect(findingOf(CDMDPI_FINDING_PLAYED_DIFFERS) != CDMDPI_NONE && finding.frame == 0 &&
               finding.pixels == 1,
           "the frame the machine showed otherwise");
    expect(api->GetDumpFinding(plugin, info.findingCount, &finding) == 0 &&
               api->GetDumpFindingPositions(plugin, info.findingCount, nullptr, 0) == 0,
           "no more findings");
    expect(api->GetDumpFrame(plugin, 0, &frame) == 1 && frame.identified == 0 &&
               frame.playedPixels == 1 && frame.timeMs == 0 && frame.durationMs == 40 &&
               api->GetDumpFrame(plugin, 1, &frame) == 1 && frame.identified == CDMDPI_NONE &&
               frame.playedPixels == CDMDPI_NONE && frame.timeMs == 40 &&
               api->GetDumpFrame(plugin, 2, &frame) == 1 && frame.identified == 7 &&
               api->GetDumpFrame(plugin, 3, &frame) == 0,
           "what became of each frame");
    std::vector<uint8_t> original(kPixels);
    std::vector<uint16_t> machine(kPixels);
    uint32_t width = 0;
    uint32_t height = 0;
    expect(api->GetDumpOriginal(plugin, 1, original.data(), kPixels, &width, &height) ==
                   kPixels &&
               width == 128 && height == 32 && original == unknown.pixels.toVector(),
           "the ROM's frame");
    expect(api->GetDumpPlayed(plugin, 0, machine.data(), kPixels, &width, &height) == kPixels &&
               width == 128 && height == 32 && machine == shown &&
               api->GetDumpPlayed(plugin, 2, nullptr, 0, nullptr, nullptr) == 0,
           "the machine's picture, and none after the recording's last one");

    // What cannot be checked keeps the dump of before.
    answers = {};
    api->CheckDump(plugin, (file + ".none").c_str(), &dumpChecked, &answers);
    QCoreApplication::processEvents();
    expect(answers.results == std::vector<uint32_t>{CDMDPI_DUMP_FAILED} &&
               !answers.error.empty() && api->GetDumpInfo(plugin, &info) == 1 &&
               info.frameCount == 3,
           "no such file");
    answers = {};
    {
        QDialog modal;
        modal.setModal(true);
        modal.show();
        api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers);
        QCoreApplication::processEvents();
    }
    expect(answers.results == std::vector<uint32_t>{CDMDPI_DUMP_FAILED} &&
               answers.error.find("window") != std::string::npos,
           "another window has the editor");
    answers = {};
    app::setProjectTaskDialogDelayMs(0);
    std::atomic<bool> go{false};
    app::setProjectTaskWorkerStartHook([&go]() {
        while (!go) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
    app::setProjectTaskDialogShownHook([&go](app::ProjectTaskDialog& dialog) {
        dialog.requestCancel();
        go = true;
    });
    api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers);
    QCoreApplication::processEvents();
    app::setProjectTaskDialogDelayMs(300);
    app::setProjectTaskWorkerStartHook({});
    app::setProjectTaskDialogShownHook({});
    expect(answers.results == std::vector<uint32_t>{CDMDPI_DUMP_CANCELLED}, "cancelled");

    open = false;
    expect(api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers) == 0, "no project");
    open = true;
    answers = {};
    expect(api->CheckDump(plugin, file.c_str(), &dumpChecked, &answers) == 1, "asked");
    plugins.reset();
    QCoreApplication::processEvents();
    expect(answers.results.empty(), "no answer after the plugins are gone");
}

void testFrameTags()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    document.setFrameTags(1, {"Multiball", "Bonus"});
    edit::UndoHistories histories;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    const uint32_t plugin = 7;
    const auto tags = [api](uint32_t frame) {
        std::vector<char> text(api->GetFrameTags(frame, nullptr, 0));
        api->GetFrameTags(frame, text.data(), static_cast<uint32_t>(text.size()));
        return text.empty() ? std::string("no frame") : std::string(text.data());
    };
    char small[16] = "kept";
    expect(tags(0).empty() && api->GetFrameTags(0, nullptr, 0) == 1 &&
               tags(1) == "Bonus, Multiball" && tags(999) == "no frame" &&
               api->GetFrameTags(1, small, sizeof small) == 17 && std::string(small) == "kept",
           "the tags as one text, filled only when it fits");

    const uint32_t frames[] = {0, 1};
    const uint32_t missing[] = {0, 999};
    expect(api->ChangeFrameTags(plugin, frames, 2, "review required", nullptr) == 0,
           "no tags without a batch");
    expect(api->BeginEdit(plugin, "Tags") == 1, "a batch for the tags");
    expect(api->ChangeFrameTags(plugin, nullptr, 2, "A", nullptr) == 0 &&
               api->ChangeFrameTags(plugin, frames, 0, "A", nullptr) == 0 &&
               api->ChangeFrameTags(plugin, missing, 2, "A", nullptr) == 0 &&
               api->ChangeFrameTags(plugin, frames, 2, nullptr, " , ") == 0 &&
               api->ChangeFrameTags(plugin, frames, 2, "A", "A") == 0 && tags(0).empty(),
           "no frames, a frame that does not exist, no tag and a tag in both are refused");
    expect(api->ChangeFrameTags(plugin, frames, 2, "review required, Mode", "Bonus") == 1 &&
               tags(0) == "Mode, review required" &&
               tags(1) == "Mode, Multiball, review required",
           "tags added and removed, the others stay");
    expect(api->EndEdit(plugin, 1) == 1, "one step");
    expect(histories.undo(edit::structureHistoryKey(), document) && tags(0).empty() &&
               tags(1) == "Bonus, Multiball",
           "one undo takes it back");
}

// Version 17: a plugin's tab in the settings window.
void testSettingsTab()
{
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    TabPlugin plugin{api, 0, {}, {}};
    const ColorizingDMDSettingField fields[] = {
        {"address", "Address", CDMDPI_FIELD_TEXT, "localhost", nullptr, "Where it runs"},
        {"steady", "Steady", CDMDPI_FIELD_CHECKBOX, "1", nullptr, nullptr},
        {"test", "Test", CDMDPI_FIELD_BUTTON, nullptr, nullptr, nullptr},
        {"state", "Not tested", CDMDPI_FIELD_NOTE, nullptr, nullptr, nullptr},
    };
    const auto openSettings = [&plugins]() {
        auto dialog = std::make_unique<app::SettingsDialog>(
            app::Theme::Light, app::DmdRenderOptions{}, app::DmdOutputSettings{}, false);
        plugins.addSettingsTabs(*dialog);
        return dialog;
    };
    int own = 0;
    {
        const auto dialog = openSettings();
        own = dialog->tabs()->count();
    }

    // Refused: a consent box, an image, two fields of one key, a button nobody hears.
    const ColorizingDMDSettingField consent{"agree", "Agree", CDMDPI_FIELD_CONSENT, nullptr,
                                            nullptr, nullptr};
    const ColorizingDMDSettingField image{"image", "Image", CDMDPI_FIELD_IMAGE, nullptr, nullptr,
                                          nullptr};
    const ColorizingDMDSettingField twice[] = {fields[0], fields[0]};
    expect(api->SetSettingsTab(7, "T", &consent, 1, nullptr, nullptr, nullptr) == 0 &&
               api->SetSettingsTab(7, "T", &image, 1, nullptr, nullptr, nullptr) == 0 &&
               api->SetSettingsTab(7, "T", twice, 2, nullptr, nullptr, nullptr) == 0 &&
               api->SetSettingsTab(7, "T", nullptr, 1, nullptr, nullptr, nullptr) == 0 &&
               api->SetSettingsTab(7, "T", fields, 4, &onTabSaved, nullptr, nullptr) == 0,
           "a tab with fields it cannot show is refused");
    expect(api->EditSettings(7, "T", &fields[2], 1, &onSettings, nullptr) == 0,
           "a window of the plugin takes no button field");

    expect(api->SetSettingsTab(7, "A & B", fields, 4, &onTabSaved, &onTabPressed, &plugin) == 1,
           "the plugin sets its tab");
    char value[32] = {};
    expect(api->GetFormValue(7, "address", value, sizeof(value)) == 0,
           "no values while the settings are closed");
    {
        const auto dialog = openSettings();
        expect(dialog->tabs()->count() == own + 1 && dialog->tabs()->tabText(own) == "A && B",
               "the tab is behind the editor's own, under the plugin's title");
        const app::PluginForm* form = plugins.settingsForm("");
        expect(form && dialog->tabs()->widget(own)->isAncestorOf(form),
               "the fields are in the tab");
        auto* address = form ? qobject_cast<QLineEdit*>(form->input("address")) : nullptr;
        expect(address && address->text() == "localhost", "it shows the defaults");
        plugins.saveSettingsTabs();
        expect(plugin.saved == 0 && plugins.setting("", "address").empty(),
               "OK without a change tells the plugin nothing, and a default stays one");

        address->setText(QStringLiteral("example.test"));
        form->row("test")->findChild<QPushButton*>()->click();
        expect(plugin.pressed == "test" && plugin.address == "example.test" &&
                   qobject_cast<QLabel*>(form->row("state"))->text() == "Connected",
               "the button's plugin reads the address not saved yet and shows the result");
        api->ShowMessage(7, "T", "Text");
        expect(dialog->findChild<QMessageBox*>(),
               "a message of the plugin belongs to the settings window, which blocks the others");
    }
    expect(plugins.setting("", "address").empty() && plugin.saved == 0,
           "Cancel keeps nothing");
    {
        const auto dialog = openSettings();
        const app::PluginForm* form = plugins.settingsForm("");
        qobject_cast<QLineEdit*>(form->input("address"))->setText(QStringLiteral("example.test"));
        // The tab set anew while it is shown: the author's values still go to its settings.
        expect(api->SetSettingsTab(7, "Later", fields, 1, &onTabSaved, nullptr, &plugin) == 1,
               "set while the settings are open");
        plugins.saveSettingsTabs();
        expect(plugins.setting("", "address") == "example.test" &&
                   plugins.setting("", "steady").empty() && plugin.saved == 1,
               "OK keeps what changed and tells the plugin once");
    }
    {
        const auto dialog = openSettings();
        const app::PluginForm* form = plugins.settingsForm("");
        expect(dialog->tabs()->tabText(own) == "Later" && form->fields().size() == 1 &&
                   form->value("address") == "example.test",
               "the next time the new tab shows, with the kept value");
    }
    expect(api->SetSettingsTab(7, nullptr, nullptr, 0, nullptr, nullptr, nullptr) == 1 &&
               openSettings()->tabs()->count() == own,
           "without fields the tab is gone");
}

// Version 9: a form the plugin changes while it is open, with an extra button and pictures.
void testLiveForm()
{
    document::ProjectDocument document =
        document::ProjectDocument::createEmpty({"live", 2, false, 16});
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [](std::unique_ptr<edit::EditCommand>) { return true; };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());

    std::vector<uint16_t> pixels(4 * 2, 0xf800);
    const ColorizingDMDFormImage pictures[] = {
        {pixels.data(), 4, 2, 3, "Start"},
        {pixels.data(), 4, 2, 0, nullptr},
    };
    const ColorizingDMDFormField fields[] = {
        {"transition", "Transition", CDMDPI_FIELD_CHOICE, "dissolve", "dissolve=Dissolve\nslide",
         nullptr, 0, nullptr, 0},
        {"option", "Direction", CDMDPI_FIELD_CHOICE, nullptr, "up\ndown", nullptr,
         CDMDPI_FORM_DISABLED, nullptr, 0},
        {"frames", "Number of frames", CDMDPI_FIELD_CHOICE, "3", "1\n2\n3", nullptr, 0, nullptr,
         0},
        {"preview", nullptr, CDMDPI_FIELD_IMAGE, nullptr, nullptr, nullptr, 0, pictures, 1},
        {"hint", "A hint", CDMDPI_FIELD_NOTE, nullptr, nullptr, nullptr, CDMDPI_FORM_HIDDEN,
         nullptr, 0},
    };
    LiveForm form;
    form.api = api;
    form.plugin = 7;
    form.fields = fields;
    form.fieldCount = 5;

    // Refused: unknown flags, two fields of one key, a picture too big, too many buttons, an
    // image in a form of version 4.
    ColorizingDMDFormField wrong[2] = {fields[0], fields[0]};
    expect(api->ShowLiveForm(7, "T", "Apply", nullptr, 0, wrong, 2, nullptr, &onFormClosed,
                             &form) == 0,
           "two fields of one key are refused");
    wrong[0].flags = 0x4;
    expect(api->ShowLiveForm(7, "T", "Apply", nullptr, 0, wrong, 1, nullptr, &onFormClosed,
                             &form) == 0,
           "an unknown flag is refused");
    const ColorizingDMDFormImage huge{pixels.data(), 2000, 2, 1, nullptr};
    wrong[0] = fields[3];
    wrong[0].images = &huge;
    expect(api->ShowLiveForm(7, "T", "Apply", nullptr, 0, wrong, 1, nullptr, &onFormClosed,
                             &form) == 0,
           "a picture out of range is refused");
    const char* const tooMany[] = {"1", "2", "3", "4", "5", "6", "7"};
    expect(api->ShowLiveForm(7, "T", "Apply", tooMany, 7, fields, 5, nullptr, &onFormClosed,
                             &form) == 0,
           "more than six extra buttons are refused");
    expect(api->ShowLiveForm(7, "T", "Apply", nullptr, 0, fields, 5, nullptr, nullptr, &form) ==
               0,
           "a form nobody hears closing is refused");
    const ColorizingDMDSettingField image{"preview", "Preview", CDMDPI_FIELD_IMAGE, nullptr,
                                          nullptr, nullptr};
    expect(api->ShowForm(7, "T", "Apply", &image, 1, &onSettings, nullptr) == 0,
           "ShowForm takes no image");

    const ColorizingDMDSettingField text{"name", "Name", CDMDPI_FIELD_TEXT, nullptr, nullptr,
                                         nullptr};
    expect(openLiveForm(form) == 1 && openLiveForm(form) == 0 &&
               api->ShowForm(7, "T", "Apply", &text, 1, &onSettings, nullptr) == 0,
           "the form opens, once, and no other form meanwhile");
    app::PluginSettingsDialog* dialog = plugins.settingsWindow("");
    expect(dialog && !dialog->isModal() && dialog->extraButton(0) &&
               dialog->extraButton(0)->text() == "Back" && !dialog->row("option")->isEnabled() &&
               dialog->row("hint")->isHidden() && !dialog->row("frames")->isHidden(),
           "beside the editor, with Back, a disabled and a hidden field");
    const QList<QLabel*> shown = dialog->row("preview")->findChildren<QLabel*>();
    expect(shown.size() == 2 && shown[0]->pixmap().size() == QSize(12, 6) &&
               shown[1]->text() == "Start",
           "a picture three times its size, with its caption");

    // The author chooses Slide: the plugin enables the direction and gives five frames.
    auto* transition = qobject_cast<QComboBox*>(dialog->input("transition"));
    auto* frames = qobject_cast<QComboBox*>(dialog->input("frames"));
    transition->setCurrentIndex(1);
    Q_EMIT transition->activated(1);
    expect(form.changed == std::vector<std::string>{"transition"} &&
               dialog->row("option")->isEnabled() && frames->count() == 5 &&
               frames->currentData().toString() == "3" &&
               dialog->helpLabel("frames")->text() == "At most 5" &&
               !dialog->helpLabel("frames")->isHidden(),
           "the plugin changes the form as the author fills it in; the value stays in the list");

    ColorizingDMDFormFieldUpdate update{};
    update.changes = CDMDPI_FORM_SET_CHOICES;
    update.choices = "1\n2";
    expect(api->SetFormField(7, "frames", &update) == 1 &&
               frames->currentData().toString() == "1" && form.changed.size() == 1,
           "a value no longer in the list becomes the first, without telling the plugin");
    update.changes = CDMDPI_FORM_SET_VALUE;
    update.value = "4";
    expect(api->SetFormField(7, "frames", &update) == 0, "a value not in the list is refused");
    update.value = "2";
    expect(api->SetFormField(7, "frames", &update) == 1 &&
               frames->currentData().toString() == "2",
           "one in the list is set");
    update.changes = CDMDPI_FORM_SET_VALUE;
    expect(api->SetFormField(7, "preview", &update) == 0 &&
               api->SetFormField(7, "missing", &update) == 0,
           "a picture has no value; a field that does not exist is refused");
    update.changes = 0x80;
    expect(api->SetFormField(7, "frames", &update) == 0, "an unknown change is refused");
    update = {};
    update.changes = CDMDPI_FORM_SET_IMAGES | CDMDPI_FORM_SET_LABEL;
    update.images = pictures;
    update.imageCount = 2;
    update.label = "Preview";
    expect(api->SetFormField(7, "preview", &update) == 1 &&
               dialog->row("preview")->findChildren<QLabel*>().size() == 3 &&
               dialog->rowLabel("preview")->text() == "Preview",
           "new pictures and a label");
    update = {};
    update.changes = CDMDPI_FORM_SET_VISIBLE | CDMDPI_FORM_SET_LABEL;
    update.visible = 1;
    update.label = "Another hint";
    expect(api->SetFormField(7, "hint", &update) == 1 && !dialog->row("hint")->isHidden() &&
               qobject_cast<QLabel*>(dialog->row("hint"))->text() == "Another hint",
           "a hidden note is shown with another text");

    char value[16] = {};
    expect(api->GetFormValue(7, "transition", nullptr, 0) == 6 &&
               api->GetFormValue(7, "frames", value, sizeof(value)) == 2 &&
               std::string(value) == "2" && api->GetFormValue(7, "preview", value, 16) == 0,
           "the values shown, not saved yet");
    expect(plugins.setting("", "transition").empty(), "nothing is kept before it closes");

    // Back closes the form, keeps the values, and the plugin opens the previous step.
    form.reopenOn = CDMDPI_FORM_BUTTON;
    dialog->extraButton(0)->click();
    expect(form.closed == std::vector<uint32_t>{CDMDPI_FORM_BUTTON} &&
               form.closingValue == "slide" && plugins.setting("", "transition") == "slide" &&
               plugins.settingsWindow("") && plugins.settingsWindow("") != dialog,
           "Back: the values are read and kept, and the next form opens from the callback");
    dialog = plugins.settingsWindow("");
    expect(api->GetFormValue(7, "transition", value, sizeof(value)) == 6 &&
               std::string(value) == "slide",
           "the new form shows the kept values");
    qobject_cast<QComboBox*>(dialog->input("frames"))->setCurrentIndex(0);
    dialog->reject();
    expect(form.closed.back() == CDMDPI_FORM_CANCELLED && plugins.setting("", "frames") == "2" &&
               api->GetFormValue(7, "frames", value, sizeof(value)) == 0,
           "Cancel keeps nothing; the form is gone");
    expect(openLiveForm(form) == 1 && api->CloseForm(7) == 1 && api->CloseForm(7) == 0 &&
               form.closed.size() == 2 && !plugins.settingsWindow(""),
           "the plugin closes its form without hearing of it");
    expect(openLiveForm(form) == 1, "a form for Apply");
    plugins.settingsWindow("")->accept();
    expect(form.closed.back() == CDMDPI_FORM_ACCEPTED, "Apply");
}

// A radio field's buttons by their value.
std::map<std::string, QRadioButton*> radioButtons(app::PluginSettingsDialog* dialog,
                                                  const std::string& key)
{
    std::map<std::string, QRadioButton*> buttons;
    for (QRadioButton* button : dialog->input(key)->findChildren<QRadioButton*>()) {
        buttons[button->property("choice").toString().toStdString()] = button;
    }
    return buttons;
}

// Version 10: a choice shown as radio buttons, in a settings form and in a live form.
void testLongTextAndSaveFile()
{
    document::ProjectDocument document =
        document::ProjectDocument::createEmpty({"longtext", 1, false, 16});
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [](std::unique_ptr<edit::EditCommand>) { return true; };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());

    // Markup stays what it is: letters.
    const std::string text = "# Skill\n<b style=\"font-size:0\">hidden</b>\n\nLast line";
    const ColorizingDMDFormField fields[] = {
        {"text", "Text", CDMDPI_FIELD_LONG_TEXT, text.c_str(), nullptr, nullptr,
         CDMDPI_FORM_DISABLED, nullptr, 0},
        {"file", "Save as", CDMDPI_FIELD_SAVE_FILE, "/skills/score.md", "Skills (*.md)", nullptr,
         0, nullptr, 0},
        {"note", "Short", CDMDPI_FIELD_NOTE, nullptr, nullptr, nullptr, 0, nullptr, 0},
    };
    LiveForm form;
    form.api = api;
    form.plugin = 7;
    form.fields = fields;
    form.fieldCount = 3;
    plugins.setSetting("", "text", "a setting of that name");
    expect(openLiveForm(form) == 1, "a live form takes a long text and a file to write");
    app::PluginSettingsDialog* dialog = plugins.settingsWindow("");
    auto* box = qobject_cast<QPlainTextEdit*>(dialog->input("text"));
    auto* file = qobject_cast<QLineEdit*>(dialog->input("file"));
    expect(box && box->toPlainText().toStdString() == text && box->isReadOnly() &&
               box->isEnabled(),
           "the text letter by letter, not a setting's; disabled it can still be scrolled");
    expect(file && file->text() == "/skills/score.md", "the file's name");

    ColorizingDMDFormFieldUpdate update{};
    update.changes = CDMDPI_FORM_SET_VALUE | CDMDPI_FORM_SET_ENABLED;
    update.value = "Two\nlines";
    update.enabled = 1;
    expect(api->SetFormField(7, "text", &update) == 1 && !box->isReadOnly() &&
               form.changed.empty(),
           "the plugin's own change does not call it back");
    box->insertPlainText("The author's ");
    char value[64] = {};
    expect(form.changed == std::vector<std::string>{"text"} &&
               api->GetFormValue(7, "text", value, sizeof value) == 23 &&
               std::string(value) == "The author's Two\nlines",
           "the author's change does, and the plugin reads all lines");
    // A longer note gets the room it needs, and the fields do not lie over each other.
    QApplication::processEvents();
    const int before = dialog->height();
    std::string note;
    for (int line = 0; line < 8; ++line) {
        note += "Line\n";
    }
    ColorizingDMDFormFieldUpdate longer{};
    longer.changes = CDMDPI_FORM_SET_LABEL;
    longer.label = note.c_str();
    expect(api->SetFormField(7, "note", &longer) == 1 && dialog->height() > before,
           "the window grows with a note");
    dialog->accept();
    expect(form.closed == std::vector<uint32_t>{CDMDPI_FORM_ACCEPTED} &&
               plugins.setting("", "text") == "a setting of that name" &&
               plugins.setting("", "file") == "/skills/score.md",
           "the file is kept as a setting, the long text is not");
}

// Holds the requests until the test answers them.
class HeldTransport final : public app::HttpTransport {
public:
    void send(const app::HttpRequest& request, std::function<void(app::HttpReply)> done) override
    {
        requests.push_back(request);
        waiting.push_back(std::move(done));
    }
    std::vector<app::HttpRequest> requests;
    std::vector<std::function<void(app::HttpReply)>> waiting;
};

struct GitHubAnswers {
    std::vector<uint32_t> results;
    std::vector<std::string> data;
};
void MSGPIAPI gitHubAnswered(void* userData, uint32_t result, const char* data, uint32_t size)
{
    auto* answers = static_cast<GitHubAnswers*>(userData);
    answers->results.push_back(result);
    answers->data.emplace_back(data, size);
}

void testGitHub()
{
    HeldTransport transport;
    app::GitHubClient client(transport, QStringLiteral("client"));
    bool signedIn = false;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = []() { return nullptr; };
    window.editableDocument = []() { return nullptr; };
    window.gitHub = [&]() { return signedIn ? &client : nullptr; };
    GitHubAnswers answers;
    const auto press = [](QMessageBox* box, const QString& text) {
        for (QAbstractButton* button : box->buttons()) {
            if (button->text() == text) {
                button->click();
                return;
            }
        }
        expect(false, "a button " + text.toStdString());
    };
    {
        app::EditorPlugins plugins(std::move(window));
        const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
        const auto read = [&](const char* repository, const char* path) {
            return api->ReadGitHubFile(7, repository, path, &gitHubAnswered, &answers);
        };
        for (const char* repository :
             {"", "PPUC", "/skills", "PPUC/", "PPUC/..", "PPUC/a/b", "PP UC/a", "../a", "a/b?c"}) {
            expect(read(repository, "a") == 0, std::string("no repository: ") + repository);
        }
        for (const char* path : {"", "/a", "a/", "a//b", "../a", "a/../b", "."}) {
            expect(read("PPUC/skills", path) == 0, std::string("no path: ") + path);
        }
        expect(api->OpenGitHubIssue(7, "PPUC/skills", "", "Body", &gitHubAnswered, &answers) == 0 &&
                   api->OpenGitHubIssue(7, "PPUC/skills", "Title", "Body", nullptr, nullptr) == 0,
               "no title, nobody to tell");

        // The author is asked once for requests of one repository, and nothing is sent before.
        expect(read("PPUC/skills", "index.json") == 1 && read("PPUC/skills", "b.md") == 1 &&
                   !plugins.gitHubWindow(),
               "the call returns first");
        QCoreApplication::processEvents();
        expect(plugins.gitHubWindow() &&
                   plugins.gitHubWindow()->text().contains(QStringLiteral("PPUC/skills")) &&
                   transport.requests.empty(),
               "the author is asked about the repository");
        press(plugins.gitHubWindow(), QStringLiteral("Do Not Allow"));
        QCoreApplication::processEvents();
        expect(answers.results == std::vector<uint32_t>(2, CDMDPI_GITHUB_DECLINED) &&
                   transport.requests.empty() && !plugins.gitHubWindow(),
               "declined: both requests hear it, nothing is sent");

        // Allowed, but not signed in; then signed in, without another question.
        answers = {};
        read("PPUC/skills", "index.json");
        QCoreApplication::processEvents();
        expect(plugins.gitHubWindow() != nullptr, "asked again after a refusal");
        press(plugins.gitHubWindow(), QStringLiteral("Allow"));
        expect(answers.results == std::vector<uint32_t>{CDMDPI_GITHUB_DECLINED}, "not signed in");
        signedIn = true;
        answers = {};
        read("PPUC/skills", "skills/a b.md");
        read("PPUC/skills", "none");
        read("PPUC/skills", "index.json");
        api->OpenGitHubIssue(7, "PPUC/skills", "Title", "Body", &gitHubAnswered, &answers);
        QCoreApplication::processEvents();
        expect(!plugins.gitHubWindow() && transport.requests.size() == 4 &&
                   transport.requests[0].url.toEncoded().endsWith(
                       "/repos/PPUC/skills/contents/skills/a%20b.md") &&
                   transport.requests[3].method == "POST" &&
                   transport.requests[3].body.contains("Title"),
               "sent without asking again");
        transport.waiting[0]({200, R"({"sha":"1","encoding":"base64","content":"AGEA"})", {}});
        transport.waiting[1]({404, "{}", {}});
        transport.waiting[2]({401, R"({"message":"Bad credentials"})", {}});
        transport.waiting[3]({201, R"({"number":12})", {}});
        expect(answers.results == std::vector<uint32_t>{CDMDPI_GITHUB_OK,
                                                        CDMDPI_GITHUB_NOT_FOUND,
                                                        CDMDPI_GITHUB_FAILED, CDMDPI_GITHUB_OK} &&
                   answers.data[0] == std::string("\0a\0", 3) && !answers.data[2].empty() &&
                   answers.data[3] == "https://github.com/PPUC/skills/issues/12",
               "the answers, byte for byte");

        // Another repository needs its own permission.
        read("PPUC/other", "a");
        QCoreApplication::processEvents();
        expect(plugins.gitHubWindow() && transport.requests.size() == 4, "asked for another one");
        press(plugins.gitHubWindow(), QStringLiteral("Allow"));
        expect(transport.requests.size() == 5, "sent after the answer");
        answers = {};
    }
    // The window is gone: an answer that comes now reaches nobody.
    transport.waiting[4]({200, R"({"encoding":"base64","content":"YQ=="})", {}});
    expect(answers.results.empty(), "no answer after the plugins are gone");
}

void testRadioButtons()
{
    document::ProjectDocument document =
        document::ProjectDocument::createEmpty({"radio", 1, false, 16});
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [](std::unique_ptr<edit::EditCommand>) { return true; };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());

    ColorizingDMDSettingField setting{"place", "Place", CDMDPI_FIELD_RADIO, "end",
                                      "after=After it\nend=At the end", nullptr};
    ColorizingDMDSettingField empty = setting;
    empty.choices = "";
    Answers answers;
    expect(api->ShowForm(7, "T", "Start", &empty, 1, &onSettings, &answers) == 0,
           "radio buttons without choices are refused");
    expect(api->ShowForm(7, "T", "Start", &setting, 1, &onSettings, &answers) == 1,
           "a form of version 4 takes radio buttons");
    app::PluginSettingsDialog* dialog = plugins.settingsWindow("");
    std::map<std::string, QRadioButton*> place = radioButtons(dialog, "place");
    expect(place.size() == 2 && place["after"]->text() == "After it" &&
               !place["after"]->isChecked() && place["end"]->isChecked() &&
               dialog->value("place") == "end",
           "a button per choice, the default checked");
    place["after"]->click();
    expect(dialog->value("place") == "after" && !place["end"]->isChecked(), "one at a time");
    dialog->accept();
    expect(answers.saved == 1 && plugins.setting("", "place") == "after",
           "the value is kept as a setting");
    expect(api->EditSettings(7, "T", &setting, 1, &onSettings, &answers) == 1 &&
               radioButtons(plugins.settingsWindow(""), "place")["after"]->isChecked(),
           "and shown the next time");
    plugins.settingsWindow("")->reject();

    const ColorizingDMDFormField fields[] = {
        {"effect", "Effect", CDMDPI_FIELD_RADIO, "dissolve",
         "dissolve=Dissolve\nfade=Fade\nslide=Slide\nsplit=Split\nwipe=Wipe", nullptr, 0,
         nullptr, 0},
    };
    LiveForm form;
    form.api = api;
    form.plugin = 7;
    form.fields = fields;
    form.fieldCount = 1;
    expect(openLiveForm(form) == 1, "a live form takes radio buttons");
    dialog = plugins.settingsWindow("");
    std::map<std::string, QRadioButton*> effect = radioButtons(dialog, "effect");
    expect(effect.size() == 5 && effect["dissolve"]->isChecked(),
           "five buttons, the default checked");
    const auto* grid = qobject_cast<QGridLayout*>(dialog->input("effect")->layout());
    const auto line = [grid](QWidget* button) {
        int row = -1, column = -1, rows = 0, columns = 0;
        grid->getItemPosition(grid->indexOf(button), &row, &column, &rows, &columns);
        return row;
    };
    expect(grid && line(effect["split"]) == 0 && line(effect["wipe"]) == 1,
           "four on a line, the fifth on the next");

    // The author clicks Slide: the plugin hears of it.
    effect["slide"]->click();
    char value[16] = {};
    expect(form.changed == std::vector<std::string>{"effect"} &&
               api->GetFormValue(7, "effect", value, sizeof(value)) == 6 &&
               std::string(value) == "slide",
           "a click tells the plugin");

    ColorizingDMDFormFieldUpdate update{};
    update.changes = CDMDPI_FORM_SET_VALUE;
    update.value = "none";
    expect(api->SetFormField(7, "effect", &update) == 0, "a value not in the list is refused");
    update.value = "fade";
    expect(api->SetFormField(7, "effect", &update) == 1 && effect["fade"]->isChecked() &&
               !effect["slide"]->isChecked() && form.changed.size() == 1,
           "the plugin sets one in the list, without hearing of it");
    update.changes = CDMDPI_FORM_SET_CHOICES;
    update.choices = "";
    expect(api->SetFormField(7, "effect", &update) == 0, "no choices are refused");
    update.choices = "fade=Fade\nwipe=Wipe";
    expect(api->SetFormField(7, "effect", &update) == 1, "other choices");
    effect = radioButtons(dialog, "effect");
    expect(effect.size() == 2 && effect["fade"]->isChecked(),
           "the buttons of the new choices; the value stays in the list");
    update.choices = "split=Split\nwipe=Wipe";
    expect(api->SetFormField(7, "effect", &update) == 1 &&
               dialog->value("effect") == "split" && form.changed.size() == 1,
           "a value no longer in the list becomes the first");
    radioButtons(dialog, "effect")["wipe"]->click();
    expect(form.changed.size() == 2 && dialog->value("effect") == "wipe",
           "the new buttons tell the plugin too");
    dialog->accept();
    expect(plugins.setting("", "effect") == "wipe", "kept when the form closes");
}

// Version 9: a scene made from frames, and the frame that starts it.
void testScenes()
{
    document::ProjectDocument document =
        document::ProjectDocument::createEmpty({"scenes", 3, false, 16});
    document.setColorizedPixel(2, render::Resolution::Sd, 5, 2, 0xf800);
    edit::UndoHistories histories;
    std::vector<std::string> recorded;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        const auto* batch = dynamic_cast<const edit::EditBatchCommand*>(command.get());
        recorded.push_back(batch ? batch->name() : std::string());
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    const uint32_t plugin = 7;

    ColorizingDMDScene scene{};
    scene.sceneId = CDMDPI_NONE;
    scene.name = "Wipe";
    scene.durationMs = 40;
    scene.finish = CDMDPI_SCENE_BLACK;
    scene.flags = CDMDPI_SCENE_INTERRUPTABLE | CDMDPI_SCENE_BACK_AND_FORTH |
                  CDMDPI_SCENE_START_WITH_NEXT_FRAME;
    const uint32_t from[] = {1, 2};
    uint32_t sceneId = 0;
    uint32_t first = 0;
    expect(api->CreateScene(plugin, &scene, from, 2, &sceneId, &first) == 0,
           "no scene without a batch");
    expect(api->BeginEdit(plugin, "Transition") == 1, "a batch");
    ColorizingDMDScene wrong = scene;
    wrong.flags = 0x200;
    expect(api->CreateScene(plugin, &wrong, from, 2, nullptr, nullptr) == 0,
           "an unknown flag is refused");
    wrong.flags = CDMDPI_SCENE_IMMEDIATE_START | CDMDPI_SCENE_START_WITH_NEXT_FRAME;
    expect(api->CreateScene(plugin, &wrong, from, 2, nullptr, nullptr) == 0,
           "two start modes are refused");
    wrong = scene;
    wrong.groups = 3;
    expect(api->CreateScene(plugin, &wrong, from, 2, nullptr, nullptr) == 0 &&
               document.frameCount() == 3,
           "frames that do not fill the groups are refused");
    expect(api->CreateScene(plugin, &scene, from, 2, &sceneId, &first) == 1 &&
               sceneId == document::kFirstSceneId && first == 3 && document.frameCount() == 5,
           "the scene gets the lowest free ID and its frames behind the last");
    const document::SceneDefinition* made =
        document.colorizationSettings() ? document.colorizationSettings()->scene(50000)
                                        : nullptr;
    expect(made && made->name == "Wipe" && made->frameCount == 2 && made->durationMs == 40 &&
               made->interruptable && made->startMode == document::kSceneStartWithNextFrame &&
               made->options == (document::kSceneBlackWhenFinished |
                                 document::kSceneBackAndForth) &&
               document.colorizedPixel(4, render::Resolution::Sd, 5, 2) == 0xf800,
           "with the settings given, its frames made like the frames given");
    wrong = scene;
    wrong.sceneId = 50000;
    expect(api->CreateScene(plugin, &wrong, from, 2, nullptr, nullptr) == 0,
           "an ID taken is refused");

    expect(api->SetFrameScene(plugin, 0, sceneId) == 1 &&
               document.sceneTriggerId(0) == document::kFirstSceneId,
           "a frame starts the scene");
    ColorizingDMDFrameInfo info{};
    expect(api->GetFrameInfo(0, &info) == 1 && info.triggerId == sceneId,
           "as the frame's summary says");
    expect(api->SetFrameScene(plugin, 3, sceneId) == 0 &&
               api->SetFrameScene(plugin, 1, 50001) == 0 &&
               api->SetFrameScene(plugin, 9, sceneId) == 0,
           "not a frame of a scene, not a scene the project lacks, not a frame that is not there");
    expect(api->EndEdit(plugin, 1) == 1 && recorded == std::vector<std::string>{"Transition"},
           "one step");
    expect(histories.undo(edit::structureHistoryKey(), document) && document.frameCount() == 3 &&
               !document.colorizationSettings() &&
               document.sceneTriggerId(0) == document::kNoTriggerId,
           "one undo takes the scene, its frames and the trigger back");
    expect(api->BeginEdit(plugin, "Again") == 1 &&
               api->CreateScene(plugin, &scene, from, 2, &sceneId, nullptr) == 1 &&
               api->SetFrameScene(plugin, 0, sceneId) == 1 &&
               api->SetFrameScene(plugin, 0, CDMDPI_NONE) == 1 &&
               document.sceneTriggerId(0) == document::kNoTriggerId &&
               api->EndEdit(plugin, 1) == 1,
           "CDMDPI_NONE clears the trigger");

    // Version 13: a frame's own duration; a frame of the scene shows for it when it plays.
    const uint32_t gameDuration = document.frameDurationMs(1);
    expect(api->SetFrameDuration(plugin, 3, 120) == 0, "no duration without a batch");
    expect(api->BeginEdit(plugin, "Times") == 1 && api->SetFrameDuration(plugin, 3, 120) == 1 &&
               api->SetFrameDuration(plugin, 1, 250) == 1 &&
               document.frameDurationMs(3) == 120 && document.frameDurationMs(1) == 250 &&
               document.frameDurationMs(4) == 40,
           "a frame of the scene and a frame of the game take a duration of their own");
    info = {};
    expect(api->GetFrameInfo(3, &info) == 1 && info.durationMs == 120,
           "as the frame's summary says");
    expect(api->SetFrameDuration(plugin, 3, 0) == 0 &&
               api->SetFrameDuration(plugin, 3, 65536) == 0 &&
               api->SetFrameDuration(plugin, 1, CDMDPI_NONE) == 0 &&
               api->SetFrameDuration(plugin, 9, 100) == 0 && document.frameDurationMs(3) == 120,
           "not 0 for a frame of a scene, not beyond 65535, no scene's duration for a frame of "
           "the game, not a frame that is not there");
    expect(api->SetFrameDuration(plugin, 4, 90) == 1 &&
               api->SetFrameDuration(plugin, 4, CDMDPI_NONE) == 1 &&
               document.frameDurationMs(4) == 40,
           "CDMDPI_NONE gives a frame of a scene the scene's duration again");
    expect(api->EndEdit(plugin, 1) == 1 &&
               histories.undo(edit::structureHistoryKey(), document) &&
               document.frameDurationMs(3) == 40 && document.frameDurationMs(1) == gameDuration,
           "one undo takes the durations back");
}
// Version 15: sprites, palettes and color sets, color rotations, triggers, DOF events, speaker
// lights, brightness and pasted frames, on the full project (RuntimeFixtures::makeFullProject:
// frame 4 looks for sprites 1 and 0 in its first two slots, frame 5 has color rotations),
// with a palette as a project made of a package has them.
void testVersion15()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary);
    document::PaletteRecord imported;
    imported.colors.assign(document::kPaletteColorCount, 0x0841);
    imported.name = "Imported";
    snapshot.palettes.push_back(imported);
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    edit::UndoHistories histories;
    std::vector<std::string> recorded;
    QMenu menu;
    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        const auto* batch = dynamic_cast<const edit::EditBatchCommand*>(command.get());
        recorded.push_back(batch ? batch->name() : std::string());
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = []() { return std::optional<std::size_t>(0); };
    window.selectedFrames = []() { return std::vector<std::size_t>{0}; };
    app::EditorPlugins plugins(std::move(window));
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    const uint32_t plugin = 7;
    const auto undo = [&]() { return histories.undo(edit::structureHistoryKey(), document); };

    // Sprites: what the sprite panel and the Frame Sprites list show.
    ColorizingDMDSpriteInfo sprite{};
    expect(api->GetSpriteInfo(0, &sprite) == 1 &&
               std::string(sprite.name) == document.sprite(0).name &&
               api->GetSpriteInfo(99, &sprite) == 0,
           "a sprite's name, not of a sprite that is not there");
    std::vector<ColorizingDMDSpriteSlot> slots(CDMDPI_SPRITE_SLOTS);
    expect(api->GetFrameSpriteSlots(4, slots.data(), CDMDPI_SPRITE_SLOTS) == 2 &&
               slots[0].sprite == 1 && slots[0].minX == 80 && slots[0].maxY == 30 &&
               slots[1].sprite == 0 && api->GetFrameSpriteSlots(0, nullptr, 0) == 0,
           "a frame's slots up to the last used one");

    const std::size_t sprites = document.spriteCount();
    uint32_t captured = 0;
    expect(api->CaptureSprite(plugin, CDMDPI_NONE, "Ball", 4, 10, 2, 8, 6, nullptr, 0,
                              &captured) == 0,
           "no capture without a batch");
    expect(api->BeginEdit(plugin, "Sprites") == 1, "a batch");
    expect(api->CaptureSprite(plugin, CDMDPI_NONE, document.sprite(0).name.c_str(), 4, 10, 2, 8,
                              6, nullptr, 0, &captured) == 0 &&
               api->CaptureSprite(plugin, CDMDPI_NONE, "Ball", 4, 125, 2, 8, 6, nullptr, 0,
                                  &captured) == 0 &&
               document.spriteCount() == sprites,
           "a name taken and an area outside the frame are refused");
    expect(api->CaptureSprite(plugin, CDMDPI_NONE, "Ball", 4, 10, 2, 8, 6, nullptr, 0,
                              &captured) == 1 &&
               captured == sprites && document.spriteCount() == sprites + 1 &&
               document.sprite(captured).name == "Ball" &&
               document.spriteSourceFrame(captured) == 4,
           "a new sprite captured from an area of the frame");
    expect(api->GetSpriteInfo(captured, &sprite) == 1 && sprite.detectionAreas[0].x == 0 &&
               sprite.detectionAreas[0].width == 8 && sprite.detectionAreas[0].height == 6 &&
               sprite.detectionAreas[1].x == CDMDPI_NONE,
           "its first detection area is the whole capture");
    std::vector<uint8_t> select(128 * 32, 0);
    select[3 * 128 + 12] = 1;
    select[4 * 128 + 15] = 1;
    expect(api->CaptureSprite(plugin, captured, nullptr, 4, 0, 0, 0, 0, select.data(),
                              static_cast<uint32_t>(select.size()), nullptr) == 1 &&
               api->GetSpriteInfo(captured, &sprite) == 1 &&
               sprite.detectionAreas[0].width == 4 && sprite.detectionAreas[0].height == 2,
           "a sprite replaced from selected pixels, the area their bounds");
    expect(api->SetSpriteName(plugin, captured, "Saucer") == 1 &&
               api->SetSpriteName(plugin, captured, "") == 0 &&
               api->SetSpriteShapeMode(plugin, captured, 1) == 1 &&
               api->SetSpriteShapeMode(plugin, captured, 2) == 0 &&
               document.sprite(captured).name == "Saucer" &&
               document.sprite(captured).shapeMode == 1,
           "a sprite renamed and set to its shape");
    const ColorizingDMDRect outside{250, 0, 10, 2};
    expect(api->SetSpriteDetectionAreas(plugin, 0, &outside, 1) == 0,
           "a detection area outside the sprite is refused");
    const ColorizingDMDRect slot0 = {0, 0, 4, 1};
    const bool word = document.spriteDetectionAreaHasWord(
        0, document::SpriteDetectionArea{0, 0, 4, 1});
    expect(api->SetSpriteDetectionAreas(plugin, 0, &slot0, 1) == (word ? 1 : 0),
           "one with four pixels of the sprite in a row is taken, one without refused");
    const ColorizingDMDSpriteSlot onFrame[] = {{captured, 0, 0, 127, 31, 0, 0},
                                               {1, 80, 10, 110, 30, -2, 3}};
    const ColorizingDMDSpriteSlot badSlot[] = {{captured, 10, 0, 5, 31, 0, 0}};
    const ColorizingDMDSpriteSlot noSprite[] = {{999, 0, 0, 127, 31, 0, 0}};
    expect(api->SetFrameSpriteSlots(plugin, 4, badSlot, 1) == 0 &&
               api->SetFrameSpriteSlots(plugin, 4, noSprite, 1) == 0,
           "bounds with min above max and a sprite that is not there are refused");
    expect(api->SetFrameSpriteSlots(plugin, 4, onFrame, 2) == 1 &&
               api->GetFrameSpriteSlots(4, slots.data(), CDMDPI_SPRITE_SLOTS) == 2 &&
               slots[0].sprite == captured && slots[1].offsetX == -2 && slots[1].offsetY == 3,
           "a frame's slots set, in order");
    expect(api->SetFrameSpriteSlots(plugin, 3, nullptr, 0) == 1 &&
               api->GetFrameSpriteSlots(3, nullptr, 0) == 0,
           "and emptied");
    expect(api->EndEdit(plugin, 1) == 1 && undo() && document.spriteCount() == sprites &&
               document.frameSpriteReferences(4)[0].spriteId == 1 &&
               document.frameSpriteReferences(3)[0].spriteId == 2,
           "one undo takes the sprite and the slots back");
    expect(api->BeginEdit(plugin, "Delete") == 1 && api->DeleteSprite(plugin, 2) == 1 &&
               document.spriteCount() == sprites - 1 && api->DeleteSprite(plugin, 99) == 0 &&
               api->EndEdit(plugin, 1) == 1 && undo() && document.spriteCount() == sprites,
           "a sprite deleted, and back");

    // Palettes and color sets.
    std::vector<uint16_t> colors(64, 1);
    char name[64] = {};
    const uint32_t palettes = static_cast<uint32_t>(document.paletteCount());
    {
        expect(api->GetPalette(0, colors.data(), 64, name, sizeof(name)) == 64 &&
                   colors[3] == 0x0841 && std::string(name) == "Imported",
               "a palette's colors and name");
        const uint16_t mine[] = {0xf800, 0x07e0};
        expect(api->BeginEdit(plugin, "Palette") == 1 &&
                   api->SetPaletteColors(plugin, 0, mine, 2) == 1 &&
                   api->SetPaletteColors(plugin, palettes, mine, 2) == 0 &&
                   document.paletteColor(0, 1) == 0x07e0 && api->EndEdit(plugin, 1) == 1 &&
                   undo() && document.paletteColor(0, 1) == colors[1],
               "a palette's colors set, and back");
    }
    expect(api->GetPalette(palettes, nullptr, 0, nullptr, 0) == 0,
           "no palette that is not there");
    uint32_t active = 9;
    expect(api->GetColorSet(5, colors.data(), 16, name, sizeof(name), &active) == 16 &&
               active == 0 && api->GetColorSet(64, nullptr, 0, nullptr, 0, nullptr) == 0,
           "a color set, not one out of range");
    const uint16_t set[] = {0x001f, 0xffff, 0xf81f};
    expect(api->BeginEdit(plugin, "Set") == 1 &&
               api->SetColorSet(plugin, 5, set, 3, "Blues", 1) == 1 &&
               api->SetColorSet(plugin, 5, set, 17, nullptr, 1) == 0 &&
               api->GetColorSet(5, colors.data(), 16, name, sizeof(name), &active) == 16 &&
               colors[2] == 0xf81f && std::string(name) == "Blues" && active == 1 &&
               api->EndEdit(plugin, 1) == 1 && undo() &&
               api->GetColorSet(5, colors.data(), 16, name, sizeof(name), &active) == 16 &&
               active == 0 && std::string(name) != "Blues",
           "a color set's colors, name and state set, and back");

    // Color rotations.
    std::vector<ColorizingDMDColorRotation> rotations(CDMDPI_COLOR_ROTATIONS);
    const uint16_t firstLength = document.colorRotationLength(5, render::Resolution::Sd, 0);
    expect(api->GetColorRotations(5, 0, rotations.data(), CDMDPI_COLOR_ROTATIONS) == 4 &&
               rotations[0].length == firstLength &&
               api->GetColorRotations(5, 1, nullptr, 0) == 0,
           "a frame's rotations, none on a plane it has no picture on");
    ColorizingDMDColorRotation rotation{};
    rotation.length = 3;
    rotation.delayMs = 80;
    rotation.colors[0] = 0x1111;
    rotation.colors[2] = 0x3333;
    ColorizingDMDColorRotation tooLong = rotation;
    tooLong.length = 63;
    expect(api->BeginEdit(plugin, "Rotate") == 1 &&
               api->SetColorRotations(plugin, 5, 0, &tooLong, 1) == 0 &&
               api->SetColorRotations(plugin, 5, 1, &rotation, 1) == 0 &&
               api->SetColorRotations(plugin, 0, 0, &rotation, 1) == 1 &&
               document.colorRotationLength(0, render::Resolution::Sd, 0) == 3 &&
               document.colorRotationDelayMs(0, render::Resolution::Sd, 0) == 80 &&
               document.colorRotationColor(0, render::Resolution::Sd, 0, 2) == 0x3333 &&
               api->SetColorRotations(plugin, 5, 0, nullptr, 0) == 1 &&
               document.colorRotationLength(5, render::Resolution::Sd, 0) == 0 &&
               api->EndEdit(plugin, 1) == 1 && undo() &&
               document.colorRotationLength(0, render::Resolution::Sd, 0) == 0 &&
               document.colorRotationLength(5, render::Resolution::Sd, 0) == firstLength,
           "rotations set and cleared, refused beyond 62 colors and on a plane without "
           "a picture, and back");

    // Triggers and DOF events.
    uint32_t pup = 0;
    uint32_t scene = 0;
    uint32_t monochrome = 9;
    const ColorizingDMDDofEvent events[] = {{'S', 5, 255, 1, 0}, {'L', 12, 1, 0, 0}};
    const ColorizingDMDDofEvent badEvent[] = {{'s', 5, 255, 0, 0}};
    expect(api->BeginEdit(plugin, "Triggers") == 1 &&
               api->SetFramePupTrigger(plugin, 1, 4711) == 1 &&
               api->SetFramePupTrigger(plugin, 1, 50000) == 0 &&
               api->SetFrameMonochrome(plugin, 1, CDMDPI_MONOCHROME_PALETTE) == 1 &&
               api->SetFrameMonochrome(plugin, 1, 3) == 0 &&
               api->SetDofEvents(plugin, 1, events, 2) == 1 &&
               api->SetDofEvents(plugin, 1, badEvent, 1) == 0,
           "a PUP trigger, a monochrome trigger and DOF events set; out of range refused");
    std::vector<ColorizingDMDDofEvent> read(4);
    expect(api->GetFrameTriggers(1, &pup, &scene, &monochrome) == 1 && pup == 4711 &&
               scene == CDMDPI_NONE && monochrome == CDMDPI_MONOCHROME_PALETTE &&
               api->GetDofEvents(1, read.data(), 4) == 2 && read[0].type == 'S' &&
               read[0].hasOffValue == 1 && read[1].number == 12 &&
               document::formatDofEvents(document.frameDofEvents(1)) == "S5=255;0 L12=1",
           "as the frame keeps them");
    expect(api->EndEdit(plugin, 1) == 1 && undo() &&
               document.pupTriggerId(1) == document::kNoTriggerId &&
               document.monochromeTriggerId(1) == document::kNoTriggerId &&
               document.frameDofEvents(1).empty(),
           "and back");

    // Speaker lights.
    ColorizingDMDLightEffect effect{};
    std::strncpy(effect.name, "Pulse", sizeof(effect.name) - 1);
    effect.mode = 1;
    effect.speed = 500;
    effect.colors[0] = 0x00ff0000;
    effect.brightness = 200;
    uint32_t effectId = 0;
    ColorizingDMDLightEffect badEffect = effect;
    badEffect.speed = 1;
    expect(api->BeginEdit(plugin, "Lights") == 1 &&
               api->SetLightEffect(plugin, &badEffect, nullptr) == 0 &&
               api->SetLightEffect(plugin, &effect, &effectId) == 1 && effectId >= 1,
           "a light effect added, one out of range refused");
    ColorizingDMDLightEffect readEffect{};
    expect(api->GetLightEffect(0, &readEffect) == 1 && readEffect.id == effectId &&
               std::string(readEffect.name) == "Pulse" && readEffect.speed == 500 &&
               api->GetLightEffect(1, &readEffect) == 0,
           "the project's effects");
    effect.id = effectId;
    effect.speed = 900;
    expect(api->SetLightEffect(plugin, &effect, nullptr) == 1 &&
               document.speakerLights().effects.front().speed == 900,
           "an effect changed by its id");
    const ColorizingDMDLightAction lights[] = {{CDMDPI_LIGHT_EFFECT, effectId, 0},
                                               {CDMDPI_LIGHT_COLOR, 0, 0x000000ff},
                                               {CDMDPI_LIGHT_OFF, 0, 0},
                                               {CDMDPI_LIGHT_UNCHANGED, 0, 0}};
    const ColorizingDMDLightAction missingEffect[] = {{CDMDPI_LIGHT_EFFECT, 999, 0},
                                                      {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
    std::vector<ColorizingDMDLightAction> frameLights(4);
    expect(api->SetFrameLights(plugin, 2, lights, 4) == 1 &&
               api->SetFrameLights(plugin, 2, lights, 3) == 0 &&
               api->SetFrameLights(plugin, 2, missingEffect, 4) == 0 &&
               api->GetFrameLights(2, frameLights.data(), 4) == 4 &&
               frameLights[0].kind == CDMDPI_LIGHT_EFFECT &&
               frameLights[0].effectId == effectId && frameLights[1].color == 0x000000ff &&
               frameLights[2].kind == CDMDPI_LIGHT_OFF,
           "what a frame does to the channels; an effect the project lacks is refused");
    expect(api->EndEdit(plugin, 1) == 1 && undo() && document.speakerLights().effects.empty() &&
               document::changesNothing(document.frameLights(2)),
           "and back");

    // Brightness and pasted frames.
    const uint16_t lit = document.colorizedPixel(4, render::Resolution::Sd, 30, 8);
    std::vector<uint8_t> area(128 * 32, 0);
    area[8 * 128 + 30] = 1;
    expect(api->BeginEdit(plugin, "Brighter") == 1 &&
               api->SetBrightness(plugin, 4, 0, nullptr, 0, 2001) == 0 &&
               api->SetBrightness(plugin, 4, 0, area.data(), 5, 50) == 0 &&
               api->SetBrightness(plugin, 4, 0, area.data(), 128 * 32, 50) == 1 &&
               document.colorizedPixel(4, render::Resolution::Sd, 30, 8) ==
                   edit::brightenedColor(lit, 0.5),
           "brightness on the selected pixels; a factor out of range and a selection of the "
           "wrong size are refused");
    const uint32_t from[] = {4};
    const uint32_t onto[] = {0, 1};
    const uint32_t overlap[] = {0};
    const uint32_t overlapOnto[] = {4};
    expect(api->PasteFrames(plugin, from, 1, onto, 2, CDMDPI_SETTINGS_SPRITES) == 1 &&
               document.colorizedPixel(1, render::Resolution::Sd, 30, 8) ==
                   document.colorizedPixel(4, render::Resolution::Sd, 30, 8) &&
               document.frameSpriteReferences(1)[0].spriteId == 1 &&
               api->PasteFrames(plugin, from, 1, onto, 2, 0x1000) == 0 &&
               api->PasteFrames(plugin, overlap, 1, overlapOnto, 1, 0) == 1,
           "one frame pasted onto two, with its sprites; an unknown part refused");
    expect(api->EndEdit(plugin, 1) == 1 && undo() &&
               document.colorizedPixel(4, render::Resolution::Sd, 30, 8) == lit &&
               (document.frameSpriteReferences(1).empty() ||
                document.frameSpriteReferences(1)[0].spriteId == document::kNoSpriteId),
           "and back");
}
#endif

}  // namespace

// What `--list-plugins` runs instead of the tests: the ids of the plugins found.
int listFoundPlugins()
{
    for (const std::string& id : vpx::Host::instance().pluginIds()) {
        std::cout << id << '\n';
    }
    return 0;
}

void runEditorPluginsWidgetTests()
{
    testUserPluginsWithoutShippedFolder();
    document::ProjectDocument document = document::ProjectDocument::createEmpty({"api", 3, false, 16});
    document.setColorizedPixel(1, render::Resolution::Sd, 5, 2, 0xf800);
    document.markClean();
    std::optional<std::size_t> current = 1;
    std::vector<std::size_t> selected{1};
    std::vector<std::size_t> shown;
    edit::UndoHistories histories;
    std::vector<std::string> recorded;
    QMenu menu;
    // The Edit menu's helpers, whose actions a plugin may run (editor API version 12).
    QMenu editMenu;
    app::EditMenuActions editActions(&editMenu, nullptr);
    editActions.setState(true, false);
    int selectedAll = 0;
    editActions.onSelectAll = [&selectedAll]() { ++selectedAll; };

    app::EditorPlugins::Window window;
    window.menu = &menu;
    window.menuAction = [&editMenu](const QString& id) {
        return editMenu.findChild<QAction*>(id);
    };
    window.document = [&document]() { return &document; };
    window.editableDocument = [&document]() { return &document; };
    window.recordEdit = [&](std::unique_ptr<edit::EditCommand> command) {
        const auto* batch = dynamic_cast<const edit::EditBatchCommand*>(command.get());
        recorded.push_back(batch ? batch->name() : std::string());
        histories.push(edit::structureHistoryKey(), std::move(command));
        return true;
    };
    window.currentFrame = [&current]() { return current; };
    window.selectedFrames = [&selected]() { return selected; };
    window.showFrames = [&](std::size_t frame, const std::vector<std::size_t>& frames) {
        current = frame;
        shown = frames;
    };
    bool canSign = false;
    std::optional<QString> settingsRefusal;
    int termsFixed = 0;
    QString status;
    window.canSign = [&canSign]() { return canSign; };
    window.settingsRefusal = [&settingsRefusal]() { return settingsRefusal; };
    window.releaseTermsFixed = [&termsFixed]() { ++termsFixed; };
    window.showStatus = [&status](const QString& text) { status = text; };
    app::EditorPlugins plugins(std::move(window));

    // The menu shows only while a plugin has entries in it.
    expect(!menu.menuAction()->isVisible(), "the Plugins menu is hidden without entries");
    int triggered = 0;
    plugins.addMenuEntry("Test", "Do it", [&triggered]() { ++triggered; });
    expect(menu.menuAction()->isVisible() && menu.actions().size() == 1,
           "a plugin's entry shows the menu");
    menu.actions().front()->trigger();
    expect(triggered == 1, "the entry runs the plugin's action");
    plugins.removeMenuEntries("Test");
    expect(!menu.menuAction()->isVisible() && menu.actions().isEmpty(),
           "its entries go with the plugin");

    // What a plugin learns of the author's editor (issue #80).
    expect(plugins.language() == app::currentLanguage().toStdString() &&
               plugins.language() == "en",
           "the language in effect, English in the tests");
    // As a theme leaves the application's palette; the palette is put back afterwards.
    const QPalette applicationPalette = QApplication::palette();
    QPalette darkPalette = applicationPalette;
    darkPalette.setColor(QPalette::Window, QColor(0x20, 0x20, 0x20));
    QApplication::setPalette(darkPalette);
    const bool dark = plugins.darkTheme();
    QPalette lightPalette = applicationPalette;
    lightPalette.setColor(QPalette::Window, QColor(0xf0, 0xf0, 0xf0));
    QApplication::setPalette(lightPalette);
    const bool light = plugins.darkTheme();
    QApplication::setPalette(applicationPalette);
    expect(dark && !light, "whether the dark theme is shown");

    // The editor's own actions a plugin may run (issue #81): every published id is an action of
    // the Edit menu, an action outside the list or not enabled is refused.
    bool allThere = true;
    for (const std::string& id : app::EditorPlugins::pluginEditorActionIds()) {
        allThere = allThere && editMenu.findChild<QAction*>(QString::fromStdString(id));
    }
    expect(allThere && app::EditorPlugins::pluginEditorActionIds().size() == 33,
           "every published action is in the Edit menu");
    expect(plugins.editorActionEnabled("select-all") && plugins.runEditorAction("select-all") &&
               selectedAll == 1,
           "a published action runs as from the menu");
    expect(editMenu.findChild<QAction*>(QStringLiteral("brightness")) &&
               !plugins.editorActionEnabled("brightness") &&
               !plugins.runEditorAction("brightness") && !plugins.runEditorAction("no-such"),
           "one that opens a window, or no action, is refused");
    editActions.setState(false, false);
    expect(!plugins.editorActionEnabled("select-all") && !plugins.runEditorAction("select-all") &&
               selectedAll == 1,
           "and so is one not enabled now");
    editActions.setState(true, false);

#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
    const auto* api = static_cast<const ColorizingDMDEditorAPI*>(vpx::editorApiTable());
    expect(api && api->version == 22, "the API table is version 22");

    // Version 11 (issue #80): the language in effect and whether the theme is dark.
    char code[8] = {};
    expect(api->GetLanguage(nullptr, 0) == 3 && api->GetLanguage(code, 2) == 3 &&
               code[0] == '\0' && api->GetLanguage(code, sizeof(code)) == 3 &&
               std::string(code) == app::currentLanguage().toStdString(),
           "GetLanguage gives the language's size, and its code where it fits");
    expect(api->IsDarkTheme() == (app::isDarkThemeShown() ? 1 : 0),
           "IsDarkTheme gives the theme shown");

    ColorizingDMDProjectInfo project{};
    expect(api->GetProjectInfo(&project) == 1 && project.hasProject == 1 &&
               std::string(project.romName) == "api" && project.frameCount == 3 &&
               project.colorCount == 16 && project.sdWidth == 128 && project.sdHeight == 32 &&
               project.hdWidth == 256 && project.hdHeight == 64 &&
               project.revision == document.revision(),
           "the project summary");

    ColorizingDMDFrameInfo frame{};
    const uint8_t maskId = document.comparisonMaskId(1);
    expect(api->GetFrameInfo(1, &frame) == 1 &&
               frame.comparisonMask ==
                   (maskId == document::kNoComparisonMaskId ? CDMDPI_NONE : maskId) &&
               frame.background == CDMDPI_NONE && frame.triggerId == CDMDPI_NONE &&
               frame.section == CDMDPI_NONE && frame.hasDynamicPixels == 0 && frame.hasHd == 0,
           "a frame's summary");
    expect(api->GetFrameInfo(3, &frame) == 0, "no summary for a frame that does not exist");

    uint32_t width = 0;
    uint32_t height = 0;
    expect(api->GetOriginalFrame(0, nullptr, 0, &width, &height) == 128 * 32 && width == 128 &&
               height == 32,
           "asking with no buffer gives the size");
    std::vector<uint16_t> colorized(128 * 32, 1);
    expect(api->GetColorizedFrame(1, 0, colorized.data(),
                                  static_cast<uint32_t>(colorized.size()), &width, &height) ==
                   colorized.size() &&
               colorized[2 * 128 + 5] == 0xf800 && colorized[0] == 0,
           "the colorized frame");
    std::vector<uint16_t> tooSmall(10, 7);
    api->GetColorizedFrame(1, 0, tooSmall.data(), 10, nullptr, nullptr);
    expect(tooSmall[0] == 7, "a buffer that is too small stays untouched");
    std::vector<uint8_t> dynamicMask(128 * 32, 0);
    expect(api->GetDynamicMask(1, dynamicMask.data(), static_cast<uint32_t>(dynamicMask.size()),
                               nullptr, nullptr) == dynamicMask.size() &&
               dynamicMask[100] == 255,
           "a frame without dynamic zones: every pixel outside them");
    expect(api->GetDynamicColors(1, nullptr, 0) == CDMDPI_DYNAMIC_SETS * 16,
           "32 dynamic sets of 16 colors");

    expect(api->GetCurrentFrame() == 1, "the current frame");
    selected = {0, 2};
    std::vector<uint32_t> frames(4, 9);
    expect(api->GetSelectedFrames(frames.data(), 4) == 2 && frames[0] == 0 && frames[1] == 2,
           "the selected frames");
    const uint32_t toShow[] = {0, 1};
    expect(api->ShowFrames(2, toShow, 2) == 1 && current == 2 && shown.size() == 2,
           "a plugin shows frames");
    const uint32_t missing[] = {7};
    expect(api->ShowFrames(0, missing, 1) == 0 && current == 2,
           "but not frames that do not exist");

    // Editing: a batch of changes, one undo step.
    const uint32_t plugin = 7;
    // Version 12: the editor's own actions, not while a batch is open.
    const int before = selectedAll;
    expect(api->IsEditorActionEnabled("select-all") == 1 &&
               api->RunEditorAction(plugin, "select-all") == 1 && selectedAll == before + 1 &&
               api->RunEditorAction(plugin, "brightness") == 0,
           "RunEditorAction runs a published action");
    expect(api->BeginEdit(plugin, "Open") == 1 &&
               api->RunEditorAction(plugin, "select-all") == 0 &&
               api->IsEditorActionEnabled("select-all") == 0 && selectedAll == before + 1 &&
               api->EndEdit(plugin, 0) == 1,
           "and none while a batch is open");

    std::vector<uint8_t> keep(128 * 32, 0);
    expect(api->ResetFramePixels(plugin, 1, keep.data(), 128 * 32, CDMDPI_NONE) == 0,
           "no change without a batch");
    expect(api->BeginEdit(plugin, "Strip") == 1 && api->BeginEdit(plugin, "Again") == 0,
           "one batch at a time");
    expect(api->ResetFramePixels(plugin + 1, 1, keep.data(), 128 * 32, CDMDPI_NONE) == 0,
           "only for the plugin that began it");
    expect(api->ResetFramePixels(plugin, 1, keep.data(), 5, CDMDPI_NONE) == 0,
           "a keep mask of the wrong size is refused");
    std::vector<uint16_t> plain(16, 1);
    expect(api->GetPlainColors(plain.data(), 16) == 16, "the plain colors of 16 shades");
    expect(api->ResetFramePixels(plugin, 1, keep.data(), 128 * 32, CDMDPI_NONE) == 1 &&
               document.colorizedPixel(1, render::Resolution::Sd, 5, 2) ==
                   plain[document.originalFrame(1).pixels[2 * 128 + 5]],
           "the frame gets the original's plain look at once");
    expect(api->ResetFramePixels(plugin, 2, keep.data(), 128 * 32, 0x10000) == 0 &&
               api->ResetFramePixels(plugin, 2, keep.data(), 128 * 32, 0) == 1 &&
               document.colorizedPixel(2, render::Resolution::Sd, 9, 9) == 0,
           "a fill color, RGB565");
    std::vector<uint8_t> zones(128 * 32, 255);
    zones[0] = 40;
    expect(api->SetDynamicZones(plugin, 1, zones.data(), 128 * 32) == 0,
           "a dynamic set out of range is refused");
    expect(api->ClearColorRotations(plugin, 1) == 1 && api->DeleteBackground(plugin, 0) == 0,
           "a change that changes nothing is made; a background that does not exist is refused");
    expect(api->EndEdit(plugin + 1, 1) == 0 && api->EndEdit(plugin, 1) == 1 &&
               recorded == std::vector<std::string>{"Strip"},
           "the batch is recorded as one step under its name");
    expect(histories.undo(edit::structureHistoryKey(), document) &&
               document.colorizedPixel(1, render::Resolution::Sd, 5, 2) == 0xf800,
           "and undone as one");

    expect(api->BeginEdit(plugin, "Cancelled") == 1 &&
               api->ResetFramePixels(plugin, 1, keep.data(), 128 * 32, CDMDPI_NONE) == 1 &&
               api->EndEdit(plugin, 0) == 1 &&
               document.colorizedPixel(1, render::Resolution::Sd, 5, 2) == 0xf800 &&
               recorded.size() == 1,
           "a batch ended without applying takes its changes back");
    expect(api->BeginEdit(plugin, "Left open") == 1 &&
               api->ResetFramePixels(plugin, 1, keep.data(), 128 * 32, CDMDPI_NONE) == 1,
           "a batch left open");
    plugins.tick();
    expect(recorded.size() == 2 && recorded.back() == "Left open" &&
               api->BeginEdit(plugin, "Next") == 1 && api->EndEdit(plugin, 1) == 1 &&
               recorded.size() == 2,
           "is recorded by the next bus tick; an empty batch records nothing");

    // Version 16: the release terms a plugin asks for.
    expect(api->GetReleaseTerms() == 0 &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_NO_KEY &&
               !plugins.termsWindow(),
           "without a signing key nobody is asked");
    canSign = true;
    settingsRefusal = QStringLiteral("busy");
    expect(api->GetReleaseTerms() == CDMDPI_RELEASE_CAN_SIGN &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_REFUSED,
           "nor while a team member changes the settings");
    settingsRefusal.reset();
    expect(api->BeginEdit(plugin, "Open") == 1 &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_REFUSED &&
               api->EndEdit(plugin, 0) == 1,
           "nor while a batch is open");
    const auto answer = [&plugins](QMessageBox::ButtonRole role) {
        QMessageBox* box = plugins.termsWindow();
        expect(box != nullptr, "the author is asked");
        for (QAbstractButton* button : box->buttons()) {
            if (box->buttonRole(button) == role) {
                button->click();
                return;
            }
        }
        expect(false, "the question has the button");
    };
    const uint64_t asked = document.revision();
    expect(api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_ASKING &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_ASKING &&
               plugins.termsWindow()->text().contains(QStringLiteral("PPUC-CL-1.0-PDO")) &&
               document.revision() == asked,
           "one question, and nothing changes before the answer");
    answer(QMessageBox::RejectRole);
    expect(!document.license().fixed && document.revision() == asked && !plugins.termsWindow() &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_DECLINED &&
               !plugins.termsWindow(),
           "declined, the project stays as it is and nobody is asked again");
    expect(api->RequestReleaseTerms(plugin, 1) == CDMDPI_TERMS_ASKING,
           "unless the author wants it");
    answer(QMessageBox::AcceptRole);
    expect(document.license().fixed && document.hasPpucReleaseTerms() && termsFixed == 1 &&
               !status.isEmpty() &&
               api->GetReleaseTerms() == (CDMDPI_RELEASE_CAN_SIGN |
                                          CDMDPI_RELEASE_PPUC_DMD_ONLY | CDMDPI_RELEASE_FIXED) &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_FIXED && termsFixed == 1,
           "agreed, the terms are fixed");

    // A project that has them already is fixed without a question.
    document = document::ProjectDocument::createEmpty({"api", 3, false, 16});
    document::ProjectLicense ppuc;
    ppuc.kind = document::LicenseKind::PpucColorization;
    ppuc.realMachinesOnlyPpucDmd = true;
    document.setLicense(ppuc);
    expect(api->GetReleaseTerms() == (CDMDPI_RELEASE_CAN_SIGN | CDMDPI_RELEASE_PPUC_DMD_ONLY) &&
               api->RequestReleaseTerms(plugin, 0) == CDMDPI_TERMS_FIXED &&
               !plugins.termsWindow() && document.license().fixed && termsFixed == 2,
           "a project with the terms is fixed without a question");
#endif

    // A plugin's settings, in an INI file of a test organization.
    QTemporaryDir directory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("EditorPluginsWidgetTests"));
    expect(plugins.setting("Test", "port").empty(), "a setting is empty until set");
    plugins.setSetting("Test", "port", "8975");
    expect(plugins.setting("Test", "port") == "8975" && plugins.setting("Other", "port").empty(),
           "a plugin's setting is kept, for that plugin");
    expect(app::EditorPlugins::enabledInSettings().isEmpty() && plugins.loaded().isEmpty(),
           "no plugin is chosen at first");
#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
    testPictures();
    testBackgrounds();
    testFrameTags();
    testIdentification();
    testCheckDump();
    testLiveForm();
    testRadioButtons();
    testLongTextAndSaveFile();
    testGitHub();
    testScenes();
    testVersion15();
    testSettingsTab();
#endif
    QSettings().remove(QStringLiteral("plugins"));
    QCoreApplication::setOrganizationName(QString());
    QSettings::setDefaultFormat(QSettings::NativeFormat);
}
