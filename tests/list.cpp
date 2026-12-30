// Exercise overflow without adding fictitious LFO types to the extension.
#include "List.hpp"

using namespace opxy;
using namespace opxy::extensions;
using namespace opxy::extensions::lfo_bank;
#define CHECK(x) do { if (!(x)) return __LINE__; } while (false)

namespace {
struct Track {
    u32 writes = 0;
    u32 top = 0;
    u32 height = 0;
    bool outside = false;
};

void fill(void* context, u32 x, u32 y, u32 width, u32 height, u8)
{
    auto& track = *static_cast<Track*>(context);
    track.outside |= x != 475 || width != 2 || y < 40 || !height || y + height > 220;
    if (!track.writes) track.outside |= y != 40 || height != 180;
    ++track.writes;
    track.top = y;
    track.height = height;
}
} // namespace

int main()
{
    LabelScroll name{};
    for (u32 frame = 0; frame < 100; ++frame) {
        CHECK(name.offset(1, kLabelWidth, false) == 0);
    }
    constexpr u32 widths[] = {96, 135, 280};
    for (u32 width : widths) {
        const u32 travel = width - kLabelWidth;
        for (u32 f = 0; f < 32; ++f) CHECK(name.offset(2, width, false) == 0);
        for (u32 f = 0; f < travel; ++f) CHECK(name.offset(2, width, false) == f);
        for (u32 f = 0; f < 50; ++f) CHECK(name.offset(2, width, true) == travel);
        for (u32 f = 0; f < 32; ++f) CHECK(name.offset(2, width, false) == travel);
        for (u32 f = 0; f < travel; ++f) CHECK(name.offset(2, width, false) == travel - f);
        CHECK(name.offset(2, width, false) == 0);
        for (u32 f = 0; f < 32; ++f) CHECK(name.offset(2, width, false) == 0);
        CHECK(name.offset(2, width, false) == 1);
        CHECK(name.offset(3, width, false) == 0);
    }
    for (u32 rows = 1; rows <= 256; ++rows) {
        u32 lastTop = 40;
        for (u32 selected = 0; selected < rows; ++selected) {
            const auto window = listWindow(rows, selected);
            CHECK(window.count == (rows > 9 ? 9 : rows));
            CHECK(window.rowY(0) == (rows >= 9 ? 40 : 50));
            CHECK(window.rowY(window.count) == (rows >= 9 ? 220 : 50 + 20 * rows));
            CHECK(window.first <= selected && selected < window.first + window.count);
            CHECK(window.first + window.count <= rows);
            Track track;
            scrollbar({&track, fill}, 475, rows, window);
            if (rows <= 9) {
                CHECK(!track.writes && !window.first);
                continue;
            }
            CHECK(track.writes == 2 && !track.outside);
            CHECK(track.top >= lastTop && track.height >= 4 && track.height < 180);
            if (selected == 0) CHECK(track.top == 40);
            if (selected == rows - 1) CHECK(track.top + track.height == 220);
            lastTop = track.top;
        }
    }
    return 0;
}
