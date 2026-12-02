#pragma once
#include <Ogre.h>
#include <OgreOverlay.h>
#include <OgreTextAreaOverlayElement.h>
#include <memory>
#include <string>

class IntroTitle;

class GameHud
{
  public:
    GameHud();
    ~GameHud();
    void update(const std::string& hint);
    void showVictory();
    void showIntroTitle();
    void tick(float dt);

  private:
    Ogre::Overlay* overlay;
    Ogre::Overlay* victory;
    Ogre::TextAreaOverlayElement* prompt;
    std::unique_ptr<IntroTitle> intro;
};
