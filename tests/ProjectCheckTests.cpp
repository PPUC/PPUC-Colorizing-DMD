// checkProject(): what it reports of damaged and unfinished projects, and nothing of a sound one.

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "document/ProjectCheck.h"
#include "document/ProjectDocument.h"
#include "document/ProjectLimits.h"
#include "document/ProjectSnapshot.h"
#include "edit/ProjectRepair.h"
#include "runtime/FrameIdentification.h"

namespace document = colorizing::document;

using document::ProjectDocument;
using document::ProjectFinding;
using document::ProjectSnapshot;
using Kind = ProjectFinding::Kind;
using Severity = ProjectFinding::Severity;

namespace {

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: project check: " << message << '\n';
        std::exit(1);
    }
}

// Three frames of a 4 color ROM with every shade it has, and a sprite.
ProjectDocument soundProject()
{
    ProjectSnapshot snapshot;
    snapshot.romName = "check";
    snapshot.colorCount = 4;
    for (int frame = 0; frame < 3; ++frame) {
        document::IndexedFrame original =
            document::makeIndexedFrame(colorizing::render::kSdFrameSize);
        for (std::size_t i = 0; i < 8; ++i) {
            original.pixels[i] = static_cast<uint8_t>(i % 4);
        }
        snapshot.frames.push_back(document::makeUncolorizedFrameSnapshot(
            colorizing::render::ProjectGeometry(), 4, original, 30));
    }
    snapshot.sprites.push_back(
        ProjectDocument::fromSnapshot(snapshot).makeBlankSprite("sprite"));
    snapshot.sprites[0].originalSd.pixels[0] = 3;
    return ProjectDocument::fromSnapshot(std::move(snapshot));
}

template <typename Change>
std::vector<ProjectFinding> findingsAfter(Change change)
{
    ProjectSnapshot snapshot = soundProject().toSnapshot();
    change(snapshot);
    return document::checkProject(ProjectDocument::fromSnapshot(std::move(snapshot)));
}

void expectOne(const std::vector<ProjectFinding>& findings,
               Kind kind,
               Severity severity,
               bool ofSprite,
               std::size_t index,
               const std::string& what)
{
    expect(findings.size() == 1, what + ": one finding, not " + std::to_string(findings.size()));
    const ProjectFinding& found = findings.front();
    expect(found.kind == kind && found.severity == severity && found.ofSprite == ofSprite &&
               found.index == index,
           what + ": the right finding");
    expect(document::errorCount(findings) == (severity == Severity::Error ? 1u : 0u),
           what + ": counted as an error or not");
}

void testDamagedPixels()
{
    // 255 in the mask is no dynamic pixel, 31 the last set; 4 is no shade of 4 colors.
    auto findings = findingsAfter([](ProjectSnapshot& project) {
        project.frames[1].originalSd.pixels[0] = 4;
        project.frames[1].originalSd.pixels[9] = 7;
    });
    expectOne(findings, Kind::ShadeBeyondColors, Severity::Error, false, 1, "a frame's shades");
    expect(findings[0].count == 2 && findings[0].highestValue == 7, "how many and how high");

    findings = findingsAfter([](ProjectSnapshot& project) {
        project.frames[2].dynamicData->maskSd.pixels[0] = 31;
        project.frames[2].dynamicData->maskSd.pixels[1] = 32;
        project.frames[2].dynamicData->maskSd.pixels[2] = 254;
    });
    expectOne(findings, Kind::DynamicSetBeyondLimit, Severity::Error, false, 2, "a frame's sets");
    expect(findings[0].count == 2 && findings[0].highestValue == 254, "sets 32 and 254");

    findings = findingsAfter(
        [](ProjectSnapshot& project) { project.sprites[0].originalSd.pixels[1] = 9; });
    expectOne(findings, Kind::ShadeBeyondColors, Severity::Error, true, 0, "a sprite's shades");

    findings = findingsAfter([](ProjectSnapshot& project) {
        project.sprites[0].dynamicMaskSd.pixels[0] = 8;
        project.sprites[0].dynamicMaskSd.pixels[1] = 9;
    });
    expectOne(findings, Kind::DynamicSetBeyondLimit, Severity::Error, true, 0, "a sprite's sets");
    expect(findings[0].count == 1, "a sprite has sets 0 to 8");
}

void testReferences()
{
    expectOne(findingsAfter([](ProjectSnapshot& project) {
                  project.frames[0].comparisonMaskId = 5;
              }),
              Kind::References, Severity::Error, false, 0, "a missing mask");
    const auto useSprite = [](ProjectSnapshot& project, std::size_t slot, uint16_t sprite) {
        auto& slots = project.frames[0].spriteReferences;
        if (slots.size() <= slot) {
            slots.resize(slot + 1);
        }
        slots[slot].spriteId = sprite;
    };
    expectOne(findingsAfter([&](ProjectSnapshot& project) { useSprite(project, 0, 77); }),
              Kind::References, Severity::Error, false, 0, "a missing sprite");
    expectOne(findingsAfter([&](ProjectSnapshot& project) { useSprite(project, 1, 0); }),
              Kind::References, Severity::Note, false, 0, "a gap in the sprite slots");
    const auto fill = [&](std::size_t sprites) {
        return findingsAfter([&](ProjectSnapshot& project) {
            for (std::size_t slot = 0; slot < sprites; ++slot) {
                useSprite(project, slot, 0);
            }
        });
    };
    expect(fill(document::kSpritesPerFrameWarning).empty(), "as many sprites as advised");
    const auto many = fill(document::kSpritesPerFrameWarning + 1);
    expectOne(many, Kind::ManySprites, Severity::Note, false, 0, "a sprite more");
    expect(many[0].count == document::kSpritesPerFrameWarning + 1, "how many sprites");
}

// Only what came up in the editor is new, and only once.
void testKnownErrors()
{
    const auto damage = [](ProjectDocument& project, std::size_t frame) {
        document::IndexedFrame original = project.originalFrame(frame);
        original.pixels[0] = 4;
        project.setOriginalFrame(frame, original);
    };
    const auto takeNew = [](document::KnownErrors& known, const ProjectDocument& project) {
        return known.takeNew(project, document::checkProject(project));
    };
    ProjectDocument project = soundProject();
    damage(project, 0);
    document::KnownErrors known;
    known.reset(project);
    expect(takeNew(known, project).empty(), "an error the project was opened with is known");

    // Frame 1 is damaged in the editor, before frame 2 comes damaged with an import.
    damage(project, 1);
    known.beforeImport(project);
    damage(project, 2);
    known.afterImport(project);
    const std::vector<ProjectFinding> added = takeNew(known, project);
    expect(added.size() == 1 && added[0].index == 1,
           "the error made in the editor is new, the imported one is not");
    expect(takeNew(known, project).empty(), "a new error is reported once");
}

void testRepair()
{
    ProjectSnapshot snapshot = soundProject().toSnapshot();
    snapshot.frames[1].originalSd.pixels[0] = 4;
    snapshot.frames[1].dynamicData->maskSd.pixels[0] = 200;
    snapshot.frames[1].dynamicData->maskSd.pixels[1] = 3;
    snapshot.frames[2].comparisonMaskId = 5;
    auto& slots = snapshot.frames[2].spriteReferences;
    slots.resize(std::max<std::size_t>(slots.size(), 2));
    slots[0].spriteId = 77;
    slots[1].spriteId = 0;
    snapshot.sprites[0].dynamicMaskSd.pixels[0] = 9;
    ProjectDocument project = ProjectDocument::fromSnapshot(std::move(snapshot));
    const std::size_t slotCount = project.frameSpriteReferences(2).size();
    const std::vector<ProjectFinding> findings = document::checkProject(project);
    expect(document::errorCount(findings) == 4, "four errors to repair");

    const auto command = colorizing::edit::repairFindings(project, findings);
    expect(command && document::checkProject(project).empty(), "repaired, nothing is left");
    expect(project.originalFrame(1).pixels[0] == 0 && project.originalFrame(1).pixels[1] == 1,
           "only the shade the ROM does not have is off");
    expect(project.dynamicData(1)->maskSd.pixels[0] == 255 &&
               project.dynamicData(1)->maskSd.pixels[1] == 3,
           "only the set that does not exist is gone");
    expect(project.comparisonMaskId(2) == document::kNoComparisonMaskId &&
               project.frameSpriteReferences(2).size() == slotCount &&
               project.frameSpriteReferences(2)[0].spriteId == 0 &&
               project.frameSpriteReferences(2)[1].spriteId == document::kNoSpriteId,
           "the missing mask and sprite are not named, the sprite behind moved up");
    expect(project.sprite(0).dynamicMaskSd.pixels[0] == 255, "the sprite's set is gone");
    expect(command->target().kind == colorizing::edit::EditKind::ProjectStructure,
           "one step of the structure history");

    const auto target = command->target();
    expect(target.frameIndices == std::vector<std::size_t>{1, 2} &&
               command->spriteIndices() == std::vector<std::size_t>{0},
           "it names what it repaired, for the claims of a team");

    // Undone and done again after another frame was edited: that edit stays.
    project.setColorizedPixel(0, colorizing::render::Resolution::Sd, 3, 3, 0x1234);
    command->revert(project);
    expect(document::errorCount(document::checkProject(project)) == 4 &&
               project.originalFrame(1).pixels[0] == 4 &&
               project.sprite(0).dynamicMaskSd.pixels[0] == 9,
           "undo brings all of it back");
    command->apply(project);
    expect(document::checkProject(project).empty() &&
               project.colorizedFrame(0, colorizing::render::Resolution::Sd)
                       .pixels[3 * 128 + 3] == 0x1234,
           "redo repairs again and leaves the other frame alone");

    // What cannot be repaired stays.
    snapshot = soundProject().toSnapshot();
    snapshot.sprites[0].originalSd.pixels[1] = 9;
    project = ProjectDocument::fromSnapshot(std::move(snapshot));
    expect(!colorizing::edit::repairFindings(project, document::checkProject(project)),
           "a sprite with wrong shades has to be captured anew");
}

// Frames by their picture: "AAB" has two same frames, then another.
ProjectDocument projectOf(const std::string& pictures)
{
    ProjectSnapshot snapshot;
    snapshot.romName = "same";
    snapshot.colorCount = 4;
    for (const char picture : pictures) {
        document::IndexedFrame original =
            document::makeIndexedFrame(colorizing::render::kSdFrameSize);
        original.pixels[static_cast<std::size_t>(picture - 'A')] = 1;
        snapshot.frames.push_back(document::makeUncolorizedFrameSnapshot(
            colorizing::render::ProjectGeometry(), 4, original, 30));
    }
    return ProjectDocument::fromSnapshot(std::move(snapshot));
}

// Every frame that a machine showing any picture in any order can get to.
std::vector<bool> reached(const ProjectDocument& project)
{
    const colorizing::runtime::FrameIdentification identification(project);
    std::vector<bool> found(project.frameCount(), false);
    std::vector<std::size_t> starts{0};
    std::vector<bool> searched(project.frameCount(), false);
    while (!starts.empty()) {
        const std::size_t start = starts.back();
        starts.pop_back();
        if (searched[start]) {
            continue;
        }
        searched[start] = true;
        for (std::size_t shown = 0; shown < project.frameCount(); ++shown) {
            const auto frame = identification.identify(project.originalFrame(shown), start);
            found[*frame] = true;
            starts.push_back(*frame);
        }
    }
    return found;
}

void testNeverIdentified()
{
    const auto neverOf = [](const ProjectDocument& project) {
        std::string frames;
        for (const auto& never : colorizing::runtime::framesNeverIdentified(project)) {
            frames += std::to_string(never.frame) + "<" + std::to_string(never.insteadOf) + " ";
        }
        return frames;
    };
    expect(neverOf(projectOf("ABC")).empty(), "different frames are all identified");
    expect(neverOf(projectOf("ABAC")).empty(), "a picture that comes again after another is, too");
    expect(neverOf(projectOf("BAAAC")) == "2<1 3<1 ", "the second of same frames in a row is not");
    // Frame 0 is reached only by a search from the frames behind the last A: there is none.
    expect(neverOf(projectOf("BCAA")) == "3<2 ", "at the end of the project");

    ProjectDocument trigger = projectOf("BAAC");
    trigger.setPupTriggerId(2, 7);
    expect(neverOf(trigger).empty(), "a frame with a trigger is left out");

    // Against the search itself, for every project of six frames with three pictures.
    for (int code = 0; code < 729; ++code) {
        std::string pictures;
        for (int rest = code, i = 0; i < 6; ++i, rest /= 3) {
            pictures += static_cast<char>('A' + rest % 3);
        }
        const ProjectDocument project = projectOf(pictures);
        const std::vector<bool> found = reached(project);
        std::vector<bool> expected(project.frameCount(), true);
        for (const auto& never : colorizing::runtime::framesNeverIdentified(project)) {
            expected[never.frame] = false;
            expect(found[never.insteadOf], pictures + ": the other frame is identified");
        }
        expect(found == expected, pictures + ": exactly the frames no search ends at");
    }
}

}  // namespace

void runProjectCheckTests()
{
    expect(document::checkProject(soundProject()).empty(), "nothing to report of a sound project");
    testDamagedPixels();
    testReferences();
    testKnownErrors();
    testRepair();
    testNeverIdentified();
}
