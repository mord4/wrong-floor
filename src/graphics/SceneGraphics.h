#pragma once
#include "GameState.h"
#include "LevelMap.h"
#include <Ogre.h>
#include <memory>
#include <vector>

class CreatureAI;
enum class CreatureKind { Wendigo, Bacteria };

Ogre::SceneNode* createBackroomsScene(Ogre::SceneManager& scene, Ogre::RenderWindow& window,
                                      const LevelMap& map);

void updateSceneLighting(Ogre::SceneManager& scene, const LevelMap& map,
                         const Ogre::Vector3& player, const Ogre::Vector3& creature,
                         const std::array<Ogre::Vector4, 3>& darkZones = {});

class SceneEnvironment
{
  public:
    SceneEnvironment(Ogre::SceneManager& scene, LevelMap& map);
    void update(float dt, const Ogre::Vector3& player, const Ogre::Vector3& creature, bool active);
    void reset();

  private:
    Ogre::SceneManager& scene;
    const LevelMap& map;
    std::vector<std::unique_ptr<GameObject>> objects;
    float elapsed = 0;
    std::array<Ogre::Vector4, 3> darkZones{};
    std::array<Ogre::Billboard*, 3> smiles{};
    std::array<Ogre::GpuProgramParametersSharedPtr, 5> terrainParameters;
};

class FuseGraphics
{
  public:
    FuseGraphics(Ogre::SceneManager& scene, Ogre::SceneNode& viewNode, const LevelMap& map,
                 const std::array<Fuse, 3>& fuses);
    void sync(const std::array<Fuse, 3>& fuses);
    void hideCarried() { carriedModel->setVisible(false); }
    const Ogre::Vector3& panelPosition() const { return panel; }

  private:
    std::array<Ogre::SceneNode*, 3> floorModels{};
    std::array<Ogre::SceneNode*, 3> installedModels{};
    Ogre::SceneNode* carriedModel = nullptr;
    Ogre::Vector3 panel;
};

class Elevator
{
  public:
    static constexpr float rideDuration = ElevatorSequence::rideDuration;
    using Phase = ElevatorSequence::Phase;
    Elevator(Ogre::SceneManager& scene, const LevelMap& map);
    void update(float dt, bool powered);
    void reset();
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

class CreatureGraphics
{
  public:
    CreatureGraphics(Ogre::SceneManager& scene, const LevelMap& map);
    CreatureGraphics(Ogre::SceneManager& scene, const LevelMap& map, CreatureKind kind);
    void sync(const CreatureAI& ai, float dt);
    void update(float dt);
    bool playAnimation(const Ogre::String& name);
    void beginCapture(const Ogre::Vector3& player);
    void updateCapture(float time, float dt);
    void reset(const CreatureAI& ai);
    float captureFocusHeight() const { return kind == CreatureKind::Bacteria ? 2.4f : 2.0f; }
    Ogre::SceneNode* node() const { return creatureNode; }

  private:
    CreatureKind kind = CreatureKind::Wendigo;
    Ogre::Entity* entity;
    Ogre::SceneNode* creatureNode;
    Ogre::AnimationState* animation = nullptr;
    Ogre::SceneNode* modelNode = nullptr;
    Ogre::AnimationState* previousAnimation = nullptr;
    float blendTime = 0;
    float movementHold = 0;
    Ogre::Vector3 captureStart;
    Ogre::Vector3 captureDirection;
    Ogre::Quaternion captureFacing;
    float captureDistance = 0;
};
