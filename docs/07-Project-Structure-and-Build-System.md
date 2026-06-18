# 07 · Project Structure & Build System

## 1. Repository layout

```
CG-Assignment/                  (repo root)
├── CMakeLists.txt              # top-level build
├── vcpkg.json                  # pinned dependency manifest
├── README.md
├── CREDITS.md                  # asset attributions
├── .gitignore
├── .clang-format               # style (Doc 08)
├── .github/workflows/ci.yml    # build + format check (optional but recommended)
│
├── docs/                       # this blueprint (00–11)
│
├── include/helios/             # public headers, mirrors src/ layout
│   ├── platform/   (Window.hpp, Input.hpp, Clock.hpp, Log.hpp)
│   ├── render/     (Shader.hpp, Mesh.hpp, MeshFactory.hpp, Texture.hpp,
│   │                Cubemap.hpp, Material.hpp, OBJLoader.hpp, Renderer.hpp)
│   ├── scene/      (Transform.hpp, Camera.hpp, CelestialBody.hpp, Scene.hpp,
│   │                SceneNode.hpp, SceneLoader.hpp, TimeController.hpp)
│   └── app/        (Application.hpp, UiPanel.hpp)
│
├── src/                        # implementation, same subfolders as include/
│   ├── platform/  ├── render/  ├── scene/  ├── app/
│   └── main.cpp                # creates Application, returns app.run()
│
├── assets/                     # runtime data (copied next to the binary on build)
│   ├── scene.json              # the scene definition (Doc 06)
│   ├── shaders/   (planet.vert/frag, sun.*, skybox.*, orbit.*, ring.*)
│   ├── textures/  (sun.jpg, earth_day.jpg, … , saturn_ring.png)
│   ├── skybox/    (px,nx,py,ny,pz,nz .png)
│   ├── models/    (optional OBJ/GLTF for OBJLoader showcase)
│   └── CREDITS.md
│
├── third_party/                # vendored libs not in vcpkg (e.g., GLAD generated, stb, ImGui)
│   ├── glad/   ├── stb/   └── imgui/
│
└── tests/                      # unit + smoke tests (Doc 10)
    ├── math_tests.cpp          # transform/projection correctness
    ├── loader_tests.cpp        # scene.json parsing
    └── smoke/                  # headless one-frame render check
```

**Header/source mirroring** keeps navigation obvious for six contributors: every `src/render/Foo.cpp`
has `include/helios/render/Foo.hpp`.

## 2. Dependencies (pinned — NFR-10)

| Library | Version | Acquisition | Purpose |
|---|---|---|---|
| GLFW | 3.4 | vcpkg / FetchContent | window, context, input |
| GLAD | 2 (GL 4.6 core) | generated, vendored in `third_party/glad` | GL loader |
| GLM | 1.0.1 | vcpkg | vector/matrix math |
| Assimp | 5.4 | vcpkg | model import (`OBJLoader`) |
| stb_image | latest single-header | vendored in `third_party/stb` | image decode |
| Dear ImGui | 1.90.x (docking) | vendored in `third_party/imgui` | UI |
| nlohmann/json | 3.11 | vcpkg / FetchContent | `scene.json` parse |
| (test) Catch2 | 3.x | vcpkg / FetchContent | unit tests |

> Two acquisition paths are supported so no member is blocked: **vcpkg manifest** (preferred,
> reproducible) or **CMake `FetchContent`** (no extra tooling). Pick one per the team's setup; the
> top-level `CMakeLists.txt` supports both behind an option.

### `vcpkg.json`

```json
{
  "name": "helios",
  "version": "1.0.0",
  "dependencies": ["glfw3", "glm", "assimp", "nlohmann-json", "catch2"],
  "builtin-baseline": "<pin-a-commit-sha-here>"
}
```

## 3. Top-level `CMakeLists.txt` (shape)

```cmake
cmake_minimum_required(VERSION 3.20)
project(helios LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # clangd / tooling

option(HELIOS_USE_VCPKG "Resolve deps via vcpkg" ON)
option(HELIOS_BUILD_TESTS "Build unit tests" ON)

find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_subdirectory(third_party/glad)
add_subdirectory(third_party/imgui)

add_library(helios_core
    src/platform/... src/render/... src/scene/... src/app/...)
target_include_directories(helios_core PUBLIC include third_party)
target_link_libraries(helios_core PUBLIC
    glfw glad glm::glm assimp::assimp nlohmann_json::nlohmann_json imgui)

if (MSVC)
    target_compile_options(helios_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(helios_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(helios src/main.cpp)
target_link_libraries(helios PRIVATE helios_core)

# Copy assets next to the binary so scene.json/shaders/textures resolve at runtime
add_custom_command(TARGET helios POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:helios>/assets)

if (HELIOS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
```

## 4. Build instructions (NFR-04 — two commands per platform)

### Linux (GCC/Clang)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake --build build -j
./build/helios            # run from build/ so assets/ resolves
```
System packages if not using vcpkg (Debian/Ubuntu):
`sudo apt install build-essential cmake libglfw3-dev libglm-dev libassimp-dev`

### Windows (MSVC / Visual Studio)
```powershell
cmake -B build -DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
.\build\Release\helios.exe
```

## 5. Asset path resolution

The binary looks for `./assets/scene.json` relative to its working directory. CMake copies `assets/`
next to the executable on build, so running from the build dir "just works." A `--scene <path>` CLI
flag overrides the default for experimentation.

## 6. Runtime configuration & CLI

| Flag | Effect |
|---|---|
| `--scene <path>` | Load an alternate scene file. |
| `--width / --height` | Window size override. |
| `--vsync 0/1` | Toggle vsync (uncap FPS for benchmarking). |
| `--low` | Use the 1K texture set (NFR-06 low-memory mode). |

## 7. `.gitignore` essentials

```
/build/
/out/
/.vs/  /.idea/  /.cache/
*.user
vcpkg_installed/
compile_commands.json
```

Large binary assets are committed (they're modest at 2K and needed to run), but anything > ~25 MB
should be discussed — consider Git LFS if the starfield is large.

Continue to **[08 · Coding Standards & Git Workflow](08-Coding-Standards-and-Git-Workflow.md)**.
