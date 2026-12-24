// checkProject(): what it reports of damaged and unfinished projects, and nothing of a sound one.

#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "document/ProjectCheck.h"
#include "document/ProjectDocument.h"
#include "document/ProjectLimits.h"
#include "document/ProjectSnapshot.h"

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

}  // namespace

void runProjectCheckTests()
{
    expect(document::checkProject(soundProject()).empty(), "nothing to report of a sound project");
    testDamagedPixels();
    testReferences();
    testKnownErrors();
}
