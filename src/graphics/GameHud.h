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
    void showDefeat();
    void reset();
    void setBreath(float strength);
    void setCaptureFade(float strength);
    void showIntroTitle();
    void hideIntroTitle();
    void tick(float dt);

  private:
    Ogre::Overlay* overlay;
    Ogre::Overlay* victory;
    Ogre::TextAreaOverlayElement* prompt;
    std::string lastHint;
    std::unique_ptr<IntroTitle> intro;
    Ogre::Overlay* effects;
    Ogre::OverlayContainer* breathPanel;
    Ogre::OverlayContainer* capturePanel;
    Ogre::GpuProgramParametersSharedPtr breathParameters;
    Ogre::GpuProgramParametersSharedPtr captureParameters;
    float breathTarget = 0;
    float breathAmount = 0;
    float breathPhase = 0;
    float captureAmount = 0;
    void showOutcome(bool escaped);
};
