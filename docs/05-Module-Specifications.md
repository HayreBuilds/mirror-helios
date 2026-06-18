# 05 · Module Specifications

Class-by-class CPU-side design. Each spec lists responsibility, a representative interface (C++17,
illustrative — not final code), collaborators, and the assignment method it realizes. Signatures are a
contract for parallel work, not a frozen API.

> Convention: headers in `include/helios/<layer>/`, sources in `src/<layer>/`. See Doc 07.

---

## Platform layer

### `Window`
- **Responsibility:** Create the GLFW window + GL 4.6 core context, request MSAA, own resize/viewport, present frames.
- **Realizes:** `glfwWindowHint(GLFW_SAMPLES,…)` (FR-33), `glViewport` (FR-34).
```cpp
struct WindowConfig { int width=1280, height=720; int samples=4; std::string title; bool vsync=true; };
class Window {
public:
    explicit Window(const WindowConfig&);
    bool   shouldClose() const;
    void   pollEvents();
    void   swapBuffers();
    glm::ivec2 framebufferSize() const;        // for glViewport + aspect
    GLFWwindow* handle() const;
    void   setResizeCallback(std::function<void(int,int)>);
};
```

### `Input`
- **Responsibility:** Per-frame snapshot of keyboard/mouse; mouse delta for look; scroll for zoom.
- **Realizes:** the event source behind `Camera::ProcessKeyboard` (FR-27, FR-28).
```cpp
class Input {
public:
    void   beginFrame();                       // latch previous state
    bool   isDown(Key) const;
    bool   wasPressed(Key) const;              // edge for toggles (pause, presets)
    glm::vec2 mouseDelta() const;
    float  scrollDelta() const;
};
```

### `Clock`
- **Responsibility:** Wall time, `deltaTime`, smoothed FPS.
- **Realizes:** `deltaTime` frame synchronization (FR-21).
```cpp
class Clock { public: float tick(); float fps() const; double now() const; };
```

### `Log`
- **Responsibility:** Leveled logging (`trace/info/warn/error`); receives the GL debug callback.

---

## Rendering layer

### `Shader`
- **Responsibility:** Compile/link GLSL from files, cache uniform locations, typed setters, hot-reload (debug).
- **Realizes:** `Shader::setVec3`, `Shader::setFloat` (FR-17, FR-18, FR-20).
```cpp
class Shader {
public:
    Shader(const fs::path& vert, const fs::path& frag);
    void use() const;
    void setBool (std::string_view, bool)  const;
    void setInt  (std::string_view, int)   const;
    void setFloat(std::string_view, float) const;   // attenuation terms
    void setVec3 (std::string_view, const glm::vec3&) const;  // lightPos/lightColor/viewPos
    void setMat3 (std::string_view, const glm::mat3&) const;  // normal matrix
    void setMat4 (std::string_view, const glm::mat4&) const;  // M, V, P
    bool reloadIfChanged();                          // debug hot-reload
private:
    GLuint program_{};
    std::unordered_map<std::string, GLint> uniformCache_;
};
```

### `Mesh`
- **Responsibility:** Own a VAO/VBO/EBO; upload vertex/index data; issue the draw call.
- **Realizes:** `Mesh::setupMesh()` (FR-09).
```cpp
struct Vertex { glm::vec3 position; glm::vec3 normal; glm::vec2 uv; };
class Mesh {
public:
    Mesh(std::vector<Vertex> verts, std::vector<uint32_t> indices);
    void draw() const;                          // glDrawElements
    void drawInstanced(GLsizei count) const;    // asteroid belt (FR-08 stretch)
private:
    GLuint vao_{}, vbo_{}, ebo_{}; GLsizei indexCount_{};
    void setupMesh();                           // configures attribute pointers 0/1/2
};
```

### `MeshFactory`
- **Responsibility:** Procedural geometry: UV sphere, orbit ring, skybox cube, Saturn annulus.
- **Realizes:** dense triangular sphere primitives (PDF §3.1, FR-09).
```cpp
namespace MeshFactory {
    Mesh makeUVSphere(float radius, int sectors=64, int stacks=48);  // smooth at default zoom
    Mesh makeOrbitRing(float radius, int segments=256);              // FR-04
    Mesh makeSkyboxCube();                                           // FR-05
    Mesh makeRingAnnulus(float inner, float outer, int segments=128);// FR-07
}
```
> Subdivision defaults (64×48) are a starting point; tune for the smoothness/perf budget (NFR-01).

### `Texture`
- **Responsibility:** Load a 2D image (stb_image), configure wrap/filter, generate mipmaps.
- **Realizes:** `Texture::load()` (FR-13).
```cpp
class Texture {
public:
    static Texture load(const fs::path&, bool srgb=true, bool mipmaps=true);
    void bind(GLuint unit) const;
    glm::ivec2 size() const;
};
```

### `Cubemap`
- **Responsibility:** Load 6 faces into a `GL_TEXTURE_CUBE_MAP`. (FR-05)
```cpp
class Cubemap { public: static Cubemap load(const std::array<fs::path,6>& faces); void bind(GLuint unit) const; };
```

### `Material`
- **Responsibility:** Hold surface params + texture handles; bind them to a `Shader`.
- **Realizes:** `Material::apply()` (FR-19).
```cpp
struct Material {
    Texture* diffuse{};                 // surface map
    float    ambient = 0.03f;           // night-side floor (FR-16)
    float    specularStrength = 0.2f;   // per-surface (oceans/ice high)
    float    shininess = 32.0f;
    bool     emissive = false;          // true only for the Sun (FR-01)
    void apply(Shader&) const;          // setFloat/setInt + bind textures
};
```

### `OBJLoader`
- **Responsibility:** Import optional high-fidelity models via Assimp into `Mesh` objects.
- **Realizes:** `OBJLoader::Load()` (FR-10).
```cpp
namespace OBJLoader { std::vector<Mesh> Load(const fs::path& modelFile); }
```

### `Renderer`
- **Responsibility:** Own GL render state and the pass ordering from Doc 03 §5 / Doc 04 §8.
- **Realizes:** `glEnable(GL_DEPTH_TEST)`, `glClear`, `glDepthFunc(GL_LESS)` (FR-31, FR-32).
```cpp
class Renderer {
public:
    void init();                                        // one-time GL state, debug callback
    void beginFrame(glm::ivec2 fbSize);                 // viewport + clear + depth on
    void drawSkybox  (const Camera&, const Cubemap&);
    void drawOpaque  (const Scene&, const Camera&);     // Sun + planets
    void drawTransparent(const Scene&, const Camera&);  // rings (blend, depth-write off)
    void setToggles(const RenderToggles&);              // demo switches (G2)
};
```

---

## Scene layer

### `Transform`
- **Responsibility:** Store TRS; compose a model matrix; support parent-relative world matrices.
- **Realizes:** `Transform::getModelMatrix()`, `Transform::rotate(axis, angle)` (FR-12, FR-23).
```cpp
class Transform {
public:
    glm::vec3 position{0}; glm::quat rotation{1,0,0,0}; glm::vec3 scale{1};
    glm::mat4 getModelMatrix() const;                   // T*R*S
    void      rotate(const glm::vec3& axis, float radians);
    glm::mat3 normalMatrix(const glm::mat4& world) const;
};
```

### `Camera`
- **Responsibility:** View + projection; free-fly movement; zoom; presets.
- **Realizes:** `Camera::GetProjectionMatrix()`, `Camera::ProcessKeyboard()` (FR-11, FR-27, FR-28, FR-30).
```cpp
class Camera {
public:
    glm::mat4 GetViewMatrix() const;                    // glm::lookAt
    glm::mat4 GetProjectionMatrix(float aspect) const;  // glm::perspective (FR-11)
    void ProcessKeyboard(const Input&, float dt);       // WASD/QE (FR-27)
    void ProcessMouse(glm::vec2 delta);                 // yaw/pitch
    void ProcessScroll(float dy);                       // fov zoom (FR-28)
    void applyPreset(CameraPreset);                     // top-down / ecliptic / Earth (FR-30)
    glm::vec3 position() const;                         // → viewPos uniform (FR-18)
private:
    glm::vec3 position_{0,40,120}, front_, up_, worldUp_{0,1,0};
    float yaw_=-90, pitch_=0, fovY_=45, near_=0.1f, far_=10000.f, speed_=30.f;
};
```

### `CelestialBody`
- **Responsibility:** A renderable body: mesh + material + orbital and spin parameters + transform.
- **Realizes:** PDF §2 bodies; advanced each frame by `Scene::Update`.
```cpp
struct OrbitParams {
    float radius;            // distance from parent (scene units)
    float orbitalSpeed;      // radians/sec at time-scale 1 (FR-22)
    float inclinationDeg;    // orbital plane tilt (FR-26)
    float phaseDeg;          // starting angle, so bodies don't line up
};
struct SpinParams { glm::vec3 axis{0,1,0}; float axialTiltDeg; float spinSpeed; };  // FR-23

class CelestialBody {
public:
    std::string name;
    const Mesh* mesh{};
    Material    material;
    OrbitParams orbit;
    SpinParams  spin;
    Transform   transform;             // recomputed each update
    float       orbitAngle=0, spinAngle=0;
    void update(float simDt);          // advances angles, rebuilds local transform
};
```

### `SceneNode` & `Scene`
- **Responsibility:** The graph; world-matrix propagation; the central update; draw-item collection.
- **Realizes:** `Scene::Update(float dt)` (FR-24); hierarchical transforms (FR-06).
```cpp
struct SceneNode {
    CelestialBody* body{};             // null for pure pivots
    glm::mat4 worldMatrix{1};
    std::vector<std::unique_ptr<SceneNode>> children;
};
class Scene {
public:
    Camera camera;
    void Update(float simDt);          // update bodies, then propagate world matrices (FR-24)
    std::span<const DrawItem> opaqueItems() const;
    std::span<const DrawItem> transparentItems() const;   // orbit rings, Saturn ring
private:
    std::unique_ptr<SceneNode> root_;  // Sun
    void propagate(SceneNode&, const glm::mat4& parentWorld);  // world = parent * local
};
```

### `TimeController`
- **Responsibility:** Global time-scale, pause, reset; convert real `dt` → `simDt`.
- **Realizes:** interactive speed/pause/reset (FR-25).
```cpp
class TimeController {
public:
    float  timeScale = 1.0f;           // 0.1×…1000× via ImGui
    bool   paused = false;
    float  apply(float dt) const { return paused ? 0.f : dt * timeScale; }
    void   reset();                    // zero all body angles
    double simTime() const;
};
```

### `SceneLoader`
- **Responsibility:** Parse `scene.json` (nlohmann/json) into bodies, materials, orbits, camera; load textures.
- **Realizes:** `SceneLoader::Load()` (FR-26, FR-36, FR-37).
```cpp
namespace SceneLoader {
    Scene Load(const fs::path& sceneJson, ResourceCache& cache);   // throws/logs on malformed input
}
```

---

## Application layer

### `Application`
- **Responsibility:** Wire all layers; own the frame loop (Doc 03 §5); host the ImGui panel.
- **Realizes:** `main()` loop; FR-29 control panel; G2 demo toggles.
```cpp
class Application {
public:
    int run();                         // the loop in Doc 03 §5
private:
    Window window_; Renderer renderer_; Scene scene_;
    TimeController time_; Input input_; Clock clock_; UiPanel ui_;
};
```

### `UiPanel` (Dear ImGui)
- **Responsibility:** Runtime controls — time-scale slider, pause/reset, render toggles (lighting,
  attenuation, wireframe, orbits, skybox), camera presets, FPS/diagnostics. (FR-29, FR-30, G2)

---

## Module-to-requirement matrix

| Module | Requirements covered |
|---|---|
| `Window` | FR-33, FR-34, NFR-08 |
| `Mesh` / `MeshFactory` | FR-09, FR-04, FR-05, FR-07, FR-08 |
| `Texture` / `Cubemap` | FR-05, FR-13 |
| `Shader` / `Material` | FR-15…FR-20 |
| `Renderer` | FR-31, FR-32, FR-35, G2 toggles |
| `Camera` | FR-11, FR-27, FR-28, FR-30 |
| `Transform` / `CelestialBody` / `Scene` | FR-06, FR-12, FR-22, FR-23, FR-24 |
| `TimeController` | FR-21, FR-25 |
| `SceneLoader` | FR-26, FR-36, FR-37 |
| `OBJLoader` | FR-10 |
| `Application` / `UiPanel` | FR-25, FR-29, G2 |

Continue to **[06 · Data Model & Scene Configuration](06-Data-Model-and-Scene-Configuration.md)**.
