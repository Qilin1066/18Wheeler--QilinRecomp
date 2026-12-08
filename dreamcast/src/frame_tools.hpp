#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "maple.hpp"

namespace dreamcast::frame_tools {

bool number(std::string_view text, uint64_t& value);

class InputScript {
public:
    // Changes the script only when the entire string is valid. Returns an error message on failure.
    std::string load(std::string_view text);
    void apply(unsigned port, uint64_t picture, maple::Controls& controls) const;

private:
    enum class Analog { none, lt, rt, x, y };
    struct Press {
        uint64_t first, last, interval, length;
        uint16_t button;
        Analog analog;
        uint8_t value;
    };
    std::array<std::vector<Press>, 4> ports_;
};

struct Captures {
    std::string folder;
    uint64_t every = 60, first = 0, last = UINT64_MAX;
    std::vector<uint64_t> exact;
    bool includes(uint64_t picture) const;
};

bool parse_captures(std::string_view text, Captures& out);
bool parse_dumps(std::string_view text, Captures& out);
bool ppm_pixels(std::span<const uint8_t> rgba, uint32_t width, uint32_t height, std::vector<uint8_t>& rgb);

}  // namespace dreamcast::frame_tools
