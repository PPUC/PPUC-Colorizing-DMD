// The version suggested for an exported cROMc: how much is colorized, what changed since the
// last export, and the version in the cROMc's text.

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "RuntimeFixtures.h"
#include "document/ProjectLicense.h"
#include "edit/ExportVersion.h"
#include "project/ProjectFile.h"

namespace {

using namespace colorizing;
using edit::ExportState;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: export version: " << message << '\n';
        std::exit(1);
    }
}

void expectSuggestion(const ExportState& state,
                      const std::string& previous,
                      const std::string& expected)
{
    const std::string got = edit::suggestedExportVersion(state, previous);
    expect(got == expected, "after \"" + previous + "\": " + got + " instead of " + expected);
}

void testSuggestions()
{
    const auto state = [](std::size_t colorized, std::size_t changed, bool anyChange = true) {
        return ExportState{1000, colorized, changed, anyChange};
    };
    // A first export: by the share, never 1.0.
    expectSuggestion(state(0, 0), "", "0.01");
    expectSuggestion(state(500, 0), "", "0.47");
    expectSuggestion(state(1000, 0), "", "0.95");
    expectSuggestion(ExportState{}, "", "0.01");
    // Nothing changed.
    expectSuggestion(state(1000, 0, false), "0.95", "0.95");
    // Below 1.0.
    expectSuggestion(state(500, 1), "0.47", "0.48");
    expectSuggestion(state(800, 300), "0.47", "0.76");
    expectSuggestion(state(1000, 1), "0.9", "0.95");
    expectSuggestion(state(1000, 1), "0.98", "0.99");
    expectSuggestion(state(1000, 500), "0.99", "0.99.1");
    expectSuggestion(state(1000, 500), "0.99.1", "0.99.2");
    expectSuggestion(state(1000, 500), "0.4.2", "0.4.3");
    // From 1.0 on.
    expectSuggestion(state(1000, 99), "1.0", "1.0.1");
    expectSuggestion(state(1000, 0), "1.0.1", "1.0.2");
    expectSuggestion(state(1000, 100), "1.0.2", "1.1");
    expectSuggestion(state(1000, 5), "v2", "v2.0.1");
    // The author's own form.
    expectSuggestion(state(1000, 100), "final", "final");
    expectSuggestion(state(1000, 100), "1.0 beta", "1.0 beta");

    expect(edit::cleanExportVersion("  1.0\n beta ") == "1.0 beta", "one line");
    std::string umlauts;
    for (int i = 0; i < 40; ++i) {
        umlauts += "\xc3\xbc";
    }
    expect(edit::cleanExportVersion(umlauts) == umlauts.substr(0, 64),
           "cut to 32 whole characters");
}

void stamp(document::ProjectDocument& document, int64_t ms)
{
    project::ProjectFileOptions options;
    options.stamp = project::RevisionStamp{"Kraken", ms};
    std::vector<document::StampedMeta> stamped;
    project::forEachProjectEntry(document.toSnapshot(), options,
                                 [](const std::string&, const std::string&) {}, &stamped);
    document.adoptComponentMeta(stamped);
}

void testState()
{
    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 4);
    // A blank screen has nothing to colorize.
    for (uint8_t& pixel : snapshot.frames[3].originalSd.pixels) {
        pixel = 0;
    }
    for (uint16_t& pixel : snapshot.frames[3].colorizedSd.pixels) {
        pixel = 0;
    }
    document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(std::move(snapshot));
    stamp(document, 1000);
    ExportState state = edit::exportState(document);
    expect(state.frames == 3 && state.anyChange && state.changed == 0,
           "a first export: " + std::to_string(state.frames) + " frames");

    document.setLastExport({"0.95", 2000, edit::exportContentHash(document)});
    expect(document.isDirty(), "the project keeps the export");
    stamp(document, 3000);
    state = edit::exportState(document);
    expect(!state.anyChange && state.changed == 0, "nothing changed since");

    document.setColorizedPixel(1, render::Resolution::Sd, 0, 0, 0x1234);
    stamp(document, 3000);
    state = edit::exportState(document);
    expect(state.anyChange && state.changed == 1,
           "one frame changed: " + std::to_string(state.changed));
}

void testText()
{
    expect(document::colorizationText("afm_113b", {}, {}, "0.95")
                   .rfind("Serum colorization\nROM: afm_113b\nVersion: 0.95\nAuthor: ", 0) == 0,
           "the cROMc's text names the version");
    expect(document::colorizationText("afm_113b", {}).find("Version:") == std::string::npos,
           "and none without one");
}

}  // namespace

void runExportVersionTests()
{
    testSuggestions();
    testState();
    testText();
}
