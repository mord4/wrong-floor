#pragma once
#include <OgreFont.h>
#include <OgreOverlay.h>
#include <OgreTextAreaOverlayElement.h>
#include <array>

class IntroTitle
{
  public:
    IntroTitle();
    ~IntroTitle();
    IntroTitle(const IntroTitle&) = delete;
    IntroTitle& operator=(const IntroTitle&) = delete;
    void show();
    void hide();
    void update(float dt);

  private:
    void animate();
    Ogre::Overlay* overlay;
    Ogre::FontPtr font;
    std::array<Ogre::TextAreaOverlayElement*, 10> letters{};
    std::array<Ogre::TextAreaOverlayElement*, 10> shadows{};
    float elapsed = -1;
};
