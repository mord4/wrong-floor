#include "GameController.h"
#include <SDL2/SDL_keycode.h>
#include <algorithm>
#include <cmath>

void GameController::updateWalkingCamera(float distance, float dt)
{

    walkPhase = std::fmod(walkPhase + distance * 4.0f, Ogre::Math::TWO_PI);
    Ogre::Vector3 target = Ogre::Vector3::ZERO;
    if (distance > 0.00001f) {
        target.x = std::sin(walkPhase) * 0.004f;
        target.y = std::sin(walkPhase * 2) * 0.008f;
    }
    const float blend = 1 - std::exp(-12.0f * dt);
    viewNode->setPosition(viewNode->getPosition() + (target - viewNode->getPosition()) * blend);
}

bool GameController::tryPickFuse(const float dx, const float dz, const int i)
{
    if (dx * dx + dz * dz <= 1.2f * 1.2f) {
        if (!session.pickUp(i))
            return false;
        fuseGraphics.sync(session.fuses());

        return true;
    }

    return false;
}

bool GameController::tryInsertFuse(const float dx, const float dz)
{
    const auto toPanel = fuseGraphics.panelPosition() - playerNode->getPosition();
    if (dx * dx + dz * dz <= 1.5f * 1.5f &&
        gazeDirection().dotProduct(toPanel.normalisedCopy()) > 0.5f) {
        if (!session.installCarried())
            return false;
        fuseGraphics.sync(session.fuses());

        return true;
    }

    return false;
}

bool GameController::isElevatorPowered() const
{
    return session.isPowered();
}

Ogre::Vector3 GameController::gazeDirection() const
{
    return (playerNode->getOrientation() * viewNode->getOrientation()) *
           Ogre::Vector3::NEGATIVE_UNIT_Z;
}

bool GameController::tryUseElevator(const Ogre::Vector3& position)
{
    if (!isElevatorPowered() || !elevator.canPressButton(position, gazeDirection()))
        return false;
    if (!elevator.beginDeparture())
        return false;
    boardingStart = playerNode->getPosition();
    boardingOrientation = playerNode->getOrientation();
    boardingPitch = pitchAngle;
    forward = backward = left = right = false;
    hud.update("");
    return true;
}

void GameController::updateHud()
{
    const auto position = playerNode->getPosition();
    const auto nearby = [&](float x, float z, float radius) {
        const float dx = position.x - x, dz = position.z - z;
        return dx * dx + dz * dz <= radius * radius;
    };
    std::string hint;
    const auto& panel = fuseGraphics.panelPosition();
    for (const auto& fuse : session.fuses())
        if (fuse.state == FuseState::OnFloor && nearby(fuse.x, fuse.z, 1.2f)) {
            hint = session.carriedIndex() == -1 ? "E — взять предохранитель" : "Руки заняты";
            break;
        }
    if (nearby(panel.x, panel.z, 1.5f) &&
        gazeDirection().dotProduct((panel - position).normalisedCopy()) > 0.5f) {
        if (session.carriedIndex() != -1)
            hint = "E — установить предохранитель";
        else
            hint = "Щиток: " + std::to_string(session.installedCount()) + "/" +
                   std::to_string(session.fuses().size()) +
                   (isElevatorPowered() ? " — питание включено" : " — нужны предохранители");
    }
    if (elevator.canPressButton(position, gazeDirection()))
        hint = isElevatorPowered() ? "E — нажать кнопку и уехать" : "Кнопка лифта: нет питания";
    hud.update(hint);
}

GameController::GameController(Ogre::SceneNode* node, Ogre::SceneNode* view,
                               const LevelMap& levelMap, GameSession& gameSession,
                               FuseGraphics& graphics, CreatureGraphics& creatureModel,
                               Elevator& lift, GameHud& gameHud,
                               OgreBites::ApplicationContext& context)
    : playerNode(node), map(levelMap), viewNode(view), session(gameSession), fuseGraphics(graphics),
      creature(creatureModel), elevator(lift), hud(gameHud), app(context)
{
}

bool GameController::keyPressed(const OgreBites::KeyboardEvent& evt)
{
    if (evt.keysym.sym == OgreBites::SDLK_ESCAPE)
        Ogre::Root::getSingleton().queueEndRendering();

    if (won)
        return true;

    if (evt.keysym.sym == SDLK_LALT || evt.keysym.sym == SDLK_RALT) {
        if (evt.keysym.sym == SDLK_LALT)
            leftAltHeld = true;
        else
            rightAltHeld = true;
        if (!evt.repeat)
            app.setWindowGrab(false);
        return true;
    }

    if (elevator.isCinematic())
        return true;

    if (evt.keysym.sym == 'w')
        forward = true;

    if (evt.keysym.sym == 's')
        backward = true;

    if (evt.keysym.sym == 'a')
        left = true;

    if (evt.keysym.sym == 'd')
        right = true;

    if (evt.keysym.sym == 'e' && !evt.repeat) {
        const Ogre::Vector3 position = playerNode->getPosition();

        if (tryUseElevator(position))
            return true;

        if (session.carriedIndex() != -1) {
            const Ogre::Vector3& panel = fuseGraphics.panelPosition();

            const float dx = position.x - panel.x;
            const float dz = position.z - panel.z;

            tryInsertFuse(dx, dz);
        } else {
            for (int i = 0; i < static_cast<int>(session.fuses().size()); ++i) {
                if (session.fuses()[i].state != FuseState::OnFloor)
                    continue;

                const float dx = position.x - session.fuses()[i].x;
                const float dz = position.z - session.fuses()[i].z;

                if (tryPickFuse(dx, dz, i))
                    break;
            }
        }
    }

    return true;
}

bool GameController::keyReleased(const OgreBites::KeyboardEvent& evt)
{
    if (evt.keysym.sym == SDLK_LALT || evt.keysym.sym == SDLK_RALT) {
        if (evt.keysym.sym == SDLK_LALT)
            leftAltHeld = false;
        else
            rightAltHeld = false;
        app.setWindowGrab(!won && !leftAltHeld && !rightAltHeld);
        return true;
    }

    if (evt.keysym.sym == 'w')
        forward = false;

    if (evt.keysym.sym == 's')
        backward = false;

    if (evt.keysym.sym == 'a')
        left = false;

    if (evt.keysym.sym == 'd')
        right = false;

    return true;
}

bool GameController::frameRenderingQueued(const Ogre::FrameEvent& evt)
{
    if (won)
        return true;

    creature.update(std::min(evt.timeSinceLastFrame, 0.1f));
    const bool cinematic = elevator.isCinematic();
    const auto previousPhase = elevator.currentPhase();
    elevator.update(std::min(evt.timeSinceLastFrame, 0.1f), isElevatorPowered());
    if (previousPhase == Elevator::Phase::Arriving &&
        elevator.currentPhase() == Elevator::Phase::Opening)
        hud.showIntroTitle();
    hud.tick(std::min(evt.timeSinceLastFrame, 0.1f));
    if (cinematic) {
        auto position = playerNode->getPosition();
        const auto phase = elevator.currentPhase();
        if (phase == Elevator::Phase::Boarding || phase == Elevator::Phase::Closing ||
            phase == Elevator::Phase::Departing || phase == Elevator::Phase::Finished) {
            float t = elevator.boardingProgress();
            t = t * t * (3 - 2 * t);
            position = boardingStart + (elevator.centreViewPosition() - boardingStart) * t;
            playerNode->setOrientation(
                Ogre::Quaternion::Slerp(t, boardingOrientation, elevator.facing(), true));
            pitchAngle = boardingPitch * (1 - t);
        }
        viewNode->setPosition(Ogre::Vector3::ZERO);
        position.y = 1.7f + elevator.cameraShake();
        playerNode->setPosition(position);
        const float turn = std::min(evt.timeSinceLastFrame * 3.0f, 1.0f);
        playerNode->setOrientation(
            Ogre::Quaternion::Slerp(turn, playerNode->getOrientation(), elevator.facing(), true));
        pitchAngle *= (1 - turn);
        viewNode->setOrientation(Ogre::Quaternion(Ogre::Degree(pitchAngle), Ogre::Vector3::UNIT_X));
        hud.update("");
        if (elevator.finished()) {
            won = true;
            hud.showVictory();
            app.setWindowGrab(false);
        }
        return true;
    }

    Ogre::Vector3 direction = Ogre::Vector3::ZERO;
    const Ogre::Vector3 previousPosition = playerNode->getPosition();

    if (forward)
        direction.z -= 1;

    if (backward)
        direction.z += 1;

    if (left)
        direction.x -= 1;

    if (right)
        direction.x += 1;

    if (direction.squaredLength() > 0) {
        direction.normalise();

        const float dt = std::min(evt.timeSinceLastFrame, 0.05f);
        const Ogre::Vector3 movement = (playerNode->getOrientation() * direction) * speed * dt;

        Ogre::Vector3 position = playerNode->getPosition();
        constexpr float radius = 0.25f;

        if (map.canStand(position.x + movement.x, position.z, radius) &&
            elevator.canStand(position.x + movement.x, position.z, radius))
            position.x += movement.x;

        if (map.canStand(position.x, position.z + movement.z, radius) &&
            elevator.canStand(position.x, position.z + movement.z, radius))
            position.z += movement.z;

        playerNode->setPosition(position);
    }

    updateWalkingCamera((playerNode->getPosition() - previousPosition).length(),
                        std::min(evt.timeSinceLastFrame, 0.1f));
    updateHud();
    return true;
}

bool GameController::mouseMoved(const OgreBites::MouseMotionEvent& evt)
{
    if (won || elevator.isCinematic() || leftAltHeld || rightAltHeld)
        return true;

    playerNode->yaw(Ogre::Degree(-evt.xrel * sensitivity), Ogre::Node::TS_WORLD);

    pitchAngle = std::clamp(pitchAngle - evt.yrel * sensitivity, -80.0f, 80.0f);

    viewNode->setOrientation(Ogre::Quaternion(Ogre::Degree(pitchAngle), Ogre::Vector3::UNIT_X));

    return true;
}
