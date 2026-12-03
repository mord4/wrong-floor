#pragma once

#include "LevelMap.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <queue>
#include <vector>

enum class CreatureState { Patrolling, Chasing, Searching };

struct CreaturePosition {
    float x = 0;
    float z = 0;
};

class CreatureAI
{
  private:
    CreatureState state = CreatureState::Patrolling;

    CreaturePosition position;
    CreaturePosition lastSeenPosition;

    CreaturePosition pathTarget;

    std::vector<CreaturePosition> patrolPoints;
    std::size_t patrolIndex = 0;

    std::vector<CreaturePosition> currentPath;
    std::size_t pathIndex = 0;
    float lostSightTime = 0;

    const LevelMap& map;

    bool canTravelTo(CreaturePosition target) const
    {
        constexpr float radius = 0.3f;
        const int minX = map.columnAt(std::min(position.x, target.x) - radius);
        const int maxX = map.columnAt(std::max(position.x, target.x) + radius);
        const int minZ = map.rowAt(std::min(position.z, target.z) - radius);
        const int maxZ = map.rowAt(std::max(position.z, target.z) + radius);
        const float extent = LevelMap::cellSize / 2 + radius;
        for (int z = minZ; z <= maxZ; ++z) {
            for (int x = minX; x <= maxX; ++x) {
                if (!map.isWall(x, z))
                    continue;
                float enter = 0, leave = 1;
                const auto intersects = [&](float origin, float delta, float centre) {
                    if (std::abs(delta) < 0.000001f)
                        return origin >= centre - extent && origin <= centre + extent;
                    float first = (centre - extent - origin) / delta;
                    float last = (centre + extent - origin) / delta;
                    if (first > last)
                        std::swap(first, last);
                    enter = std::max(enter, first);
                    leave = std::min(leave, last);
                    return enter <= leave;
                };
                if (intersects(position.x, target.x - position.x, map.worldX(x)) &&
                    intersects(position.z, target.z - position.z, map.worldZ(z)))
                    return false;
            }
        }
        return map.canPassProps(position.x, position.z, target.x, target.z, radius);
    }

    bool sameCell(CreaturePosition a, CreaturePosition b) const
    {
        return map.columnAt(a.x) == map.columnAt(b.x) && map.rowAt(a.z) == map.rowAt(b.z);
    }

    std::vector<CreaturePosition> findPath(CreaturePosition target) const
    {
        int startX = map.columnAt(position.x);
        int startZ = map.rowAt(position.z);
        int targetX = map.columnAt(target.x);
        int targetZ = map.rowAt(target.z);

        if (map.isWall(startX, startZ) || map.isWall(targetX, targetZ))
            return {};

        int start = startZ * map.width() + startX;
        int goal = targetZ * map.width() + targetX;

        std::vector<int> parent(map.width() * map.height(), -1);
        std::queue<int> pending;
        parent[start] = start;
        pending.push(start);

        while (!pending.empty() && parent[goal] == -1) {
            int current = pending.front();
            pending.pop();

            int x = current % map.width();
            int z = current / map.width();

            for (auto [dx, dz] : {std::pair{0, 1}, {1, 0}, {-1, 0}, {0, -1}}) {
                int nx = x + dx;
                int nz = z + dz;

                if (map.isWall(nx, nz))
                    continue;

                int next = nz * map.width() + nx;

                if (parent[next] != -1)
                    continue;

                parent[next] = current;
                pending.push(next);
            }
        }

        if (parent[goal] == -1)
            return {};

        std::vector<CreaturePosition> path;
        int current = goal;

        while (true) {
            int x = current % map.width();
            int z = current / map.width();

            path.push_back({map.worldX(x), map.worldZ(z)});

            if (current == start)
                break;
            current = parent[current];
        }

        std::reverse(path.begin(), path.end());
        return path;
    }

    void buildPath(CreaturePosition target)
    {
        pathTarget = target;
        currentPath = findPath(target);
        pathIndex = 0;
    }

    bool followPath(float speed, float dt)
    {
        if (currentPath.empty())
            return false;

        if (pathIndex >= currentPath.size())
            return true;

        while (pathIndex + 1 < currentPath.size() && canTravelTo(currentPath[pathIndex + 1]))
            ++pathIndex;

        if (moveTowards(currentPath[pathIndex], speed, dt))
            pathIndex++;

        return pathIndex >= currentPath.size();
    }

  public:
    void reset(CreaturePosition start)
    {
        position = lastSeenPosition = pathTarget = start;
        state = CreatureState::Patrolling;
        currentPath.clear();
        pathIndex = patrolIndex = 0;
        lostSightTime = 0;
    }

    explicit CreatureAI(const LevelMap& levelMap, CreaturePosition start)
        : position(start), lastSeenPosition(start), map(levelMap)
    {
    }

    CreatureState currentState() const { return state; }

    bool currentStateIs(CreatureState check) const { return state == check; }

    void setCreatureState(CreatureState newState)
    {
        if (state == newState)
            return;

        state = newState;
        currentPath.clear();
        pathIndex = 0;
        lostSightTime = 0;
    }

    CreaturePosition currentPosition() const { return position; }

    void setCreaturePosition(CreaturePosition newPosition) { position = newPosition; }

    void setCreatureTarget(CreaturePosition newPosition) { lastSeenPosition = newPosition; }

    bool isInLastSeenCell() const { return sameCell(position, lastSeenPosition); }

    void updatePerception(bool seesPlayer, CreaturePosition playerPosition, float dt = 0.05f)
    {
        if (seesPlayer) {
            lostSightTime = 0;
            setCreatureTarget(playerPosition);
            setCreatureState(CreatureState::Chasing);
        }

        else if (currentStateIs(CreatureState::Chasing)) {
            lostSightTime += std::clamp(dt, 0.0f, 0.05f);
            if (lostSightTime >= 0.65f)
                setCreatureState(CreatureState::Searching);
        }
    }

    bool moveTowards(CreaturePosition target, float speed, float dt)
    {
        float dx = target.x - position.x;
        float dz = target.z - position.z;

        float distance = std::sqrt(dx * dx + dz * dz);

        if (distance < 0.001f)
            return true;

        float step = speed * std::clamp(dt, 0.0f, 0.05f);

        CreaturePosition next;

        if (step >= distance)
            next = target;
        else {
            next.x = position.x + dx / distance * step;
            next.z = position.z + dz / distance * step;
        }

        if (!map.canStand(next.x, next.z, 0.3f))
            return false;

        position = next;
        return step >= distance;
    }

    void update(float dt, CreaturePosition playerPosition)
    {
        bool seesPlayer = canSeePlayer(playerPosition);

        updatePerception(seesPlayer, playerPosition, dt);

        if (currentStateIs(CreatureState::Chasing)) {
            if (isInLastSeenCell()) {
                currentPath.clear();
                pathIndex = 0;

                moveTowards(lastSeenPosition, 2.7f, dt);
            } else {
                if (currentPath.empty() || !sameCell(pathTarget, lastSeenPosition))
                    buildPath(lastSeenPosition);

                followPath(2.7f, dt);
            }
        } else if (currentStateIs(CreatureState::Searching)) {
            if (currentPath.empty())
                buildPath(lastSeenPosition);

            if (currentPath.empty() || followPath(1.3f, dt))
                setCreatureState(CreatureState::Patrolling);
        } else if (currentStateIs(CreatureState::Patrolling)) {
            if (patrolPoints.empty())
                return;

            if (currentPath.empty())
                buildPath(patrolPoints[patrolIndex]);

            if (currentPath.empty() || followPath(1.2f, dt)) {
                patrolIndex = (patrolIndex + 1) % patrolPoints.size();
                currentPath.clear();
                pathIndex = 0;
            }
        }
    }

    void setPatrolRoute(const std::vector<CreaturePosition>& points)
    {
        if (currentStateIs(CreatureState::Patrolling)) {
            currentPath.clear();
            pathIndex = 0;
        }

        patrolPoints = points;
        patrolIndex = 0;
    }

    bool canSeePlayer(CreaturePosition playerPosition) const
    {
        float dx = playerPosition.x - position.x;
        float dz = playerPosition.z - position.z;

        float distance = std::sqrt(dx * dx + dz * dz);

        if (distance > 10.0f)
            return false;

        int steps = static_cast<int>(std::ceil(distance / 0.15f));
        if (steps < 1)
            steps = 1;

        for (int i = 0; i <= steps; i++) {
            float t = static_cast<float>(i) / steps;
            float x = position.x + dx * t;
            float z = position.z + dz * t;

            if (!map.canStand(x, z, 0.0f))
                return false;
        }

        return true;
    }
};
