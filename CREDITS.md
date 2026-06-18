# Credits & Attributions

Helios uses the following third-party libraries and assets. All are redistributed
under their respective licenses.

## Libraries (vendored under `third_party/`)

| Library | Version | License | Use |
|---|---|---|---|
| [GLAD 2](https://github.com/Dav1dde/glad) | generated (GL 4.6 core) | MIT / public-domain | OpenGL function loader |
| [Dear ImGui](https://github.com/ocornut/imgui) | 1.90.x (docking) | MIT | Debug / control UI |
| [stb_image](https://github.com/nothings/stb) | v2.30 | public domain (MIT alt) | Image/texture decoding |
| [nlohmann/json](https://github.com/nlohmann/json) | 3.11.3 | MIT | `scene.json` parsing |

## Libraries (resolved by the build via system packages / conda / vcpkg)

| Library | License | Use |
|---|---|---|
| [GLFW](https://www.glfw.org/) | zlib/libpng | Window, context, input |
| [GLM](https://github.com/g-truc/glm) | MIT / Happy Bunny | Vector / matrix math |
| [Assimp](https://github.com/assimp/assimp) (optional) | BSD-3-Clause | Model import (FR-10) |

## Assets

Planetary and starfield textures will be sourced from public-domain / CC sets
(e.g. NASA imagery, Solar System Scope maps) and listed here with their license
as they are added in milestones M1–M4. See `assets/CREDITS.md`.

Until real maps are dropped into `assets/textures/` (and `assets/skybox/`), all
surfaces are **generated procedurally at load time** — no external image files are
required to run the demo:

| Asset | Source | Generator |
|---|---|---|
| Planet / Sun / Moon surfaces | project-authored, public domain | `Texture::proceduralPlanet` / `proceduralSun` / `proceduralEarth` |
| Saturn ring (banded, Cassini gap) | project-authored, public domain | `Texture::proceduralSaturnRing` |
| Starfield cubemap | project-authored, public domain | `Cubemap::proceduralStarfield` |
| `assets/models/satellite.obj` (showcase model, FR-10) | project-authored, public domain | hand-authored Wavefront OBJ |

Each is superseded automatically if a matching file is present (real texture paths
in `scene.json`, six face images under `assets/skybox/`, an `.obj` under
`assets/models/`).

> No proprietary or unlicensed assets are committed to this repository (Risk R-7).
