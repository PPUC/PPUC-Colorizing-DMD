#pragma once

#include <cstdint>
#include <istream>
#include <memory>
#include <optional>
#include <string>

namespace colorizing::importing {

enum class DumpFileKind {
    // The dump with the shades.
    Shades,
    // The luminance dump of the same recording (FrameDumpReader.h).
    Luminance,
    // What the display showed in the same recording (ColoredDumpReader.h), as ".565.txt" and
    // as ".888.txt".
    Colored565,
    Colored888,
};

// A frame dump file opened for reading: a dump as it is, or one compressed as gzip (.gz) or in
// a zip archive (.zip), decompressed while it is read. Which it is is told by the first bytes,
// not by the name. A zip may hold the dumps of one recording: of the entries whose names end in
// ".txt", the first that ends in ".lum.txt" is the luminance dump, the first that ends in
// ".565.txt" or ".888.txt" the colored dump of that kind, and the first that ends in none of
// these is the dump. A zip without a ".txt" entry has its first file taken for the dump.
struct DumpFile {
    std::unique_ptr<std::istream> stream;
    // The bytes the stream gives (the uncompressed dump), for a progress display; 0 when it is
    // not known.
    uint64_t sizeBytes = 0;
    // The zip entry read; empty otherwise.
    std::string entryName;
    // Why the file cannot be read; empty when stream is set.
    std::string error;

    [[nodiscard]] bool ok() const { return stream != nullptr; }
};

[[nodiscard]] DumpFile openDumpFile(const std::string& path,
                                    DumpFileKind kind = DumpFileKind::Shades);

// The luminance dump that belongs to a dump, for a proposal: the dump's own path if it is a
// zip that holds one, otherwise a file beside it named like it with ".lum" before its ".txt"
// ("game.txt" and "game.lum.txt", "game.txt.gz" and "game.lum.txt.gz"). Empty if there is none.
[[nodiscard]] std::string luminanceDumpFor(const std::string& dumpPath);

// The colored dump that belongs to a dump, found in the same way: in the dump's own zip, or
// beside it as "game.565.txt" or "game.888.txt" for "game.txt". Of both, the 565 one, which has
// libserum's own colors.
struct ColoredDumpFile {
    std::string path;
    DumpFileKind kind = DumpFileKind::Colored565;
};
[[nodiscard]] std::optional<ColoredDumpFile> coloredDumpFor(const std::string& dumpPath);

// The dump a file chosen for it stands for: for a colored dump ("game.565.txt") the dump beside
// it ("game.txt") when there is one, otherwise the path itself.
[[nodiscard]] std::string dumpOfColoredDump(const std::string& path);

}  // namespace colorizing::importing
