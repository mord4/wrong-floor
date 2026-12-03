#include "GameController.h"
#include "SceneGraphics.h"
#include <OgreOverlaySystem.h>
#include <OgreRTShaderSystem.h>
#include <exception>
#include <iostream>
#include <random>

int main()
{
    try {
        OgreBites::ApplicationContext ctx("WrongFloor");
        ctx.initApp();

        Ogre::Root* root = ctx.getRoot();
        Ogre::SceneManager* scnMgr = root->createSceneManager();

        LevelMap map("maps/test.txt");
        Ogre::SceneNode* playerNode = createBackroomsScene(*scnMgr, *ctx.getRenderWindow(), map);

        Ogre::SceneNode* viewNode = scnMgr->getSceneNode("PlayerViewNode");
        Elevator elevator(*scnMgr, map);
        playerNode->setPosition(elevator.spawnPosition());
        playerNode->setOrientation(elevator.facing());
        GameSession session(placeFuses(map, std::random_device{}()));
        FuseGraphics fuseGraphics(*scnMgr, *viewNode, map, session.fuses());
        CreatureGraphics creature(*scnMgr, map);
        auto spawn = creature.node()->getPosition();
        CreatureAI creatureAI(map, {spawn.x, spawn.z});
        creatureAI.setPatrolRoute({{map.worldX(5), map.worldZ(2)},
                                   {map.worldX(21), map.worldZ(2)},
                                   {map.worldX(22), map.worldZ(15)},
                                   {map.worldX(2), map.worldZ(15)},
                                   {map.worldX(12), map.worldZ(9)}});

        scnMgr->addRenderQueueListener(ctx.getOverlaySystem());
        {
            GameHud hud;
            Ogre::RTShader::ShaderGenerator::getSingleton().validateScheme(
                Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
            GameController keyHandler(playerNode, viewNode, map, session, fuseGraphics, creature,
                                      creatureAI, elevator, hud, ctx);
            ctx.addInputListener(&keyHandler);
            root->addFrameListener(&keyHandler);

            ctx.setWindowGrab(true);

            ctx.getRoot()->startRendering();
            root->removeFrameListener(&keyHandler);
            ctx.removeInputListener(&keyHandler);
        }
        scnMgr->removeRenderQueueListener(ctx.getOverlaySystem());
        ctx.closeApp();

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Wrong Floor: " << error.what() << '\n';
        return 1;
    }
}
