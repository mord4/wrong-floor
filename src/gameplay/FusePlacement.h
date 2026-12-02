#pragma once
#include "Fuse.h"
#include "LevelMap.h"
#include <array>

std::array<Fuse, 3> placeFuses(const LevelMap& map, unsigned seed);
