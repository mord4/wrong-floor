# Wrong Floor

A first-person Backrooms horror prototype built in C++17 with Ogre3D.

![Arrival in Wrong Floor](docs/screenshots/title.png)

You arrive in an elevator on the wrong floor. Explore the yellow corridors,
collect three fuses and restore the elevator's power to leave. Carry one fuse
at a time, return it to the panel inside the cabin, then press the elevator button.

The prototype includes sliding elevator doors, arrival and departure sequences,
a fading title, textured walls, contextual interaction prompts and an animated
Wendigo. The level layout is fixed; fuse positions change each run. The creature
currently plays its idle animation. Patrol, pursuit and procedural level generation
are planned.

## Build and run

Tested on Ubuntu 24.04 with GCC 13 and Ogre 14.6.4. A desktop session with OpenGL
is required to run the game.

Install system dependencies:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config curl \
  libfreetype-dev libsdl2-dev libgl1-mesa-dev libglu1-mesa-dev \
  libxrandr-dev libzzip-dev libpugixml-dev
```

From the project root:

```bash
./scripts/build-ogre.sh
./scripts/build.sh
cd build
./wrong_floor
```

The first command downloads pinned Ogre and ImGui source archives, checks their
SHA-256 hashes, builds Ogre and installs the SDK into `.local/ogre`. Run it once
per checkout, or again after removing the SDK. It does not install system packages.
`OGRE_BUILD_JOBS=4` and `BUILD_JOBS=4` can override the default two compilation jobs.

The application build copies runtime assets into `build/`. Start the executable
from that directory so resource paths resolve correctly. Run `scripts/build.sh`
from the project root after changing code or assets. An existing Ogre SDK can be selected with
`./scripts/build.sh -DOGRE_DIR=/path/to/sdk/lib/OGRE/cmake`.

## Controls

| Input | Action |
| --- | --- |
| W / A / S / D | Move |
| Mouse | Look around |
| E | Pick up a fuse, install it in the panel, or press the elevator button |
| Hold either Alt | Release the cursor |
| Esc | Exit |

Prompts appear near interactive objects. Arrival and departure take five seconds
each. During departure the camera moves to the cabin centre before the doors close.

## Project layout

```text
src/
  main.cpp          Entry point and error reporting
  app/              Application setup, input and frame coordination
  gameplay/         Fuse inventory, placement and elevator sequence
  world/            Map parsing, validation, reachability and wall collisions
  graphics/         Level, models, materials, elevator presentation and HUD
assets/             Runtime meshes, textures, fonts and attribution
maps/               Test level and generator format
scripts/            Ogre and application build commands
resources/          Ogre runtime configuration templates
tests/              Gameplay regression tests
docs/lab/           Original assignment and first-stage research
```

`GameSession`, `ElevatorSequence` and `LevelMap` have no Ogre dependency.
`GameController` translates input into gameplay changes and updates presentation.
Graphics classes display gameplay state; `GameApplication` creates and connects
the components. The same reachable-cell traversal serves fuse and creature placement.

Map rules for a future generator are documented in [maps/FORMAT.txt](maps/FORMAT.txt).
The elevator replaces one cell of the top boundary wall and opens directly into
the level.

## Tests

`build.sh` builds the game and runs the gameplay tests. Logic can also be tested
without installing Ogre or opening a window:

```bash
cmake -S . -B build-tests -DWRONG_FLOOR_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

The tests cover single-item carrying, installation, power requirements, deterministic
and reachable fuse placement across 100 seeds, invalid maps, and elevator timing.
GitHub Actions runs this suite for pushes and pull requests.

## Assets

Ready-to-use Ogre meshes, textures and animations are included in `assets/`.
No asset conversion tools or Python dependencies are required. The Wendigo rig
has 18 bones with procedural Idle, Walk and Run clips. The original model was
static; its rig and clips were added for this project.

Third-party assets retain their own licenses:

- **Wendigo by DannyAg** — CC BY 4.0. See [model attribution](assets/models/wendigo/CREDITS.txt).
- **Cartridge fuse by Innerscene** — CC0. See [model attribution](assets/models/fuse/CREDITS.txt).
- **Backrooms wallpaper** — CC0. See [texture attribution](assets/textures/backrooms/CREDITS.txt).
- **DejaVu Sans** — see [font license](assets/fonts/LICENSE-DejaVu.txt).

Engine sources, installed dependencies, build output and logs are excluded
from Git. Historical lab material is retained in `docs/lab/`.

## First push

For an uninitialized local checkout, run from the project root:

```bash
git init -b main
git add .
git diff --cached --stat
git commit -m "Initial Wrong Floor prototype"
git remote add origin https://github.com/mord4/wrong-floor.git
git push -u origin main
```
