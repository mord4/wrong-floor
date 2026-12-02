#include "LevelMap.h"
#include <cmath>
#include <fstream>
#include <queue>
#include <stdexcept>

LevelMap::LevelMap(const std::string& path)
{
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot open level map: " + path);
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        rows.push_back(line);
    }
    if (rows.size() < 3 || rows.front().size() < 3)
        throw std::runtime_error("Map must be at least 3x3");
    int starts = 0;
    for (int z = 0; z < height(); ++z) {
        if (rows[z].size() != rows.front().size())
            throw std::runtime_error("Map rows must have equal width");
        for (int x = 0; x < width(); ++x) {
            char c = rows[z][x];
            if (c != '#' && c != '.' && c != 'S')
                throw std::runtime_error("Unknown map symbol");
            if ((x == 0 || z == 0 || x == width() - 1 || z == height() - 1) && c != '#' && c != 'S')
                throw std::runtime_error("Map border must contain walls or elevator entrance S");
            if (c == 'S') {
                ++starts;
                startX = x;
                startZ = z;
            }
        }
    }
    if (starts != 1)
        throw std::runtime_error("Map needs exactly one S (elevator entrance)");
    if (startZ != 0 || startX == 0 || startX == width() - 1)
        throw std::runtime_error("Elevator S must be on the top border, not in a corner");
    if (isWall(startX, 1))
        throw std::runtime_error("Elevator needs a corridor directly below S");
}

char LevelMap::cell(int column, int row) const
{
    if (column < 0 || row < 0 || column >= width() || row >= height())
        return '#';
    return rows[row][column];
}

bool LevelMap::canStand(float x, float z, float radius) const
{
    const float originX = worldX(0) - cellSize / 2;
    const float originZ = worldZ(0) - cellSize / 2;

    const int minColumn = static_cast<int>(std::floor((x - radius - originX) / cellSize));
    const int maxColumn = static_cast<int>(std::floor((x + radius - originX) / cellSize));

    const int minRow = static_cast<int>(std::floor((z - radius - originZ) / cellSize));
    const int maxRow = static_cast<int>(std::floor((z + radius - originZ) / cellSize));

    for (int row = minRow; row <= maxRow; row++) {
        for (int col = minColumn; col <= maxColumn; col++)
            if (isWall(col, row))
                return false;
    }

    return true;
}

std::vector<std::pair<int, int>> LevelMap::reachableFloorCells(int minimumSteps) const
{
    std::vector<int> distances(width() * height(), -1);
    std::queue<std::pair<int, int>> pending;
    pending.emplace(startX, startZ);
    distances[startZ * width() + startX] = 0;
    std::vector<std::pair<int, int>> result;
    while (!pending.empty()) {
        const auto [x, z] = pending.front();
        pending.pop();
        const int steps = distances[z * width() + x];
        if (steps >= minimumSteps && cell(x, z) == '.')
            result.emplace_back(x, z);
        for (auto [dx, dz] : {std::pair{0, 1}, {1, 0}, {-1, 0}, {0, -1}}) {
            const int nx = x + dx, nz = z + dz;
            if (isWall(nx, nz))
                continue;
            auto& next = distances[nz * width() + nx];
            if (next != -1)
                continue;
            next = steps + 1;
            pending.emplace(nx, nz);
        }
    }
    return result;
}
