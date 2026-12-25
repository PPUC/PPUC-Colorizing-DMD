// The project's license: the document, its undo step and the .cRPX chunk LICN.

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "RuntimeFixtures.h"
#include "edit/LicenseEdits.h"
#include "edit/RomNameEdits.h"
#include "team/TeamChanges.h"
#include "legacy/LegacyProjectFileReader.h"
#include "platform/Utf8Path.h"
#include "project/ProjectFile.h"
#include "ProjectTestFiles.h"

namespace test_files = colorizing::test_files;

namespace {

using namespace colorizing;
using document::LicenseKind;
using document::ProjectLicense;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: license: " << message << '\n';
        std::exit(1);
    }
}

ProjectLicense makeLicense()
{
    ProjectLicense license;
    license.kind = LicenseKind::CcByNcSa;
    license.attribution = "Kraken & D\xc3\xa9j\xc3\xa0 Vu";
    license.url = "https://example.org/colorization";
    return license;
}

void testNames()
{
    expect(document::licenseShortName(LicenseKind::CcBySa) == "CC BY-SA 4.0" &&
               document::licenseShortName(LicenseKind::Cc0) == "CC0 1.0" &&
               document::licenseShortName(LicenseKind::Custom).empty(),
           "the licenses' short names");
    expect(document::licenseDeedUrl(LicenseKind::CcByNc) ==
                   "https://creativecommons.org/licenses/by-nc/4.0/" &&
               document::licenseDeedUrl(LicenseKind::AllRightsReserved).empty(),
           "the Creative Commons deeds");
    expect(!ProjectLicense{}.isSet() && makeLicense().isSet(), "a license is set or not");
}

void testDocumentAndUndo()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    expect(!document.license().isSet(), "a project starts without a license");
    const uint64_t revision = document.revision();
    const auto command = edit::setLicense(document, makeLicense());
    expect(command && document.license() == makeLicense() && document.isDirty() &&
               document.revision() != revision,
           "setting the license changes the project");
    expect(edit::setLicense(document, makeLicense()) == nullptr,
           "setting the same license is no step");
    command->revert(document);
    expect(!document.license().isSet(), "undo takes the license back");
    command->apply(document);
    expect(document.license() == makeLicense(), "redo sets it again");
    expect(document.toSnapshot().license == makeLicense(), "a snapshot carries it");

    ProjectLicense unknown;
    unknown.kind = static_cast<LicenseKind>(document::kLastLicenseKind + 1);
    bool refused = false;
    try {
        (void)edit::setLicense(document, unknown);
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    expect(refused && document.license() == makeLicense(), "an unknown kind is refused");
}

// The ROM name can be changed; the first one is remembered until it is set again.
void testRomName()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 2));
    const std::string first = document.romName();
    const uint64_t settings = team::settingsHash(document);
    const auto command = edit::setRomName(document, "afm_113b");
    expect(command && document.romName() == "afm_113b" && document.firstRomName() == first &&
               document.isDirty() && team::settingsHash(document) != settings,
           "changing the ROM name changes the project and its settings");
    expect(edit::setRomName(document, "afm_113b") == nullptr, "the same name is no step");

    const document::ProjectDocument loaded =
        document::ProjectDocument::fromSnapshot(document.toSnapshot());
    expect(loaded.romName() == "afm_113b" && loaded.firstRomName() == first &&
               team::settingsHash(loaded) == team::settingsHash(document),
           "a snapshot carries both names");
    for (const std::string& name : {std::string(), std::string("a/b"), std::string(64, 'a')}) {
        bool refused = false;
        try {
            (void)edit::setRomName(document, name);
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        expect(refused && document.romName() == "afm_113b", "a name no file can have is refused");
    }
    command->revert(document);
    expect(document.romName() == first && document.firstRomName() == first &&
               team::settingsHash(document) == settings,
           "undo leaves no trace in the settings");
    command->apply(document);
    expect(document.romName() == "afm_113b", "redo changes it again");
}

std::filesystem::path tempPath(const std::string& suffix)
{
    static int counter = 0;
    static const std::string run =
        std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    return std::filesystem::temp_directory_path() /
           ("colorizing_qt_v2_license_" + run + "_" + std::to_string(counter++) + suffix);
}

std::vector<char> readFile(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::vector<char>(std::istreambuf_iterator<char>(in), {});
}

void writeFile(const std::filesystem::path& path, const std::vector<char>& bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

// Where the chunk LICN starts in the file, or npos.
std::size_t chunkStart(const std::vector<char>& bytes)
{
    const std::string text(bytes.begin(), bytes.end());
    return text.rfind("LICN");
}

void testFiles()
{
    document::ProjectSnapshot snapshot;
    snapshot.license = makeLicense();
    snapshot.license.customText = "Kept text\nof two lines";
    // The fixed files of a project with that license; the cRPX is changed below, so a copy.
    const std::filesystem::path cromPath = test_files::legacyFixturePath("license.cROM");
    const std::filesystem::path crpxPath = tempPath(".cRPX");
    std::filesystem::copy_file(test_files::legacyFixturePath("license.cRPX"), crpxPath);
    const legacy::LegacyProjectPaths paths{platform::utf8FromPath(cromPath),
                                           platform::utf8FromPath(crpxPath)};
    legacy::LegacyLoadResult loaded = legacy::LegacyProjectFileReader().load(paths);
    expect(loaded.ok && loaded.snapshot.license == snapshot.license,
           "and loads with its license (chunk LICN)");

    // A kind of a later editor is read as a custom license with its texts.
    std::vector<char> bytes = readFile(crpxPath);
    const std::size_t start = chunkStart(bytes);
    expect(start != std::string::npos, "the .cRPX has the chunk");
    bytes[start + 16] = 99;
    writeFile(crpxPath, bytes);
    loaded = legacy::LegacyProjectFileReader().load(paths);
    expect(loaded.ok && loaded.snapshot.license.kind == LicenseKind::Custom &&
               loaded.snapshot.license.attribution == snapshot.license.attribution,
           "an unknown kind is read as a custom license");

    // A text longer than the chunk.
    bytes[start + 16 + 4] = 0x7f;
    writeFile(crpxPath, bytes);
    loaded = legacy::LegacyProjectFileReader().load(paths);
    expect(!loaded.ok && loaded.error.message.find("license") != std::string::npos,
           "a damaged chunk is refused: " + loaded.error.message);

    std::filesystem::remove(crpxPath);
}

bool contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

// The kinds the editor offers allow no changes; their terms say what the choices allow.
void testTermsAndText()
{
    expect(!document::licenseAllowsChanges(LicenseKind::CcByNcNd) &&
               !document::licenseAllowsChanges(LicenseKind::PpucColorization) &&
               document::licenseAllowsChanges(LicenseKind::CcBySa),
           "which kinds allow changes");
    expect(document::licenseShortName(LicenseKind::CcByNcNd) == "CC BY-NC-ND 4.0" &&
               document::licenseDeedUrl(LicenseKind::CcByNd) ==
                   "https://creativecommons.org/licenses/by-nd/4.0/",
           "the no-changes Creative Commons licenses");

    ProjectLicense cc;
    cc.kind = LicenseKind::CcByNcNd;
    std::string terms;
    for (const std::string& term : document::licenseTerms(cc)) {
        terms += term + "\n";
    }
    expect(contains(terms, "not commercially") && !contains(terms, "CC+"),
           "CC BY-NC-ND without the permission");
    cc.commercialWithPpucDmd = true;
    terms.clear();
    for (const std::string& term : document::licenseTerms(cc)) {
        terms += term + "\n";
    }
    expect(contains(terms, "Additional permission (CC+)") &&
               contains(terms, "a PPUC/DMD, one of the devices listed at https://ppuc.org or "
                               "https://ppucdmd.org") &&
               contains(terms, "any device not listed there, for example PIN2DMD or PIN2DMD MMI"),
           "and with the CC+ permission for a PPUC/DMD, the devices listed at ppuc.org or "
           "ppucdmd.org");

    ProjectLicense ppuc;
    ppuc.kind = LicenseKind::PpucColorization;
    ppuc.attribution = "Kraken";
    ppuc.url = "https://example.org/colorization";
    ppuc.contact = "kraken@example.org";
    ppuc.realMachinesOnlyPpucDmd = true;
    const std::string text = document::colorizationText("afm_113b", ppuc);
    expect(text.rfind("Serum colorization\nROM: afm_113b\nAuthor: Kraken\n"
                      "Contact: kraken@example.org\n"
                      "License: PPUC Colorization License 1.0, PPUC/DMD only\n",
                      0) == 0,
           "the text starts with its fields: " + text);
    expect(contains(text, "On a real pinball machine the colorization may be used only "
                              "with a PPUC/DMD") &&
               contains(text, "Link: https://example.org/colorization") &&
               contains(text, "License URL: https://ppuc.org/docs/colorization_license/\n"),
           "the PPUC license's choices");
    expect(contains(text, "Do not change this file") &&
               contains(text, "do not remove or change its signature") &&
               contains(text, "join the Serum community") &&
               contains(text, "Modified or re-signed versions are not authorized") &&
               contains(text, "together with its author (contact: kraken@example.org).") &&
               !contains(text, "AI assistants"),
           "the terms every cROMc carries");
    expect(contains(document::colorizationText("afm_113b", ProjectLicense{}),
                    "Author: not named\n"),
           "a text without an author says so");
    // The PPUC license speaks of real pinball machines, not of commercial use. An earlier
    // project's commercial choice restricts real machines, named once.
    ProjectLicense earlier = ppuc;
    earlier.realMachinesOnlyPpucDmd = false;
    earlier.commercialWithPpucDmd = true;
    for (const ProjectLicense& license : {ppuc, earlier}) {
        std::string ppucTerms;
        for (const std::string& term : document::licenseTerms(license)) {
            ppucTerms += term + "\n";
        }
        expect(!contains(ppucTerms, "ommercial") &&
               ppucTerms.find("PIN2DMD MMI") == ppucTerms.rfind("PIN2DMD MMI") &&
               contains(ppucTerms, "On a real pinball machine the colorization may be used "
                                   "only with a PPUC/DMD"),
               "the PPUC license without commercial use: " + ppucTerms);
    }
    expect(document::licenseName(earlier) == "PPUC Colorization License 1.0, PPUC/DMD only",
           "an earlier commercial choice names the PPUC/DMD only variant");
    earlier.commercialWithPpucDmd = false;
    expect(document::licenseName(earlier) == "PPUC Colorization License 1.0" &&
               contains(document::colorizationText("afm_113b", earlier),
                        "License: PPUC Colorization License 1.0\n"),
           "without the option the license's plain name");
    std::string free;
    for (const std::string& term : document::licenseTerms(earlier)) {
        free += term + "\n";
    }
    expect(!contains(free, "PPUC/DMD"), "without the choice no device is named: " + free);
    expect(!contains(document::colorizationText("afm_113b", ProjectLicense{}), "Contributors") &&
               contains(document::colorizationText("afm_113b", ppuc, {"A", "B"}),
                        "Contact: kraken@example.org\nContributors: A, B\n"),
           "the contributors after the contact, only when there are some");
}

// Who worked on a project, by the change information of its components.
void testComponentAuthors()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    snapshot.frames[0].meta.author = "Markus";
    snapshot.frames[1].meta.author = "Kraken";
    snapshot.frames[2].meta.author = "Markus";
    document::PaletteRecord palette;
    palette.meta.author = "Pastor";
    snapshot.palettes.push_back(palette);
    expect(document::componentAuthors(snapshot) ==
               std::vector<std::string>{"Markus", "Kraken", "Pastor"},
           "each author once, in the order met");
}

// The project file keeps the new kinds and their choices.
void testProjectFile()
{
    document::ProjectSnapshot snapshot =
        document::ProjectDocument::fromSnapshot(
            runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 1))
            .toSnapshot();
    snapshot.license.kind = LicenseKind::PpucColorization;
    snapshot.license.commercialWithPpucDmd = true;
    snapshot.license.realMachinesOnlyPpucDmd = true;
    snapshot.license.contact = "Discord: kraken";
    const std::filesystem::path path = tempPath(".cdmd");
    const legacy::LegacySaveResult saved =
        project::saveProjectFile(platform::utf8FromPath(path), snapshot, {"test"});
    expect(saved.ok, "saved: " + saved.error.message);
    const legacy::LegacyLoadResult loaded =
        project::loadProjectFile(platform::utf8FromPath(path));
    expect(loaded.ok && loaded.snapshot.license == snapshot.license,
           "the PPUC license, its choices and the contact come back");
    std::filesystem::remove(path);
}

// PPUC-CL-1.0-PDO and the signature, fixed for a project: nothing takes them back.
void testFixedTerms()
{
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 1));
    expect(!document.hasPpucReleaseTerms(), "a project starts without the terms");
    const document::ProjectDocument before = document;
    const auto chosen = edit::setLicense(document, makeLicense());
    document::ColorizationSettings unsignedSettings;
    unsignedSettings.signCromc = false;
    document.setColorizationSettings(unsignedSettings);

    document.fixReleaseTerms();
    const auto holds = [&document]() {
        return document.license().fixed && document.hasPpucReleaseTerms() &&
               document::licenseName(document.license()) ==
                   "PPUC Colorization License 1.0, PPUC/DMD only";
    };
    expect(holds() && document.license().attribution == makeLicense().attribution,
           "the license and the signature are fixed, the author stays named");
    chosen->revert(document);
    expect(holds() && document.license().attribution.empty(),
           "undoing the earlier choice of a license keeps them");
    document.setColorizationSettings(unsignedSettings);
    expect(holds(), "signing cannot be turned off");
    document.setColorizationSettings(std::nullopt);
    expect(holds(), "nor by having no settings");
    ProjectLicense other = makeLicense();
    other.contact = "kraken@example.org";
    document.setLicense(other);
    expect(holds() && document.license().url == other.url &&
               document.license().contact == other.contact,
           "another license is not taken, the link and the contact are");
    document.restoreState(before);
    expect(holds(), "an undo that brings an earlier state back keeps them");

    const std::filesystem::path path = tempPath(".cdmd");
    expect(project::saveProjectFile(platform::utf8FromPath(path), document.toSnapshot(), {"test"})
               .ok,
           "saved");
    legacy::LegacyLoadResult loaded = project::loadProjectFile(platform::utf8FromPath(path));
    std::filesystem::remove(path);
    expect(loaded.ok && loaded.snapshot.license.fixed, "the project file keeps them");
    loaded.snapshot.license.kind = LicenseKind::CcBy;
    loaded.snapshot.colorizationSettings = unsignedSettings;
    document = document::ProjectDocument::fromSnapshot(std::move(loaded.snapshot));
    expect(holds(), "and a file that says otherwise is read with them");
}

}  // namespace

void runLicenseTests()
{
    testFixedTerms();
    testNames();
    testDocumentAndUndo();
    testRomName();
    testFiles();
    testTermsAndText();
    testProjectFile();
    testComponentAuthors();
}
