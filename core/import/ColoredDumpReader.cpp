#include "import/ColoredDumpReader.h"

#include <algorithm>
#include <string_view>
#include <utility>

namespace colorizing::importing {

namespace {

// No display is larger; a longer line is no row.
constexpr std::size_t kMaxWidth = 1024;
constexpr std::size_t kMaxHeight = 512;

int hexValue(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

std::optional<uint32_t> parseHex(std::string_view digits)
{
    uint32_t value = 0;
    for (char c : digits) {
        const int digit = hexValue(c);
        if (digit < 0) {
            return std::nullopt;
        }
        value = (value << 4) | static_cast<uint32_t>(digit);
    }
    return value;
}

bool isTimecode(std::string_view line)
{
    return line.size() > 2 && line.size() <= 10 && line[0] == '0' &&
           (line[1] == 'x' || line[1] == 'X');
}

uint16_t rgb565Of(uint32_t rgb888)
{
    return static_cast<uint16_t>(((rgb888 >> 8) & 0xf800) | ((rgb888 >> 5) & 0x07e0) |
                                 ((rgb888 >> 3) & 0x001f));
}

}  // namespace

ColoredDumpFrame::ColoredDumpFrame(uint32_t timecode,
                                   render::Size size,
                                   const std::vector<uint16_t>& pixels)
    : m_timecode(timecode),
      m_size(size),
      m_packed(document::compact_storage::pack(pixels.data(), pixels.size() * sizeof(uint16_t)))
{
}

document::Rgb565Frame ColoredDumpFrame::picture() const
{
    document::Rgb565Frame frame = document::makeRgb565Frame(m_size);
    if (!document::compact_storage::unpack(m_packed, frame.pixels.data(),
                                           frame.pixels.size() * sizeof(uint16_t))) {
        return {};
    }
    return frame;
}

const ColoredDumpFrame* ColoredDump::shownAt(uint32_t timecode) const
{
    if (frames.empty() || timecode > frames.back().timecode()) {
        return nullptr;
    }
    const auto later = std::upper_bound(
        frames.begin(), frames.end(), timecode,
        [](uint32_t time, const ColoredDumpFrame& frame) { return time < frame.timecode(); });
    return later == frames.begin() ? nullptr : &*std::prev(later);
}

ColoredDump readColoredDump(std::istream& stream,
                            std::size_t digitsPerPixel,
                            const std::function<bool(uint64_t)>& progress)
{
    ColoredDump dump;
    std::string buffer;
    std::size_t lineNumber = 0;
    uint64_t bytesRead = 0;
    uint64_t reported = 0;

    std::optional<uint32_t> timecode;
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<uint16_t> pixels;
    // The first frame's height: a later frame of the same width with fewer rows was cut.
    std::size_t firstWidth = 0;
    std::size_t firstHeight = 0;

    const auto fail = [&dump](std::size_t line, std::string message) {
        dump.damage = DumpError{std::move(message), line};
    };
    // Takes the frame read so far; false when it is none.
    const auto finishFrame = [&]() {
        if (!timecode) {
            return true;
        }
        if (height == 0 || (width == firstWidth && height != firstHeight && firstHeight != 0)) {
            return false;
        }
        if (firstHeight == 0) {
            firstWidth = width;
            firstHeight = height;
        }
        dump.frames.emplace_back(
            *timecode, render::Size{static_cast<int>(width), static_cast<int>(height)}, pixels);
        timecode.reset();
        return true;
    };

    std::size_t frameLine = 0;
    while (!dump.damage && std::getline(stream, buffer)) {
        ++lineNumber;
        bytesRead += buffer.size() + 1;
        // A line the file ends inside of has no line end: its row may lack digits.
        const bool cutLine = stream.eof();
        std::string_view line = buffer;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
            line.remove_suffix(1);
        }
        if (line.empty()) {
            continue;
        }
        if (isTimecode(line)) {
            if (!finishFrame()) {
                fail(frameLine, "the frame has too few rows");
                break;
            }
            const std::optional<uint32_t> time = parseHex(line.substr(2));
            if (!time || (!dump.frames.empty() && *time < dump.frames.back().timecode())) {
                // A time that goes back belongs to another recording.
                fail(lineNumber, time ? "the time goes back" : "not a time");
                break;
            }
            timecode = time;
            frameLine = lineNumber;
            width = 0;
            height = 0;
            pixels.clear();
        } else {
            const std::size_t columns = line.size() / digitsPerPixel;
            const bool fits = timecode && line.size() % digitsPerPixel == 0 &&
                              columns <= kMaxWidth && (width == 0 || columns == width) &&
                              height < kMaxHeight;
            if (!fits) {
                if (cutLine && timecode) {
                    break;
                }
                fail(lineNumber, timecode ? "the row has another width" : "no time before the row");
                break;
            }
            width = columns;
            ++height;
            for (std::size_t x = 0; x < columns; ++x) {
                const std::optional<uint32_t> color =
                    parseHex(line.substr(x * digitsPerPixel, digitsPerPixel));
                if (!color) {
                    fail(lineNumber, "a pixel is no hexadecimal number");
                    break;
                }
                pixels.push_back(digitsPerPixel == 6 ? rgb565Of(*color)
                                                     : static_cast<uint16_t>(*color));
            }
        }
        if (progress && bytesRead - reported >= (uint64_t{1} << 20)) {
            reported = bytesRead;
            if (!progress(bytesRead)) {
                dump.frames.clear();
                dump.cancelled = true;
                return dump;
            }
        }
    }
    if (!dump.damage) {
        // A last frame with rows missing is left out. That cannot be told of the only one.
        (void)finishFrame();
    }
    if (dump.frames.empty()) {
        dump.error = dump.damage ? dump.damage->text() : "the dump has no frames";
    }
    return dump;
}

}  // namespace colorizing::importing
