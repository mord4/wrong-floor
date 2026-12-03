#pragma once

#include "CreatureAI.h"
#include "GameHud.h"
#include "GameState.h"
#include "LevelMap.h"
#include "SceneGraphics.h"

#include <Ogre.h>
#include <OgreApplicationContext.h>

class GameController : public OgreBites::InputListener, public Ogre::FrameListener
{
  public:
    GameController(Ogre::SceneNode* node, Ogre::SceneNode* view, const LevelMap& levelMap,
                   GameSession& gameSession, FuseGraphics& graphics,
                   std::array<CreatureGraphics, 2>& models, std::array<CreatureAI, 2>& ais,
                   SceneEnvironment& environment, Elevator& lift, GameHud& gameHud,
                   OgreBites::ApplicationContext& context);

    bool keyPressed(const OgreBites::KeyboardEvent& evt) override;

    bool keyReleased(const OgreBites::KeyboardEvent& evt) override;

    bool frameRenderingQueued(const Ogre::FrameEvent& evt) override;

    bool mouseMoved(const OgreBites::MouseMotionEvent& evt) override;

  private:
    enum class Phase { Playing, Capturing, Lost, Won };
    Phase phase = Phase::Playing;
    Ogre::SceneNode* playerNode;
    const LevelMap& map;
    float speed = 3.0f;
    float sprintSpeed = 5.4f;

    Ogre::SceneNode* viewNode;
    Ogre::Camera* camera;
    float pitchAngle = 0.0f;
    float sensitivity = 0.12f;

    bool forward = false;
    bool backward = false;
    bool left = false;
    bool right = false;
    bool leftShiftHeld = false;
    bool rightShiftHeld = false;
    bool leftCtrlHeld = false;
    bool rightCtrlHeld = false;

    GameSession& session;
    FuseGraphics& fuseGraphics;
    std::array<CreatureGraphics, 2>& creatures;
    std::array<CreatureAI, 2>& creatureAIs;
    std::size_t attacker = 0;
    SceneEnvironment& environment;
    Elevator& elevator;
    GameHud& hud;
    OgreBites::ApplicationContext& app;
    PlayerCondition condition;
    std::array<CreaturePosition, 2> creatureSpawns;
    bool leftAltHeld = false;
    bool rightAltHeld = false;
    Ogre::Vector3 boardingStart;
    Ogre::Quaternion boardingOrientation;
    float boardingPitch = 0;
    float walkPhase = 0;
    float breathPhase = 0;
    float cameraPitch = 0;
    float cameraRoll = 0;
    float captureTime = 0;
    Ogre::Vector3 capturePosition;
    Ogre::Vector3 captureDestination;
    Ogre::Quaternion captureOrientation;

    void updateWalkingCamera(float distance, float dt, bool sprinting);
    void beginCapture();
    void updateCapture(float dt);
    void restart();

    bool withinReach(float x, float z, float radius) const;
    bool tryPickFuse(int index);

    bool tryInsertFuse();

    void setMovementKey(int key, bool pressed);

    Ogre::Vector3 gazeDirection() const;

    bool tryUseElevator(const Ogre::Vector3& position);

    void updateHud();
};
