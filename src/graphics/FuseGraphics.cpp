#include "FuseGraphics.h"
#include "RenderPrimitives.h"
#include <algorithm>
#include <cmath>

using graphics::box;
using graphics::fuseModel;
using graphics::makeMaterial;

FuseGraphics::FuseGraphics(Ogre::SceneManager& scene, Ogre::SceneNode& viewNode,
                           const LevelMap& map, const std::array<Fuse, 3>& fuses)
{
    Ogre::ResourceGroupManager::getSingleton().addResourceLocation("assets/models/fuse",
                                                                   "FileSystem", "General");
    makeMaterial("FuseAsset/Zinc", Ogre::ColourValue::White, false, "fuse-0.png");
    makeMaterial("FuseAsset/Ceramic", Ogre::ColourValue::White, false, "fuse-1.png");
    makeMaterial("FuseAsset/Print", Ogre::ColourValue::White, false, "fuse-2.png");
    auto metal = Ogre::MaterialManager::getSingleton().getByName("FuseAsset/Zinc");
    metal->getTechnique(0)->getPass(0)->setSpecular(0.5f, 0.5f, 0.5f, 1);
    metal->getTechnique(0)->getPass(0)->setShininess(48);
    makeMaterial("Fuse/Panel", Ogre::ColourValue(0.13f, 0.16f, 0.15f));
    makeMaterial("Fuse/Socket", Ogre::ColourValue(0.025f, 0.03f, 0.025f));

    const Ogre::Quaternion rotation(Ogre::Degree(180), Ogre::Vector3::UNIT_Y);
    auto* panelNode = scene.getRootSceneNode()->createChildSceneNode("FusePanel");
    panel = Ogre::Vector3(map.worldX(map.elevatorColumn()), 1.3f, map.worldZ(map.elevatorRow())) +
            rotation * Ogre::Vector3(0, 0, 1.28f);
    panelNode->setPosition(panel);

    panelNode->setOrientation(rotation *
                              Ogre::Quaternion(Ogre::Degree(180), Ogre::Vector3::UNIT_Y));
    box(scene, "PanelCase", {0, 0, 0}, {0.9f, 0.65f, 0.15f}, "Fuse/Panel", panelNode);
    for (int i = 0; i < 3; ++i) {
        const auto id = std::to_string(i);
        const float slotX = (i - 1) * 0.26f;
        box(scene, "Socket" + id, {slotX, 0, 0.09f}, {0.2f, 0.42f, 0.04f}, "Fuse/Socket",
            panelNode);
        installedModels[i] = fuseModel(scene, *panelNode, "InstalledFuse" + id, {slotX, 0, 0.15f});
        floorModels[i] = fuseModel(scene, *scene.getRootSceneNode(), "FloorFuse" + id,
                                   {fuses[i].x, 0.17f, fuses[i].z});
    }
    carriedModel = fuseModel(scene, viewNode, "CarriedFuse", {0.25f, -0.16f, -0.65f});
    carriedModel->roll(Ogre::Degree(-12));
    sync(fuses);
}

void FuseGraphics::sync(const std::array<Fuse, 3>& fuses)
{
    bool carrying = false;
    for (std::size_t i = 0; i < fuses.size(); ++i) {
        floorModels[i]->setPosition(fuses[i].x, 0.17f, fuses[i].z);
        floorModels[i]->setVisible(fuses[i].state == FuseState::OnFloor);
        installedModels[i]->setVisible(fuses[i].state == FuseState::Installed);
        carrying = carrying || fuses[i].state == FuseState::Carried;
    }
    carriedModel->setVisible(carrying);
}
