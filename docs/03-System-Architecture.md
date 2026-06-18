# 03 · System Architecture

## 1. Architectural goals

- **Separation of concerns** so six people can work in parallel with minimal merge conflicts.
- **A thin platform layer** over GLFW/GLAD so the rest of the code talks to a small internal API.
- **Data-driven scene** so content changes don't touch engine code.
- **A clear frame loop** where the order of operations (update → cull → draw opaque → draw transparent → UI) is explicit and documented.

The design is a small **layered engine** with a lightweight **scene graph**. It is intentionally *not* a
full ECS — that would be over-engineering for this scope — but transforms are hierarchical so the Moon
can be a child of Earth (FR-06).

## 2. Layered overview

```
┌──────────────────────────────────────────────────────────────┐
│  Application Layer                                            │
│  Application · main loop · ImGui control panel · input glue  │
├──────────────────────────────────────────────────────────────┤
│  Scene Layer                                                 │
│  Scene · SceneNode (graph) · SceneLoader · CelestialBody     │
│  Camera · OrbitController · TimeController                   │
├──────────────────────────────────────────────────────────────┤
│  Rendering Layer                                            │
│  Renderer · Shader · Material · Mesh · Texture · Cubemap     │
│  MeshFactory (UV sphere, ring, skybox cube) · OBJLoader      │
├──────────────────────────────────────────────────────────────┤
│  Platform Layer                                             │
│  Window (GLFW) · GLContext (GLAD) · Input · Clock · Log      │
├──────────────────────────────────────────────────────────────┤
│  Third-party: GLFW · GLAD · GLM · Assimp · stb_image ·       │
│               Dear ImGui · nlohmann/json                     │
└──────────────────────────────────────────────────────────────┘
```

**Dependency rule:** arrows point downward only. The Rendering layer never knows about `Scene`;
the Scene layer never calls raw GL. The Application layer wires everything together.

## 3. Component responsibilities

| Component | Layer | Responsibility | Maps to PDF method |
|---|---|---|---|
| `Application` | App | Owns the window, the render loop, the scene, the UI. Entry point lifecycle. | `main()` loop |
| `Window` | Platform | GLFW window + GL context, MSAA hints, resize/viewport, swap. | `glfwWindowHint`, `glViewport` |
| `Input` | Platform | Polls keyboard/mouse, exposes a frame-stable input snapshot. | `Camera::ProcessKeyboard` source |
| `Clock` | Platform | Wall-clock time, `deltaTime`, FPS. | `deltaTime` |
| `Log` | Platform | Leveled console logging; GL debug callback sink. | — |
| `Renderer` | Render | Sets GL state (depth, blend, clear), executes draw passes. | `glEnable(GL_DEPTH_TEST)`, `glClear`, `glDepthFunc` |
| `Shader` | Render | Compiles/links GLSL, caches uniform locations, typed setters. | `Shader::setVec3/setFloat` |
| `Mesh` | Render | VAO/VBO/EBO + draw call. | `Mesh::setupMesh` |
| `MeshFactory` | Render | Procedural UV sphere, orbit ring, skybox cube, Saturn annulus. | `Mesh::setupMesh` |
| `Texture` | Render | 2D texture load (stb_image), sampler params, mip generation. | `Texture::load` |
| `Cubemap` | Render | 6-face skybox texture. | PDF §2.3 |
| `Material` | Render | Diffuse/specular/shininess + texture handles; binds to shader. | `Material::apply` |
| `OBJLoader` | Render | Assimp import of optional high-fidelity models. | `OBJLoader::Load` |
| `Camera` | Scene | View + projection matrices; free-fly controls; zoom. | `Camera::GetProjectionMatrix`, `ProcessKeyboard` |
| `Transform` | Scene | TRS → model matrix; parent-relative composition. | `Transform::getModelMatrix`, `rotate` |
| `SceneNode` | Scene | A node in the graph: a transform + optional body + children. | hierarchical transforms |
| `CelestialBody` | Scene | A planet/sun/moon: mesh + material + orbital & spin params. | PDF §2 |
| `Scene` | Scene | Owns the graph and the camera; `Update(dt)`; collects draw items. | `Scene::Update` |
| `SceneLoader` | Scene | Parses `scene.json` into the graph. | `SceneLoader::Load` |
| `TimeController` | Scene | Global time-scale, pause, reset, accumulated sim-time. | PDF §3.3 |

## 4. Scene graph & transform hierarchy

The scene is a tree of `SceneNode`s rooted at the Sun.

```
Root (Sun, emissive, point light @ origin)
├── Mercury        ├── Venus         ├── Earth
│                                     └── Moon   (child → orbits Earth)
├── Mars   ├── Jupiter   ├── Saturn
│                         └── Saturn Ring (child → follows Saturn)
├── Uranus  └── Neptune
└── Skybox (special: drawn with depth trick, not a body)
```

Each node's **world matrix** = `parent.world * local.model`. The Moon's local transform is its small
orbit around Earth; multiplying by Earth's world matrix makes it follow Earth around the Sun for free —
the hierarchical-transform requirement (FR-06) demonstrated with the minimum necessary mechanism.

## 5. The frame loop (authoritative ordering)

This is the single most important sequence in the system. The render loop in `Application::Run()`:

```
while (!window.shouldClose()):
    1. dt          = clock.tick()                  // deltaTime (FR-21)
    2. input.poll()                                // keyboard/mouse snapshot
    3. ui.beginFrame()                             // ImGui new frame
    4. camera.processInput(input, dt)              // FR-27, FR-28
    5. time.update(dt)                             // applies time-scale/pause → simDt
    6. scene.update(simDt)                         // FR-22..FR-24: orbits, spins, world matrices
    7. renderer.beginFrame():                      // FR-32, FR-34
         glViewport(fbWidth, fbHeight)
         glClearColor(0,0,0,1); glClear(COLOR|DEPTH)
         glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS)
    8. renderer.drawSkybox(scene.camera)           // FR-05 (depth = LEQUAL trick)
    9. renderer.drawOpaque(scene.bodies, camera)   // Sun + planets (FR-01,FR-02,FR-15)
   10. renderer.drawTransparent(orbits, rings)     // blend on, depth-write off (FR-04,FR-07,FR-35)
   11. ui.draw(controlPanel)                       // FR-29 ImGui panel
   12. window.swapBuffers()                        // present
```

**Why this order:** opaque-before-transparent makes alpha blending correct without sorting every
triangle; the skybox is drawn first (or with a depth trick) so it never overpaints planets; UI is last so
it overlays everything.

## 6. Update vs. render split

- **Update** (`Scene::Update(simDt)`) mutates *only* simulation state: each body advances its orbit
  angle (`angle += orbitalSpeed * simDt`) and spin angle, then recomputes its `Transform`. No GL calls.
- **Render** reads the now-current world matrices and issues draw calls. No simulation state changes.

This clean split is what keeps motion frame-rate-independent (NFR-01/FR-21) and makes the system
deterministic for a given `simDt` sequence — important for testing (Doc 10).

## 7. Data flow

```
scene.json ──SceneLoader──▶ Scene graph (CelestialBody + Transform + Material)
textures/  ──Texture/Cubemap──▶ GPU texture handles ──▶ Material
shaders/   ──Shader──▶ compiled programs ──▶ Renderer
   │
   ▼ (per frame)
Clock.dt ▶ TimeController ▶ Scene.Update ▶ world matrices
                                              │
Camera ▶ view+proj ─────────────────────────▶ Renderer ▶ GL draw ▶ framebuffer ▶ screen
```

## 8. Key design decisions (ADR-style log)

| # | Decision | Alternatives considered | Rationale |
|---|----------|-------------------------|-----------|
| AD-1 | Scene graph, not full ECS | ECS; flat array | Only hierarchy needed is Moon→Earth & Ring→Saturn; a tree is simpler and clearer for a 6-person team. |
| AD-2 | Procedural UV spheres as primary geometry | Import sphere OBJs | Lets us tune subdivision for the smoothness/perf trade-off live; `OBJLoader` kept for FR-10 showcase. |
| AD-3 | GLM for math types, but matrices documented by hand | Hand-rolled math lib | Balanced rubric: we *explain* projection/view math (Doc 04) but don't reinvent vec/mat plumbing. |
| AD-4 | Blinn-Phong, not full PBR | Cook-Torrance PBR | Phong is the rubric target; cheaper; specular term still convincing. Bloom/HDR is a stretch goal. |
| AD-5 | Kinematic orbits (trig from time) | N-body integration | Matches PDF §3.3; stable; no drift; fits timeline. |
| AD-6 | `scene.json` data-driven content | Hard-coded bodies | FR-36; lets non-engine members tune the system. |
| AD-7 | Dear ImGui for controls | Custom GL UI; no UI | Industry-standard immediate-mode UI; minimal code for big interactivity win. |

Continue to **[04 · Rendering Pipeline & Shaders](04-Rendering-Pipeline-and-Shaders.md)**.
