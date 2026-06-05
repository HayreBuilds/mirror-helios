#pragma once
#include "helios/platform/Clock.hpp"
#include "helios/platform/Input.hpp"
#include "helios/platform/Window.hpp"
#include "helios/render/Cubemap.hpp"
#include "helios/render/ResourceCache.hpp"
#include "helios/render/Renderer.hpp"
#include "helios/render/Shader.hpp"
#include "helios/scene/Camera.hpp"
#include "helios/scene/Scene.hpp"
#include "helios/scene/TimeController.hpp"

#include <glm/vec3.hpp>

#include <optional>
#include <string>

namespace helios {

struct AppConfig {
    WindowConfig window{};
    int maxFrames = 0;          // >0: render this many frames then exit (headless smoke test)
    std::string screenshotPath; // non-empty: dump the final frame to this .ppm
    std::string scenePath = "assets/scene.json"; // data-driven content (FR-36)
    bool lowDetail = false;     // --low: coarse meshes + small textures (NFR-06)
    std::string focusName;      // --focus NAME: start the Easy-Controls cam on a body
    std::string recordDir;      // --record DIR: dump one PPM per frame for a video
    bool demo = false;          // --demo: run the choreographed showcase tour
    int recordFps = 30;         // --record-fps: fixed timestep for record/demo
};

// Top-level object: owns the window, the subsystems, and the frame loop
// (Doc 03 §5). M3 renders the full data-driven solar system: Sun + 8 planets
// (+ Moon) orbiting and spinning under a time controller, with orbit rings.
class Application {
public:
    explicit Application(const AppConfig& cfg = {});
    ~Application();

    int run();

private:
    void beginUiFrame();
    void drawUi();
    void drawEasyControls(); // big beginner button panel: fly-to, orbit, zoom, time
    // Shared motion for the on-screen pad and the keyboard arrows/zoom keys.
    void applyNav(float dt, bool up, bool down, bool left, bool right, bool zin, bool zout,
                  bool home);
    void endUiFrame();

    void updateCamera(float dt); // mouse/touchpad drag + WASD/QE/arrows + scroll zoom
    void handleHotkeys();        // keyboard shortcuts: time, follow, number-key fly-to
    void updateDemo(int frame);  // --demo: choreographed camera/time tour by frame
    void drawDemoOverlay();      // --demo: on-screen title + per-shot caption
    void drawScene();            // update + sun/planet/skybox/ring/orbit passes
    void capturePPM(const std::string& path) const;     // glReadPixels → binary PPM
    void saveScreenshot(const std::string& path) const; // capturePPM wrapper (final frame)

    // Real dt, or the fixed record/demo timestep when one is set (deterministic video).
    float frameDt() const;

    // Camera presets (FR-30). Close-up/follow aim at the named body each call/frame.
    enum class Preset { TopDown, Ecliptic, EarthCloseup };
    void applyPreset(Preset p);

    int maxFrames_ = 0;
    std::string screenshotPath_;

    Window window_;
    Renderer renderer_;
    Clock clock_;
    Input input_;

    Camera camera_;
    ResourceCache cache_;       // owns shared meshes + textures (outlives scene_)
    std::optional<Scene> scene_; // the loaded world (bodies, light, scale, camera)
    TimeController time_;        // real dt → simulated dt (scale/pause/reset)

    std::optional<Shader> planetShader_; // Blinn-Phong lit bodies
    std::optional<Shader> sunShader_;    // emissive bodies
    std::optional<Shader> orbitShader_;  // faint transparent orbit rings
    std::optional<Shader> skyboxShader_; // starfield cubemap background (FR-05)
    std::optional<Shader> ringShader_;   // Saturn's textured ring (FR-07)
    std::optional<Cubemap> skybox_;      // procedural or loaded starfield

    // UI / interaction state.
    bool showDemo_ = false;
    bool wireframe_ = false;
    bool showPanel_ = true; // H toggles the whole control panel
    // Mouse/touchpad drag mode while a button is held (cursor is captured):
    // Look = left/right-drag rotates the view, Pan = middle-drag trucks sideways.
    enum class DragMode { None, Look, Pan };
    DragMode dragMode_ = DragMode::None;
    bool lightingEnabled_ = true;
    bool attenuationEnabled_ = true;
    bool showOrbits_ = true;
    float orbitAlpha_ = 0.25f;
    glm::vec3 orbitColor_{0.35f, 0.40f, 0.55f};
    bool showSkybox_ = true; // FR-05 toggle
    bool showRings_ = true;  // FR-07 Saturn ring toggle

    // Follow-cam: when on, the camera re-aims at `followName_` every frame (FR-30).
    bool followEnabled_ = false;
    std::string followName_ = "Earth";

    // Beginner "Easy Controls": when following, the camera orbits the target on a
    // sphere. These are driven by the on-screen arrow-pad / zoom buttons so a
    // non-technical user can fly the whole tour without the keyboard or mouse.
    float followAzimuth_ = 90.0f;   // degrees around the target
    float followElevation_ = 18.0f; // degrees above the orbital plane
    float followDistance_ = 6.0f;   // multiples of the body's render radius
    bool simpleControls_ = true;    // show the big beginner panel by default

    // Focus the easy-controls camera on a named body (turns follow on, resets framing).
    void focusBody(const std::string& name);

    int drawCalls_ = 0; // per-frame diagnostic (FR-29)

    // Recording / demo. dtOverride_ > 0 forces a fixed timestep so an offline render
    // is smooth and reproducible regardless of how fast the headless loop spins.
    std::string recordDir_;       // non-empty: write frame_NNNNN.ppm here each frame
    bool demo_ = false;           // run the scripted showcase tour
    int recordFps_ = 30;
    float dtOverride_ = 0.0f;     // 0 = use the real clock
    std::string demoCaption_;     // current shot's on-screen caption
    bool demoShowPanel_ = false;  // reveal the control panel during a demo shot
};

} // namespace helios
