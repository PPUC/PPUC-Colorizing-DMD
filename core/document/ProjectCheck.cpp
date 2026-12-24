#include "document/ProjectCheck.h"

#include <algorithm>
#include <optional>

#include "document/ProjectLimits.h"

namespace colorizing::document {

namespace {

using Kind = ProjectFinding::Kind;
using Severity = ProjectFinding::Severity;

constexpr uint8_t kUnused = 255;

struct Pixels {
    std::size_t count = 0;
    uint8_t highest = 0;

    void add(uint8_t value)
    {
        ++count;
        highest = std::max(highest, value);
    }
};

void report(std::vector<ProjectFinding>& findings,
            Kind kind,
            bool ofSprite,
            std::size_t index,
            const Pixels& pixels)
{
    if (pixels.count > 0) {
        findings.push_back({kind, Severity::Error, ofSprite, index, pixels.count, pixels.highest,
                            0});
    }
}

void checkFrame(const ProjectDocument& document,
                std::size_t frame,
                std::vector<ProjectFinding>& findings)
{
    Pixels shades;
    for (const uint8_t shade : document.originalFrame(frame).pixels) {
        if (shade >= document.colorCount()) {
            shades.add(shade);
        }
    }
    report(findings, Kind::ShadeBeyondColors, false, frame, shades);

    if (const std::optional<FrameDynamicData>& dynamic = document.dynamicData(frame)) {
        Pixels sets;
        const IndexedFrame& mask = document.dynamicPlane() == render::Resolution::Hd
                                       ? dynamic->maskHd
                                       : dynamic->maskSd;
        for (const uint8_t set : mask.pixels) {
            if (set != kUnused && set >= kMaxDynamicSetsPerFrame) {
                sets.add(set);
            }
        }
        report(findings, Kind::DynamicSetBeyondLimit, false, frame, sets);
    }

    const FrameReferenceProblems references = document.frameReferenceProblems(frame);
    if (references.any()) {
        // A gap alone only leaves out the sprites behind it.
        const bool missing =
            references.comparisonMask || references.background || references.sprite;
        findings.push_back({Kind::References, missing ? Severity::Error : Severity::Note, false,
                            frame, 0, 0, 0});
    }
    if (document.frameHdGaps(frame).any()) {
        findings.push_back({Kind::HdGaps, Severity::Note, false, frame, 0, 0, 0});
    }
    const std::vector<FrameSpriteReference>& slots = document.frameSpriteReferences(frame);
    const auto sprites = static_cast<std::size_t>(
        std::count_if(slots.begin(), slots.end(), [](const FrameSpriteReference& slot) {
            return slot.spriteId != kNoSpriteId;
        }));
    if (sprites > kSpritesPerFrameWarning) {
        findings.push_back({Kind::ManySprites, Severity::Note, false, frame, sprites, 0, 0});
    }
}

void checkSprite(const ProjectDocument& document,
                 std::size_t index,
                 std::vector<ProjectFinding>& findings)
{
    const SpriteRecord& sprite = document.sprite(index);
    Pixels shades;
    for (const uint8_t shade : sprite.originalSd.pixels) {
        if (shade != kUnused && shade >= document.colorCount()) {
            shades.add(shade);
        }
    }
    report(findings, Kind::ShadeBeyondColors, true, index, shades);

    Pixels sets;
    const IndexedFrame& mask = document.dynamicPlane() == render::Resolution::Hd
                                   ? sprite.dynamicMaskHd
                                   : sprite.dynamicMaskSd;
    for (const uint8_t set : mask.pixels) {
        if (set != kUnused && set >= kMaxDynamicSetsPerSprite) {
            sets.add(set);
        }
    }
    report(findings, Kind::DynamicSetBeyondLimit, true, index, sets);
}

}  // namespace

std::vector<ProjectFinding> checkProject(const ProjectDocument& document)
{
    std::vector<ProjectFinding> findings;
    for (std::size_t frame = 0; frame < document.frameCount(); ++frame) {
        checkFrame(document, frame, findings);
    }
    for (std::size_t sprite = 0; sprite < document.spriteCount(); ++sprite) {
        checkSprite(document, sprite, findings);
    }
    return findings;
}

std::size_t errorCount(const std::vector<ProjectFinding>& findings)
{
    return static_cast<std::size_t>(
        std::count_if(findings.begin(), findings.end(), [](const ProjectFinding& finding) {
            return finding.severity == Severity::Error;
        }));
}

KnownErrors::Key KnownErrors::keyOf(const ProjectDocument& document, const ProjectFinding& finding)
{
    return {finding.kind, finding.ofSprite,
            finding.ofSprite ? document.spriteMeta(finding.index).id
                             : document.frameMeta(finding.index).id};
}

std::set<KnownErrors::Key> KnownErrors::errorsOf(const ProjectDocument& document)
{
    std::set<Key> errors;
    for (const ProjectFinding& finding : checkProject(document)) {
        if (finding.severity == Severity::Error) {
            errors.insert(keyOf(document, finding));
        }
    }
    return errors;
}

void KnownErrors::reset(const ProjectDocument& document)
{
    m_known = errorsOf(document);
}

void KnownErrors::beforeImport(const ProjectDocument& document)
{
    m_beforeImport = errorsOf(document);
}

void KnownErrors::afterImport(const ProjectDocument& document)
{
    for (const Key& error : errorsOf(document)) {
        if (!m_beforeImport.contains(error)) {
            m_known.insert(error);
        }
    }
}

std::vector<ProjectFinding> KnownErrors::takeNew(const ProjectDocument& document,
                                                 const std::vector<ProjectFinding>& findings)
{
    std::vector<ProjectFinding> added;
    for (const ProjectFinding& finding : findings) {
        if (finding.severity == Severity::Error &&
            m_known.insert(keyOf(document, finding)).second) {
            added.push_back(finding);
        }
    }
    return added;
}

}  // namespace colorizing::document
