#include "CreatureGraphics.h"
#include "RenderPrimitives.h"
#include <algorithm>
#include <stdexcept>

using graphics::makeMaterial;

CreatureGraphics::CreatureGraphics(Ogre::SceneManager& scene, const LevelMap& map)
{
    Ogre::ResourceGroupManager::getSingleton().addResourceLocation("assets/models/wendigo",
                                                                   "FileSystem", "General");
    makeMaterial("Wendigo/Material0", Ogre::ColourValue::White, false, "wendigo-0.png");
    makeMaterial("Wendigo/Material1", Ogre::ColourValue::White, false, "wendigo-1.png");
    entity = scene.createEntity("BackroomsCreature", "wendigo-rigged.mesh");
    creatureNode = scene.getRootSceneNode()->createChildSceneNode("CreatureNode");

    const auto candidates = map.reachableFloorCells(3);
    if (candidates.empty())
        throw std::runtime_error("No reachable creature spawn point");
    const auto [spawnX, spawnZ] = candidates.front();
    creatureNode->setPosition(map.worldX(spawnX), 0, map.worldZ(spawnZ));
    creatureNode->yaw(Ogre::Degree(180));
    modelNode = creatureNode->createChildSceneNode("CreatureModelNode");
    modelNode->attachObject(entity);

    entity->getMesh()->_setBounds(Ogre::AxisAlignedBox(-1.35f, -0.02f, -1.25f, 1.35f, 2.95f, 1.25f),
                                  false);
    entity->getMesh()->_setBoundingSphereRadius(3.5f);
    playAnimation("Idle");
}

bool CreatureGraphics::playAnimation(const Ogre::String& name)
{
    if (!entity->hasSkeleton() || !entity->getAllAnimationStates()->hasAnimationState(name))
        return false;
    auto* next = entity->getAnimationState(name);
    if (animation == next)
        return true;

    if (previousAnimation)
        previousAnimation->setEnabled(false);
    previousAnimation = animation;
    if (previousAnimation)
        previousAnimation->setWeight(1);
    animation = next;
    animation->setTimePosition(0);
    animation->setLoop(true);
    animation->setWeight(previousAnimation ? 0 : 1);
    animation->setEnabled(true);
    blendTime = 0;
    return true;
}

void CreatureGraphics::update(float dt)
{
    if (!animation)
        return;
    animation->addTime(dt);
    if (previousAnimation) {
        previousAnimation->addTime(dt);
        blendTime += dt;
        const float blend = std::min(blendTime / 0.18f, 1.0f);
        previousAnimation->setWeight(1 - blend);
        animation->setWeight(blend);
        if (blend >= 1) {
            previousAnimation->setEnabled(false);
            previousAnimation = nullptr;
        }
    }
}
