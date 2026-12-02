#pragma once
#include <Ogre.h>

namespace graphics
{
void makeMaterial(const Ogre::String& name, const Ogre::ColourValue& colour, bool emissive = false,
                  const Ogre::String& texture = "");
Ogre::SceneNode* box(Ogre::SceneManager& scene, const Ogre::String& name,
                     const Ogre::Vector3& position, const Ogre::Vector3& size,
                     const Ogre::String& material, Ogre::SceneNode* parent = nullptr);
Ogre::SceneNode* fuseModel(Ogre::SceneManager& scene, Ogre::SceneNode& parent,
                           const Ogre::String& name, const Ogre::Vector3& position);
}
