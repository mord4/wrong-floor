#pragma once
#include "LevelMap.h"
#include <Ogre.h>

class CreatureGraphics
{
  public:
    CreatureGraphics(Ogre::SceneManager& scene, const LevelMap& map);
    void update(float dt);
    bool playAnimation(const Ogre::String& name);
    Ogre::SceneNode* node() const { return creatureNode; }

  private:
    Ogre::Entity* entity;
    Ogre::SceneNode* creatureNode;
    Ogre::AnimationState* animation = nullptr;
    Ogre::SceneNode* modelNode = nullptr;
    Ogre::AnimationState* previousAnimation = nullptr;
    float blendTime = 0;
};
