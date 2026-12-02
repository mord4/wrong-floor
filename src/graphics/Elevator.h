#pragma once
#include "ElevatorSequence.h"
#include "LevelMap.h"
#include <Ogre.h>

class Elevator
{
  public:
    static constexpr float rideDuration = ElevatorSequence::rideDuration;
    using Phase = ElevatorSequence::Phase;
    Elevator(Ogre::SceneManager& scene, const LevelMap& map);
    void update(float dt, bool powered);
    bool beginDeparture();
    bool canPressButton(const Ogre::Vector3& position, const Ogre::Vector3& gaze) const;
    bool canStand(float x, float z, float radius) const;
    bool isCinematic() const { return currentPhase() != Phase::Ready; }
    bool finished() const { return currentPhase() == Phase::Finished; }
    Ogre::Vector3 spawnPosition() const;
    Ogre::Vector3 centreViewPosition() const { return centre + Ogre::Vector3(0, 1.7f, 0); }
    float boardingProgress() const;
    Ogre::Quaternion facing() const { return rotation; }
    float cameraShake() const;
    Phase currentPhase() const { return sequence.currentPhase(); }

  private:
    Ogre::SceneNode* leftDoor;
    Ogre::SceneNode* rightDoor;
    Ogre::Entity* buttonLamp;
    Ogre::Light* cabinLight;
    Ogre::Vector3 centre;
    Ogre::Vector3 button;
    Ogre::Quaternion rotation;
    ElevatorSequence sequence;
};
