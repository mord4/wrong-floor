# Wrong Floor

A first-person Backrooms horror prototype built in C++17 with Ogre3D.

![Arrival in Wrong Floor](docs/screenshots/title.png)

You arrive in an elevator on the wrong floor. Explore the yellow corridors,
collect three fuses and restore the elevator's power to leave. Carry one fuse
at a time, return it to the panel inside the cabin, then press the elevator button.

The prototype includes sliding elevator doors, arrival and departure sequences,
a fading title, textured walls, contextual interaction prompts and an animated
Wendigo. The test level is 25 × 19 cells (75 × 57 metres), with narrow corridors
and passages two or three cells wide. Its layout is fixed; fuse positions change
each run. The creature
patrols the corridors, pursues a visible player and searches the last known cell
after losing sight. Its movement pauses during elevator sequences. Procedural
level generation is planned.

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
| Hold either Shift | Sprint while stamina is available |
| E | Pick up a fuse, install it in the panel, or press the elevator button |
| Hold either Alt | Release the cursor |
| R | Restart after defeat or victory |
| Esc | Exit |

Prompts appear near interactive objects. Arrival and departure take five seconds
each. During departure the camera moves to the cabin centre before the doors close.

A full stamina reserve allows about six seconds of sprinting. Recovery starts
1.25 seconds after the last sprint, including while walking. Exhaustion locks
sprinting until stamina reaches 35%. Walking has light camera sway; sprinting
has stronger movement. Fatigue adds a subtle pale haze and breathing motion.

If the creature reaches you without a wall between you, a short capture sequence
plays before the defeat screen. Press R to start a new round from the elevator;
fuses, the creature, stamina and camera effects are reset.


## Project layout

```text
src/
  main.cpp          Application setup, component wiring and error reporting
  app/
    GameController.h/.cpp   Input, player movement and frame coordination
  gameplay/
    GameState.h/.cpp        Fuses, inventory, stamina and elevator sequence
    CreatureAI.h            Patrol, navigation, vision, chase and search
  world/
    LevelMap.h/.cpp         Map parsing, validation and collisions
  graphics/
    SceneGraphics.h/.cpp    Level, models, materials and elevator presentation
    GameHud.h/.cpp          Prompts, fatigue effects, title and outcome screens
assets/             Runtime meshes, textures, fonts and attribution
maps/               Test level and generator format
scripts/            Ogre and application build commands
resources/          Ogre runtime configuration templates
docs/lab/           Original assignment and first-stage research
```

`GameSession`, `ElevatorSequence` and `LevelMap` have no Ogre dependency.
`GameController` translates input into gameplay changes and updates presentation.
Graphics classes display gameplay state; `main.cpp` creates and connects the
components. The source is grouped into 12 files. The same reachable-cell traversal serves fuse and creature placement.

Map rules for a future generator are documented in [maps/FORMAT.txt](maps/FORMAT.txt).
The elevator replaces one cell of the top boundary wall and opens directly into
the level.

## Rendering

Static surfaces are batched into 4 × 4 cell chunks, with internal wall faces
removed. Wall, floor and ceiling lighting is calculated when the map loads.
A pool of up to eight nearby point lights illuminates moving objects, with
four lights per material; the elevator retains its own animated light.
The creature uses GPU skinning. Geometry beyond the fully opaque fog is culled,
and the ceiling is a continuous surface without overlapping panels.

## Assets

Ready-to-use Ogre meshes, textures and animations are included in `assets/`.
No asset conversion tools or Python dependencies are required. The Wendigo rig
has 18 bones with procedural Idle, Walk and Run clips, plus a runtime Catch clip. The original model was
static; its rig and clips were added for this project.

Third-party assets retain their own licenses:

- **Wendigo by DannyAg** — CC BY 4.0. See [model attribution](assets/models/wendigo/CREDITS.txt).
- **Cartridge fuse by Innerscene** — CC0. See [model attribution](assets/models/fuse/CREDITS.txt).
- **Backrooms wallpaper** — CC0. See [texture attribution](assets/textures/backrooms/CREDITS.txt).
- **DejaVu Sans** — see [font license](assets/fonts/LICENSE-DejaVu.txt).

Engine sources, installed dependencies, build output and logs are excluded
from Git. Historical lab material is retained in `docs/lab/`.
