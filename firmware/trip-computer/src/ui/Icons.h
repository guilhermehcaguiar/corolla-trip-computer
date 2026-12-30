#pragma once

#include <cstdint>

namespace corolla {
namespace icons {

// Hand-drawn 1-bit icons: '#' is a lit pixel. Kept as text so they can be reviewed.
struct Icon {
    const char* const* rows;
    uint8_t height;
};

constexpr const char* kPumpRows[] = {
    "#######....", "#.....#.#..", "#.....#..#.", "#.....#..##", "#######...#", "#######...#",
    "#######.#.#", "#######.#.#", "#######.###", "#######....", "#########..",
};
constexpr const char* kCarRows[] = {
    ".......########.........", ".....##...#...##........", "...##.....#.....###.....",
    ".####################...", "#......................#", "#..###............###..#",
    "###...############...###", "..###..............###..",
};
constexpr const char* kBarsRows[] = {
    "........##.", "........##.", "........##.", "....##..##.", "....##..##.",
    "....##..##.", "##..##..##.", "##..##..##.", "##..##..##.",
};
constexpr const char* kRoadRows[] = {
    "...#...#...", "...#.#.#...", "..#..#..#..", "..#.....#..", ".#...#...#.",
    ".#...#...#.", "#....#....#", "#.........#", "#....#....#",
};
constexpr const char* kGaugeRows[] = {
    "...#####...", ".##.....##.", ".#...#...#.", "#.......#.#", "#......#..#",
    "#.#...#.#.#", "#....##...#", ".#.......#.", ".##.....##.", "...#####...",
};
constexpr const char* kEngineRows[] = {
    "...#####...", ".....#.....", "..#######..", ".##.....###", "##......#.#",
    "#.........#", "##......#.#", ".##.....###", "..#######..",
};
constexpr const char* kGearRows[] = {
    "....###....", ".##.###.##.", ".#########.", "..###.###..", "###.....###", "###.....###",
    "###.....###", "..###.###..", ".#########.", ".##.###.##.", "....###....",
};
constexpr const char* kGridRows[] = {
    "####.####", "####.####", "####.####", "####.####", ".........",
    "####.####", "####.####", "####.####", "####.####",
};
constexpr const char* kWrenchRows[] = {
    ".......##..", "......##...", "......##..#", "......#####", ".....#####.", "....###....",
    "...###.....", "..###......", ".###.......", "###........", "##.........",
};
constexpr const char* kCheckRows[] = {
    "......#####......", "....##.....##....", "...#.........#...", "..#...........#..",
    ".#..........#..#.", ".#.........##..#.", "#.........##....#", "#..#.....##.....#",
    "#..##...##......#", "#...##.##.......#", "#....###........#", ".#....#........#.",
    ".#.............#.", "..#...........#..", "...#.........#...", "....##.....##....",
    "......#####......",
};

template <uint8_t N>
constexpr Icon makeIcon(const char* const (&rows)[N]) {
    return Icon{rows, N};
}

constexpr Icon kPump = makeIcon(kPumpRows);
constexpr Icon kCar = makeIcon(kCarRows);
constexpr Icon kBars = makeIcon(kBarsRows);
constexpr Icon kRoad = makeIcon(kRoadRows);
constexpr Icon kGauge = makeIcon(kGaugeRows);
constexpr Icon kEngine = makeIcon(kEngineRows);
constexpr Icon kGear = makeIcon(kGearRows);
constexpr Icon kGrid = makeIcon(kGridRows);
constexpr Icon kWrench = makeIcon(kWrenchRows);
constexpr Icon kCheck = makeIcon(kCheckRows);

}  // namespace icons
}  // namespace corolla
