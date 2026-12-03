#pragma once
#include <string>
#include <utility>
#include <vector>

class LevelMap
{
  public:
    static constexpr float cellSize = 3.0f;
    explicit LevelMap(const std::string& path);
    int width() const { return static_cast<int>(rows.front().size()); }
    int height() const { return static_cast<int>(rows.size()); }
    char cell(int column, int row) const;
    bool isWall(int column, int row) const { return cell(column, row) == '#'; }
    int startColumn() const { return startX; }
    int startRow() const { return startZ; }

    int elevatorColumn() const { return startX; }
    int elevatorRow() const { return startZ; }
    float worldX(int column) const { return (column - (width() - 1) / 2.0f) * cellSize; }
    float worldZ(int row) const { return (row - (height() - 1) / 2.0f) * cellSize; }
    std::vector<std::pair<int, int>> reachableFloorCells(int minimumSteps) const;
    bool canStand(float x, float z, float radius) const;
    bool hasLamp(int column, int row) const;

    void addObstacle(float x, float z, float radius);
    bool canPassProps(float ax, float az, float bx, float bz, float radius) const;
    int columnAt(float x) const;
    int rowAt(float z) const;

  private:
    struct Obstacle {
        float x, z, radius;
    };
    std::vector<Obstacle> obstacles;
    std::vector<std::string> rows;
    std::vector<bool> lamps;
    int startX = -1;
    int startZ = -1;
};
