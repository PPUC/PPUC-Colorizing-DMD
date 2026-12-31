// Team projects (team/TeamChanges.h, team/TeamMerge.h): two copies of one project, shared and
// merged both ways, with conflicts, deletions, added frames and the common state moving on.

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "RuntimeFixtures.h"
#include "document/ProjectDocument.h"
#include "document/ProjectTime.h"
#include "edit/FrameMove.h"
#include "platform/Utf8Path.h"
#include "project/ProjectFile.h"
#include "team/Claims.h"
#include "team/TeamChanges.h"
#include "team/TeamHistory.h"
#include "team/TeamMerge.h"

namespace {

using namespace colorizing;
using document::ComponentKind;
using document::ProjectDocument;
using team::MergeAction;
using team::MergeChoice;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: team: " << message << '\n';
        std::exit(1);
    }
}

std::string tempPath(const std::string& name)
{
    static const std::string run =
        std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    return platform::utf8FromPath(std::filesystem::temp_directory_path() /
                                  ("colorizing_qt_v2_team_" + run + "_" + name));
}

// Saves as the app does: revisions for what changed, taken over by the document.
void save(ProjectDocument& document, const std::string& path, const std::string& author,
          int64_t time)
{
    project::ProjectFileOptions options{"test"};
    options.stamp = project::RevisionStamp{author, time};
    std::vector<document::StampedMeta> stamped;
    const legacy::LegacySaveResult result =
        project::saveProjectFile(path, document.toSnapshot(), options, nullptr, &stamped);
    expect(result.ok, "saved: " + result.error.message);
    document.adoptComponentMeta(stamped);
    document.markClean();
}

ProjectDocument load(const std::string& path)
{
    legacy::LegacyDocumentLoadResult loaded = project::loadProjectDocument(path);
    expect(loaded.ok, "loaded: " + loaded.error.message);
    return std::move(*loaded.document);
}

team::ChangePackage share(ProjectDocument& document, const std::string& path,
                          const std::string& author, int64_t time, const std::string& name,
                          const std::string& comment = {})
{
    save(document, path, author, time);
    team::ChangePackage made = team::makeChangePackage(document, author, time);
    made.comment = comment;
    const std::string packagePath = tempPath(name + ".cdmdchanges");
    expect(team::writeChangePackage(packagePath, made, "test").ok, "the package is written");
    document::TeamState state = *document.team();
    state.sent.push_back(team::sentPackageOf(made));
    document.setTeam(state);
    save(document, path, author, time);
    team::ChangePackageLoad read = team::readChangePackage(packagePath);
    expect(read.package.has_value(), "the package is read: " + read.error);
    std::filesystem::remove(platform::pathFromUtf8(packagePath));
    return std::move(*read.package);
}

const team::MergeItem* itemOf(const team::MergePlan& plan, ComponentKind kind,
                              const document::ComponentId& id)
{
    for (const team::MergeItem& item : plan.items) {
        if (item.kind == kind && item.id == id) {
            return &item;
        }
    }
    return nullptr;
}

struct Team {
    std::string ownerPath = tempPath("kraken.cdmd");
    std::string partnerPath = tempPath("enthusiast.cdmd");
    ProjectDocument owner;
    ProjectDocument partner;
};

Team startTeam()
{
    Team team{tempPath("kraken.cdmd"), tempPath("enthusiast.cdmd"),
              ProjectDocument::fromSnapshot(
                  runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary)),
              {}};
    team.owner.setFrameDurationMs(0, 120);
    bool refused = false;
    try {
        (void)team::startTeam(team.owner, "serum-team/afm", "kraken", {"enthusiast"});
    } catch (const std::logic_error&) {
        refused = true;
    }
    expect(refused, "a team does not start from unsaved changes");
    save(team.owner, team.ownerPath, "kraken", 1000);
    team.owner.setTeam(team::startTeam(team.owner, "serum-team/afm", "kraken", {"enthusiast"}));
    save(team.owner, team.ownerPath, "kraken", 1000);
    // The partner starts from the snapshot: a copy of the file.
    std::filesystem::copy_file(platform::pathFromUtf8(team.ownerPath),
                               platform::pathFromUtf8(team.partnerPath),
                               std::filesystem::copy_options::overwrite_existing);
    team.partner = load(team.partnerPath);
    return team;
}

void testStart()
{
    Team team = startTeam();
    expect(team.partner.team() && *team.partner.team() == *team.owner.team() &&
               team.owner.team()->members ==
                   std::vector<std::string>{"kraken", "enthusiast"},
           "the team state goes through the file, the owner a member");
    expect(team::changesSinceCommon(team.owner).empty() &&
               team::changesSinceCommon(team.partner).empty(),
           "nothing changed since the snapshot");
}

void testTakeAndAcknowledge()
{
    Team team = startTeam();
    team.owner.setFrameDurationMs(2, 777);
    const uint16_t oldColor = team.owner.frameSnapshotOf(2).colorizedSd.pixels[0];
    team.owner.setColorizedPixel(2, render::Resolution::Sd, 0, 0, 0xf81f);
    team.owner.setComparisonMaskPixel(1, 3, 3, 1);
    save(team.owner, team.ownerPath, "kraken", 2000);
    const team::ChangeSet changes = team::changesSinceCommon(team.owner);
    expect(changes.changed[0].size() == 1 && changes.changed[1].size() == 1 &&
               !changes.orderChanged && !changes.settingsChanged,
           "a changed frame and mask");

    // The common version of the changed frame stays in the file, for a conflict.
    const document::ComponentId frame2 = team.owner.frameMeta(2).id;
    const document::ComponentId common2 = team.owner.team()->common[0].at(frame2);
    const auto commonPictures = project::readCommonFramePictures(team.ownerPath, frame2, common2);
    const auto ownPictures =
        project::readCommonFramePictures(team.ownerPath, frame2, team.owner.frameMeta(2).revision);
    expect(commonPictures && commonPictures->colorizedSd.pixels[0] == oldColor && ownPictures &&
               ownPictures->colorizedSd.pixels[0] == 0xf81f,
           "the file keeps the frame's common version beside its own");
    expect(!project::readCommonFramePictures(team.ownerPath, frame2,
                                             document::ComponentId::generate()),
           "no other version");

    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "a1");
    expect(package.carries(ComponentKind::Frame, frame2) &&
               package.carries(ComponentKind::ComparisonMask,
                               team.owner.comparisonMaskMeta(1).id) &&
               !package.carries(ComponentKind::Frame, team.owner.frameMeta(3).id),
           "the package carries what changed");

    const team::MergePlan plan = team::planMerge(team.partner, package);
    expect(plan.problem.empty() && plan.conflictCount() == 0 &&
               itemOf(plan, ComponentKind::Frame, frame2)->action == MergeAction::Take,
           "the partner takes the frame: " + plan.problem);
    const auto merge = team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    expect(team.partner.frameDurationMs(2) == 777 &&
               team.partner.comparisonMaskPixel(1, 3, 3) == 1 &&
               team.partner.frameMeta(2) == team.owner.frameMeta(2),
           "with its content and its revision, author and time");
    save(team.partner, team.partnerPath, "enthusiast", 3000);
    expect(team.partner.frameMeta(2).author == "kraken" &&
               team::changesSinceCommon(team.partner).empty(),
           "a save there gives it no revision of its own: nothing to share");
    expect(!team::planMerge(team.partner, package).problem.empty(),
           "a package is merged once");

    // The partner's next package says it merged the owner's; the owner's change is common
    // then, as every member has it.
    team.partner.setFrameDurationMs(4, 40);
    const team::ChangePackage reply =
        share(team.partner, team.partnerPath, "enthusiast", 4000, "b1");
    expect(reply.merged.size() == 1 && reply.merged[0] == package.packageId,
           "the reply names the merged package");
    expect(!team::changesSinceCommon(team.owner).changed[0].empty(), "not common yet");
    (void)team::mergeChangePackage(team.owner, reply, {}, "kraken");
    expect(team.owner.frameDurationMs(4) == 40 && team.owner.team()->sent.empty() &&
               team::changesSinceCommon(team.owner).changed[0].count(frame2) == 0,
           "the owner's change is common, its package done");

    merge->revert(team.partner);
}

void testConflicts()
{
    for (const MergeChoice choice : {MergeChoice::Mine, MergeChoice::Theirs}) {
        Team team = startTeam();
        team.owner.setFrameDurationMs(3, 300);
        team.partner.setFrameDurationMs(3, 333);
        save(team.partner, team.partnerPath, "enthusiast", 2500);
        const team::ChangePackage package =
            share(team.owner, team.ownerPath, "kraken", 2000, "c1");
        const document::ComponentId frame3 = team.owner.frameMeta(3).id;
        const team::MergePlan plan = team::planMerge(team.partner, package);
        expect(plan.conflictCount() == 1 &&
                   itemOf(plan, ComponentKind::Frame, frame3)->action == MergeAction::Conflict,
               "both changed the frame: a conflict");
        team::MergeChoices choices;
        choices.components[frame3] = choice;
        const auto merge = team::mergeChangePackage(team.partner, package, choices, "enthusiast");
        expect(merge->counts().conflicts == 1 &&
                   team.partner.frameDurationMs(3) ==
                       (choice == MergeChoice::Theirs ? 300u : 333u),
               "the conflict keeps the side chosen");
        save(team.partner, team.partnerPath, "enthusiast", 5000);
        const bool shared = team::changesSinceCommon(team.partner).changed[0].count(frame3) > 0;
        expect(shared == (choice == MergeChoice::Mine),
               "kept, mine is shared next; taken, nothing is");
        if (choice == MergeChoice::Mine) {
            // The owner takes it without a conflict: it was based on the owner's version.
            const team::ChangePackage reply =
                share(team.partner, team.partnerPath, "enthusiast", 6000, "c2");
            const team::MergePlan back = team::planMerge(team.owner, reply);
            expect(itemOf(back, ComponentKind::Frame, frame3)->action == MergeAction::Take,
                   "the kept version goes back without a conflict");
        }
    }
}

void testAddDeleteSettingsAndUndo()
{
    Team team = startTeam();
    const std::size_t frames = team.owner.frameCount();
    const document::ComponentId deleted = team.owner.frameMeta(5).id;
    std::vector<std::size_t> remove = {5};
    (void)team.owner.removeFrames(remove);
    document::RemovedFrames added;
    added.indices = {2};
    added.frames.push_back(team.owner.makeUncolorizedFrame(
        document::makeIndexedFrame(team.owner.originalFrameSize(), 1), 50));
    added.tables = team.owner.recordTables();
    team.owner.insertFrames(std::move(added));
    const document::ComponentId newFrame = team.owner.frameMeta(2).id;
    document::ProjectLicense license;
    license.kind = document::LicenseKind::Cc0;
    team.owner.setLicense(license);
    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "d1");
    expect(package.orderChanged && package.settingsChanged &&
               package.deleted[0].count(deleted) == 1,
           "the order, the settings and the deletion are in the package");

    const ProjectDocument before = team.partner;
    const team::MergePlan plan = team::planMerge(team.partner, package);
    expect(plan.takeOrder && plan.takeSettings &&
               itemOf(plan, ComponentKind::Frame, deleted)->action == MergeAction::Delete &&
               itemOf(plan, ComponentKind::Frame, newFrame)->action == MergeAction::Add,
           "the partner takes the order and the settings, deletes and adds");
    const auto merge = team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    expect(team.partner.frameCount() == frames && team.partner.frameMeta(2).id == newFrame &&
               !team.partner.frameIndexOf(deleted) &&
               team.partner.license().kind == document::LicenseKind::Cc0,
           "the frame is added in its place, the other deleted, the license taken");
    save(team.partner, team.partnerPath, "enthusiast", 3000);
    const team::ChangeSet after = team::changesSinceCommon(team.partner);
    expect(after.empty(), "the partner has nothing of its own to share afterwards");

    merge->revert(team.partner);
    expect(team.partner.frameCount() == before.frameCount() &&
               team.partner.frameIndexOf(deleted) && *team.partner.team() == *before.team(),
           "undo brings the frames and the team state back");
}

// A changed ROM name reaches the partners with the settings, through the files.
void testRomName()
{
    Team team = startTeam();
    const std::string first = team.partner.romName();
    team.owner.setRomName("afm_113b");
    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "r1");
    const team::MergePlan plan = team::planMerge(team.partner, package);
    expect(package.settingsChanged && plan.takeSettings, "the settings are shared");
    const auto merge = team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    expect(team.partner.romName() == "afm_113b" && team.partner.firstRomName() == first,
           "the partner has the new ROM name");
    save(team.partner, team.partnerPath, "enthusiast", 3000);
    expect(team::changesSinceCommon(team.partner).empty(), "and nothing of its own to share");
    merge->revert(team.partner);
    expect(team.partner.romName() == first, "undoing the merge brings the old name back");
}

// Where the ambient lighting takes its colors from reaches the partners with the settings.
void testAmbientLightingSource()
{
    Team team = startTeam();
    document::SpeakerLightSettings lights = team.owner.speakerLights();
    lights.ambientFromHd = true;
    team.owner.setSpeakerLights(lights);
    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "l1");
    expect(package.settingsChanged && team::planMerge(team.partner, package).takeSettings,
           "the source of the ambient lighting is one of the settings");
    const auto merge = team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    expect(team.partner.speakerLights().ambientFromHd, "the partner takes it");
    save(team.partner, team.partnerPath, "enthusiast", 3000);
    expect(team::changesSinceCommon(team.partner).empty(), "and has nothing of its own to share");
    merge->revert(team.partner);
    expect(!team.partner.speakerLights().ambientFromHd, "undoing the merge takes it back");
}

// Release terms a partner fixed hold here too, whatever this copy's settings say.
void testFixedReleaseTerms()
{
    Team team = startTeam();
    team.owner.fixReleaseTerms();
    document::ProjectLicense license;
    license.kind = document::LicenseKind::Cc0;
    license.attribution = "Enthusiast";
    team.partner.setLicense(license);
    save(team.partner, team.partnerPath, "enthusiast", 1500);
    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "f1");
    expect(team::planMerge(team.partner, package).settingsConflict, "both changed the settings");
    const auto merge = team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    expect(team.partner.license().fixed && team.partner.hasPpucReleaseTerms() &&
               team.partner.license().attribution == "Enthusiast",
           "mine are kept, with the partner's fixed terms");
    merge->revert(team.partner);
    expect(team.partner.license().fixed, "also after an undo of the merge");
}

void testRefusals()
{
    Team team = startTeam();
    team.owner.setFrameDurationMs(1, 11);
    team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "e1");
    package.snapshotId = document::ComponentId::generate();
    expect(team::planMerge(team.partner, package).problem.find("snapshot") != std::string::npos,
           "a package of another snapshot is refused");
    ProjectDocument solo = ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    expect(!team::planMerge(solo, package).problem.empty(), "a solo project merges nothing");
    expect(!team::readChangePackage(team.ownerPath).package,
           "a project file is no change package");
}

void testClaims()
{
    Team team = startTeam();
    const document::ComponentId frame1 = team.owner.frameMeta(1).id;
    const document::ComponentId frame6 = team.owner.frameMeta(6).id;
    team::Claims claims;
    claims.claims.push_back({ComponentKind::Frame, frame6, "enthusiast", 500, false});
    team.owner.setFrameDurationMs(1, 10);
    save(team.owner, team.ownerPath, "kraken", 2000);
    const team::Claims mine = team::withMyClaims(
        claims, "kraken", team::changesSinceCommon(team.owner),
        {{ComponentKind::Background, team.owner.backgroundMeta(0).id}}, 2000);
    expect(mine.claims.size() == 3 && !mine.order && !mine.settings,
           "the partner's claim, the changed frame and the reservation");
    expect(team::partnerClaim(mine, ComponentKind::Frame, frame6, "kraken") &&
               team::partnerClaim(mine, ComponentKind::Frame, frame6, "kraken")->login ==
                   "enthusiast" &&
               !team::partnerClaim(mine, ComponentKind::Frame, frame1, "kraken") &&
               team::partnerClaim(mine, ComponentKind::Frame, frame1, "enthusiast"),
           "a claim is another member's or this one's");
    const team::Claims later =
        team::withMyClaims(mine, "kraken", team::changesSinceCommon(team.owner), {}, 9000);
    const auto claimOf = [&](const team::Claims& list, const document::ComponentId& id) {
        for (const team::Claim& claim : list.claims) {
            if (claim.id == id) {
                return claim;
            }
        }
        return team::Claim{};
    };
    expect(later.claims.size() == 2 && claimOf(later, frame1).sinceMs == 2000,
           "a claim keeps its time; a reservation given up is gone");
    expect(claimOf(later, frame1).revision == team.owner.frameMeta(1).revision,
           "a claim names the claimer's revision");

    team::Claims full = later;
    full.order = team::WholeClaim{"enthusiast", 700, 0x0123456789abcdefULL};
    full.lockBreak = team::LockBreak{"kraken", 800, document::ComponentId::generate()};
    std::string error;
    const std::optional<team::Claims> read = team::parseClaims(team::writeClaims(full), error);
    expect(read && *read == full, "the claims file reads back: " + error);
    expect(team::parseClaims("", error) == team::Claims{} &&
               !team::parseClaims("{\"claims\": [{\"kind\": \"frame\"}]}", error),
           "an empty file has no claims, a damaged one is refused");
}

}  // namespace

// Merged, a partner's change no longer keeps this copy off: the claim names the version this
// copy has as the common one now. A new version, or an edit not saved yet, does again.
void testMergedClaimsRelease()
{
    Team team = startTeam();
    const document::ComponentId frame2 = team.owner.frameMeta(2).id;
    team.owner.setFrameDurationMs(2, 222);
    (void)edit::moveFrames(team.owner, {6}, 0);
    save(team.owner, team.ownerPath, "kraken", 2000);
    const auto ownerClaims = [](const team::ChangeSet& changes) {
        return team::withMyClaims({}, "kraken", changes, {}, 2000);
    };
    const auto blocked = [&team, frame2](const team::Claims& claims) {
        const document::TeamState& common = *team.partner.team();
        const auto found = common.common[0].find(frame2);
        return team::blockingClaim(claims, ComponentKind::Frame, frame2, "enthusiast",
                                   found != common.common[0].end() ? found->second
                                                                   : document::ComponentId{}) !=
               nullptr;
    };
    const auto orderBlocked = [&team](const team::Claims& claims) {
        return team::wholeClaimBlocks(claims.order, "enthusiast",
                                      team::orderHash(team.partner.team()->commonOrder));
    };
    team::Claims claims = ownerClaims(team::changesSinceCommon(team.owner));
    expect(blocked(claims) && orderBlocked(claims),
           "before the merge the owner's frame and frame order are claimed");

    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "c1");
    (void)team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    save(team.partner, team.partnerPath, "enthusiast", 3000);
    expect(team.partner.frameDurationMs(*team.partner.frameIndexOf(frame2)) == 222 &&
               team::partnerClaim(claims, ComponentKind::Frame, frame2, "enthusiast"),
           "the owner still claims the frame (the partner has not acknowledged yet)");
    expect(!blocked(claims) && !orderBlocked(claims),
           "but merged, it keeps the partner off neither the frame nor the frame order");

    // The owner goes on with the frame: unsaved first, then saved.
    team::ChangeSet unsaved = team::changesSinceCommon(team.owner);
    unsaved.changed[0].insert_or_assign(frame2, document::ComponentId{});
    unsaved.orderHash = 0;
    claims = ownerClaims(unsaved);
    expect(blocked(claims) && orderBlocked(claims), "an edit not saved yet keeps the partner off");
    team.owner.setFrameDurationMs(team.owner.frameIndexOf(frame2).value(), 333);
    save(team.owner, team.ownerPath, "kraken", 4000);
    claims = ownerClaims(team::changesSinceCommon(team.owner));
    expect(blocked(claims), "a new version does");
}

// Each author's time: the session counts for the author, a partner's larger time is taken and
// the total grows by it; the times go through the project file and a shared change.
void testAuthorTimes()
{
    using Times = std::map<std::string, uint64_t>;
    document::ProjectTime time;
    time.open(10000, {{"kraken", 3000}});
    expect(time.totalMs(500) == 10500 &&
               time.authorsMs("enthusiast", 500) == Times{{"kraken", 3000}, {"enthusiast", 500}},
           "the session counts for its author and in the total");
    expect(time.authorsMs("", 500) == Times{{"kraken", 3000}}, "without a name for nobody");
    time.merge({{"kraken", 5000}, {"enthusiast", 400}}, "enthusiast", 500);
    expect(time.totalMs(500) == 12500 &&
               time.authorsMs("enthusiast", 500) == Times{{"kraken", 5000}, {"enthusiast", 500}},
           "the partner's larger time is taken, an older one of mine is not");
    time.merge({{"enthusiast", 500}}, "enthusiast", 800);
    expect(time.totalMs(800) == 12800, "my own time coming back adds nothing");
    time.merge({{"enthusiast", 2000}}, "enthusiast", 800);
    expect(time.totalMs(800) == 14000 &&
               time.authorsMs("enthusiast", 800).at("enthusiast") == 2000,
           "my time from another copy of mine is taken too");
    time.open(100, {{"kraken", 3000}});
    expect(time.totalMs(0) == 3000, "a total below the authors' sum counts their sum");

    // Through the project file.
    Team team = startTeam();
    document::ProjectSnapshot snapshot = team.owner.toSnapshot();
    snapshot.editorMetadata.authorTimeMs = {{"kraken", 7200000}, {"Ünal", 60000}};
    const std::string path = tempPath("times.cdmd");
    const legacy::LegacySaveResult saved =
        project::saveProjectFile(path, snapshot, project::ProjectFileOptions{"test"});
    expect(saved.ok, "saved: " + saved.error.message);
    const auto loaded = project::loadProjectDocument(path);
    expect(loaded.document &&
               loaded.document->editorMetadata().authorTimeMs ==
                   snapshot.editorMetadata.authorTimeMs,
           "the authors' times go through the project file");
    std::filesystem::remove(platform::pathFromUtf8(path));

    // Through a shared change.
    team.owner.setFrameDurationMs(2, 222);
    save(team.owner, team.ownerPath, "kraken", 2000);
    team::ChangePackage made = team::makeChangePackage(team.owner, "kraken", 2000);
    made.authorTimes = {{"kraken", 7200000}};
    const std::string packagePath = tempPath("times.cdmdchanges");
    expect(team::writeChangePackage(packagePath, made, "test").ok, "the package is written");
    const team::ChangePackageLoad read = team::readChangePackage(packagePath);
    expect(read.package && read.package->authorTimes == made.authorTimes,
           "and through a shared change");
    std::filesystem::remove(platform::pathFromUtf8(packagePath));
}

void testHistory()
{
    Team team = startTeam();
    const document::ComponentId deleted = team.owner.frameMeta(5).id;
    std::vector<std::size_t> remove = {5};
    (void)team.owner.removeFrames(remove);
    document::RemovedFrames added;
    added.indices = {2};
    added.frames.push_back(team.owner.makeUncolorizedFrame(
        document::makeIndexedFrame(team.owner.originalFrameSize(), 1), 50));
    added.tables = team.owner.recordTables();
    team.owner.insertFrames(std::move(added));
    const document::ComponentId newFrame = team.owner.frameMeta(2).id;
    team.owner.setFrameDurationMs(4, 333);
    const document::ComponentId changedFrame = team.owner.frameMeta(4).id;
    team.owner.setComparisonMaskPixel(1, 3, 3, 1);
    const team::ChangePackage package = share(team.owner, team.ownerPath, "kraken", 2000, "h1",
                                              "Fixed the 8-digit score: a frame and mask 1");
    expect(package.comment == "Fixed the 8-digit score: a frame and mask 1",
           "the comment goes through the package file");

    const document::TeamHistoryEntry entry = team::historyEntryOf(package);
    expect(entry.packageId == package.packageId && entry.author == "kraken" &&
               entry.createdMs == 2000 && entry.comment == package.comment &&
               entry.orderChanged && !entry.settingsChanged,
           "the entry has the package's author, time, comment and facts");
    expect(entry.added[0] == std::vector<document::ComponentId>{newFrame} &&
               entry.changed[0] == std::vector<document::ComponentId>{changedFrame} &&
               entry.deleted[0] == std::vector<document::ComponentId>{deleted} &&
               entry.changed[1].size() == 1 && entry.added[1].empty() &&
               entry.changed[2].empty() && entry.changed[3].empty() && entry.changed[4].empty(),
           "the entry has what the package added, changed and deleted, not what came along");

    expect(team.partner.team()->history.empty(), "nothing in the history before the merge");
    const ProjectDocument before = team.partner;
    const auto merge = team::mergeChangePackage(team.partner, package, {}, "enthusiast");
    expect(team.partner.team()->history == std::vector<document::TeamHistoryEntry>{entry},
           "the merge records the package in the history");
    const std::vector<team::HistoryChange> changes =
        team::describeHistoryEntry(team.partner.team()->history[0], team.partner);
    using What = team::HistoryChange::What;
    expect(changes.size() == 4 && changes[0].kind == ComponentKind::Frame &&
               changes[0].what == What::Added &&
               changes[0].numbers == std::vector<std::size_t>{2} && changes[0].missing == 0 &&
               changes[1].what == What::Changed &&
               changes[1].numbers == std::vector<std::size_t>{4} &&
               changes[2].what == What::Deleted && changes[2].numbers.empty() &&
               changes[2].missing == 1 && changes[2].count() == 1 &&
               changes[3].kind == ComponentKind::ComparisonMask &&
               changes[3].what == What::Changed &&
               changes[3].numbers == std::vector<std::size_t>{1},
           "the description has the numbers in the project now");

    // The history is saved with the project.
    save(team.partner, team.partnerPath, "enthusiast", 3000);
    const ProjectDocument reloaded = load(team.partnerPath);
    expect(reloaded.team() && reloaded.team()->history == team.partner.team()->history,
           "the history goes through the project file");

    // Recorded once, and undone with the merge.
    document::TeamState state = *team.partner.team();
    team::recordInHistory(state, package);
    expect(state.history.size() == 1, "a package is recorded once");
    merge->revert(team.partner);
    expect(team.partner.team()->history.empty() && *team.partner.team() == *before.team(),
           "undoing the merge takes it out of the history");
}

// One author on two computers: the copy taken to the laptop becomes the member
// "kraken.laptop"; the desktop and the laptop share and merge as partners do, and a change is
// common only once the laptop merged it too.
void testTwoComputers()
{
    expect(team::memberLogin("kraken.laptop") == "kraken" &&
               team::memberComputer("kraken.laptop") == "laptop" &&
               team::memberLogin("kraken") == "kraken" && team::memberComputer("kraken").empty(),
           "a member is a login, or one of its computers");
    expect(team::computerName("Kraken's iMac.local") == "kraken-s-imac-local" &&
               team::computerName("  ..  ").empty() &&
               team::computerName(std::string(40, 'a')).size() == 24,
           "a computer's name is made of letters, digits and hyphens");

    Team team = startTeam();
    team.owner.setFrameDurationMs(2, 222);
    const team::ChangePackage day = share(team.owner, team.ownerPath, "kraken", 2000, "d1");

    // In the evening the project file goes to the laptop.
    const std::string laptopPath = tempPath("kraken-laptop.cdmd");
    std::filesystem::copy_file(platform::pathFromUtf8(team.ownerPath),
                               platform::pathFromUtf8(laptopPath),
                               std::filesystem::copy_options::overwrite_existing);
    ProjectDocument laptop = load(laptopPath);
    expect(!team::changesSinceCommon(laptop).empty(), "the copy has the desktop's changes");
    laptop.setTeam(team::onAnotherComputer(laptop, "kraken.laptop", "laptop-id"));
    save(laptop, laptopPath, "kraken", 2500);
    laptop = load(laptopPath);
    const document::TeamState& onLaptop = *laptop.team();
    expect(onLaptop.member == "kraken.laptop" && onLaptop.computerId == "laptop-id" &&
               onLaptop.members ==
                   std::vector<std::string>{"kraken", "enthusiast", "kraken.laptop"} &&
               onLaptop.sent.empty() &&
               std::find(onLaptop.mergedPackages.begin(), onLaptop.mergedPackages.end(),
                         day.packageId) != onLaptop.mergedPackages.end(),
           "the laptop is a member of its own and has the desktop's package: " +
               onLaptop.member);
    expect(team::changesSinceCommon(laptop).empty(),
           "nothing on the laptop is a change of its own: it claims nothing");

    // The laptop names itself in the claims, so that the others wait for it.
    const team::Claims claims =
        team::withMyClaims({}, "kraken.laptop", team::changesSinceCommon(laptop), {}, 2600);
    expect(claims.computers == std::vector<std::string>{"kraken.laptop"},
           "the laptop is listed in the claims");
    std::string error;
    expect(team::parseClaims(team::writeClaims(claims), error) == claims,
           "and that goes through claims.json");
    expect(team::withMyClaims(claims, "enthusiast", {}, {}, 2700).computers == claims.computers,
           "the others keep it");

    // The partner merges the desktop's package. The desktop knows of the laptop from the
    // claims: the change is not common before the laptop merged it too.
    (void)team::mergeChangePackage(team.partner, day, {}, "enthusiast");
    team.partner.setFrameDurationMs(6, 66);
    const team::ChangePackage reply =
        share(team.partner, team.partnerPath, "enthusiast", 3000, "e1");
    (void)team::mergeChangePackage(team.owner, reply, {}, "kraken", claims.computers);
    expect(team.owner.team()->sent.size() == 1 &&
               std::find(team.owner.team()->members.begin(), team.owner.team()->members.end(),
                         "kraken.laptop") != team.owner.team()->members.end(),
           "the desktop waits for the laptop");

    // The laptop's evening work goes to the desktop; it names the desktop's package as merged.
    laptop.setFrameDurationMs(3, 333);
    const team::ChangePackage evening = share(laptop, laptopPath, "kraken.laptop", 4000, "l1");
    expect(evening.author == "kraken.laptop" &&
               std::find(evening.merged.begin(), evening.merged.end(), day.packageId) !=
                   evening.merged.end(),
           "the laptop's package says it has the desktop's");
    const team::MergePlan plan = team::planMerge(team.owner, evening);
    expect(plan.problem.empty() && plan.conflictCount() == 0, "no conflict: " + plan.problem);
    (void)team::mergeChangePackage(team.owner, evening, {}, "kraken");
    expect(team.owner.frameDurationMs(3) == 333 && team.owner.team()->sent.empty() &&
               team::changesSinceCommon(team.owner).changed[0].empty(),
           "the desktop takes it, and its own change is common now");
    (void)team::mergeChangePackage(laptop, reply, {}, "kraken.laptop");
    expect(laptop.frameDurationMs(6) == 66, "the laptop merges the partner's too");
    (void)team::mergeChangePackage(team.partner, evening, {}, "enthusiast");
    expect(team.partner.frameDurationMs(3) == 333 &&
               std::find(team.partner.team()->members.begin(),
                         team.partner.team()->members.end(),
                         "kraken.laptop") != team.partner.team()->members.end(),
           "and the partner the laptop's, which it counts as a member then");
    document::TeamState state = *team.partner.team();
    const std::vector<std::string> members = state.members;
    team::addComputers(state, {"stranger.pc", "kraken", "kraken.laptop"});
    expect(state.members == members, "only another computer of a member joins, once");
    std::filesystem::remove(platform::pathFromUtf8(laptopPath));
}

void runTeamTests()
{
    testStart();
    testTakeAndAcknowledge();
    testConflicts();
    testAddDeleteSettingsAndUndo();
    testRomName();
    testAmbientLightingSource();
    testFixedReleaseTerms();
    testRefusals();
    testClaims();
    testMergedClaimsRelease();
    testAuthorTimes();
    testHistory();
    testTwoComputers();
}
