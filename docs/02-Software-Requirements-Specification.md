# 02 · Software Requirements Specification (SRS)

Every requirement is **testable** and **traceable**: it cites the originating assignment clause and is
referenced by a module (Doc 05) and a test (Doc 10). Obligation levels follow RFC 2119
(MUST / SHOULD / MAY).

## 1. Functional requirements (FR)

### 1.1 Celestial bodies & scene content

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-01 | The system MUST render the Sun at the world origin as a high-poly sphere using **emissive** shading (unaffected by scene lighting). | MUST | PDF §2.1 |
| FR-02 | The system MUST render all **eight** planets as textured, lit, high-poly spheres, each with a distinct surface texture and size. | MUST | PDF §2.2 |
| FR-03 | The system MUST place planets at distinct orbital radii so their distance ordering from the Sun is correct and visually distinguishable. | MUST | PDF §2.2 |
| FR-04 | The system MUST render a faint, semi-transparent **orbit ring** on the ecliptic plane for each planet. | MUST | PDF §2.2 |
| FR-05 | The system MUST render a **cubemap starfield** skybox surrounding the scene, drawn behind all geometry. | MUST | PDF §2.3 |
| FR-06 | The system MUST render **Earth's Moon** orbiting Earth using a **parent-relative (hierarchical)** transform. | MUST | PDF §3.3 ("hierarchical transformation"), §5 future-work pulled into v1 |
| FR-07 | The system SHOULD render **Saturn's ring** as a textured, transparent annulus. | SHOULD | PDF §2.2 (surface detail / showcase) |
| FR-08 | The system MAY render a stretch-goal asteroid belt via instanced rendering. | MAY | PDF §5 future work |

### 1.2 Geometry & projection

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-09 | Spheres MUST be generated procedurally as UV-spheres with a configurable subdivision count high enough to appear smooth at default zoom. | MUST | PDF §3.1 |
| FR-10 | The system MUST support importing external high-fidelity models (OBJ/GLTF) via an `OBJLoader::Load`-style path, even if v1 ships mostly procedural spheres. | SHOULD | PDF §3.1 table (`OBJLoader::Load`) |
| FR-11 | The system MUST use a **perspective projection** matrix with configurable field-of-view and near/far clipping planes. | MUST | PDF §3.1 (`Camera::GetProjectionMatrix`) |
| FR-12 | Each body MUST compute its own **model matrix** (translation, rotation, scale) per frame. | MUST | PDF §3.1 (`Transform::getModelMatrix`) |
| FR-13 | Planetary surfaces MUST be textured via 2D image maps loaded at startup. | MUST | PDF §3.1 (`Texture::load`) |

### 1.3 Lighting & shading

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-14 | Lighting MUST come from a **single point light** positioned at the Sun (world origin). | MUST | PDF §3.2 |
| FR-15 | Planet surfaces MUST be shaded **per fragment** using a Blinn-Phong model (ambient + diffuse + specular). | MUST | PDF §3.2 |
| FR-16 | The lit/unlit terminator MUST produce a clear **day/night** boundary; the night side MUST fall to near-darkness (subject to a small ambient floor). | MUST | PDF §3.2 |
| FR-17 | The point light MUST apply **distance attenuation** (constant/linear/quadratic) so farther planets receive less light. | MUST | PDF §3.2 (`setFloat("constant/linear/quadratic")`) |
| FR-18 | Specular highlights MUST use the **viewer position** so highlights track the camera. | MUST | PDF §3.2 (`setVec3("viewPos")`) |
| FR-19 | Each body MUST carry **material parameters** (diffuse strength, specular strength, shininess) bound to the shader. | MUST | PDF §3.2 (`Material::apply`) |
| FR-20 | Light **color and intensity** MUST be passable as uniforms (`lightColor`, `lightPos`). | MUST | PDF §3.2 (`setVec3`) |

### 1.4 Animation mechanics

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-21 | All motion MUST be driven by **`deltaTime`** so speeds are frame-rate independent. | MUST | PDF §3.3 (frame synchronization) |
| FR-22 | Each planet MUST **revolve** around the Sun on its orbit using time-based trigonometry, with per-planet angular speed. | MUST | PDF §3.3 |
| FR-23 | Each planet MUST **rotate** on its own axis at a per-planet spin speed (`Transform::rotate(axis, angle)`). | MUST | PDF §3.3 |
| FR-24 | A central `Scene::Update(dt)` step MUST update every body's transform each frame. | MUST | PDF §3.3 (`Scene::Update`) |
| FR-25 | The user MUST be able to change a global **time-scale** (speed up / slow down), **pause**, and **reset** the simulation at runtime. | MUST | PDF §3.3 (interactive) |
| FR-26 | Orbital radii, inclinations, and velocities MUST be loaded from external config (`SceneLoader::Load`). | MUST | PDF §3.3 (`SceneLoader::Load`) |

### 1.5 Camera & interaction

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-27 | The system MUST provide a **free-fly camera** controlled by keyboard (WASD/QE) for movement and mouse for look (`Camera::ProcessKeyboard`, `ProcessMouse`). | MUST | PDF §3.3 (`Camera::ProcessKeyboard`) |
| FR-28 | Mouse scroll MUST adjust zoom (field of view). | SHOULD | PDF §3.1 (adjustable FOV) |
| FR-29 | The system SHOULD provide an **on-screen control panel** (ImGui) for time-scale, pause/reset, render toggles, and camera presets. | SHOULD | PDF §1 (interactive platform) |
| FR-30 | The system SHOULD provide camera **presets** (top-down system view, ecliptic view, Earth close-up). | SHOULD | PDF §3.1 (switch wide-angle ↔ close-up) |

### 1.6 Depth, occlusion & visual quality

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-31 | The system MUST enable the **Z-buffer** (`glEnable(GL_DEPTH_TEST)`, `glDepthFunc(GL_LESS)`) so nearer surfaces correctly occlude farther ones. | MUST | PDF §3.4 |
| FR-32 | The depth buffer MUST be cleared each frame (`glClear(GL_DEPTH_BUFFER_BIT)`). | MUST | PDF §3.4 |
| FR-33 | The system MUST enable **MSAA** anti-aliasing (`glfwWindowHint(GLFW_SAMPLES, …)`). | MUST | PDF §3.4 |
| FR-34 | The viewport MUST track window size on resize (`glViewport`), preserving aspect ratio. | MUST | PDF §3.4 |
| FR-35 | Transparent elements (orbit rings, Saturn ring) MUST blend correctly and be drawn after opaque geometry. | SHOULD | PDF §2.2 (transparent orbit lines) |

### 1.7 Data & configuration

| ID | Requirement | Level | Traces to |
|----|-------------|-------|-----------|
| FR-36 | The full scene (bodies, radii, sizes, speeds, textures, materials, camera) MUST be defined in an external `scene.json`. | MUST | PDF §3.3 (data-driven setup) |
| FR-37 | Missing or malformed config MUST fail gracefully with a clear console error and, where possible, a safe default. | SHOULD | Engineering quality |

## 2. Non-functional requirements (NFR)

| ID | Category | Requirement | Target |
|----|----------|-------------|--------|
| NFR-01 | Performance | Sustained frame rate at 1080p with the full scene. | ≥ 60 FPS on a mid-range GPU (e.g., GTX 1650 / Iris Xe). |
| NFR-02 | Performance | Frame time stability (no stutter). | 99th-percentile frame time ≤ 25 ms. |
| NFR-03 | Startup | Time from launch to first rendered frame. | ≤ 3 s with all assets. |
| NFR-04 | Portability | Builds and runs on Linux (GCC/Clang) and Windows (MSVC). | Two-command build per Doc 07. |
| NFR-05 | Maintainability | New body added via config only. | No recompilation needed for FR-36 changes that reuse existing textures. |
| NFR-06 | Memory | Peak GPU memory. | ≤ 1 GB with default 2K textures. |
| NFR-07 | Usability | Controls discoverable. | On-screen help + ImGui panel; no manual required to fly the camera. |
| NFR-08 | Robustness | No crash on window resize, minimize, alt-tab, or missing optional asset. | Verified in QA (Doc 10). |
| NFR-09 | Code quality | Warnings-as-errors clean; consistent style. | `-Wall -Wextra` clean; formatted per Doc 08. |
| NFR-10 | Reproducibility | Pinned dependency versions. | Versions locked in Doc 07 / `vcpkg.json`. |

## 3. Acceptance criteria (demo gate)

The project is **accepted** when, in a live run:

1. The Sun glows at center; all 8 planets orbit and spin; rings and starfield are visible. *(FR-01…FR-05, FR-22, FR-23)*
2. Flying to a planet's terminator shows a crisp day/night line; the far side is dark. *(FR-15, FR-16)*
3. A planet visibly passes **behind** the Sun and is correctly occluded. *(FR-31)*
4. Increasing time-scale speeds all orbits together; pause freezes; reset restores. *(FR-21, FR-25)*
5. The Moon orbits Earth (not the Sun directly). *(FR-06)*
6. Editing a radius in `scene.json` and relaunching changes the orbit — no recompile. *(FR-36)*
7. Each rubric concept can be toggled/highlighted on demand via the ImGui panel. *(G2)*

## 4. Requirements traceability summary

| Assignment table | Methods | Requirements |
|---|---|---|
| §3.1 Geometry & Projection | `Mesh::setupMesh`, `Camera::GetProjectionMatrix`, `OBJLoader::Load`, `Transform::getModelMatrix`, `Texture::load` | FR-09…FR-13 |
| §3.2 Lighting & Shading | `setVec3(lightColor/lightPos/viewPos)`, `setFloat(attenuation)`, `Material::apply` | FR-14…FR-20 |
| §3.3 Animation | `deltaTime`, `Scene::Update`, `Transform::rotate`, `SceneLoader::Load`, `Camera::ProcessKeyboard` | FR-21…FR-27 |
| §3.4 Z-Buffer | `glEnable(GL_DEPTH_TEST)`, `glClear`, `glfwWindowHint(SAMPLES)`, `glViewport`, `glDepthFunc(GL_LESS)` | FR-31…FR-34 |

Continue to **[03 · System Architecture](03-System-Architecture.md)**.
