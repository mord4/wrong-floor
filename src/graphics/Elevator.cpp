#include "Elevator.h"
#include "RenderPrimitives.h"
#include <algorithm>
#include <cmath>

using graphics::box;
using graphics::makeMaterial;

Elevator::Elevator(Ogre::SceneManager& scene, const LevelMap& map)
{
    centre = Ogre::Vector3(map.worldX(map.elevatorColumn()), 0, map.worldZ(map.elevatorRow()));
    rotation = Ogre::Quaternion(Ogre::Degree(180), Ogre::Vector3::UNIT_Y);
    auto* cabin = scene.getRootSceneNode()->createChildSceneNode("ElevatorCabin");
    cabin->setPosition(centre);
    cabin->setOrientation(rotation);
    makeMaterial("Lift/Steel", Ogre::ColourValue(0.35f, 0.38f, 0.36f));
    makeMaterial("Lift/Door", Ogre::ColourValue(0.49f, 0.51f, 0.46f));
    makeMaterial("Lift/Dark", Ogre::ColourValue(0.08f, 0.09f, 0.08f));
    makeMaterial("Lift/Red", Ogre::ColourValue(0.8f, 0.12f, 0.04f), true);
    makeMaterial("Lift/Green", Ogre::ColourValue(0.1f, 0.8f, 0.25f), true);
    makeMaterial("Lift/Light", Ogre::ColourValue(0.8f, 0.85f, 0.7f), true);
    box(scene, "LiftFloor", {0, 0.015f, 0}, {2.8f, 0.03f, 2.8f}, "Lift/Dark", cabin);
    box(scene, "LiftRoof", {0, 2.75f, 0}, {2.8f, 0.1f, 2.8f}, "Lift/Steel", cabin);
    box(scene, "LiftBack", {0, 1.35f, 1.4f}, {2.8f, 2.7f, 0.15f}, "Lift/Steel", cabin);
    for (int side : {-1, 1}) {
        const auto id = std::to_string(side);
        box(scene, "LiftSide" + id, {side * 1.4f, 1.35f, 0}, {0.15f, 2.7f, 2.8f}, "Lift/Steel",
            cabin);
        box(scene, "LiftJamb" + id, {side * 1.125f, 1.35f, -1.4f}, {0.65f, 2.7f, 0.18f},
            "Lift/Steel", cabin);
        box(scene, "LiftRail" + id, {side * 1.28f, 0.95f, 0.35f}, {0.07f, 0.06f, 1.7f}, "Lift/Dark",
            cabin);
    }
    box(scene, "LiftLintel", {0, 2.55f, -1.4f}, {1.6f, 0.3f, 0.18f}, "Lift/Steel", cabin);
    leftDoor = cabin->createChildSceneNode("LeftSlidingDoor");
    rightDoor = cabin->createChildSceneNode("RightSlidingDoor");
    for (int side : {-1, 1}) {
        auto* door = side == -1 ? leftDoor : rightDoor;
        const auto id = std::to_string(side);
        door->setPosition(side * 0.4f, 1.2f, -1.4f);
        box(scene, "LiftDoor" + id, {0, 0, 0}, {0.8f, 2.4f, 0.08f}, "Lift/Door", door);
        box(scene, "LiftDoorSeam" + id, {-side * 0.39f, 0, 0.048f}, {0.018f, 2.4f, 0.015f},
            "Lift/Dark", door);
        box(scene, "LiftDoorInset" + id, {0, 0, 0.045f}, {0.012f, 1.7f, 0.012f}, "Lift/Steel",
            door);
    }
    box(scene, "LiftIndicatorFrame", {0, 2.55f, -1.29f}, {0.5f, 0.19f, 0.04f}, "Lift/Dark", cabin);
    for (int i = 0; i < 3; ++i)
        box(scene, "LiftIndicatorBar" + std::to_string(i), {-0.12f + i * 0.12f, 2.55f, -1.26f},
            {0.055f, 0.09f, 0.015f}, "Lift/Light", cabin);
    box(scene, "LiftThreshold", {0, 0.025f, -1.4f}, {1.6f, 0.04f, 0.25f}, "Lift/Steel", cabin);
    box(scene, "LiftLamp", {0, 2.68f, 0}, {1.2f, 0.035f, 0.6f}, "Lift/Light", cabin);
    box(scene, "LiftButtonPlate", {1.29f, 1.3f, -0.75f}, {0.05f, 0.4f, 0.25f}, "Lift/Dark", cabin);
    box(scene, "LiftButton", {1.245f, 1.3f, -0.75f}, {0.05f, 0.12f, 0.12f}, "Lift/Red", cabin);
    buttonLamp = scene.getEntity("LiftButton");
    button = centre + rotation * Ogre::Vector3(1.22f, 1.3f, -0.75f);
    cabinLight = scene.createLight("LiftCabinLight");
    cabinLight->setDiffuseColour(0.65f, 0.72f, 0.57f);
    cabinLight->setAttenuation(6, 1, 0.1f, 0.06f);
    auto* lightNode = cabin->createChildSceneNode();
    lightNode->setPosition(0, 2.5f, 0);
    lightNode->attachObject(cabinLight);
}

void Elevator::update(float dt, bool powered)
{
    sequence.update(dt);
    const auto phase = sequence.currentPhase();
    const float time = sequence.elapsed();
    const float openness = sequence.doorOpenness();
    leftDoor->setPosition(-0.4f - openness * 0.85f, 1.2f, -1.4f);
    rightDoor->setPosition(0.4f + openness * 0.85f, 1.2f, -1.4f);
    buttonLamp->setMaterialName(powered ? "Lift/Green" : "Lift/Red");
    const float flicker = (phase == Phase::Arriving || phase == Phase::Departing)
                              ? 0.88f + 0.12f * std::sin(time * 17)
                              : 1;
    cabinLight->setDiffuseColour(0.65f * flicker, 0.72f * flicker, 0.57f * flicker);
}

bool Elevator::beginDeparture()
{
    return sequence.beginDeparture();
}

bool Elevator::canPressButton(const Ogre::Vector3& position, const Ogre::Vector3& gaze) const
{
    if (currentPhase() != Phase::Ready)
        return false;
    const auto local = rotation.Inverse() * (position - centre);
    if (std::abs(local.x) > 1.1f || std::abs(local.z) > 1.1f)
        return false;
    const auto delta = button - position;
    return delta.squaredLength() <= 1.15f * 1.15f &&
           gaze.dotProduct(delta.normalisedCopy()) > 0.65f;
}

bool Elevator::canStand(float x, float z, float radius) const
{
    const auto local = rotation.Inverse() * (Ogre::Vector3(x, 0, z) - centre);
    const auto overlaps = [&](float cx, float cz, float sx, float sz) {
        return std::abs(local.x - cx) < sx / 2 + radius && std::abs(local.z - cz) < sz / 2 + radius;
    };
    if (overlaps(0, 1.4f, 2.8f, 0.15f) || overlaps(-1.4f, 0, 0.15f, 2.8f) ||
        overlaps(1.4f, 0, 0.15f, 2.8f) || overlaps(-1.125f, -1.4f, 0.65f, 0.18f) ||
        overlaps(1.125f, -1.4f, 0.65f, 0.18f))
        return false;
    return sequence.doorOpenness() >= 0.99f || !overlaps(0, -1.4f, 1.6f, 0.08f);
}

Ogre::Vector3 Elevator::spawnPosition() const
{
    return centre + rotation * Ogre::Vector3(0, 1.7f, 0.45f);
}
float Elevator::boardingProgress() const
{
    return sequence.boardingProgress();
}
float Elevator::cameraShake() const
{
    const auto phase = sequence.currentPhase();
    const float time = sequence.elapsed();
    if (phase != Phase::Arriving && phase != Phase::Departing)
        return 0;
    const float envelope = std::min(time, 1.0f) * std::min(rideDuration - time, 1.0f);
    return 0.018f * std::max(envelope, 0.0f) * std::sin(time * 23);
}
