#include "GameController.h"
#include <SDL2/SDL_keycode.h>
#include <algorithm>
#include <cmath>
#include <random>

void GameController::updateWalkingCamera(float distance, float dt, bool sprinting)
{
    const bool walking = distance > 0.00001f;
    walkPhase = std::fmod(walkPhase + distance * (sprinting ? 2.0f : 2.2f), Ogre::Math::TWO_PI);
    const float fatigue = condition.fatigue();
    breathPhase = std::fmod(breathPhase + dt * (2.5f + 3 * fatigue), Ogre::Math::TWO_PI);
    Ogre::Vector3 target(0, std::sin(breathPhase) * 0.008f * fatigue, 0);
    if (leftCtrlHeld || rightCtrlHeld)
        target.y -= 0.65f;
    float pitch = std::sin(breathPhase) * 0.12f * fatigue;
    float roll = 0;
    if (walking) {
        target.x += std::sin(walkPhase) * (sprinting ? 0.015f : 0.0035f);
        target.y += std::sin(walkPhase * 2) * (sprinting ? 0.026f : 0.0065f);
        pitch += std::sin(walkPhase * 2) * (sprinting ? 0.22f : 0.035f);
        roll = std::sin(walkPhase) * (sprinting ? 0.4f : 0.06f);
    }
    const float blend = 1 - std::exp(-12.0f * dt);
    viewNode->setPosition(viewNode->getPosition() + (target - viewNode->getPosition()) * blend);
    cameraPitch += (pitch - cameraPitch) * blend;
    cameraRoll += (roll - cameraRoll) * blend;
    viewNode->setOrientation(
        Ogre::Quaternion(Ogre::Degree(pitchAngle + cameraPitch), Ogre::Vector3::UNIT_X) *
        Ogre::Quaternion(Ogre::Degree(cameraRoll), Ogre::Vector3::UNIT_Z));
    const float fov = 65 + std::sin(breathPhase) * 0.35f * fatigue;
    if (std::abs(camera->getFOVy().valueDegrees() - fov) > 0.001f)
        camera->setFOVy(Ogre::Degree(fov));
    hud.setBreath(fatigue);
}

void GameController::beginCapture()
{
    phase = Phase::Capturing;
    captureTime = 0;
    capturePosition = captureDestination = playerNode->getPosition();
    auto retreat = capturePosition - creatures[attacker].node()->getPosition();
    retreat.y = 0;
    if (retreat.normalise() > 0.001f) {
        for (int step = 1; step <= 9; ++step) {
            const auto next = capturePosition + retreat * (step * 0.05f);
            if (!map.canStand(next.x, next.z, 0.18f) || !elevator.canStand(next.x, next.z, 0.18f))
                break;
            captureDestination = next;
        }
    }
    captureOrientation = playerNode->getOrientation() * viewNode->getOrientation();
    forward = backward = left = right = leftShiftHeld = rightShiftHeld = leftCtrlHeld = rightCtrlHeld = false;
    viewNode->setPosition(Ogre::Vector3::ZERO);
    viewNode->setOrientation(Ogre::Quaternion::IDENTITY);
    playerNode->setOrientation(captureOrientation);
    fuseGraphics.hideCarried();
    creatures[attacker].beginCapture(captureDestination);
    hud.reset();
    app.setWindowGrab(true);
}

void GameController::updateCapture(float dt)
{
    captureTime += dt;
    creatures[attacker].updateCapture(captureTime, dt);
    const auto head = creatures[attacker].node()->getPosition() +
                      Ogre::Vector3(0, creatures[attacker].captureFocusHeight(), 0);
    float retreat = std::clamp(captureTime / 0.28f, 0.0f, 1.0f);
    retreat = retreat * retreat * (3 - 2 * retreat);
    const auto bodyPosition = capturePosition + (captureDestination - capturePosition) * retreat -
                              Ogre::Vector3(0, std::min(captureTime, 1.0f) * 0.1f, 0);
    const auto direction = (head - bodyPosition).normalisedCopy();
    const auto facing =
        Ogre::Quaternion(Ogre::Radian(std::atan2(-direction.x, -direction.z)),
                         Ogre::Vector3::UNIT_Y) *
        Ogre::Quaternion(Ogre::Radian(std::asin(std::clamp(direction.y, -1.0f, 1.0f))),
                         Ogre::Vector3::UNIT_X);
    float turn = std::clamp(captureTime / 0.28f, 0.0f, 1.0f);
    turn = turn * turn * (3 - 2 * turn);
    playerNode->setOrientation(Ogre::Quaternion::Slerp(turn, captureOrientation, facing, true));
    const float shake =
        std::min(captureTime / 0.2f, 1.0f) * std::clamp((1.45f - captureTime) / 0.5f, 0.0f, 1.0f);
    playerNode->setPosition(bodyPosition);
    viewNode->setPosition(std::sin(captureTime * 43) * 0.009f * shake,
                          std::sin(captureTime * 37) * 0.007f * shake, 0);
    viewNode->setOrientation(Ogre::Quaternion(
        Ogre::Degree(std::sin(captureTime * 19) * 1.2f * shake), Ogre::Vector3::UNIT_Z));
    camera->setFOVy(Ogre::Degree(65 - 6 * std::min(captureTime / 0.7f, 1.0f)));
    float fade = std::clamp((captureTime - 1.0f) / 0.5f, 0.0f, 1.0f);
    hud.setCaptureFade(fade * fade * (3 - 2 * fade));
    hud.tick(dt);
    if (captureTime >= 1.65f) {
        phase = Phase::Lost;
        hud.showDefeat();
        app.setWindowGrab(false);
    }
}

void GameController::restart()
{
    session = GameSession(placeFuses(map, std::random_device{}()));
    fuseGraphics.sync(session.fuses());
    for (std::size_t i = 0; i < creatures.size(); ++i) {
        creatureAIs[i].reset(creatureSpawns[i]);
        creatures[i].reset(creatureAIs[i]);
    }
    attacker = 0;
    environment.reset();
    elevator.reset();
    condition = PlayerCondition{};
    phase = Phase::Playing;
    forward = backward = left = right = leftShiftHeld = rightShiftHeld = leftCtrlHeld = rightCtrlHeld = false;
    leftAltHeld = rightAltHeld = false;
    walkPhase = breathPhase = pitchAngle = cameraPitch = cameraRoll = captureTime = 0;
    playerNode->setPosition(elevator.spawnPosition());
    playerNode->setOrientation(elevator.facing());
    viewNode->setPosition(Ogre::Vector3::ZERO);
    viewNode->setOrientation(Ogre::Quaternion::IDENTITY);
    camera->setFOVy(Ogre::Degree(65));
    hud.reset();
    hud.showIntroTitle();
    app.setWindowGrab(true);
}

bool GameController::withinReach(float x, float z, float radius) const
{
    const auto& position = playerNode->getPosition();
    const float dx = position.x - x, dz = position.z - z;
    return dx * dx + dz * dz <= radius * radius;
}

bool GameController::tryPickFuse(int index)
{
    const auto& fuse = session.fuses()[index];
    if (!withinReach(fuse.x(), fuse.z(), 1.2f) || !session.pickUp(index))
        return false;
    fuseGraphics.sync(session.fuses());
    return true;
}

bool GameController::tryInsertFuse()
{
    const auto& panel = fuseGraphics.panelPosition();
    const auto toPanel = panel - playerNode->getPosition();
    if (withinReach(panel.x, panel.z, 1.5f) &&
        gazeDirection().dotProduct(toPanel.normalisedCopy()) > 0.5f && session.installCarried()) {
        fuseGraphics.sync(session.fuses());
        return true;
    }
    return false;
}

Ogre::Vector3 GameController::gazeDirection() const
{
    return (playerNode->getOrientation() * viewNode->getOrientation()) *
           Ogre::Vector3::NEGATIVE_UNIT_Z;
}

bool GameController::tryUseElevator(const Ogre::Vector3& position)
{
    if (!session.isPowered() || !elevator.canPressButton(position, gazeDirection()))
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
    std::string hint;
    const auto& panel = fuseGraphics.panelPosition();
    for (const auto& fuse : session.fuses())
        if (fuse.state() == FuseState::OnFloor && withinReach(fuse.x(), fuse.z(), 1.2f)) {
            hint = session.carriedIndex() == -1 ? "E — взять предохранитель" : "Руки заняты";
            break;
        }
    if (withinReach(panel.x, panel.z, 1.5f) &&
        gazeDirection().dotProduct((panel - position).normalisedCopy()) > 0.5f) {
        if (session.carriedIndex() != -1)
            hint = "E — установить предохранитель";
        else
            hint = "Щиток: " + std::to_string(session.installedCount()) + "/" +
                   std::to_string(session.fuses().size()) +
                   (session.isPowered() ? " — питание включено" : " — нужны предохранители");
    }
    if (elevator.canPressButton(position, gazeDirection()))
        hint = session.isPowered() ? "E — нажать кнопку и уехать" : "Кнопка лифта: нет питания";
    hud.update(hint);
}

GameController::GameController(Ogre::SceneNode* node, Ogre::SceneNode* view,
                               const LevelMap& levelMap, GameSession& gameSession,
                               FuseGraphics& graphics, std::array<CreatureGraphics, 2>& models,
                               std::array<CreatureAI, 2>& ais, SceneEnvironment& surroundings,
                               Elevator& lift, GameHud& gameHud,
                               OgreBites::ApplicationContext& context)
    : playerNode(node), map(levelMap), viewNode(view),
      camera(node->getCreator()->getCamera("PlayerCamera")), session(gameSession),
      fuseGraphics(graphics), creatures(models), creatureAIs(ais), environment(surroundings),
      elevator(lift), hud(gameHud), app(context)
{
    for (std::size_t i = 0; i < creatures.size(); ++i)
        creatureSpawns[i] = creatureAIs[i].currentPosition();
    hud.showIntroTitle();
}

void GameController::setMovementKey(int key, bool pressed)
{
    switch (key) {
    case 'w':
        forward = pressed;
        break;
    case 's':
        backward = pressed;
        break;
    case 'a':
        left = pressed;
        break;
    case 'd':
        right = pressed;
        break;
    }
}

bool GameController::keyPressed(const OgreBites::KeyboardEvent& evt)
{
    if (evt.keysym.sym == OgreBites::SDLK_ESCAPE)
        Ogre::Root::getSingleton().queueEndRendering();

    if (phase == Phase::Won || phase == Phase::Lost) {
        if (evt.keysym.sym == 'r' && !evt.repeat)
            restart();
        return true;
    }
    if (phase == Phase::Capturing)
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

    if (evt.keysym.sym == SDLK_LSHIFT || evt.keysym.sym == SDLK_RSHIFT) {
        if (evt.keysym.sym == SDLK_LSHIFT)
            leftShiftHeld = true;
        else
            rightShiftHeld = true;
        return true;
    }

    if (evt.keysym.sym == SDLK_LCTRL || evt.keysym.sym == SDLK_RCTRL) {
        if (evt.keysym.sym == SDLK_LCTRL)
            leftCtrlHeld = true;
        else
            rightCtrlHeld = true;
        return true;
    }

    if (elevator.isCinematic())
        return true;

    setMovementKey(evt.keysym.sym, true);

    if (evt.keysym.sym == 'e' && !evt.repeat) {
        if (tryUseElevator(playerNode->getPosition()))
            return true;
        if (session.carriedIndex() != -1) {
            tryInsertFuse();
        } else {
            for (int i = 0; i < static_cast<int>(session.fuses().size()); ++i)
                if (session.fuses()[i].state() == FuseState::OnFloor && tryPickFuse(i))
                    break;
        }
    }

    return true;
}

bool GameController::keyReleased(const OgreBites::KeyboardEvent& evt)
{
    if (evt.keysym.sym == SDLK_LSHIFT || evt.keysym.sym == SDLK_RSHIFT) {
        if (evt.keysym.sym == SDLK_LSHIFT)
            leftShiftHeld = false;
        else
            rightShiftHeld = false;
        return true;
    }

    if (evt.keysym.sym == SDLK_LCTRL || evt.keysym.sym == SDLK_RCTRL) {
        if (evt.keysym.sym == SDLK_LCTRL)
            leftCtrlHeld = false;
        else
            rightCtrlHeld = false;
        return true;
    }

    if (evt.keysym.sym == SDLK_LALT || evt.keysym.sym == SDLK_RALT) {
        if (evt.keysym.sym == SDLK_LALT)
            leftAltHeld = false;
        else
            rightAltHeld = false;
        app.setWindowGrab(phase == Phase::Capturing ||
                          (phase == Phase::Playing && !leftAltHeld && !rightAltHeld));
        return true;
    }

    setMovementKey(evt.keysym.sym, false);

    return true;
}

bool GameController::frameRenderingQueued(const Ogre::FrameEvent& evt)
{
    if (phase == Phase::Won || phase == Phase::Lost)
        return true;

    const float creatureDt = std::clamp(evt.timeSinceLastFrame, 0.0f, 0.05f);
    std::size_t nearest = attacker;
    if (phase == Phase::Playing &&
        playerNode->getPosition().squaredDistance(creatures[1 - nearest].node()->getPosition()) <
            playerNode->getPosition().squaredDistance(creatures[nearest].node()->getPosition()))
        nearest = 1 - nearest;
    environment.update(creatureDt, playerNode->getPosition(),
                       creatures[nearest].node()->getPosition(),
                       phase == Phase::Playing && !elevator.isCinematic());
    if (phase == Phase::Capturing) {
        updateCapture(creatureDt);
        return true;
    }
    const bool cinematic = elevator.isCinematic();
    const auto previousPhase = elevator.currentPhase();
    elevator.update(std::min(evt.timeSinceLastFrame, 0.1f), session.isPowered());
    if (previousPhase == Elevator::Phase::Arriving &&
        elevator.currentPhase() == Elevator::Phase::Opening)
        hud.hideIntroTitle();
    hud.tick(std::min(evt.timeSinceLastFrame, 0.1f));
    if (cinematic) {
        condition.update(creatureDt, false);
        hud.setBreath(condition.fatigue());
        for (auto& model : creatures) {
            model.playAnimation("Idle");
            model.update(creatureDt);
        }
        auto position = playerNode->getPosition();
        const auto liftPhase = elevator.currentPhase();
        if (liftPhase == Elevator::Phase::Boarding || liftPhase == Elevator::Phase::Closing ||
            liftPhase == Elevator::Phase::Departing || liftPhase == Elevator::Phase::Finished) {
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
            phase = Phase::Won;
            hud.showVictory();
            app.setWindowGrab(false);
        }
        return true;
    }

    Ogre::Vector3 direction(right - left, 0, backward - forward);
    const Ogre::Vector3 previousPosition = playerNode->getPosition();
    const bool crouching = leftCtrlHeld || rightCtrlHeld;
    const bool sprinting = !crouching && (leftShiftHeld || rightShiftHeld) && condition.canSprint();

    if (direction.squaredLength() > 0) {
        direction.normalise();

        const float dt = std::min(evt.timeSinceLastFrame, 0.05f);
        const float movementSpeed = crouching ? 1.4f : (sprinting ? sprintSpeed : speed);
        const Ogre::Vector3 movement =
            (playerNode->getOrientation() * direction) * movementSpeed * dt;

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

    const float distance = (playerNode->getPosition() - previousPosition).length();
    condition.update(creatureDt, sprinting && distance > 0.00001f);
    updateWalkingCamera(distance, creatureDt, sprinting);
    const auto playerPosition = playerNode->getPosition();
    for (std::size_t i = 0; i < creatures.size(); ++i) {
        creatureAIs[i].update(creatureDt, {playerPosition.x, playerPosition.z});
        creatures[i].sync(creatureAIs[i], creatureDt);
        creatures[i].update(creatureDt);
        const auto delta = creatures[i].node()->getPosition() - playerPosition;
        if (delta.x * delta.x + delta.z * delta.z <= 1.05f * 1.05f &&
            creatureAIs[i].canSeePlayer({playerPosition.x, playerPosition.z})) {
            attacker = i;
            beginCapture();
            return true;
        }
    }
    updateHud();
    return true;
}

bool GameController::mouseMoved(const OgreBites::MouseMotionEvent& evt)
{
    if (phase != Phase::Playing || elevator.isCinematic() || leftAltHeld || rightAltHeld)
        return true;

    playerNode->yaw(Ogre::Degree(-evt.xrel * sensitivity), Ogre::Node::TS_WORLD);

    pitchAngle = std::clamp(pitchAngle - evt.yrel * sensitivity, -80.0f, 80.0f);

    viewNode->setOrientation(
        Ogre::Quaternion(Ogre::Degree(pitchAngle + cameraPitch), Ogre::Vector3::UNIT_X) *
        Ogre::Quaternion(Ogre::Degree(cameraRoll), Ogre::Vector3::UNIT_Z));

    return true;
}
