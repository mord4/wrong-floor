#pragma once
#include "Fuse.h"
#include "LevelMap.h"
#include <Ogre.h>
#include <array>

class FuseGraphics
{
  public:
    FuseGraphics(Ogre::SceneManager& scene, Ogre::SceneNode& viewNode, const LevelMap& map,
                 const std::array<Fuse, 3>& fuses);
    void sync(const std::array<Fuse, 3>& fuses);
    const Ogre::Vector3& panelPosition() const { return panel; }

  private:
    std::array<Ogre::SceneNode*, 3> floorModels{};
    std::array<Ogre::SceneNode*, 3> installedModels{};
    Ogre::SceneNode* carriedModel = nullptr;
    Ogre::Vector3 panel;
};
