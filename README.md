# Project 2 — Part 1 (House Theme)

A small OpenGL 3.3 Core engine that loads external, textured 3D models and
renders **two different rooms of the same theme**.

> **Scope:** This repository contains **Part 1 only** — the engine, the asset
> pipeline, and two static textured scenes. Parts 2, 3 and 4 (navigation /
> camera views / scene switching, the three light types and interactions,
> and the horror / audio / integration work) are handled by teammates and are
> intentionally **not** implemented here.

---

## Theme

**House** — the two rooms are:

1. **Living Room**
2. **Bedroom / Study**

Both rooms are fully different: different floor and wall materials, different
furniture, and no model is reused inside a room or between the two rooms.

See [`SCENE_MODELS.md`](SCENE_MODELS.md) for the final model lists, transforms
and the acceptance checklist.

---

## What Part 1 implements

| Requirement | Where |
| --- | --- |
| OpenGL 3.3+ Core Profile window | `src/main.cpp` (GLFW 3.4 + GLAD) |
| Input handling | `src/main.cpp` (GLFW callbacks) |
| Delta-time render loop | `src/main.cpp` |
| Shader loading / uniforms | `src/Shader.cpp`, `assets/shaders/` |
| Texture loading (sRGB, mipmaps) | `src/Texture.cpp` (stb_image) |
| External model loading | `src/Model.cpp` (Assimp: OBJ, FBX, glTF) |
| Per-model translation / rotation / scale | `src/Scene.cpp` (`Transform`) |
| Textures on every model | `src/Model.cpp` + `src/Mesh.cpp` |
| Two static scenes, same theme | `src/Scene.cpp` |
| Ground, four walls and a ceiling | `src/SceneRuntime.cpp` |
| Movement boundaries | `src/Camera.cpp` + `Scene::boundsMin/Max` |
| Player model asset defined | `PLAYER_MODEL_FILE` in `src/Scene.h` |

Part 1 deliberately uses **one directional light + ambient light**. The three
light types, interactions and animations are Part 3.

---

## Requirements

- CMake **3.20+**
- A C++17 compiler (MSVC 2019+, GCC 11+, Clang 12+)
- OpenGL 3.3 capable GPU/driver
- Internet access on the **first** configure (CMake downloads GLFW and Assimp
  with `FetchContent`)
- Git (used by `FetchContent`)

Vendored dependencies (already in `external/`): GLAD, GLM 1.0.1, `stb_image`.

---

## Build

### Windows — MinGW / Ninja or Make

```bat
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### Windows — Visual Studio

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

### Linux / macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The build copies `assets/` next to the executable automatically, so the
program runs from either the project root or the build folder.

---

## Run

```bat
:: Living Room (default)
build\Project2.exe

:: Bedroom / Study
build\Project2.exe --scene bedroom
```

### Controls

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` | Move |
| Mouse | Look |
| `Space` / `Left Ctrl` | Move up / down |
| `Esc` | Quit |

> Runtime scene switching (`1` / `2`) is **Part 2** and is not implemented.
> Part 1 chooses the room with `--scene` when the program starts.

---

## Project layout

```
assets/
  models/
    living_room/   10 unique Poly Haven glTF models (PBR textures)
    bedroom/       10 unique Poly Haven glTF models (PBR textures)
    player/        character-a.obj + .mtl + texture (Kenney, CC0)
  shaders/         model.vert / model.frag
  textures/        floor and wall textures
external/          GLAD, GLM, stb_image (vendored)
src/
  main.cpp         window, input, delta-time loop, CLI
  Camera.*         yaw/pitch camera + bounds clamp
  Shader.*         GLSL compile/link + uniform helpers
  Texture.*        image loading, sRGB, mipmaps, cache
  Mesh.*           VAO/VBO/EBO + draw
  Model.*          Assimp import -> meshes, materials, textures, AABB
  Primitives.*     unit floor / wall quads
  Scene.*          scene definitions, transforms, player asset constant
  SceneRuntime.*   GPU resources for one scene (floor, walls, ceiling, models)
tools/
  download_assets.ps1   reproducible CC0 asset downloader
```

---

## Assets & credits

All models and textures are **CC0 (public domain)**:

- **Poly Haven** — 20 furniture/prop models (glTF 1k PBR packages) and the
  wood/plaster floor and wall textures. <https://polyhaven.com/>
- **Kenney** — *Blocky Characters* player model (`character-a.obj`).
  <https://kenney.nl/assets/blocky-characters>

`tools/download_assets.ps1` documents the exact asset IDs used, so the
`assets/` folder can be recreated from scratch.

---

## Notes

- Textures are sampled as sRGB and the final colour is gamma-corrected in
  `model.frag`.
- Models are rendered double-sided because some Poly Haven assets contain
  thin geometry (leaves, cloth).
- Models without a base-colour texture (for example clock glass) use a white
  1×1 texture plus the material's tint/opacity instead of a flat debug colour.
- `PLAYER_MODEL_FILE` in `src/Scene.h` defines the player asset for Part 2.
  Part 1 loads it once to validate the OBJ + MTL + PNG pipeline, but does not
  draw it.
