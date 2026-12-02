#include "GameHud.h"
#include "IntroTitle.h"
#include <OgreFontManager.h>
#include <OgreOverlayContainer.h>
#include <OgreOverlayManager.h>
#include <OgreRTShaderSystem.h>

namespace
{
void prepareShaders(const Ogre::MaterialPtr& material)
{
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    const auto& scheme = Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME;
    shaders.createShaderBasedTechnique(material->getTechnique(0), scheme);
    shaders.validateMaterial(scheme, *material);
}

Ogre::TextAreaOverlayElement* text(Ogre::OverlayContainer& panel, const Ogre::String& name, float x,
                                   float y, float size, const std::string& caption,
                                   bool centred = false, bool bottom = false)
{
    auto* label = static_cast<Ogre::TextAreaOverlayElement*>(
        Ogre::OverlayManager::getSingleton().createOverlayElement("TextArea", name));
    label->setMetricsMode(Ogre::GMM_PIXELS);
    label->setPosition(x, y);
    label->setDimensions(1, size * 2);
    label->setFontName("WrongFloor/HudFont");
    label->setCharHeight(size);
    label->setColour(Ogre::ColourValue(0.94f, 0.92f, 0.78f));
    label->setCaption(Ogre::String(caption));
    if (centred) {
        label->setHorizontalAlignment(Ogre::GHA_CENTER);
        label->setAlignment(Ogre::TextAreaOverlayElement::Center);
    }
    if (bottom)
        label->setVerticalAlignment(Ogre::GVA_BOTTOM);
    panel.addChild(label);
    return label;
}
Ogre::OverlayContainer* panel(const Ogre::String& name)
{
    auto* result = static_cast<Ogre::OverlayContainer*>(
        Ogre::OverlayManager::getSingleton().createOverlayElement("Panel", name));
    result->setDimensions(1, 1);
    return result;
}
}

GameHud::GameHud()
{
    auto& resources = Ogre::ResourceGroupManager::getSingleton();
    resources.addResourceLocation("assets/fonts", "FileSystem", "General");
    auto font = Ogre::FontManager::getSingleton().create("WrongFloor/HudFont", "General");
    font->setType(Ogre::FT_TRUETYPE);
    font->setSource("DejaVuSans.ttf");
    font->setTrueTypeSize(32);
    font->setTrueTypeResolution(96);
    font->addCodePointRange({32, 126});
    font->addCodePointRange({0x0400, 0x04ff});
    font->addCodePointRange({0x2000, 0x206f});
    font->load();
    prepareShaders(font->getMaterial());

    auto& manager = Ogre::OverlayManager::getSingleton();
    overlay = manager.create("WrongFloor/Hud");
    overlay->setZOrder(500);
    auto* root = panel("WrongFloor/HudRoot");
    overlay->add2D(root);
    prompt = text(*root, "HudPrompt", 0, -85, 24, "", true, true);
    overlay->hide();

    intro = std::make_unique<IntroTitle>();

    auto background =
        Ogre::MaterialManager::getSingleton().create("WrongFloor/VictoryBackground", "General");
    background->removeAllTechniques();
    auto* pass = background->createTechnique()->createPass();
    pass->setLightingEnabled(false);
    pass->setDepthCheckEnabled(false);
    pass->setDepthWriteEnabled(false);
    pass->setDiffuse(0.025f, 0.035f, 0.025f, 1);
    pass->setSelfIllumination(0.025f, 0.035f, 0.025f);

    Ogre::uchar pixel[] = {7, 10, 8};
    Ogre::Image image;
    image.loadDynamicImage(pixel, 1, 1, 1, Ogre::PF_BYTE_RGB, false);
    Ogre::TextureManager::getSingleton().loadImage("WrongFloor/DarkPixel", "General", image);
    pass->createTextureUnitState("WrongFloor/DarkPixel");
    prepareShaders(background);
    victory = manager.create("WrongFloor/Victory");
    victory->setZOrder(600);
    auto* end = panel("WrongFloor/VictoryRoot");
    end->setMaterialName("WrongFloor/VictoryBackground");
    victory->add2D(end);
    auto* title = text(*end, "VictoryTitle", 0, -85, 42, "ВЫ ВЫБРАЛИСЬ", true);
    title->setVerticalAlignment(Ogre::GVA_CENTER);
    auto* subtitle = text(*end, "VictorySubtitle", 0, -12, 22,
                          "Питание восстановлено. Лифт доставил вас наверх.", true);
    subtitle->setVerticalAlignment(Ogre::GVA_CENTER);
    auto* instruction = text(*end, "VictoryExit", 0, 55, 18, "Esc — закрыть игру", true);
    instruction->setVerticalAlignment(Ogre::GVA_CENTER);
}

GameHud::~GameHud()
{
    auto& manager = Ogre::OverlayManager::getSingleton();
    manager.destroy(overlay);
    manager.destroy(victory);

    for (const char* name : {"HudPrompt", "VictoryTitle", "VictorySubtitle", "VictoryExit"})
        manager.destroyOverlayElement(name);
    manager.destroyOverlayElement("WrongFloor/HudRoot");
    manager.destroyOverlayElement("WrongFloor/VictoryRoot");
}

void GameHud::update(const std::string& hint)
{
    prompt->setCaption(hint);
    if (hint.empty())
        overlay->hide();
    else
        overlay->show();
}

void GameHud::showVictory()
{
    intro->hide();
    overlay->hide();
    victory->show();
}

void GameHud::showIntroTitle()
{
    intro->show();
}

void GameHud::tick(float dt)
{
    intro->update(dt);
}
