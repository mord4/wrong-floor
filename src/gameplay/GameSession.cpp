#include "GameSession.h"
#include <stdexcept>

GameSession::GameSession(std::array<Fuse, 3> fuses) : levelFuses(fuses)
{
    for (const auto& fuse : levelFuses)
        if (fuse.state != FuseState::OnFloor)
            throw std::invalid_argument("A new session requires all fuses on the floor");
}

bool GameSession::pickUp(std::size_t index)
{
    if (carried != -1 || index >= levelFuses.size() ||
        levelFuses[index].state != FuseState::OnFloor)
        return false;
    carried = static_cast<int>(index);
    levelFuses[index].state = FuseState::Carried;
    return true;
}

bool GameSession::installCarried()
{
    if (carried == -1)
        return false;
    levelFuses[carried].state = FuseState::Installed;
    carried = -1;
    ++installed;
    return true;
}
