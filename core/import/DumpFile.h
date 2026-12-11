#pragma once

#include <cstdint>
#include <istream>
#include <memory>
#include <string>

namespace colorizing::importing {

enum class DumpFileKind {
    // The dump with the shades.
    Shades,
    // The luminance dump of the same recording (FrameDumpReader.h).
    Luminance,
};

// A frame dump file opened for reading: a dump as it is, or one compressed as gzip (.gz) or in
// a zip archive (.zip), decompressed while it is read. Which it is is told by the first bytes,
// not by the name. A zip may hold the dump and its luminance dump: of the entries whose names
// end in ".txt", the first that ends in ".lum.txt" is the luminance dump and the first that
// does not is the dump. A zip without such an entry has no luminance dump, and its first file
// is taken for the dump.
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

}  // namespace colorizing::importing
