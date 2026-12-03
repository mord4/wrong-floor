#pragma once
#include "GameObject.h"
#include "LevelMap.h"
#include <array>
#include <cstddef>

enum class FuseState { OnFloor, Carried, Installed };

class Fuse final : public GameObject
{
  public:
    Fuse(float x = 0, float z = 0) : GameObject(x, z) {}
    ObjectKind kind() const override { return ObjectKind::Fuse; }
    float collisionRadius() const override { return 0; }
    bool canInteract() const override { return currentState == FuseState::OnFloor; }
    FuseState state() const { return currentState; }
    bool pickUp();
    bool install();

  private:
    FuseState currentState = FuseState::OnFloor;
};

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

std::array<Fuse, 3> placeFuses(const LevelMap& map, unsigned seed);

class PlayerCondition
{
  public:
    bool canSprint() const { return !exhausted && stamina > 0; }
    float fatigue() const;
    void update(float dt, bool sprinting);

  private:
    float stamina = 1;
    float recoveryDelay = 0;
    bool exhausted = false;
};

class ElevatorSequence
{
  public:
    enum class Phase { Arriving, Opening, Ready, Boarding, Closing, Departing, Finished };
    static constexpr float rideDuration = 5.0f;
    void update(float dt);
    bool beginDeparture();
    Phase currentPhase() const { return phase; }
    float elapsed() const { return time; }
    float doorOpenness() const { return openness; }
    float boardingProgress() const;

  private:
    Phase phase = Phase::Arriving;
    float time = 0;
    float openness = 0;
};
