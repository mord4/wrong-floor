#include "IntroTitle.h"
#include <OgreFontManager.h>
#include <OgreOverlayContainer.h>
#include <OgreOverlayManager.h>
#include <OgreRTShaderSystem.h>
#include <algorithm>
#include <cmath>
#include <string_view>

namespace
{
constexpr std::string_view caption = "WRONGFLOOR";
constexpr float duration = 4.4f;

float smooth(float value)
{
    const float t = std::clamp(value, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

Ogre::TextAreaOverlayElement* glyph(Ogre::OverlayContainer& root, const Ogre::String& name,
                                    char character)
{
    auto* label = static_cast<Ogre::TextAreaOverlayElement*>(
        Ogre::OverlayManager::getSingleton().createOverlayElement("TextArea", name));
    label->setMetricsMode(Ogre::GMM_PIXELS);
    label->setHorizontalAlignment(Ogre::GHA_CENTER);
    label->setVerticalAlignment(Ogre::GVA_CENTER);
    label->setFontName("WrongFloor/TitleFont");
    label->setCaption(Ogre::String(1, character));
    root.addChild(label);
    return label;
}
}

IntroTitle::IntroTitle()
{
    font = Ogre::FontManager::getSingleton().create("WrongFloor/TitleFont", "General");
    font->setType(Ogre::FT_TRUETYPE);
    font->setSource("DejaVuSans-ExtraLight.ttf");
    font->setTrueTypeSize(80);
    font->setTrueTypeResolution(96);
    font->addCodePointRange({32, 90});
    font->load();
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    const auto& scheme = Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME;
    shaders.createShaderBasedTechnique(font->getMaterial()->getTechnique(0), scheme);
    shaders.validateMaterial(scheme, *font->getMaterial());

    auto& manager = Ogre::OverlayManager::getSingleton();
    overlay = manager.create("WrongFloor/Intro");
    overlay->setZOrder(550);
    auto* root = static_cast<Ogre::OverlayContainer*>(
        manager.createOverlayElement("Panel", "WrongFloor/IntroRoot"));
    root->setDimensions(1, 1);
    overlay->add2D(root);
    for (std::size_t i = 0; i < caption.size(); ++i)
        shadows[i] = glyph(*root, "WrongFloor/TitleShadow" + std::to_string(i), caption[i]);
    for (std::size_t i = 0; i < caption.size(); ++i)
        letters[i] = glyph(*root, "WrongFloor/TitleLetter" + std::to_string(i), caption[i]);
    overlay->hide();
}

IntroTitle::~IntroTitle()
{
    auto& manager = Ogre::OverlayManager::getSingleton();
    manager.destroy(overlay);
    for (auto* letter : letters)
        manager.destroyOverlayElement(letter);
    for (auto* shadow : shadows)
        manager.destroyOverlayElement(shadow);
    manager.destroyOverlayElement("WrongFloor/IntroRoot");
}

void IntroTitle::show()
{
    elapsed = 0;
    animate();
    overlay->show();
}

void IntroTitle::hide()
{
    elapsed = -1;
    overlay->hide();
}

void IntroTitle::update(float dt)
{
    if (elapsed < 0)
        return;
    elapsed += std::max(dt, 0.0f);
    if (elapsed >= duration) {
        hide();
        return;
    }
    animate();
}

void IntroTitle::animate()
{
    const auto& manager = Ogre::OverlayManager::getSingleton();
    const float scale = std::clamp(
        std::min(manager.getViewportWidth() / 1280.0f, manager.getViewportHeight() / 720.0f), 0.25f,
        2.0f);
    const float settle = 1 - std::pow(1 - std::clamp(elapsed / 1.9f, 0.0f, 1.0f), 3.0f);
    const float fadeOut = smooth((duration - elapsed) / 1.25f);
    const float size = (78 - 2 * settle) * scale;
    const float tracking = (14 - 5 * settle + 3 * (1 - fadeOut)) * scale;
    const float wordGap = 30 * scale;
    float width = tracking * (caption.size() - 1) + wordGap;
    for (char character : caption)
        width += font->getGlyphInfo(character).advance * size;
    float x = -width / 2;
    for (std::size_t i = 0; i < caption.size(); ++i) {
        if (i == 5)
            x += wordGap;
        const float progress = std::clamp((elapsed - i * 0.045f) / 1.25f, 0.0f, 1.0f);
        const float reveal = smooth(progress);
        const float rise = 1 - std::pow(1 - progress, 3.0f);
        const float y = (-size / 2) + (14 * (1 - rise) - 6 * (1 - fadeOut)) * scale;
        const float alpha = reveal * fadeOut;
        letters[i]->setCharHeight(size);
        letters[i]->setDimensions(size * 2, size * 2);
        letters[i]->setPosition(x, y);
        letters[i]->setColour(Ogre::ColourValue(0.94f, 0.925f, 0.85f, alpha));
        shadows[i]->setCharHeight(size);
        shadows[i]->setDimensions(size * 2, size * 2);
        shadows[i]->setPosition(x + scale, y + 2 * scale);
        shadows[i]->setColour(Ogre::ColourValue(0.015f, 0.012f, 0.008f, alpha * 0.8f));
        x += font->getGlyphInfo(caption[i]).advance * size + tracking;
    }
}
