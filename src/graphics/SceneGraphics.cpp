#include "SceneGraphics.h"
#include "CreatureAI.h"
#include <OgreRTShaderSystem.h>
#include <OgreShaderExHardwareSkinning.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
void makeMaterial(const Ogre::String& name, const Ogre::ColourValue& colour, bool emissive = false,
                  const Ogre::String& texture = "")
{
    auto material = Ogre::MaterialManager::getSingleton().create(name, "General");
    material->removeAllTechniques();
    auto* technique = material->createTechnique();
    auto* pass = technique->createPass();
    pass->setDiffuse(colour);
    pass->setAmbient(colour);
    if (!texture.empty())
        pass->createTextureUnitState(texture);
    if (emissive)
        pass->setSelfIllumination(colour);
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    if (!shaders.createShaderBasedTechnique(technique,
                                            Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME))
        throw std::runtime_error("Cannot create material shaders: " + name);
}

Ogre::SceneNode* box(Ogre::SceneManager& scene, const Ogre::String& name,
                     const Ogre::Vector3& position, const Ogre::Vector3& size,
                     const Ogre::String& material, Ogre::SceneNode* parent = nullptr)
{
    auto* entity = scene.createEntity(name, Ogre::SceneManager::PT_CUBE);
    entity->setMaterialName(material);
    auto* node = (parent ? parent : scene.getRootSceneNode())->createChildSceneNode(name + "Node");
    node->setPosition(position);
    node->setScale(size / 100.0f);
    node->attachObject(entity);
    return node;
}

Ogre::SceneNode* fuseModel(Ogre::SceneManager& scene, Ogre::SceneNode& parent,
                           const Ogre::String& name, const Ogre::Vector3& position)
{
    auto* node = parent.createChildSceneNode(name);
    node->setPosition(position);
    auto* entity = scene.createEntity(name + "Mesh", "fuse.mesh");
    node->attachObject(entity);
    return node;
}

const std::array<Ogre::String, 5> levelMaterials{"Backrooms/Wallpaper", "Backrooms/Carpet",
                                                 "Backrooms/Ceiling", "Backrooms/LampFrame",
                                                 "Backrooms/Lamp"};
const std::array<Ogre::ColourValue, 5> levelColours{
    Ogre::ColourValue::White, Ogre::ColourValue(0.35f, 0.29f, 0.14f),
    Ogre::ColourValue(0.66f, 0.64f, 0.48f), Ogre::ColourValue(0.18f, 0.18f, 0.14f),
    Ogre::ColourValue(0.95f, 0.91f, 0.65f)};

bool hasLamp(const LevelMap& map, int x, int z)
{
    return map.cell(x, z) == '.' && (x + z) % 2 == 0;
}

struct LevelVertex {
    Ogre::Vector3 position, normal;
    Ogre::Vector2 uv;
    Ogre::ColourValue colour;
};

class LevelBatch
{
  public:
    explicit LevelBatch(const std::vector<Ogre::Vector3>& lamps) : lamps(lamps) {}

    void quad(int material, const std::array<Ogre::Vector3, 4>& points, const Ogre::Vector3& normal)
    {
        constexpr std::array<std::array<float, 2>, 4> uv{{{0, 1}, {1, 1}, {1, 0}, {0, 0}}};
        for (std::size_t i = 0; i < points.size(); ++i) {
            Ogre::ColourValue colour = levelColours[material];
            if (material != 4) {
                Ogre::ColourValue light(0.28f, 0.26f, 0.19f);
                for (const auto& lamp : lamps) {
                    const auto delta = lamp - points[i];
                    const float squared = delta.squaredLength();
                    if (squared >= 64 || squared < 0.0001f)
                        continue;
                    const float distance = std::sqrt(squared);
                    const float diffuse = std::max(0.0f, normal.dotProduct(delta) / distance);
                    light += Ogre::ColourValue(0.8f, 0.75f, 0.53f) *
                             (diffuse / (1 + 0.12f * distance + 0.04f * squared));
                }
                light.saturate();
                colour = colour * light;
                colour.saturate();
            }
            vertices[material].push_back({points[i], normal, {uv[i][0], uv[i][1]}, colour});
        }
    }

    void box(int material, const Ogre::Vector3& centre, const Ogre::Vector3& size)
    {
        const auto low = centre - size / 2, high = centre + size / 2;
        quad(material,
             {{{low.x, low.y, high.z},
               {high.x, low.y, high.z},
               {high.x, high.y, high.z},
               {low.x, high.y, high.z}}},
             Ogre::Vector3::UNIT_Z);
        quad(material,
             {{{high.x, low.y, low.z},
               {low.x, low.y, low.z},
               {low.x, high.y, low.z},
               {high.x, high.y, low.z}}},
             Ogre::Vector3::NEGATIVE_UNIT_Z);
        quad(material,
             {{{high.x, low.y, high.z},
               {high.x, low.y, low.z},
               {high.x, high.y, low.z},
               {high.x, high.y, high.z}}},
             Ogre::Vector3::UNIT_X);
        quad(material,
             {{{low.x, low.y, low.z},
               {low.x, low.y, high.z},
               {low.x, high.y, high.z},
               {low.x, high.y, low.z}}},
             Ogre::Vector3::NEGATIVE_UNIT_X);
        quad(material,
             {{{low.x, high.y, high.z},
               {high.x, high.y, high.z},
               {high.x, high.y, low.z},
               {low.x, high.y, low.z}}},
             Ogre::Vector3::UNIT_Y);
        quad(material,
             {{{low.x, low.y, low.z},
               {high.x, low.y, low.z},
               {high.x, low.y, high.z},
               {low.x, low.y, high.z}}},
             Ogre::Vector3::NEGATIVE_UNIT_Y);
    }

    void build(Ogre::SceneManager& scene, const Ogre::String& name)
    {
        auto* mesh = scene.createManualObject(name);
        mesh->setCastShadows(false);
        mesh->setQueryFlags(0);
        for (std::size_t material = 0; material < vertices.size(); ++material) {
            const auto& data = vertices[material];
            if (data.empty())
                continue;
            mesh->begin(levelMaterials[material], Ogre::RenderOperation::OT_TRIANGLE_LIST);
            for (const auto& vertex : data) {
                mesh->position(vertex.position);
                mesh->normal(vertex.normal);
                mesh->colour(vertex.colour);
                mesh->textureCoord(vertex.uv);
            }
            for (unsigned int i = 0; i < data.size(); i += 4)
                mesh->quad(i, i + 1, i + 2, i + 3);
            mesh->end();
        }
        if (mesh->getNumSections() == 0) {
            scene.destroyManualObject(mesh);
            return;
        }
        scene.getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
    }

  private:
    const std::vector<Ogre::Vector3>& lamps;
    std::array<std::vector<LevelVertex>, 5> vertices;
};

void buildLevel(Ogre::SceneManager& scene, const LevelMap& map)
{
    std::vector<Ogre::Vector3> lamps;
    for (int z = 0; z < map.height(); ++z)
        for (int x = 0; x < map.width(); ++x)
            if (hasLamp(map, x, z))
                lamps.emplace_back(map.worldX(x), 2.7f, map.worldZ(z));
    const float half = LevelMap::cellSize / 2;
    constexpr int chunkSize = 4;
    for (int cz = 0; cz < map.height(); cz += chunkSize) {
        for (int cx = 0; cx < map.width(); cx += chunkSize) {
            LevelBatch batch(lamps);
            for (int z = cz; z < std::min(cz + chunkSize, map.height()); ++z) {
                for (int x = cx; x < std::min(cx + chunkSize, map.width()); ++x) {
                    const float left = map.worldX(x) - half, right = map.worldX(x) + half;
                    const float back = map.worldZ(z) - half, front = map.worldZ(z) + half;
                    if (map.isWall(x, z)) {
                        if (!map.isWall(x, z + 1))
                            batch.quad(0,
                                       {{{left, 0, front},
                                         {right, 0, front},
                                         {right, 3, front},
                                         {left, 3, front}}},
                                       Ogre::Vector3::UNIT_Z);
                        if (!map.isWall(x, z - 1))
                            batch.quad(0,
                                       {{{right, 0, back},
                                         {left, 0, back},
                                         {left, 3, back},
                                         {right, 3, back}}},
                                       Ogre::Vector3::NEGATIVE_UNIT_Z);
                        if (!map.isWall(x + 1, z))
                            batch.quad(0,
                                       {{{right, 0, front},
                                         {right, 0, back},
                                         {right, 3, back},
                                         {right, 3, front}}},
                                       Ogre::Vector3::UNIT_X);
                        if (!map.isWall(x - 1, z))
                            batch.quad(0,
                                       {{{left, 0, back},
                                         {left, 0, front},
                                         {left, 3, front},
                                         {left, 3, back}}},
                                       Ogre::Vector3::NEGATIVE_UNIT_X);
                    } else {
                        batch.quad(1,
                                   {{{left, 0, front},
                                     {right, 0, front},
                                     {right, 0, back},
                                     {left, 0, back}}},
                                   Ogre::Vector3::UNIT_Y);
                        batch.quad(2,
                                   {{{left, 3, back},
                                     {right, 3, back},
                                     {right, 3, front},
                                     {left, 3, front}}},
                                   Ogre::Vector3::NEGATIVE_UNIT_Y);
                        if (hasLamp(map, x, z)) {
                            batch.box(3, {map.worldX(x), 2.95f, map.worldZ(z)},
                                      {1.4f, 0.08f, 0.6f});
                            batch.box(4, {map.worldX(x), 2.9f, map.worldZ(z)},
                                      {1.25f, 0.025f, 0.45f});
                        }
                    }
                }
            }
            batch.build(scene, "LevelChunk" + std::to_string(cx) + "_" + std::to_string(cz));
        }
    }
    for (int i = 0; i < 8; ++i) {
        auto* light = scene.createLight("LevelLight" + std::to_string(i));
        light->setDiffuseColour(0.8f, 0.75f, 0.53f);
        light->setAttenuation(8, 1, 0.12f, 0.04f);
        scene.getRootSceneNode()
            ->createChildSceneNode("LevelLightNode" + std::to_string(i))
            ->attachObject(light);
    }
}
}

Ogre::SceneNode* createBackroomsScene(Ogre::SceneManager& scene, Ogre::RenderWindow& window,
                                      const LevelMap& map)
{
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    shaders.addSceneManager(&scene);
    auto* lighting = shaders.getRenderState(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
    lighting->setLightCount(4);
    lighting->setLightCountAutoUpdate(false);
    scene.setAmbientLight(Ogre::ColourValue(0.28f, 0.26f, 0.19f));
    scene.setFog(Ogre::FOG_LINEAR, Ogre::ColourValue(0.16f, 0.14f, 0.08f), 0, 10, 25);

    Ogre::ResourceGroupManager::getSingleton().addResourceLocation("assets/textures/backrooms",
                                                                   "FileSystem", "General");
    makeMaterial("Backrooms/Wallpaper", Ogre::ColourValue::White, false,
                 "backrooms-wall-diffuse.png");
    auto wallpaper = Ogre::MaterialManager::getSingleton().getByName("Backrooms/Wallpaper");
    auto* texture = wallpaper->getTechnique(0)->getPass(0)->getTextureUnitState(0);
    texture->setTextureAddressingMode(Ogre::TextureUnitState::TAM_WRAP);
    texture->setTextureScale(0.2f, 0.2f);
    texture->setTextureFiltering(Ogre::TFO_ANISOTROPIC);
    texture->setTextureAnisotropy(8);
    makeMaterial("Backrooms/Carpet", Ogre::ColourValue(0.35f, 0.29f, 0.14f));
    makeMaterial("Backrooms/Ceiling", Ogre::ColourValue(0.66f, 0.64f, 0.48f));
    makeMaterial("Backrooms/LampFrame", Ogre::ColourValue(0.18f, 0.18f, 0.14f));
    makeMaterial("Backrooms/Lamp", Ogre::ColourValue(0.95f, 0.91f, 0.65f), true);

    for (const auto& name : levelMaterials) {
        auto* pass =
            Ogre::MaterialManager::getSingleton().getByName(name)->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setMaxSimultaneousLights(0);
        pass->setVertexColourTracking(Ogre::TVC_DIFFUSE);
    }
    buildLevel(scene, map);
    const Ogre::Vector3 start(map.worldX(map.elevatorColumn()), 1.7f,
                              map.worldZ(map.elevatorRow()));
    updateSceneLighting(scene, map, start, start);

    auto* camera = scene.createCamera("PlayerCamera");
    camera->setNearClipDistance(0.1f);
    camera->setFarClipDistance(28);
    camera->setAutoAspectRatio(true);
    camera->setFOVy(Ogre::Degree(65));
    auto* cameraNode = scene.getRootSceneNode()->createChildSceneNode("PlayerCameraNode");
    cameraNode->setPosition(map.worldX(map.elevatorColumn()), 1.7f, map.worldZ(map.elevatorRow()));

    auto* viewNode = cameraNode->createChildSceneNode("PlayerViewNode");
    viewNode->attachObject(camera);
    auto* viewport = window.addViewport(camera);
    viewport->setBackgroundColour(Ogre::ColourValue(0.16f, 0.14f, 0.08f));
    viewport->setMaterialScheme(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
    return cameraNode;
}

void updateSceneLighting(Ogre::SceneManager& scene, const LevelMap& map,
                         const Ogre::Vector3& player, const Ogre::Vector3& creature)
{
    struct Candidate {
        float distance = std::numeric_limits<float>::max();
        Ogre::Vector3 position = Ogre::Vector3::ZERO;
    };
    std::array<Candidate, 8> nearest;
    const std::array<Ogre::Vector3, 2> anchors{player, creature};
    for (int z = 0; z < map.height(); ++z) {
        for (int x = 0; x < map.width(); ++x) {
            if (!hasLamp(map, x, z))
                continue;
            const Ogre::Vector3 position(map.worldX(x), 2.7f, map.worldZ(z));
            for (std::size_t group = 0; group < anchors.size(); ++group) {
                const float distance = (position - anchors[group]).squaredLength();
                const std::size_t begin = group * 4, end = begin + 4;
                for (std::size_t i = begin; i < end; ++i) {
                    if (distance >= nearest[i].distance)
                        continue;
                    for (std::size_t j = end - 1; j > i; --j)
                        nearest[j] = nearest[j - 1];
                    nearest[i] = {distance, position};
                    break;
                }
            }
        }
    }
    for (std::size_t i = 0; i < nearest.size(); ++i) {
        bool visible = nearest[i].distance < std::numeric_limits<float>::max();
        for (std::size_t j = 0; j < i; ++j)
            if (nearest[i].position == nearest[j].position)
                visible = false;
        auto* node = scene.getSceneNode("LevelLightNode" + std::to_string(i));
        if (node->getPosition() != nearest[i].position)
            node->setPosition(nearest[i].position);
        if (node->getAttachedObject(0)->isVisible() != visible)
            node->getAttachedObject(0)->setVisible(visible);
    }
}

FuseGraphics::FuseGraphics(Ogre::SceneManager& scene, Ogre::SceneNode& viewNode,
                           const LevelMap& map, const std::array<Fuse, 3>& fuses)
{
    Ogre::ResourceGroupManager::getSingleton().addResourceLocation("assets/models/fuse",
                                                                   "FileSystem", "General");
    makeMaterial("FuseAsset/Zinc", Ogre::ColourValue::White, false, "fuse-0.png");
    makeMaterial("FuseAsset/Ceramic", Ogre::ColourValue::White, false, "fuse-1.png");
    makeMaterial("FuseAsset/Print", Ogre::ColourValue::White, false, "fuse-2.png");
    auto metal = Ogre::MaterialManager::getSingleton().getByName("FuseAsset/Zinc");
    metal->getTechnique(0)->getPass(0)->setSpecular(0.5f, 0.5f, 0.5f, 1);
    metal->getTechnique(0)->getPass(0)->setShininess(48);
    makeMaterial("Fuse/Panel", Ogre::ColourValue(0.13f, 0.16f, 0.15f));
    makeMaterial("Fuse/Socket", Ogre::ColourValue(0.025f, 0.03f, 0.025f));

    const Ogre::Quaternion rotation(Ogre::Degree(180), Ogre::Vector3::UNIT_Y);
    auto* panelNode = scene.getRootSceneNode()->createChildSceneNode("FusePanel");
    panel = Ogre::Vector3(map.worldX(map.elevatorColumn()), 1.3f, map.worldZ(map.elevatorRow())) +
            rotation * Ogre::Vector3(0, 0, 1.28f);
    panelNode->setPosition(panel);

    panelNode->setOrientation(rotation *
                              Ogre::Quaternion(Ogre::Degree(180), Ogre::Vector3::UNIT_Y));
    box(scene, "PanelCase", {0, 0, 0}, {0.9f, 0.65f, 0.15f}, "Fuse/Panel", panelNode);
    for (int i = 0; i < 3; ++i) {
        const auto id = std::to_string(i);
        const float slotX = (i - 1) * 0.26f;
        box(scene, "Socket" + id, {slotX, 0, 0.09f}, {0.2f, 0.42f, 0.04f}, "Fuse/Socket",
            panelNode);
        installedModels[i] = fuseModel(scene, *panelNode, "InstalledFuse" + id, {slotX, 0, 0.15f});
        floorModels[i] = fuseModel(scene, *scene.getRootSceneNode(), "FloorFuse" + id,
                                   {fuses[i].x, 0.17f, fuses[i].z});
    }
    carriedModel = fuseModel(scene, viewNode, "CarriedFuse", {0.25f, -0.16f, -0.65f});
    carriedModel->roll(Ogre::Degree(-12));
    sync(fuses);
}

void FuseGraphics::sync(const std::array<Fuse, 3>& fuses)
{
    bool carrying = false;
    for (std::size_t i = 0; i < fuses.size(); ++i) {
        floorModels[i]->setPosition(fuses[i].x, 0.17f, fuses[i].z);
        floorModels[i]->setVisible(fuses[i].state == FuseState::OnFloor);
        installedModels[i]->setVisible(fuses[i].state == FuseState::Installed);
        carrying = carrying || fuses[i].state == FuseState::Carried;
    }
    carriedModel->setVisible(carrying);
}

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

void Elevator::reset()
{
    sequence = ElevatorSequence{};
    update(0, false);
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

CreatureGraphics::CreatureGraphics(Ogre::SceneManager& scene, const LevelMap& map)
{
    Ogre::ResourceGroupManager::getSingleton().addResourceLocation("assets/models/wendigo",
                                                                   "FileSystem", "General");
    makeMaterial("Wendigo/Material0", Ogre::ColourValue::White, false, "wendigo-0.png");
    makeMaterial("Wendigo/Material1", Ogre::ColourValue::White, false, "wendigo-1.png");
    entity = scene.createEntity("BackroomsCreature", "wendigo-rigged.mesh");
    Ogre::RTShader::HardwareSkinningFactory::prepareEntityForSkinning(entity);
    auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
    for (unsigned int i = 0; i < entity->getNumSubEntities(); ++i) {
        auto material = entity->getSubEntity(i)->getMaterial();
        auto* state = shaders.getRenderState(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME,
                                             *material, 0);
        state->addTemplateSubRenderState(shaders.createSubRenderState("SGX_HardwareSkinning"));
    }
    creatureNode = scene.getRootSceneNode()->createChildSceneNode("CreatureNode");

    const auto candidates = map.reachableFloorCells(3);
    if (candidates.empty())
        throw std::runtime_error("No reachable creature spawn point");
    const auto [spawnX, spawnZ] = candidates.back();
    creatureNode->setPosition(map.worldX(spawnX), 0, map.worldZ(spawnZ));
    creatureNode->yaw(Ogre::Degree(180));
    modelNode = creatureNode->createChildSceneNode("CreatureModelNode");
    modelNode->attachObject(entity);

    entity->getMesh()->_setBounds(Ogre::AxisAlignedBox(-1.35f, -0.02f, -1.25f, 1.35f, 2.95f, 1.25f),
                                  false);
    entity->getMesh()->_setBoundingSphereRadius(3.5f);
    auto* skeleton = entity->getSkeleton();
    if (!skeleton->hasAnimation("Catch")) {
        auto* attack = skeleton->createAnimation("Catch", 1.6f);
        attack->setInterpolationMode(Ogre::Animation::IM_SPLINE);
        const std::array<float, 6> times{0, 0.18f, 0.42f, 0.65f, 1.05f, 1.6f};
        const auto track = [&](const Ogre::String& bone,
                               const std::array<Ogre::Vector3, 6>& angles) {
            auto* animationTrack = attack->createNodeTrack(skeleton->getBone(bone)->getHandle());
            for (std::size_t i = 0; i < times.size(); ++i) {
                auto* key = animationTrack->createNodeKeyFrame(times[i]);
                key->setRotation(
                    Ogre::Quaternion(Ogre::Degree(angles[i].x), Ogre::Vector3::UNIT_X) *
                    Ogre::Quaternion(Ogre::Degree(angles[i].y), Ogre::Vector3::UNIT_Y) *
                    Ogre::Quaternion(Ogre::Degree(angles[i].z), Ogre::Vector3::UNIT_Z));
            }
        };
        track("Chest", {{{0, 0, 0}, {-10, 0, 0}, {12, 0, 0}, {20, 0, 0}, {16, 0, 0}, {16, 0, 0}}});
        track("Neck", {{{0, 0, 0}, {4, -8, -12}, {6, 10, 14}, {10, 0, -10}, {8, 0, 6}, {8, 0, 6}}});
        track("Head", {{{0, 0, 0}, {-5, 0, -8}, {12, 0, 12}, {18, 0, -6}, {15, 0, 5}, {15, 0, 5}}});
        track(
            "UpperArm.L",
            {{{0, 0, 0}, {20, 0, -10}, {-82, 0, -14}, {-110, 0, -8}, {-95, 0, -8}, {-95, 0, -8}}});
        track(
            "UpperArm.R",
            {{{0, 0, 0}, {14, 0, 12}, {-95, 0, 16}, {-115, 0, 10}, {-100, 0, 10}, {-100, 0, 10}}});
        track("Forearm.L",
              {{{0, 0, 0}, {-15, 0, 0}, {-35, 0, 0}, {-10, 0, 0}, {-20, 0, 0}, {-20, 0, 0}}});
        track("Forearm.R",
              {{{0, 0, 0}, {-20, 0, 0}, {-40, 0, 0}, {-12, 0, 0}, {-25, 0, 0}, {-25, 0, 0}}});
    }
    entity->refreshAvailableAnimationState();
    playAnimation("Idle");
}

void CreatureGraphics::sync(const CreatureAI& ai, float dt)
{
    dt = std::clamp(dt, 0.0f, 0.05f);
    const auto position = ai.currentPosition();
    const Ogre::Vector3 next(position.x, 0, position.z);
    const auto movement = next - creatureNode->getPosition();
    creatureNode->setPosition(next);

    if (movement.squaredLength() > 0.00000001f) {
        movementHold = 0.12f;
        const auto forward = creatureNode->getOrientation() * Ogre::Vector3::UNIT_Z;
        const float current = std::atan2(forward.x, forward.z);
        const float desired = std::atan2(movement.x, movement.z);
        const float difference = std::remainder(desired - current, Ogre::Math::TWO_PI);
        const float angle = current + std::clamp(difference, -4.0f * dt, 4.0f * dt);
        creatureNode->setOrientation(Ogre::Quaternion(Ogre::Radian(angle), Ogre::Vector3::UNIT_Y));
    } else {
        movementHold = std::max(0.0f, movementHold - dt);
    }

    if (movementHold == 0)
        playAnimation("Idle");
    else if (ai.currentState() == CreatureState::Chasing)
        playAnimation("Run");
    else
        playAnimation("Walk");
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

void CreatureGraphics::beginCapture(const Ogre::Vector3& player)
{
    captureStart = creatureNode->getPosition();
    captureDirection = player - captureStart;
    captureDirection.y = 0;
    const float distance = captureDirection.normalise();
    if (distance < 0.001f)
        captureDirection = creatureNode->getOrientation() * Ogre::Vector3::UNIT_Z;
    captureDistance = std::clamp(distance - 0.95f, 0.0f, 0.18f);
    captureFacing = Ogre::Quaternion(
        Ogre::Radian(std::atan2(captureDirection.x, captureDirection.z)), Ogre::Vector3::UNIT_Y);
    playAnimation("Catch");
    animation->setLoop(false);
}

void CreatureGraphics::updateCapture(float time, float dt)
{
    float t = std::clamp((time - 0.18f) / 0.42f, 0.0f, 1.0f);
    t = t * t * (3 - 2 * t);
    creatureNode->setPosition(captureStart + captureDirection * captureDistance * t);
    creatureNode->setOrientation(Ogre::Quaternion::Slerp(
        std::min(time / 0.2f, 1.0f), creatureNode->getOrientation(), captureFacing, true));
    update(dt);
}

void CreatureGraphics::reset(const CreatureAI& ai)
{
    if (animation)
        animation->setEnabled(false);
    if (previousAnimation)
        previousAnimation->setEnabled(false);
    animation = previousAnimation = nullptr;
    blendTime = movementHold = 0;
    const auto position = ai.currentPosition();
    creatureNode->setPosition(position.x, 0, position.z);
    creatureNode->setOrientation(Ogre::Quaternion(Ogre::Degree(180), Ogre::Vector3::UNIT_Y));
    playAnimation("Idle");
}
