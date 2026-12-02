#include "FusePlacement.h"
#include <algorithm>
#include <random>
#include <stdexcept>

std::array<Fuse, 3> placeFuses(const LevelMap& map, unsigned seed)
{
    auto candidates = map.reachableFloorCells(3);
    if (candidates.size() < 3)
        throw std::runtime_error("Not enough reachable fuse locations");
    std::mt19937 random(seed);
    std::shuffle(candidates.begin(), candidates.end(), random);
    std::array<Fuse, 3> fuses{};
    for (int i = 0; i < 3; ++i) {
        fuses[i] = {map.worldX(candidates[i].first), map.worldZ(candidates[i].second)};
    }
    return fuses;
}
