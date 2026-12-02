#include "ElevatorSequence.h"
#include <algorithm>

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
