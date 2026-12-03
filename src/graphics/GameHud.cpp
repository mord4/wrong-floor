#include "GameHud.h"
#include "GameState.h"
#include <OgreFont.h>
#include <OgreFontManager.h>
#include <OgreOverlayContainer.h>
#include <OgreOverlayManager.h>
#include <OgreRTShaderSystem.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <vector>

namespace
{
void prepareShaders(const Ogre::MaterialPtr& material)
{
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    const auto& scheme = Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME;
    shaders.createShaderBasedTechnique(material->getTechnique(0), scheme);
    shaders.validateMaterial(scheme, *material);
}

Ogre::FontPtr createFont(const Ogre::String& name, const Ogre::String& source, int size,
                         bool unicode = false)
{
    auto font = Ogre::FontManager::getSingleton().create(name, "General");
    font->setType(Ogre::FT_TRUETYPE);
    font->setSource(source);
    font->setTrueTypeSize(size);
    font->setTrueTypeResolution(96);
    font->addCodePointRange({32, unicode ? 126u : 90u});
    if (unicode) {
        font->addCodePointRange({0x0400, 0x04ff});
        font->addCodePointRange({0x2000, 0x206f});
    }
    font->load();
    prepareShaders(font->getMaterial());
    return font;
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

Ogre::GpuProgramParametersSharedPtr screenMaterial(const Ogre::String& name,
                                                   const Ogre::String& texture)
{
    auto& programs = Ogre::HighLevelGpuProgramManager::getSingleton();
    if (!programs.resourceExists("WrongFloor/ScreenVP")) {
        auto vertex = programs.createProgram("WrongFloor/ScreenVP", "General", "glsl",
                                             Ogre::GPT_VERTEX_PROGRAM);
        vertex->setSource(R"(#version 150
in vec4 vertex;
in vec2 uv0;
out vec2 screenUV;
void main() { gl_Position = vertex; screenUV = uv0; }
)");
        vertex->load();
        auto fragment = programs.createProgram("WrongFloor/ScreenFP", "General", "glsl",
                                               Ogre::GPT_FRAGMENT_PROGRAM);
        fragment->setSource(R"(#version 150
uniform sampler2D image;
uniform float opacity;
in vec2 screenUV;
out vec4 fragColour;
void main() { fragColour = texture(image, screenUV); fragColour.a *= opacity; }
)");
        fragment->load();
    }
    auto material = Ogre::MaterialManager::getSingleton().create(name, "General");
    auto* technique = material->getTechnique(0);
    technique->setSchemeName(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
    auto* pass = technique->getPass(0);
    pass->setLightingEnabled(false);
    pass->setDepthCheckEnabled(false);
    pass->setDepthWriteEnabled(false);
    pass->setCullingMode(Ogre::CULL_NONE);
    pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
    pass->setVertexProgram("WrongFloor/ScreenVP");
    pass->setFragmentProgram("WrongFloor/ScreenFP");
    auto* unit = pass->createTextureUnitState(texture);
    unit->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
    unit->setTextureFiltering(Ogre::TFO_BILINEAR);
    auto parameters = pass->getFragmentProgramParameters();
    parameters->setNamedConstant("image", 0);
    parameters->setNamedConstant("opacity", 0.0f);
    material->load();
    return parameters;
}

constexpr std::string_view caption = "WRONGFLOOR";
constexpr float duration = ElevatorSequence::rideDuration;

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

IntroTitle::IntroTitle()
{
    font = createFont("WrongFloor/TitleFont", "DejaVuSans-ExtraLight.ttf", 80);

    auto& manager = Ogre::OverlayManager::getSingleton();
    overlay = manager.create("WrongFloor/Intro");
    overlay->setZOrder(550);
    auto* root = panel("WrongFloor/IntroRoot");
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

GameHud::GameHud()
{
    auto& resources = Ogre::ResourceGroupManager::getSingleton();
    resources.addResourceLocation("assets/fonts", "FileSystem", "General");
    createFont("WrongFloor/HudFont", "DejaVuSans.ttf", 32, true);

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
    auto* instruction =
        text(*end, "VictoryExit", 0, 55, 18, "R — начать заново / Esc — выйти", true);
    instruction->setVerticalAlignment(Ogre::GVA_CENTER);
    constexpr int size = 128;
    std::vector<Ogre::uchar> pixels(size * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float dx = (x + 0.5f) * 2 / size - 1;
            const float dy = (y + 0.5f) * 2 / size - 1;
            const float edge = std::clamp(std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f);
            const int i = (y * size + x) * 4;
            pixels[i] = 248;
            pixels[i + 1] = 246;
            pixels[i + 2] = 237;
            pixels[i + 3] = static_cast<Ogre::uchar>(255 * (0.2f + 0.8f * edge * edge));
        }
    }
    Ogre::Image haze;
    haze.loadDynamicImage(pixels.data(), size, size, 1, Ogre::PF_BYTE_RGBA, false);
    Ogre::TextureManager::getSingleton().loadImage("WrongFloor/BreathTexture", "General", haze);
    breathParameters = screenMaterial("WrongFloor/Breath", "WrongFloor/BreathTexture");
    captureParameters = screenMaterial("WrongFloor/CaptureFade", "WrongFloor/DarkPixel");
    effects = manager.create("WrongFloor/Effects");
    effects->setZOrder(450);
    auto* effectRoot = panel("WrongFloor/EffectsRoot");
    effects->add2D(effectRoot);
    breathPanel = panel("WrongFloor/BreathPanel");
    breathPanel->setMaterialName("WrongFloor/Breath");
    effectRoot->addChild(breathPanel);
    capturePanel = panel("WrongFloor/CapturePanel");
    capturePanel->setMaterialName("WrongFloor/CaptureFade");
    effectRoot->addChild(capturePanel);
    effects->hide();
}

GameHud::~GameHud()
{
    auto& manager = Ogre::OverlayManager::getSingleton();
    manager.destroy(overlay);
    manager.destroy(victory);
    manager.destroy(effects);
    manager.destroyOverlayElement("WrongFloor/BreathPanel");
    manager.destroyOverlayElement("WrongFloor/CapturePanel");
    manager.destroyOverlayElement("WrongFloor/EffectsRoot");

    for (const char* name : {"HudPrompt", "VictoryTitle", "VictorySubtitle", "VictoryExit"})
        manager.destroyOverlayElement(name);
    manager.destroyOverlayElement("WrongFloor/HudRoot");
    manager.destroyOverlayElement("WrongFloor/VictoryRoot");
}

void GameHud::update(const std::string& hint)
{
    if (hint == lastHint)
        return;
    lastHint = hint;
    prompt->setCaption(hint);
    if (hint.empty())
        overlay->hide();
    else
        overlay->show();
}

void GameHud::showOutcome(bool escaped)
{
    intro->hide();
    overlay->hide();
    effects->hide();
    auto& manager = Ogre::OverlayManager::getSingleton();
    auto* title =
        static_cast<Ogre::TextAreaOverlayElement*>(manager.getOverlayElement("VictoryTitle"));
    auto* subtitle = manager.getOverlayElement("VictorySubtitle");
    title->setCaption(escaped ? "ВЫ ВЫБРАЛИСЬ" : "ВАС НАШЛИ");
    title->setColour(escaped ? Ogre::ColourValue(0.94f, 0.92f, 0.78f)
                             : Ogre::ColourValue(0.8f, 0.34f, 0.25f));
    subtitle->setCaption(escaped ? "Питание восстановлено. Лифт доставил вас наверх."
                                 : "Коридоры запомнили ваши шаги.");
    victory->show();
}

void GameHud::showVictory()
{
    showOutcome(true);
}
void GameHud::showDefeat()
{
    showOutcome(false);
}

void GameHud::reset()
{
    intro->hide();
    overlay->hide();
    victory->hide();
    effects->hide();
    lastHint.clear();
    prompt->setCaption("");
    breathTarget = breathAmount = breathPhase = captureAmount = 0;
}

void GameHud::setBreath(float strength)
{
    breathTarget = std::clamp(strength, 0.0f, 1.0f);
}

void GameHud::setCaptureFade(float strength)
{
    captureAmount = std::clamp(strength, 0.0f, 1.0f);
}

void GameHud::showIntroTitle()
{
    intro->show();
}

void GameHud::tick(float dt)
{
    intro->update(dt);
    breathAmount += (breathTarget - breathAmount) * (1 - std::exp(-6.0f * dt));
    breathPhase = std::fmod(breathPhase + dt * (2.5f + 3 * breathAmount), Ogre::Math::TWO_PI);
    const float opacity = breathAmount * (0.11f + 0.025f * std::sin(breathPhase));
    breathParameters->setNamedConstant("opacity", opacity);
    captureParameters->setNamedConstant("opacity", captureAmount);
    breathPanel->setVisible(opacity > 0.001f);
    capturePanel->setVisible(captureAmount > 0);
    if (opacity > 0.001f || captureAmount > 0)
        effects->show();
    else
        effects->hide();
}

void GameHud::hideIntroTitle()
{
    intro->hide();
}
