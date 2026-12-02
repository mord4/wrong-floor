#include "RenderPrimitives.h"
#include <OgreRTShaderSystem.h>
#include <stdexcept>

namespace graphics
{
void makeMaterial(const Ogre::String& name, const Ogre::ColourValue& colour, bool emissive,
                  const Ogre::String& texture)
{
    auto material = Ogre::MaterialManager::getSingleton().create(name, "General");
    material->removeAllTechniques();
    auto* technique = material->createTechnique();
    auto* pass = technique->createPass();
    pass->setDiffuse(colour);
    pass->setAmbient(colour);
    if (!texture.empty())
        pass->createTextureUnitState(texture);
    if (emissive)
        pass->setSelfIllumination(colour);
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    if (!shaders.createShaderBasedTechnique(technique,
                                            Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME))
        throw std::runtime_error("Cannot create material shaders: " + name);
}

Ogre::SceneNode* box(Ogre::SceneManager& scene, const Ogre::String& name,
                     const Ogre::Vector3& position, const Ogre::Vector3& size,
                     const Ogre::String& material, Ogre::SceneNode* parent)
{
    auto* entity = scene.createEntity(name, Ogre::SceneManager::PT_CUBE);
    entity->setMaterialName(material);
    auto* node = (parent ? parent : scene.getRootSceneNode())->createChildSceneNode(name + "Node");
    node->setPosition(position);
    node->setScale(size / 100.0f);
    node->attachObject(entity);
    return node;
}

Ogre::SceneNode* fuseModel(Ogre::SceneManager& scene, Ogre::SceneNode& parent,
                           const Ogre::String& name, const Ogre::Vector3& position)
{
    auto* node = parent.createChildSceneNode(name);
    node->setPosition(position);
    auto* entity = scene.createEntity(name + "Mesh", "fuse.mesh");
    node->attachObject(entity);
    return node;
}
}
