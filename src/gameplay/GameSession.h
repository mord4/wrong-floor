#pragma once
#include "Fuse.h"
#include <array>
#include <cstddef>

class GameSession
{
  public:
    explicit GameSession(std::array<Fuse, 3> fuses);
    bool pickUp(std::size_t index);
    bool installCarried();
    const std::array<Fuse, 3>& fuses() const { return levelFuses; }
    int carriedIndex() const { return carried; }
    int installedCount() const { return installed; }
    bool isPowered() const { return installed == static_cast<int>(levelFuses.size()); }

  private:
    std::array<Fuse, 3> levelFuses;
    int carried = -1;
    int installed = 0;
};
