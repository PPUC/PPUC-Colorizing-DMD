#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <istream>
#include <optional>
#include <string>
#include <vector>

#include "document/ProjectDocument.h"
#include "import/FrameDumpReader.h"

namespace colorizing::importing {

// A colored dump is what a machine showed, written by libdmdutil beside the dump of the same
// recording: "<name>.565.txt" with four hexadecimal digits per pixel (RGB565) or
// "<name>.888.txt" with six (RGB888), otherwise laid out like a dump (FrameDumpReader.h).
//
// Its frames have the size of the picture on the display, such as 256x64 for a game with 128x32
// frames, and each may have another one. Their times are those of the dump's clock. A picture is
// written when it changes, so a color rotation or a scene gives pictures between two frames of
// the dump, and a frame of the dump that changes nothing on the display gives none.

// One picture, packed: a recording has thousands of them.
class ColoredDumpFrame {
public:
    ColoredDumpFrame(uint32_t timecode, render::Size size, const std::vector<uint16_t>& pixels);

    [[nodiscard]] uint32_t timecode() const { return m_timecode; }
    [[nodiscard]] render::Size size() const { return m_size; }
    [[nodiscard]] document::Rgb565Frame picture() const;

private:
    uint32_t m_timecode = 0;
    render::Size m_size{0, 0};
    std::vector<char> m_packed;
};

struct ColoredDump {
    // In the order of their times.
    std::vector<ColoredDumpFrame> frames;
    // Where the dump cannot be read any further; the frames are those before it. A last frame
    // the dump ends inside of is left out without being damage, as in FrameDumpReader.
    std::optional<DumpError> damage;
    // Empty when the dump has frames.
    std::string error;
    bool cancelled = false;

    // The picture on the display at a time of the dump's clock: the last one that is not
    // later. nullptr before the first picture and after the last one, where the recording does
    // not tell any more what the display showed.
    [[nodiscard]] const ColoredDumpFrame* shownAt(uint32_t timecode) const;
};

// digitsPerPixel: 4 (RGB565) or 6 (RGB888, whose colors are taken as RGB565). `progress` is
// called now and then with the bytes read; returning false stops reading.
[[nodiscard]] ColoredDump readColoredDump(std::istream& stream,
                                          std::size_t digitsPerPixel,
                                          const std::function<bool(uint64_t)>& progress = {});

}  // namespace colorizing::importing
