// The frame tester: the project loaded into libserum whole, frames of the selection or of a
// dump fed one after the other.

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTreeWidget>

#include "RuntimeFixtures.h"
#include "FramePictureView.h"
#include "dialogs/FrameTesterDialog.h"
#include "dialogs/ProjectTaskDialog.h"
#include "document/ProjectDocument.h"
#include "edit/FrameTags.h"
#include "edit/SceneEdits.h"
#include "runtime/DumpCheck.h"
#include "runtime/FrameTester.h"

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: frame tester: " << message << '\n';
        std::exit(1);
    }
}

std::string dumpFrame(const document::IndexedFrame& frame, uint32_t timecode)
{
    char header[16];
    std::snprintf(header, sizeof(header), "0x%08x\n", timecode);
    std::string text = header;
    for (int y = 0; y < frame.size.height; ++y) {
        for (int x = 0; x < frame.size.width; ++x) {
            const uint8_t shade =
                frame.pixels[static_cast<std::size_t>(y) * frame.size.width + x];
            text += "0123456789abcdef"[shade & 15];
        }
        text += '\n';
    }
    return text + '\n';
}

void testCore()
{
    const document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    document::IndexedFrame unknown = document::makeIndexedFrame(document.originalFrameSize(), 0);
    const std::string text = dumpFrame(document.originalFrame(0), 100) +
                             dumpFrame(unknown, 150) +
                             dumpFrame(document.originalFrame(2), 9000);
    std::istringstream stream(text);
    const runtime::TesterDump dump = runtime::readTesterDump(stream, document);
    expect(dump.error.empty() && dump.frames.size() == 3, "the dump is read: " + dump.error);
    expect(dump.frames[0].durationMs == 50 && dump.frames[1].durationMs == 30 &&
               dump.frames[2].durationMs == 30,
           "a frame lasts until the next; a gap too long and the last get the default");
    expect(runtime::findProjectFrame(document, 2, dump.frames, 0, false) == 2u &&
               runtime::findProjectFrame(document, 0, dump.frames, 0, false) == 0u &&
               !runtime::findProjectFrame(document, 1, dump.frames, 0, false),
           "found after the position, going round; not found");

    std::istringstream wrongSize("0x00000000\n0123\n0123\n");
    expect(!runtime::readTesterDump(wrongSize, document).error.empty(),
           "frames of another size are refused");

    std::istringstream damaged(text + "0x00002000\n0123\n" + text);
    const runtime::TesterDump cut = runtime::readTesterDump(damaged, document);
    expect(cut.error.empty() && cut.frames.size() == 3 && cut.damage && cut.damage->line > 0 &&
               !dump.damage,
           "a damaged dump gives the frames before the damage: " + cut.error);
}

void testDialog()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("dump.txt"));
    {
        QFile file(path);
        expect(file.open(QIODevice::WriteOnly), "write the dump");
        document::IndexedFrame unknown =
            document::makeIndexedFrame(document.originalFrameSize(), 0);
        file.write(QByteArray::fromStdString(dumpFrame(document.originalFrame(0), 0) +
                                             dumpFrame(unknown, 40) +
                                             dumpFrame(document.originalFrame(2), 80)));
    }
    app::setProjectTaskDialogDelayMs(10000);

    int added = 0;
    {
        app::FrameTesterDialog dialog(document, {0, 2});
        dialog.onAddFrameRequested = [&added](const runtime::TesterFrame&) {
            ++added;
            return false;
        };
        expect(dialog.errorText().isEmpty(), "libserum loads the project: " +
                                                 dialog.errorText().toStdString());
        expect(!dialog.isDumpMode() && dialog.frameCount() == 2 &&
                   dialog.lastResult().identified && dialog.lastResult().frameIndex == 0u,
               "the selected frames, the first fed at once");
        expect(dialog.findProjectFrame(2, false) && dialog.position() == 1 &&
                   dialog.lastResult().frameIndex == 2u,
               "a selected frame is found");
        expect(!dialog.findProjectFrame(1, false), "one that is not selected is not");

        expect(dialog.loadDumpFile(path) && dialog.isDumpMode() && dialog.frameCount() == 3,
               "the dump is loaded");
        expect(dialog.lastResult().identified && dialog.lastResult().frameIndex == 0u,
               "its first frame is identified as frame 0");
        expect(dialog.currentPicture(false) != nullptr, "and its picture shows");
        const document::Rgb565Frame identifiedPicture = *dialog.currentPicture(false);
        expect(dialog.nextUnidentified() && dialog.position() == 1 &&
                   !dialog.lastResult().identified,
               "Next Unidentified stops at the unknown frame");
        expect(dialog.infoText().contains(QStringLiteral("not identified")),
               "and says so: " + dialog.infoText().toStdString());
        expect(dialog.currentPicture(false) &&
                   dialog.currentPicture(false)->pixels == identifiedPicture.pixels &&
                   dialog.infoText().contains(QStringLiteral("keeps its picture")),
               "the display keeps the last picture, as on a machine");
        expect(!dialog.nextUnidentified() && dialog.position() == 1,
               "none behind it: it stays");
        expect(dialog.findProjectFrame(2, false) && dialog.position() == 2 &&
                   dialog.lastResult().frameIndex == 2u,
               "the dump frame of project frame 2 is found and identified");
        dialog.showPosition(0);
        expect(dialog.position() == 0 && dialog.lastResult().frameIndex == 0u, "a jump back");

        dialog.setPlaying(1);
        QCoreApplication::processEvents();
        QElapsedTimer timer;
        timer.start();
        while (dialog.position() == 0 && timer.elapsed() < 3000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
        expect(dialog.position() == 1, "playing steps to the next frame");
        // A frame back while playing: playback goes on from there.
        dialog.stepBy(-1);
        expect(dialog.position() == 0 && dialog.lastResult().frameIndex == 0u,
               "a frame back while playing");
        bool pausing = false;
        for (QPushButton* button : dialog.findChildren<QPushButton*>()) {
            pausing = pausing || button->text() == QStringLiteral("Pause");
        }
        expect(pausing, "and it plays on");
        dialog.setPlaying(0);
        dialog.stepBy(1);
        dialog.stepBy(1);
        expect(dialog.position() == 2, "frame by frame forward");
        dialog.stepBy(1);
        expect(dialog.position() == 2, "the last frame without Loop is the end");
        dialog.stepBy(-1);
        expect(dialog.position() == 1 && !dialog.lastResult().identified,
               "a frame back, fed to libserum again");

        for (QPushButton* button : dialog.findChildren<QPushButton*>()) {
            if (button->text() == QStringLiteral("Add To Project")) {
                expect(button->isEnabled(), "Add To Project is offered for a dump");
                button->click();
            }
        }
        expect(added == 1, "Add To Project asks the owner");
    }
    expect(!runtime::RuntimePreview::instance().isOpen(), "closing lets go of libserum");
    app::setProjectTaskDialogDelayMs(300);
}

// Issue #54: Under its mask finds a dump frame that differs under the mask only. It is offered
// for a frame with a mask, and the line under the pictures tells what was compared.
void testFindUnderMask()
{
    runtime_fixtures::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    snapshot.comparisonMasks.assign(1, document::makeIndexedFrame(
                                           snapshot.geometry.romFrameSize(), 0));
    snapshot.comparisonMasks[0].pixels[0] = 1;
    snapshot.frames[1].comparisonMaskId = 0;
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);

    document::IndexedFrame differs = document.originalFrame(1);
    differs.pixels[0] = static_cast<uint8_t>((differs.pixels[0] + 1) % 4);
    const std::string text = dumpFrame(document.originalFrame(0), 0) + dumpFrame(differs, 40) +
                             dumpFrame(document.originalFrame(2), 80);
    std::istringstream stream(text);
    const runtime::TesterDump dump = runtime::readTesterDump(stream, document);
    expect(!runtime::findProjectFrame(document, 1, dump.frames, 0, false),
           "pixel by pixel the frame is not in the dump");
    expect(runtime::findProjectFrame(document, 1, dump.frames, 0, true) == 1u,
           "under its mask it is");

    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("dump.txt"));
    {
        QFile file(path);
        expect(file.open(QIODevice::WriteOnly), "write the dump");
        file.write(QByteArray::fromStdString(text));
    }
    app::setProjectTaskDialogDelayMs(10000);
    {
        app::FrameTesterDialog dialog(document, {0});
        QCheckBox* underMask = nullptr;
        for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
            if (box->text() == QStringLiteral("Under its mask")) {
                underMask = box;
            }
        }
        QPushButton* find = nullptr;
        for (QPushButton* button : dialog.findChildren<QPushButton*>()) {
            if (button->text() == QStringLiteral("Find Frame")) {
                find = button;
            }
        }
        QSpinBox* frame = nullptr;
        for (QSpinBox* box : dialog.findChildren<QSpinBox*>()) {
            if (box->toolTip().startsWith(QStringLiteral("Project frame"))) {
                frame = box;
            }
        }
        expect(underMask && find && frame, "the controls of Find Frame are there");
        const auto infoShows = [&dialog](const QString& text) {
            for (const QLabel* label : dialog.findChildren<QLabel*>()) {
                if (label->text().contains(text)) {
                    return true;
                }
            }
            return false;
        };
        expect(!underMask->isEnabled(), "the selected frames are compared as they are");
        expect(dialog.loadDumpFile(path), "the dump is loaded");
        frame->setValue(0);
        expect(!underMask->isEnabled(), "a frame without a mask has nothing to leave out");
        frame->setValue(1);
        expect(underMask->isEnabled(), "a frame with a mask has");
        find->click();
        expect(dialog.position() == 0 && infoShows(QStringLiteral("not in the dump")),
               "without the check box it is not found");
        underMask->setChecked(true);
        find->click();
        expect(dialog.position() == 1 && infoShows(QStringLiteral("what mask 0 covers")),
               "with it, it is found, and the line says how");
    }
    app::setProjectTaskDialogDelayMs(300);
}

// A project to check a dump with: frame 0 is a picture of its own; frame 1 shows a word in the
// zone its comparison mask covers, so that any word there is identified as it.
constexpr int kWordLeft = 20;
constexpr int kWordWidth = 24;

runtime_fixtures::ProjectSnapshot wordProject()
{
    runtime_fixtures::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    const render::Size rom = snapshot.geometry.romFrameSize();
    snapshot.comparisonMasks.assign(1, document::makeIndexedFrame(rom, 0));
    document::IndexedFrame& original = snapshot.frames[1].originalSd;
    for (std::size_t i = 0; i < original.pixels.size(); ++i) {
        const auto x = static_cast<int>(i % static_cast<std::size_t>(rom.width));
        const auto y = static_cast<int>(i / static_cast<std::size_t>(rom.width));
        const bool zone = y == 10 && x >= kWordLeft && x < kWordLeft + 2 * kWordWidth;
        snapshot.comparisonMasks[0].pixels[i] = zone ? 1 : 0;
        original.pixels[i] = (zone && x < kWordLeft + kWordWidth) || y == 0 ? 3 : 0;
        snapshot.frames[1].colorizedSd.pixels[i] = original.pixels[i] ? 0xffff : 0;
    }
    snapshot.frames[1].comparisonMaskId = 0;
    return snapshot;
}

// The ROM frame of frame 1 with its word in the other half of the zone.
document::IndexedFrame otherWord(const document::IndexedFrame& original, uint8_t shade = 3)
{
    document::IndexedFrame rom = original;
    for (int x = 0; x < kWordWidth; ++x) {
        const auto left = static_cast<std::size_t>(10 * rom.size.width + kWordLeft + x);
        rom.pixels[left] = 0;
        rom.pixels[left + kWordWidth] = shade;
    }
    return rom;
}

std::string coloredDumpFrame(const document::Rgb565Frame& frame, uint32_t timecode)
{
    char text[16];
    std::snprintf(text, sizeof(text), "0x%08x", timecode);
    std::string dump = text;
    for (std::size_t i = 0; i < frame.pixels.size(); ++i) {
        if (i % static_cast<std::size_t>(frame.size.width) == 0) {
            dump += "\r\n";
        }
        std::snprintf(text, sizeof(text), "%04x", frame.pixels[i]);
        dump += text;
    }
    return dump + "\r\n\r\n";
}

const runtime::DumpFinding* findingOf(const runtime::DumpCheck& check,
                                      runtime::DumpFindingKind kind)
{
    for (const runtime::DumpFinding& finding : check.findings) {
        if (finding.kind == kind) {
            return &finding;
        }
    }
    return nullptr;
}

void testCheckDump()
{
    using Kind = runtime::DumpFindingKind;
    // Frame 0, the original of frame 1, another word in its place, the same ROM frame again
    // (libserum does not name its frame then), a variant of it, an unknown picture.
    const auto check = [](const runtime_fixtures::ProjectSnapshot& snapshot, uint8_t shade = 3) {
        const document::ProjectDocument document =
            document::ProjectDocument::fromSnapshot(snapshot);
        std::vector<runtime::TesterFrame> frames;
        const document::IndexedFrame word = otherWord(document.originalFrame(1), shade);
        document::IndexedFrame twoWords = word;
        twoWords.pixels[static_cast<std::size_t>(10 * word.size.width + kWordLeft)] = 3;
        for (const document::IndexedFrame& rom :
             {document.originalFrame(0), document.originalFrame(1), word, word, twoWords,
              document::makeIndexedFrame(document.originalFrameSize(), 0)}) {
            frames.push_back({rom, 40, std::nullopt, static_cast<uint32_t>(frames.size() * 40)});
        }
        const runtime::DumpCheck result = runtime::checkDump(document, frames, nullptr);
        expect(result.error.empty() && !result.cancelled, "the dump is checked: " + result.error);
        expect(!runtime::RuntimePreview::instance().isOpen(), "libserum is let go");
        return result;
    };

    runtime_fixtures::ProjectSnapshot snapshot = wordProject();
    runtime::DumpCheck result = check(snapshot);
    const runtime::DumpFinding* missing = findingOf(result, Kind::ContentMissing);
    expect(missing && missing->projectFrame == 1u &&
               missing->positions == std::vector<std::size_t>{2, 3, 4} &&
               missing->worstPosition == 2 && missing->pixels == 2 * kWordWidth,
           "the word of the original shown in place of the ROM's is found, once per frame");
    const runtime::DumpFinding* unknown = findingOf(result, Kind::NotIdentified);
    expect(unknown && !unknown->projectFrame &&
               unknown->positions == std::vector<std::size_t>{5} && result.findings.size() == 2,
           "and the unknown picture, and nothing else");

    // libserum does not say which frame it identified when its picture is on display already:
    // the finding still names the right one.
    runtime_fixtures::ProjectSnapshot twins = wordProject();
    twins.frames[0].colorizedSd = twins.frames[1].colorizedSd;
    const runtime::DumpCheck ofTwins = check(twins);
    const runtime::DumpFinding* twin = findingOf(ofTwins, Kind::ContentMissing);
    expect(twin && twin->projectFrame == 1u, "of two frames with one picture the right one");

    // A dynamic zone shows the ROM's word.
    runtime_fixtures::ProjectSnapshot dynamic = wordProject();
    runtime_fixtures::addDynamicData(dynamic, 1);
    document::IndexedFrame& zone = runtime_fixtures::nativeDynamicMask(dynamic, 1);
    for (std::size_t i = 0; i < zone.pixels.size(); ++i) {
        zone.pixels[i] = dynamic.comparisonMasks[0].pixels[i] ? 0 : 255;
    }
    dynamic.frames[1].dynamicData->colorsSd[0] = 0;
    dynamic.frames[1].dynamicData->colorsSd[3] = 0xffff;
    expect(!findingOf(check(dynamic), Kind::ContentMissing), "a dynamic zone follows the ROM");

    // Another picture that fades in by a color rotation is the author's choice.
    runtime_fixtures::ProjectSnapshot blank = wordProject();
    std::fill(blank.frames[1].colorizedSd.pixels.begin(),
              blank.frames[1].colorizedSd.pixels.end(), uint16_t{0});
    expect(!findingOf(check(blank), Kind::ContentMissing), "a blanked frame is no finding");

    // With 16 shades, the faintest are the soft edges of text.
    runtime_fixtures::ProjectSnapshot soft = wordProject();
    soft.colorCount = 16;
    for (std::size_t x = 0; x < static_cast<std::size_t>(kWordWidth); ++x) {
        soft.frames[1].originalSd.pixels[static_cast<std::size_t>(10 * 128 + kWordLeft) + x] = 2;
    }
    expect(!findingOf(check(soft, 2), Kind::ContentMissing) &&
               findingOf(check(soft, 3), Kind::ContentMissing),
           "soft edges may stay dark, brighter pixels may not");

    // HD is missed only in a project that has some.
    expect(!findingOf(result, Kind::NoHd), "a project without HD misses none");
    snapshot.frames[0].colorizedHd =
        document::makeRgb565Frame(snapshot.geometry.planeSize(render::Resolution::Hd), 0xffff);
    const runtime::DumpCheck withHd = check(snapshot);
    const runtime::DumpFinding* noHd = findingOf(withHd, Kind::NoHd);
    expect(noHd && noHd->projectFrame == 1u && noHd->positions.size() == 4,
           "a frame without HD is a hint in a project with HD");

    // A scene in front of the frame covers what it shows; one behind it does not.
    for (const uint8_t options : {uint8_t{0}, document::kSceneAsBackground}) {
        document::ProjectDocument document =
            document::ProjectDocument::fromSnapshot(wordProject());
        document::SceneDefinition definition;
        definition.sceneId = 50010;
        definition.frameCount = 2;
        definition.frameGroups = 1;
        definition.durationMs = 30;
        definition.options = options;
        expect(static_cast<bool>(edit::addScene(document, definition)), "the scene is added");
        document.setSceneTriggerId(1, 50010);
        const runtime::DumpCheck scene = runtime::checkDump(
            document,
            {{document.originalFrame(0), 40, std::nullopt, 0},
             {otherWord(document.originalFrame(1)), 40, std::nullopt, 40}},
            nullptr);
        expect(scene.error.empty() &&
                   (findingOf(scene, Kind::ContentMissing) != nullptr) == (options != 0),
               "a scene in front of the frame covers it");
    }

    const document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    expect(runtime::checkDump(document, {{document.originalFrame(0), 40, std::nullopt, 0}},
                              nullptr, [](std::size_t, std::size_t) { return false; })
               .cancelled,
           "the check can be stopped");
}

// The dialog with a dump and its colored dump: the machine's picture, the list, the tags.
void testCheckDumpDialog()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(wordProject());
    const document::IndexedFrame word = otherWord(document.originalFrame(1));
    document::Rgb565Frame first;
    document::Rgb565Frame second;
    {
        runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
        expect(preview.openProject(document, runtime::PlaneRequest::Both), "the project loads");
        first = preview.colorize(document.originalFrame(0)).rows64->image;
        second = preview.colorize(word).rows64->image;
        preview.close();
    }
    for (int x = 0; x < 7; ++x) {
        second.pixels[static_cast<std::size_t>(x)] ^= 0x0001;
    }
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("game.txt"));
    const QString coloredPath = directory.filePath(QStringLiteral("game.565.txt"));
    for (const auto& [name, text] :
         {std::pair{path, dumpFrame(document.originalFrame(0), 0) + dumpFrame(word, 40) +
                              dumpFrame(document.originalFrame(2), 80)},
          std::pair{coloredPath, coloredDumpFrame(first, 0) + coloredDumpFrame(second, 40)}}) {
        QFile file(name);
        expect(file.open(QIODevice::WriteOnly), "write the dumps");
        file.write(QByteArray::fromStdString(text));
    }
    app::setProjectTaskDialogDelayMs(10000);
    {
        app::FrameTesterDialog dialog(document, {0});
        std::vector<std::size_t> taggedFrames;
        QString taggedWith;
        dialog.onTagFramesRequested =
            [&](const std::vector<std::size_t>& frames,
                const QString& tags) -> std::optional<std::size_t> {
            taggedFrames = frames;
            taggedWith = tags;
            for (std::size_t frame : frames) {
                document.setFrameTags(frame, edit::parseFrameTags(tags.toStdString()));
            }
            return frames.size();
        };
        auto* list = dialog.findChild<QTreeWidget*>();
        QCheckBox* hints = nullptr;
        for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
            hints = box->text() == QStringLiteral("Show hints") ? box : hints;
        }
        const auto button = [&dialog](const char* text) {
            for (QPushButton* candidate : dialog.findChildren<QPushButton*>()) {
                if (candidate->text() == QLatin1String(text)) {
                    return candidate;
                }
            }
            return static_cast<QPushButton*>(nullptr);
        };
        QPushButton* checkButton = button("Check Dump");
        QPushButton* tagSelected = button("Tag Selected");
        QPushButton* tagShown = button("Tag Shown Frame");
        expect(list && hints && checkButton && tagSelected && tagShown, "the controls are there");
        expect(!checkButton->isEnabled() && !dialog.checkDump() && !dialog.playedFrame(),
               "the selected frames are not checked");

        expect(dialog.loadDumpFile(coloredPath) && dialog.frameCount() == 3,
               "the colored dump stands for the dump beside it");
        dialog.resize(900, 900);
        dialog.show();
        QCoreApplication::processEvents();
        std::set<int> heights;
        int pictures = 0;
        for (const QWidget* widget : dialog.findChildren<QWidget*>()) {
            if (dynamic_cast<const app::FramePictureView*>(widget) && widget->isVisible()) {
                ++pictures;
                heights.insert(widget->height());
            }
        }
        expect(pictures == 4, "the machine's picture is a fourth one");
        expect(*heights.rbegin() - *heights.begin() <= 1, "all four have the same room");
        expect(dialog.playedFrame() && dialog.playedFrame()->picture().pixels == first.pixels &&
                   dialog.infoText().contains(QStringLiteral("the machine showed the same")),
               "the machine's picture is compared: " + dialog.infoText().toStdString());
        dialog.showPosition(1);
        expect(dialog.infoText().contains(QStringLiteral("the machine showed 7 other pixel(s)")),
               "another picture is told: " + dialog.infoText().toStdString());
        dialog.showPosition(2);
        expect(!dialog.playedFrame(), "behind the recording nothing is known");

        checkButton->click();
        expect(dialog.position() == 2 && dialog.errorText().isEmpty() &&
                   dialog.lastResult().frameIndex == 2u,
               "after the check the tester goes on where it was");
        expect(dialog.findings().size() == 2 && list->topLevelItemCount() == 1,
               "the error is listed, the hint is not");
        hints->setChecked(true);
        expect(list->topLevelItemCount() == 2, "until hints are asked for");
        hints->setChecked(false);
        expect(tagShown->isEnabled() && !tagSelected->isEnabled(),
               "without a line, the frame on display can be tagged");
        tagShown->click();
        expect(taggedFrames == std::vector<std::size_t>{2} &&
                   taggedWith == QStringLiteral("review required"),
               "the frame on display gets the proposed tag");

        list->setCurrentItem(list->topLevelItem(0));
        expect(dialog.position() == 1 && dialog.lastResult().frameIndex == 1u &&
                   dialog.editorFrame() == 1u,
               "a line goes to its dump frame, and Show In Editor to its project frame");
        expect(tagSelected->isEnabled(), "the selected line can be tagged");
        tagSelected->click();
        expect(taggedFrames == std::vector<std::size_t>{1} &&
                   list->topLevelItem(0)->text(3) == QStringLiteral("review required"),
               "its frame is tagged, and the line says so");

        dialog.useSelectedFrames();
        expect(!dialog.playedFrame() && dialog.findings().empty(),
               "the selected frames have neither");
    }
    app::setProjectTaskDialogDelayMs(300);
}

// Issue #53: the left and right arrow keys step through the frames wherever the focus is.
void testArrowKeysStepFrames()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    app::FrameTesterDialog dialog(document, {0, 1, 2});
    const auto press = [](QWidget* widget, Qt::Key key) {
        QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
        QApplication::sendEvent(widget, &event);
    };
    std::vector<QWidget*> widgets{&dialog};
    for (QPushButton* button : dialog.findChildren<QPushButton*>()) {
        widgets.push_back(button);
    }
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
        widgets.push_back(box);
    }
    for (QSpinBox* box : dialog.findChildren<QSpinBox*>()) {
        widgets.push_back(box);
    }
    for (QSlider* slider : dialog.findChildren<QSlider*>()) {
        widgets.push_back(slider);
    }
    for (QComboBox* box : dialog.findChildren<QComboBox*>()) {
        if (box->isEditable()) {
            // In the text of a tag the keys move the cursor.
            dialog.showPosition(1);
            press(box, Qt::Key_Right);
            expect(dialog.position() == 1, "the arrow keys edit the tag");
            continue;
        }
        widgets.push_back(box);
    }
    for (QWidget* widget : widgets) {
        dialog.showPosition(1);
        press(widget, Qt::Key_Right);
        expect(dialog.position() == 2, "the right arrow is the next frame");
        press(widget, Qt::Key_Left);
        press(widget, Qt::Key_Left);
        expect(dialog.position() == 0, "the left arrow is the frame before");
    }
    QKeyEvent withShift(QEvent::KeyPress, Qt::Key_Right, Qt::ShiftModifier);
    QApplication::sendEvent(&dialog, &withShift);
    expect(dialog.position() == 0, "with a modifier the key is not a step");
}

// Frame 0 triggers a scene of two frames: the info line names the scene libserum shows, and
// without Play scenes it shows the game's frame.
void testScenes()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    document::SceneDefinition definition;
    definition.sceneId = 50010;
    definition.frameCount = 2;
    definition.frameGroups = 1;
    definition.durationMs = 30;
    expect(static_cast<bool>(edit::addScene(document, definition)) && document.frameCount() == 5,
           "the scene's frames are added");
    document.setSceneTriggerId(0, 50010);

    app::FrameTesterDialog dialog(document, {0});
    expect(dialog.errorText().isEmpty(), "libserum loads the project with the scene: " +
                                             dialog.errorText().toStdString());
    QElapsedTimer timer;
    timer.start();
    while (dialog.sceneText().isEmpty() && timer.elapsed() < 2000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
    expect(dialog.sceneText().startsWith(QStringLiteral("scene 50010 plays (frame ")) &&
               dialog.infoText().contains(dialog.sceneText()) &&
               !dialog.infoText().contains(QStringLiteral("identified as")),
           "the trigger plays the scene, which is named: " + dialog.infoText().toStdString());
    expect(dialog.editorFrame() == 0u,
           "Show In Editor goes to the frame that started the scene, not to the scene's frame");

    QCheckBox* playScenes = nullptr;
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
        if (box->text() == QStringLiteral("Play scenes")) {
            playScenes = box;
        }
    }
    expect(playScenes && playScenes->isChecked(), "Play scenes is on by default");
    playScenes->setChecked(false);
    expect(dialog.errorText().isEmpty() && dialog.position() == 0 &&
               dialog.lastResult().frameIndex == 0u,
           "without scenes the project is loaded again and the frame fed anew");
    timer.restart();
    while (timer.elapsed() < 300) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
    expect(dialog.sceneText().isEmpty() && dialog.lastResult().frameIndex == 0u,
           "and the trigger plays no scene: " + dialog.infoText().toStdString());
    dialog.setPlayScenes(true);
    expect(playScenes->isChecked(), "switched on again from the dialog");
}

// Timings To Scene: the dump frames from the current one on give the frames of a scene their
// times, in one step, and libserum gets the project again.
void testSceneTimingsFromDump()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    document::SceneDefinition definition;
    definition.sceneId = 50020;
    definition.frameCount = 2;
    definition.durationMs = 30;
    expect(static_cast<bool>(edit::addScene(document, definition)), "the scene is added");
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("dump.txt"));
    {
        QFile file(path);
        expect(file.open(QIODevice::WriteOnly), "write the dump");
        file.write(QByteArray::fromStdString(dumpFrame(document.originalFrame(0), 0) +
                                             dumpFrame(document.originalFrame(1), 120) +
                                             dumpFrame(document.originalFrame(2), 170) +
                                             dumpFrame(document.originalFrame(0), 400)));
    }
    app::setProjectTaskDialogDelayMs(10000);
    app::FrameTesterDialog dialog(document, {0});
    std::vector<uint32_t> given;
    dialog.onSceneTimingsRequested = [&](uint16_t sceneId, uint8_t group,
                                         const std::vector<uint32_t>& durationsMs)
        -> std::optional<std::size_t> {
        expect(sceneId == 50020 && group == 1, "the scene and group chosen");
        given = durationsMs;
        std::size_t applied = 0;
        const auto command =
            edit::setSceneFrameDurations(document, sceneId, group, durationsMs, &applied);
        return applied;
    };
    expect(dialog.loadDumpFile(path) && dialog.frameCount() == 4, "the dump is loaded");
    QPushButton* timings = nullptr;
    for (QPushButton* button : dialog.findChildren<QPushButton*>()) {
        if (button->text() == QStringLiteral("Timings To Scene…")) {
            timings = button;
        }
    }
    expect(timings && timings->isEnabled(), "a dump can give a scene its times");
    expect(dialog.applySceneTimings(1, 2, 50020, 1) == std::optional<std::size_t>(2) &&
               given == std::vector<uint32_t>{50, 230},
           "the dump frames' times go to the scene's frames in their order");
    const std::vector<std::size_t> frames = edit::sceneFrames(document, 50020);
    expect(document.frameDurationMs(frames[0]) == 50 &&
               document.frameDurationMs(frames[1]) == 230 && dialog.errorText().isEmpty(),
           "the frames show for those times, and libserum gets the project again");
    expect(!dialog.applySceneTimings(2, 1, 50020, 1), "an empty range gives nothing");
}

// A scene that frame 2 starts at once, for which libserum reports the scene's frame and not
// frame 2, and one that frame 2 starts at the next step and that ROM frames cannot
// interrupt, so that libserum identifies none while it plays: while a scene plays, Show In
// Editor goes to frame 2, the frame that started it.
void testShowTriggerOfScene()
{
    for (const bool immediateStart : {true, false}) {
        const std::string which = immediateStart ? "started at once: " : "started at a step: ";
        document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
            runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
        document::SceneDefinition definition;
        definition.sceneId = 50030;
        definition.frameCount = 50;
        definition.frameGroups = 1;
        definition.durationMs = 30;
        definition.startMode = immediateStart ? document::kSceneStartImmediately
                                              : document::kSceneStartAfterFirstFrame;
        expect(static_cast<bool>(edit::addScene(document, definition)), "the scene is added");
        document.setSceneTriggerId(2, 50030);

        app::FrameTesterDialog dialog(document, {1, 2});
        expect(dialog.errorText().isEmpty() && dialog.editorFrame() == 1u,
               which + "a frame of the game is shown as itself: " +
                   dialog.infoText().toStdString());
        dialog.showPosition(1);
        if (immediateStart) {
            expect(dialog.lastResult().frameIndex >= 3u,
                   which + "libserum reports the scene's frame for the trigger: " +
                       dialog.infoText().toStdString());
        }
        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < 200) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
        expect(dialog.sceneText().startsWith(QStringLiteral("scene 50030 plays")),
               which + "the trigger plays the scene: " + dialog.infoText().toStdString());
        expect(dialog.editorFrame() == 2u,
               which + "Show In Editor goes to the trigger frame: " +
                   dialog.infoText().toStdString());
        // Frame 1 again: the scene cannot be interrupted, libserum identifies nothing.
        dialog.showPosition(0);
        expect(!dialog.lastResult().identified,
               which + "the scene goes on: " + dialog.infoText().toStdString());
        expect(dialog.editorFrame() == 2u,
               which + "Show In Editor still goes to the trigger frame, not to the tested "
                       "frame: " + dialog.infoText().toStdString());
    }
}

// A background scene that two frames trigger: libserum keeps the picture for the second
// frame and puts it on top of the scene at the next step, which the tester shows.
void testBackgroundScene()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3));
    document::SceneDefinition definition;
    definition.sceneId = 50020;
    definition.frameCount = 100;
    definition.frameGroups = 1;
    definition.durationMs = 30;
    definition.interruptable = true;
    definition.options = document::kSceneAsBackground;
    expect(static_cast<bool>(edit::addScene(document, definition)), "the scene is added");
    document.setSceneTriggerId(0, 50020);
    document.setSceneTriggerId(1, 50020);

    {
        app::FrameTesterDialog dialog(document, {0, 1});
        expect(dialog.errorText().isEmpty(),
               "libserum loads the project with the background scene");
        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < 200) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
        expect(dialog.sceneText().startsWith(QStringLiteral("background scene 50020 plays")),
               "the background scene plays: " + dialog.infoText().toStdString());
        dialog.showPosition(1);
        expect(dialog.lastResult().unchanged,
               "libserum keeps the picture for a frame of the same trigger: " +
                   dialog.infoText().toStdString());
        timer.restart();
        while (dialog.lastResult().unchanged && timer.elapsed() < 2000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
        expect(!dialog.lastResult().unchanged && dialog.position() == 1,
               "the next step of the scene shows a new picture: " +
                   dialog.infoText().toStdString());
    }
    // Opened again, the tester loads the project anew: the scene the last opening left
    // running is gone, so the first frame shows its picture at once (libserum took it for the
    // scene's continuation and kept a picture there was none of).
    app::FrameTesterDialog again(document, {0});
    expect(!again.lastResult().unchanged && again.currentPicture(false) != nullptr,
           "opened again, the first frame shows a picture: " + again.infoText().toStdString());
}

}  // namespace

// The tester's pictures grow with the window, in whole screen pixels per frame pixel.
void testPicturesGrow()
{
    app::FramePictureView view;
    expect(view.pixelScale() == 0, "no frame, no scale");
    int rendered = 0;
    view.setFrame(render::Size{256, 64}, [&rendered](int scale) {
        ++rendered;
        QImage image(256 * scale, 64 * scale, QImage::Format_RGB32);
        image.fill(Qt::red);
        return image;
    });
    view.resize(512, 200);
    expect(view.pixelScale() == 2, "256x64 in 512 pixels: 2 per frame pixel");
    view.resize(1400, 500);
    expect(view.pixelScale() == 5, "a larger window, a larger picture");
    view.resize(1400, 130);
    expect(view.pixelScale() == 2, "the height limits it too");
    view.resize(100, 30);
    expect(view.pixelScale() == 1, "at least 1");
    view.resize(1400, 500);
    const QImage shown = view.grab().toImage();
    expect(rendered == 1 && shown.pixelColor(700, 250) == QColor(Qt::red) &&
               shown.pixelColor(5, 5) == QColor(Qt::black),
           "drawn once at that scale, centred on black");
    // A 128x32 and a 256x64 picture on one 256x64 grid show at the same size: 900 pixels
    // fit 3 per 256x64 pixel, so 6 per 128x32 pixel (not the 7 it would get alone).
    const auto drawn = [](int scale) { return QImage(scale, scale, QImage::Format_RGB32); };
    app::FramePictureView sd;
    app::FramePictureView hd;
    sd.setFrame(render::Size{128, 32}, drawn);
    hd.setFrame(render::Size{256, 64}, drawn);
    for (app::FramePictureView* picture : {&sd, &hd}) {
        picture->setLayoutSize(render::Size{256, 64});
        picture->resize(900, 300);
    }
    expect(sd.pixelScale() == 6 && hd.pixelScale() == 3 &&
               128 * sd.pixelScale() == 256 * hd.pixelScale(),
           "on one grid both pictures are equally large");
    sd.setLayoutSize(render::Size{0, 0});
    expect(sd.pixelScale() == 7, "without it the 128x32 picture takes all the room it has");
    view.clear();
    expect(!view.hasFrame() && view.pixelScale() == 0, "cleared");
}

void runFrameTesterWidgetTests()
{
    testPicturesGrow();
    testCore();
    testDialog();
    testCheckDump();
    testCheckDumpDialog();
    testArrowKeysStepFrames();
    testFindUnderMask();
    testScenes();
    testSceneTimingsFromDump();
    testShowTriggerOfScene();
    testBackgroundScene();
}
