#pragma once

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
