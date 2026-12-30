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
    track.outside |= x != 475 || width != 2 || y < 42 || !height || y + height > 222;
    if (!track.writes) track.outside |= y != 42 || height != 180;
    ++track.writes;
    track.top = y;
    track.height = height;
}
} // namespace

int main()
{
    for (u32 rows = 1; rows <= 256; ++rows) {
        u32 lastTop = 42;
        for (u32 selected = 0; selected < rows; ++selected) {
            const auto window = listWindow(rows, selected);
            CHECK(window.count == (rows > 9 ? 9 : rows));
            CHECK(window.rowY(0) == (rows >= 9 ? 42 : 50));
            CHECK(window.rowY(window.count) == (rows >= 9 ? 222 : 50 + 20 * rows));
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
            if (selected == 0) CHECK(track.top == 42);
            if (selected == rows - 1) CHECK(track.top + track.height == 222);
            lastTop = track.top;
        }
    }
    return 0;
}
