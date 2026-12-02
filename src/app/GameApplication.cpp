#include "GameApplication.h"
#include "FusePlacement.h"
#include "GameController.h"
#include "LevelGraphics.h"
#include <OgreOverlaySystem.h>
#include <random>

int runGame()
{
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

    scnMgr->addRenderQueueListener(ctx.getOverlaySystem());
    {
        GameHud hud;
        GameController keyHandler(playerNode, viewNode, map, session, fuseGraphics, creature,
                                  elevator, hud, ctx);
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
}
