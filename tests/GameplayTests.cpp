#include "ElevatorSequence.h"
#include "FusePlacement.h"
#include "GameSession.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void testInventory(const LevelMap& map)
{
    GameSession game(placeFuses(map, 42));
    require(!game.installCarried(), "Installing with empty hands must fail");
    require(!game.pickUp(3), "Invalid fuse index must fail");
    for (std::size_t i = 0; i < game.fuses().size(); ++i) {
        require(game.pickUp(i), "Available fuse must be picked up");
        require(game.carriedIndex() == static_cast<int>(i), "Carried index must match");
        require(!game.pickUp((i + 1) % 3), "Only one fuse can be carried");
        require(game.installCarried(), "Carried fuse must install");
        require(game.carriedIndex() == -1, "Installation must free hands");
        require(!game.pickUp(i), "Installed fuse cannot be picked up again");
        require(game.installedCount() == static_cast<int>(i + 1), "Installed count must match");
        require(game.isPowered() == (i == 2), "Power requires all three fuses");
    }
}

void testPlacement(const LevelMap& map)
{
    const auto reachable = map.reachableFloorCells(3);
    for (unsigned seed = 0; seed < 100; ++seed) {
        std::set<std::pair<float, float>> unique;
        const auto fuses = placeFuses(map, seed);
        const auto repeated = placeFuses(map, seed);
        for (std::size_t i = 0; i < fuses.size(); ++i) {
            const auto& fuse = fuses[i];
            require(fuse.x == repeated[i].x && fuse.z == repeated[i].z,
                    "Same seed must reproduce placement");
            bool found = false;
            for (auto [x, z] : reachable)
                found = found || (fuse.x == map.worldX(x) && fuse.z == map.worldZ(z));
            require(found, "Fuse must be reachable and at least three steps from elevator");
            require(map.canStand(fuse.x, fuse.z, 0.25f), "Fuse cell must be walkable");
            unique.emplace(fuse.x, fuse.z);
        }
        require(unique.size() == 3, "Fuse positions must be distinct");
    }
}

void testElevator()
{
    using Phase = ElevatorSequence::Phase;
    ElevatorSequence lift;
    require(!lift.beginDeparture(), "Cannot depart during arrival");
    lift.update(4);
    require(lift.currentPhase() == Phase::Arriving, "Arrival must last five seconds");
    lift.update(1);
    require(lift.currentPhase() == Phase::Opening, "Doors must open after arrival");
    lift.update(0.9f);
    require(std::abs(lift.doorOpenness() - 0.5f) < 0.001f, "Doors must open gradually");
    lift.update(0.9f);
    require(lift.currentPhase() == Phase::Ready, "Opening must enable exploration");
    require(lift.beginDeparture(), "Ready elevator must accept departure");
    require(!lift.beginDeparture(), "Departure cannot restart during boarding");
    lift.update(0.5f);
    require(lift.doorOpenness() == 1, "Doors must stay open while centring player");
    require(lift.boardingProgress() == 0.5f, "Boarding progress must advance");
    lift.update(0.5f);
    lift.update(1.6f);
    require(lift.currentPhase() == Phase::Departing, "Departure requires closed doors");
    require(lift.doorOpenness() == 0, "Doors must be closed during departure");
    lift.update(4);
    require(lift.currentPhase() == Phase::Departing, "Departure must last five seconds");
    lift.update(1);
    require(lift.currentPhase() == Phase::Finished, "Departure must finish");
}

void testInvalidMaps()
{
    const auto path = std::filesystem::temp_directory_path() / "wrong-floor-invalid-map.txt";
    for (const char* contents :
         {"##\n##\n", "#S##\n#..#\n###\n", "####\n#S.#\n####\n", "#SS#\n#..#\n####\n",
          "#S##\n####\n####\n", "#S##\n#x.#\n####\n"}) {
        {
            std::ofstream out(path);
            out << contents;
        }
        bool rejected = false;
        try {
            LevelMap invalid(path.string());
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        require(rejected, "Invalid map must be rejected");
    }
    {
        std::ofstream out(path);
        out << "##S###\n##.###\n######\n";
    }
    LevelMap small(path.string());
    bool rejected = false;
    try {
        placeFuses(small, 0);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "Insufficient reachable cells must be rejected");
    std::filesystem::remove(path);
}
}

int main(int argc, char** argv)
{
    try {
        require(argc == 2, "Expected map path");
        const LevelMap map(argv[1]);
        testInventory(map);
        testPlacement(map);
        testElevator();
        testInvalidMaps();
        std::cout << "PASS: inventory, placement, map validation and elevator sequence\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
