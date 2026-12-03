#include "GameState.h"
#include <algorithm>
#include <random>
#include <stdexcept>

bool Fuse::pickUp()
{
    if (!canInteract())
        return false;
    currentState = FuseState::Carried;
    return true;
}

bool Fuse::install()
{
    if (currentState != FuseState::Carried)
        return false;
    currentState = FuseState::Installed;
    return true;
}

GameSession::GameSession(std::array<Fuse, 3> fuses) : levelFuses(fuses)
{
    for (const auto& fuse : levelFuses)
        if (fuse.state() != FuseState::OnFloor)
            throw std::invalid_argument("A new session requires all fuses on the floor");
}

bool GameSession::pickUp(std::size_t index)
{
    if (carried != -1 || index >= levelFuses.size() || !levelFuses[index].pickUp())
        return false;
    carried = static_cast<int>(index);
    return true;
}

bool GameSession::installCarried()
{
    if (carried == -1 || !levelFuses[carried].install())
        return false;
    carried = -1;
    ++installed;
    return true;
}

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

float PlayerCondition::fatigue() const
{
    return std::clamp((0.7f - stamina) / 0.7f, 0.0f, 1.0f);
}

void PlayerCondition::update(float dt, bool sprinting)
{
    dt = std::clamp(dt, 0.0f, 0.05f);
    if (sprinting && canSprint()) {
        stamina = std::max(0.0f, stamina - dt / 6.0f);
        recoveryDelay = 1.25f;
        if (stamina == 0)
            exhausted = true;
    } else {
        recoveryDelay = std::max(0.0f, recoveryDelay - dt);
        if (recoveryDelay == 0)
            stamina = std::min(1.0f, stamina + dt * 0.2f);
        if (stamina >= 0.35f)
            exhausted = false;
    }
}

void ElevatorSequence::update(float dt)
{
    time += std::max(dt, 0.0f);
    const auto transition = [&](Phase next) {
        phase = next;
        time = 0;
    };
    const auto smooth = [](float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    };
    switch (phase) {
    case Phase::Arriving:
        if (time >= rideDuration)
            transition(Phase::Opening);
        break;
    case Phase::Opening:
        openness = smooth(time / 1.8f);
        if (time >= 1.8f) {
            openness = 1;
            transition(Phase::Ready);
        }
        break;
    case Phase::Boarding:
        if (time >= 1.0f)
            transition(Phase::Closing);
        break;
    case Phase::Closing:
        openness = 1 - smooth(time / 1.6f);
        if (time >= 1.6f) {
            openness = 0;
            transition(Phase::Departing);
        }
        break;
    case Phase::Departing:
        if (time >= rideDuration)
            transition(Phase::Finished);
        break;
    default:
        break;
    }
}

bool ElevatorSequence::beginDeparture()
{
    if (phase != Phase::Ready)
        return false;
    phase = Phase::Boarding;
    time = 0;
    return true;
}

float ElevatorSequence::boardingProgress() const
{
    return phase == Phase::Boarding ? std::clamp(time, 0.0f, 1.0f) : 1.0f;
}
