#include "LevelGraphics.h"
#include "RenderPrimitives.h"
#include <OgreRTShaderSystem.h>
#include <algorithm>
#include <cmath>

using graphics::box;
using graphics::makeMaterial;

Ogre::SceneNode* createBackroomsScene(Ogre::SceneManager& scene, Ogre::RenderWindow& window,
                                      const LevelMap& map)
{
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    shaders.addSceneManager(&scene);
    scene.setAmbientLight(Ogre::ColourValue(0.28f, 0.26f, 0.19f));
    scene.setFog(Ogre::FOG_LINEAR, Ogre::ColourValue(0.16f, 0.14f, 0.08f), 0, 10, 25);

    Ogre::ResourceGroupManager::getSingleton().addResourceLocation("assets/textures/backrooms",
                                                                   "FileSystem", "General");
    makeMaterial("Backrooms/Wallpaper", Ogre::ColourValue::White, false,
                 "backrooms-wall-diffuse.png");
    auto wallpaper = Ogre::MaterialManager::getSingleton().getByName("Backrooms/Wallpaper");
    auto* texture = wallpaper->getTechnique(0)->getPass(0)->getTextureUnitState(0);
    texture->setTextureAddressingMode(Ogre::TextureUnitState::TAM_WRAP);
    texture->setTextureScale(0.2f, 0.2f);
    texture->setTextureFiltering(Ogre::TFO_ANISOTROPIC);
    texture->setTextureAnisotropy(8);
    makeMaterial("Backrooms/Carpet", Ogre::ColourValue(0.35f, 0.29f, 0.14f));
    makeMaterial("Backrooms/Ceiling", Ogre::ColourValue(0.66f, 0.64f, 0.48f));
    makeMaterial("Backrooms/Trim", Ogre::ColourValue(0.25f, 0.23f, 0.12f));
    makeMaterial("Backrooms/LampFrame", Ogre::ColourValue(0.18f, 0.18f, 0.14f));
    makeMaterial("Backrooms/Lamp", Ogre::ColourValue(0.95f, 0.91f, 0.65f), true);

    const float cell = LevelMap::cellSize;
    box(scene, "Floor", {0, -0.05f, 0}, {map.width() * cell, 0.1f, map.height() * cell},
        "Backrooms/Carpet");
    box(scene, "Ceiling", {0, 3.05f, 0}, {map.width() * cell, 0.1f, map.height() * cell},
        "Backrooms/Ceiling");

    for (int row = 0; row < map.height(); ++row) {
        for (int column = 0; column < map.width(); ++column) {
            const float x = map.worldX(column), z = map.worldZ(row);
            const auto id = std::to_string(column) + "_" + std::to_string(row);

            if (map.cell(column, row) == 'S')
                continue;
            if (map.isWall(column, row)) {
                box(scene, "Wall" + id, {x, 1.5f, z}, {cell, 3, cell}, "Backrooms/Wallpaper");
                continue;
            }
            box(scene, "Panel" + id, {x, 2.99f, z}, {cell - 0.04f, 0.015f, cell - 0.04f},
                "Backrooms/Ceiling");

            if ((column + row) % 2 != 0)
                continue;
            box(scene, "LampFrame" + id, {x, 2.95f, z}, {1.4f, 0.08f, 0.6f}, "Backrooms/LampFrame");
            box(scene, "LampPanel" + id, {x, 2.9f, z}, {1.25f, 0.025f, 0.45f}, "Backrooms/Lamp");
            auto* light = scene.createLight("CeilingLight" + id);
            light->setType(Ogre::Light::LT_POINT);
            light->setDiffuseColour(0.8f, 0.75f, 0.53f);
            light->setAttenuation(8, 1, 0.12f, 0.04f);
            auto* node = scene.getRootSceneNode()->createChildSceneNode();
            node->setPosition(x, 2.7f, z);
            node->attachObject(light);
        }
    }

    auto* camera = scene.createCamera("PlayerCamera");
    camera->setNearClipDistance(0.05f);
    camera->setFarClipDistance(50);
    camera->setAutoAspectRatio(true);
    camera->setFOVy(Ogre::Degree(65));
    auto* cameraNode = scene.getRootSceneNode()->createChildSceneNode("PlayerCameraNode");
    cameraNode->setPosition(map.worldX(map.elevatorColumn()), 1.7f, map.worldZ(map.elevatorRow()));

    auto* viewNode = cameraNode->createChildSceneNode("PlayerViewNode");
    viewNode->attachObject(camera);
    auto* viewport = window.addViewport(camera);
    viewport->setBackgroundColour(Ogre::ColourValue(0.16f, 0.14f, 0.08f));
    viewport->setMaterialScheme(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
    return cameraNode;
}
