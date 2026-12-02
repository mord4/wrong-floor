#pragma once
#include "LevelMap.h"
#include <Ogre.h>

Ogre::SceneNode* createBackroomsScene(Ogre::SceneManager& scene, Ogre::RenderWindow& window,
                                      const LevelMap& map);
