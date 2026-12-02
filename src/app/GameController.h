#pragma once
#include "CreatureGraphics.h"
#include "Elevator.h"
#include "FuseGraphics.h"
#include "GameHud.h"
#include "GameSession.h"
#include "LevelMap.h"
#include <Ogre.h>
#include <OgreApplicationContext.h>

class GameController : public OgreBites::InputListener, public Ogre::FrameListener
{
  public:
    GameController(Ogre::SceneNode* node, Ogre::SceneNode* view, const LevelMap& levelMap,
                   GameSession& gameSession, FuseGraphics& graphics,
                   CreatureGraphics& creatureModel, Elevator& lift, GameHud& gameHud,
                   OgreBites::ApplicationContext& context);

    bool keyPressed(const OgreBites::KeyboardEvent& evt) override;

    bool keyReleased(const OgreBites::KeyboardEvent& evt) override;

    bool frameRenderingQueued(const Ogre::FrameEvent& evt) override;

    bool mouseMoved(const OgreBites::MouseMotionEvent& evt) override;

  private:
    Ogre::SceneNode* playerNode;
    const LevelMap& map;
    float speed = 3.0f;

    Ogre::SceneNode* viewNode;
    float pitchAngle = 0.0f;
    float sensitivity = 0.12f;

    bool forward = false;
    bool backward = false;
    bool left = false;
    bool right = false;

    GameSession& session;
    FuseGraphics& fuseGraphics;
    CreatureGraphics& creature;
    Elevator& elevator;
    GameHud& hud;
    OgreBites::ApplicationContext& app;
    bool won = false;
    bool leftAltHeld = false;
    bool rightAltHeld = false;
    Ogre::Vector3 boardingStart;
    Ogre::Quaternion boardingOrientation;
    float boardingPitch = 0;
    float walkPhase = 0;

    void updateWalkingCamera(float distance, float dt);

    bool tryPickFuse(const float dx, const float dz, const int i);

    bool tryInsertFuse(const float dx, const float dz);

    bool isElevatorPowered() const;

    Ogre::Vector3 gazeDirection() const;

    bool tryUseElevator(const Ogre::Vector3& position);

    void updateHud();
};
