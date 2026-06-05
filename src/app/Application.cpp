#include "helios/app/Application.hpp"
#include "helios/platform/Log.hpp"
#include "helios/scene/SceneLoader.hpp"
#include "helios/scene/Transform.hpp"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <vector>

namespace helios {

Application::Application(const AppConfig& cfg)
    : maxFrames_(cfg.maxFrames), screenshotPath_(cfg.screenshotPath),
      window_(cfg.window), input_(window_), recordDir_(cfg.recordDir), demo_(cfg.demo),
      recordFps_(cfg.recordFps > 0 ? cfg.recordFps : 30) {
    renderer_.init();

    // Recording or the scripted demo run on a fixed timestep so the offline render is
    // smooth and reproducible no matter how fast the headless loop spins.
    if (demo_ || !recordDir_.empty()) dtOverride_ = 1.0f / static_cast<float>(recordFps_);
    if (demo_) showPanel_ = false; // the tour reveals the panel itself in its finale
    if (!recordDir_.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(recordDir_, ec);
        if (ec) log::error("Record: cannot create " + recordDir_ + " (" + ec.message() + ")");
    }

    // Dear ImGui setup (FR-29 control panel host).
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window_.handle(), true);
    ImGui_ImplOpenGL3_Init("#version 460");

    // --- Shaders ------------------------------------------------------------
    planetShader_.emplace(std::filesystem::path("assets/shaders/planet.vert"),
                          std::filesystem::path("assets/shaders/planet.frag"));
    sunShader_.emplace(std::filesystem::path("assets/shaders/sun.vert"),
                       std::filesystem::path("assets/shaders/sun.frag"));
    orbitShader_.emplace(std::filesystem::path("assets/shaders/orbit.vert"),
                         std::filesystem::path("assets/shaders/orbit.frag"));
    skyboxShader_.emplace(std::filesystem::path("assets/shaders/skybox.vert"),
                          std::filesystem::path("assets/shaders/skybox.frag"));
    ringShader_.emplace(std::filesystem::path("assets/shaders/ring.vert"),
                        std::filesystem::path("assets/shaders/ring.frag"));
    if (!planetShader_->valid() || !sunShader_->valid() || !orbitShader_->valid() ||
        !skyboxShader_->valid() || !ringShader_->valid())
        log::error("a shader failed to build — is the working dir beside assets/?");

    // --- Scene (data-driven; meshes + textures come from the cache) ----------
    cache_.setLowDetail(cfg.lowDetail); // honour --low before any asset is built
    scene_ = SceneLoader::load(std::filesystem::path(cfg.scenePath), cache_);
    if (!scene_) {
        log::error("Scene failed to load (" + cfg.scenePath + ") — the window will be empty");
    } else {
        const CameraConfig& c = scene_->camera;
        camera_.configure(c.position, c.yaw, c.pitch, c.fovY);
        camera_.moveSpeed = c.speed;
        log::info("Helios initialised — M4 atmosphere & polish");
        // --focus NAME: snap the Easy-Controls camera onto a body at startup so any
        // planet/moon can be framed headlessly (guide screenshots, QA captures).
        if (!cfg.focusName.empty()) {
            if (scene_->find(cfg.focusName))
                focusBody(cfg.focusName);
            else
                log::warn("--focus: no body named '" + cfg.focusName + "' in the scene");
        }
    }

    // --- Skybox: load the six faces if they all exist, else generate one --------
    bool loaded = false;
    if (scene_ && scene_->skyboxFaces.size() == 6) {
        std::array<std::filesystem::path, 6> faces;
        bool allPresent = true;
        for (int i = 0; i < 6; ++i) {
            faces[i] = std::filesystem::path("assets") / scene_->skyboxFaces[i];
            allPresent = allPresent && std::filesystem::exists(faces[i]);
        }
        if (allPresent) {
            Cubemap cm = Cubemap::load(faces);
            if (cm.valid()) {
                skybox_.emplace(std::move(cm));
                loaded = true;
            }
        } else {
            log::warn("Skybox: face images missing under assets/ — procedural starfield");
        }
    }
    if (!loaded) skybox_.emplace(Cubemap::proceduralStarfield());
}

Application::~Application() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Application::beginUiFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Application::applyNav(float dt, bool up, bool down, bool left, bool right, bool zin, bool zout,
                           bool home) {
    // Shared motion for the on-screen arrow-pad AND the keyboard arrow/zoom keys, so
    // both feel identical. When following a body the pad orbits it; when free-flying
    // it glides the camera. Either way the motion is dt-scaled (frame-rate independent).
    const float rot = 70.0f * dt; // degrees/second
    if (followEnabled_) {
        if (left) followAzimuth_ -= rot;
        if (right) followAzimuth_ += rot;
        if (up) followElevation_ += rot;
        if (down) followElevation_ -= rot;
        followElevation_ = std::clamp(followElevation_, -85.0f, 85.0f);
        if (zin) followDistance_ *= (1.0f - 1.5f * dt);
        if (zout) followDistance_ *= (1.0f + 1.5f * dt);
        followDistance_ = std::clamp(followDistance_, 1.5f, 80.0f);
        if (home) {
            followAzimuth_ = 90.0f;
            followElevation_ = 18.0f;
            followDistance_ = 6.0f;
        }
    } else {
        const float step = camera_.moveSpeed * dt;
        glm::vec3 d(0.0f);
        if (left) d.x -= step;
        if (right) d.x += step;
        if (up) d.y += step;
        if (down) d.y -= step;
        if (zin) d.z += step;
        if (zout) d.z -= step;
        camera_.moveLocal(d);
        if (home) applyPreset(Preset::Ecliptic);
    }
}

void Application::drawEasyControls() {
    // A beginner-friendly, all-buttons control surface (no keyboard/mouse needed).
    // Pick a body to fly to, then orbit it with the arrow pad and zoom with +/-.
    ImGui::Checkbox("Easy Controls (point-and-click)", &simpleControls_);
    if (!simpleControls_ || !scene_) return;

    // Buttons that should act *while held* (smooth motion), not just on click.
    const float dt = clock_.deltaTime();
    auto held = [](const char* label, const ImVec2& sz) {
        ImGui::Button(label, sz);
        return ImGui::IsItemActive();
    };

    // --- Fly to a body -------------------------------------------------------
    ImGui::TextUnformatted("Fly to:");
    int col = 0;
    scene_->forEach([&](const SceneNode& n) {
        if (col++ % 4 != 0) ImGui::SameLine();
        const bool active = followEnabled_ && n.body.name == followName_;
        if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.45f, 0.80f, 1.0f));
        if (ImGui::Button(n.body.name.c_str(), ImVec2(64, 0))) focusBody(n.body.name);
        if (active) ImGui::PopStyleColor();
    });

    ImGui::Spacing();
    if (followEnabled_)
        ImGui::Text("Now viewing: %s  (hold the arrows to look around)", followName_.c_str());
    else
        ImGui::TextUnformatted("Free flight - arrows glide the camera");

    // --- Arrow pad (orbit when following, glide when free) -------------------
    const ImVec2 b(56, 30);
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    ImGui::Dummy(ImVec2(b.x + gap, 0));
    ImGui::SameLine();
    const bool up = held("Up", b);
    const bool left = held("Left", b);
    ImGui::SameLine();
    const bool home = ImGui::Button("Home", b);
    ImGui::SameLine();
    const bool right = held("Right", b);
    ImGui::Dummy(ImVec2(b.x + gap, 0));
    ImGui::SameLine();
    const bool down = held("Down", b);

    // --- Zoom --------------------------------------------------------------
    ImGui::TextUnformatted("Zoom:");
    ImGui::SameLine();
    const bool zin = held(" + ", b);
    ImGui::SameLine();
    const bool zout = held(" - ", b);
    ImGui::SameLine();
    if (ImGui::Button(followEnabled_ ? "Free fly" : "Re-lock", ImVec2(80, b.y)))
        followEnabled_ = !followEnabled_;

    // The on-screen pad and the keyboard arrow/zoom keys share one motion path.
    applyNav(dt, up, down, left, right, zin, zout, home);

    // --- Time: the three controls a beginner actually wants -----------------
    ImGui::TextUnformatted("Time:");
    ImGui::SameLine();
    if (ImGui::Button(time_.paused ? "Play" : "Pause", b)) time_.paused = !time_.paused;
    ImGui::SameLine();
    if (ImGui::Button("Slower", b)) time_.timeScale = std::max(0.1f, time_.timeScale * 0.5f);
    ImGui::SameLine();
    if (ImGui::Button("Faster", b)) time_.timeScale = std::min(1000.0f, time_.timeScale * 2.0f);
    ImGui::SameLine();
    if (ImGui::Button("Reset", b)) {
        if (scene_) scene_->reset();
        time_.simTime = 0.0;
    }
    ImGui::Text("Speed: %.1fx  %s", time_.timeScale, time_.paused ? "(paused)" : "");

    ImGui::Separator();
}

void Application::drawUi() {
    if (demo_) {
        // The tour draws its own title + caption, and only reveals the panel in its
        // finale shot. No "Press H" hint during a recording.
        drawDemoOverlay();
        if (!demoShowPanel_) return;
    } else if (!showPanel_) {
        // Hidden with H — leave a tiny, click-through reminder of how to get back.
        ImGui::SetNextWindowBgAlpha(0.35f);
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
        ImGui::Begin("hint", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                         ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav);
        ImGui::TextUnformatted("Press H for controls");
        ImGui::End();
        return;
    }

    ImGui::SetNextWindowPos(ImVec2(16, 16), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(430, 0), ImGuiCond_FirstUseEver);
    ImGui::Begin("Helios Control Panel");

    ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "Solar System Simulation");
    ImGui::Text("Milestone M4 - Atmosphere & Polish");
    ImGui::Separator();

    drawEasyControls();

    ImGui::Text("%.1f FPS  (%.2f ms/frame)", clock_.fps(), clock_.deltaTime() * 1000.0f);
    glm::ivec2 fb = window_.framebufferSize();
    ImGui::Text("Framebuffer: %d x %d", fb.x, fb.y);
    ImGui::Text("Draw calls: %d", drawCalls_);

    ImGui::SeparatorText("Time");
    ImGui::Checkbox("Pause", &time_.paused);
    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        if (scene_) scene_->reset();
        time_.simTime = 0.0;
    }
    ImGui::SetNextItemWidth(200.0f);
    ImGui::SliderFloat("time scale", &time_.timeScale, 0.1f, 1000.0f, "%.2f x",
                       ImGuiSliderFlags_Logarithmic);
    time_.clampScale(0.0f, 1000.0f);
    ImGui::Text("sim time: %.1f s", time_.simTime);

    if (scene_) {
        PointLight& light = scene_->light;
        ImGui::SeparatorText("Lighting");
        ImGui::Checkbox("Lighting", &lightingEnabled_);
        ImGui::SameLine();
        ImGui::Checkbox("Attenuation", &attenuationEnabled_);
        ImGui::SameLine();
        ImGui::Checkbox("Wireframe", &wireframe_);
        ImGui::ColorEdit3("Sun color", &light.color.x);
        ImGui::SetNextItemWidth(200.0f);
        ImGui::SliderFloat("intensity", &light.intensity, 0.0f, 5.0f, "%.2f");
        if (ImGui::TreeNode("Attenuation terms")) {
            ImGui::TextDisabled("Falloff is why outer planets read dimmer (FR-17).");
            ImGui::SliderFloat("constant", &light.attenuation.constant, 0.0f, 2.0f, "%.3f");
            ImGui::SliderFloat("linear", &light.attenuation.linear, 0.0f, 0.01f, "%.5f");
            ImGui::SliderFloat("quadratic", &light.attenuation.quadratic, 0.0f, 0.0001f, "%.7f");
            ImGui::TreePop();
        }

        ImGui::SeparatorText("Scene toggles");
        ImGui::Checkbox("Skybox", &showSkybox_);
        ImGui::SameLine();
        ImGui::Checkbox("Saturn ring", &showRings_);
        ImGui::SameLine();
        ImGui::Checkbox("Orbit rings", &showOrbits_);
        ImGui::SetNextItemWidth(160.0f);
        ImGui::SliderFloat("orbit alpha", &orbitAlpha_, 0.0f, 1.0f, "%.2f");
        ImGui::ColorEdit3("orbit color", &orbitColor_.x);
    }

    ImGui::SeparatorText("Camera");
    glm::vec3 p = camera_.position();
    ImGui::Text("pos  %.1f, %.1f, %.1f", p.x, p.y, p.z);
    ImGui::Text("fov  %.0f deg", camera_.fov());
    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderFloat("speed", &camera_.moveSpeed, 1.0f, 400.0f, "%.0f u/s");

    ImGui::TextUnformatted("Presets:");
    ImGui::SameLine();
    if (ImGui::Button("Top-down")) applyPreset(Preset::TopDown);
    ImGui::SameLine();
    if (ImGui::Button("Ecliptic")) applyPreset(Preset::Ecliptic);
    ImGui::SameLine();
    if (ImGui::Button("Earth")) applyPreset(Preset::EarthCloseup);

    ImGui::Checkbox("Follow", &followEnabled_);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(140.0f);
    if (scene_ && ImGui::BeginCombo("target", followName_.c_str())) {
        scene_->forEach([&](const SceneNode& n) {
            const bool sel = (n.body.name == followName_);
            if (ImGui::Selectable(n.body.name.c_str(), sel)) followName_ = n.body.name;
        });
        ImGui::EndCombo();
    }

    if (scene_ && ImGui::TreeNode("Bodies")) {
        scene_->forEach([](const SceneNode& n) {
            const glm::vec3 wp = n.worldPosition();
            ImGui::BulletText("%s  r=%.2f  d=%.1f  @(%.0f,%.0f,%.0f)", n.body.name.c_str(),
                              n.body.renderRadius, n.body.orbit.radius, wp.x, wp.y, wp.z);
        });
        ImGui::TreePop();
    }

    ImGui::SeparatorText("Render");
    ImGui::ColorEdit3("Clear color", &renderer_.clearColor.x);
    ImGui::Checkbox("Depth test", &renderer_.depthTest);
    ImGui::SameLine();
    ImGui::Checkbox("MSAA", &renderer_.msaa);
    ImGui::Checkbox("ImGui demo window", &showDemo_);

    ImGui::SeparatorText("All controls (keyboard / mouse / touchpad)");
    if (ImGui::TreeNode("Keyboard")) {
        ImGui::BulletText("Arrow keys : move Up / Down / Left / Right");
        ImGui::BulletText("+ / - : zoom in / out   (or PageUp / PageDown)");
        ImGui::BulletText("Home : reset the view");
        ImGui::BulletText("1-9 : fly to Sun + the planets      0 : the Moon");
        ImGui::BulletText("Space : pause/play   R : reset   ] / [ : time faster/slower");
        ImGui::BulletText("F : follow on/off   H : hide panel   Esc : quit");
        ImGui::Separator();
        ImGui::TextDisabled("Advanced free-fly: W A S D move, Q/E down/up, Shift boost");
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Mouse / Touchpad")) {
        ImGui::BulletText("Left-drag or Right-drag : look around");
        ImGui::BulletText("Middle-drag : pan (slide the camera sideways/up)");
        ImGui::BulletText("Wheel or two-finger scroll up/down : zoom");
        ImGui::BulletText("Two-finger scroll left/right : strafe");
        ImGui::TextDisabled("Tip: drag must start over the 3D view, not this panel.");
        ImGui::TreePop();
    }
    ImGui::End();

    if (showDemo_) ImGui::ShowDemoWindow(&showDemo_);
}

void Application::endUiFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Application::updateCamera(float dt) {
    // Don't fight the UI: ignore mouse/keys that Dear ImGui is consuming (hovering a
    // panel, dragging a slider, typing in a field). FR-27/28.
    const ImGuiIO& io = ImGui::GetIO();
    const bool overUi = io.WantCaptureMouse;
    const bool typing = io.WantCaptureKeyboard;
    GLFWwindow* w = window_.handle();

    bool manual = false; // did the user fly/look this frame? (then drop any follow)

    // ---- Mouse / touchpad drag --------------------------------------------
    // Left OR right drag = look; middle drag = pan. A drag only *starts* over the
    // 3D view (not the panel); once started the cursor is captured until release,
    // so a touchpad tap-drag works the same as a mouse.
    const bool lmb = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool rmb = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    const bool mmb = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
    DragMode want = DragMode::None;
    if (lmb || rmb) want = DragMode::Look;
    else if (mmb) want = DragMode::Pan;

    if (dragMode_ == DragMode::None && want != DragMode::None && !overUi) {
        dragMode_ = want;
        input_.setCursorCaptured(true);
    } else if (want == DragMode::None && dragMode_ != DragMode::None) {
        dragMode_ = DragMode::None;
        input_.setCursorCaptured(false);
    }

    const glm::vec2 md = input_.mouseDelta();
    if (dragMode_ == DragMode::Look && (md.x != 0.0f || md.y != 0.0f)) {
        camera_.ProcessMouse(md);
        manual = true;
    } else if (dragMode_ == DragMode::Pan && (md.x != 0.0f || md.y != 0.0f)) {
        const float s = 0.0025f * camera_.moveSpeed;
        camera_.moveLocal(glm::vec3(-md.x * s, md.y * s, 0.0f)); // grab-and-drag pan
        manual = true;
    }

    // ---- Scroll wheel / two-finger touchpad scroll ------------------------
    // Vertical = zoom (follow distance when locked, otherwise dolly forward/back);
    // horizontal = strafe. Touchpads report both axes; a wheel reports only y.
    if (!overUi) {
        const glm::vec2 sc = input_.scroll();
        if (followEnabled_) {
            if (sc.y != 0.0f)
                followDistance_ = std::clamp(followDistance_ * (1.0f - 0.12f * sc.y), 1.5f, 80.0f);
        } else {
            if (sc.y != 0.0f) {
                camera_.moveLocal(glm::vec3(0.0f, 0.0f, sc.y * camera_.moveSpeed * 0.5f));
                manual = true;
            }
            if (sc.x != 0.0f) {
                camera_.moveLocal(glm::vec3(sc.x * camera_.moveSpeed * 0.5f, 0.0f, 0.0f));
                manual = true;
            }
        }
    }

    // ---- Keyboard ---------------------------------------------------------
    if (!typing) {
        // Free-fly movement (advanced): WASD move, Q/E down/up, Shift to boost.
        const glm::vec3 before = camera_.position();
        camera_.ProcessKeyboard(input_, dt);
        if (camera_.position() != before) manual = true;

        // Simple pad: arrow keys move up/down/left/right and the zoom keys move in/out,
        // mirroring the on-screen Easy Controls exactly. While following a body these
        // orbit + zoom it; free-flying they glide the camera. Follow-friendly, so they
        // do NOT count as manual takeover.
        const bool kUp = input_.isDown(GLFW_KEY_UP);
        const bool kDown = input_.isDown(GLFW_KEY_DOWN);
        const bool kLeft = input_.isDown(GLFW_KEY_LEFT);
        const bool kRight = input_.isDown(GLFW_KEY_RIGHT);
        const bool kIn = input_.isDown(GLFW_KEY_EQUAL) || input_.isDown(GLFW_KEY_KP_ADD) ||
                         input_.isDown(GLFW_KEY_PAGE_UP);
        const bool kOut = input_.isDown(GLFW_KEY_MINUS) || input_.isDown(GLFW_KEY_KP_SUBTRACT) ||
                          input_.isDown(GLFW_KEY_PAGE_DOWN);
        const bool kHome = input_.isDown(GLFW_KEY_HOME);
        if (kUp || kDown || kLeft || kRight || kIn || kOut || kHome)
            applyNav(dt, kUp, kDown, kLeft, kRight, kIn, kOut, kHome);
    }

    // A manual fly/look takes over from an active follow-cam.
    if (manual) followEnabled_ = false;

    // Edge-triggered shortcuts run last so a number-key fly-to wins over the line
    // above (it re-enables follow on purpose).
    if (!typing) handleHotkeys();
}

void Application::handleHotkeys() {
    if (input_.wasPressed(GLFW_KEY_SPACE)) time_.paused = !time_.paused;
    if (input_.wasPressed(GLFW_KEY_R)) {
        if (scene_) scene_->reset();
        time_.simTime = 0.0;
    }
    if (input_.wasPressed(GLFW_KEY_F)) followEnabled_ = !followEnabled_;
    if (input_.wasPressed(GLFW_KEY_H)) showPanel_ = !showPanel_;
    // Time speed lives on ] / [ since + / - now zoom the camera.
    if (input_.wasPressed(GLFW_KEY_RIGHT_BRACKET))
        time_.timeScale = std::min(1000.0f, time_.timeScale * 2.0f);
    if (input_.wasPressed(GLFW_KEY_LEFT_BRACKET))
        time_.timeScale = std::max(0.1f, time_.timeScale * 0.5f);

    // Number keys jump to a body: 1..9 = Sun + planets, 0 = Moon.
    static const char* const order[] = {"Sun",    "Mercury", "Venus",  "Earth",  "Mars",
                                        "Jupiter", "Saturn",  "Uranus", "Neptune", "Moon"};
    if (!scene_) return;
    for (int i = 0; i < 9; ++i)
        if (input_.wasPressed(GLFW_KEY_1 + i) && scene_->find(order[i])) focusBody(order[i]);
    if (input_.wasPressed(GLFW_KEY_0) && scene_->find(order[9])) focusBody(order[9]);
}

void Application::drawScene() {
    if (!scene_ || !planetShader_ || !sunShader_ || !orbitShader_) return;
    if (!planetShader_->valid() || !sunShader_->valid() || !orbitShader_->valid()) return;

    // Advance the simulation by the time-scaled, pausable dt (FR-21/22/25).
    const float simDt = time_.apply(frameDt());
    scene_->update(simDt);

    // Follow-cam: orbit the tracked body now that its world frame is current. The
    // azimuth/elevation/distance come from the on-screen Easy Controls (FR-30).
    if (followEnabled_) {
        if (const SceneNode* n = scene_->find(followName_)) {
            const glm::vec3 target = n->worldPosition();
            const float r = std::max(n->body.renderRadius, 0.3f);
            camera_.orbitAroundTarget(target, followAzimuth_, followElevation_,
                                      r * followDistance_);
        }
    }

    drawCalls_ = 0;
    glPolygonMode(GL_FRONT_AND_BACK, wireframe_ ? GL_LINE : GL_FILL);

    const glm::mat4 view = camera_.GetViewMatrix();
    const glm::mat4 proj = camera_.GetProjectionMatrix(window_.aspect());
    const glm::vec3 viewPos = camera_.position();
    const PointLight& light = scene_->light;

    // --- Sun pass (emissive bodies; unlit, full-bright) ---------------------
    sunShader_->use();
    sunShader_->setMat4("uView", view);
    sunShader_->setMat4("uProjection", proj);
    sunShader_->setVec3("uViewPos", viewPos);
    sunShader_->setInt("uDiffuse", 0);
    scene_->forEach([&](const SceneNode& n) {
        if (!n.body.emissive || !n.body.mesh) return;
        const glm::mat4 model = n.modelMatrix();
        sunShader_->setMat4("uModel", model);
        sunShader_->setFloat("uEmissiveStrength", n.body.emissiveStrength);
        if (n.body.material.diffuse) n.body.material.diffuse->bind(0);
        n.body.mesh->draw();
        ++drawCalls_;
    });

    // --- Planet pass (Blinn-Phong, lit by the Sun) --------------------------
    planetShader_->use();
    planetShader_->setMat4("uView", view);
    planetShader_->setMat4("uProjection", proj);
    planetShader_->setVec3("uLightPos", light.position);
    planetShader_->setVec3("uLightColor", light.radiance());
    planetShader_->setVec3("uViewPos", viewPos);
    planetShader_->setFloat("uAttConstant", light.attenuation.constant);
    planetShader_->setFloat("uAttLinear", light.attenuation.linear);
    planetShader_->setFloat("uAttQuadratic", light.attenuation.quadratic);
    planetShader_->setBool("uLightingEnabled", lightingEnabled_);
    planetShader_->setBool("uAttenuationEnabled", attenuationEnabled_);
    scene_->forEach([&](const SceneNode& n) {
        if (n.body.emissive || !n.body.mesh) return;
        const glm::mat4 model = n.modelMatrix();
        planetShader_->setMat4("uModel", model);
        planetShader_->setMat3("uNormalMatrix", Transform::normalMatrix(model));
        n.body.material.apply(*planetShader_, 0);
        // Loaded models are open meshes — draw both faces so nothing vanishes.
        if (n.body.doubleSided) glDisable(GL_CULL_FACE);
        n.body.mesh->draw();
        ++drawCalls_;
        if (n.body.doubleSided) glEnable(GL_CULL_FACE);
    });

    // --- Skybox pass (starfield background, drawn after opaque) --------------
    // GL_LEQUAL + the .xyww depth trick make it fill only un-covered pixels at the
    // far plane; culling is off because we view the cube from the inside (FR-05).
    if (showSkybox_ && skybox_ && skyboxShader_ && skyboxShader_->valid()) {
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);
        skyboxShader_->use();
        skyboxShader_->setMat4("uView", glm::mat4(glm::mat3(view))); // strip translation
        skyboxShader_->setMat4("uProjection", proj);
        skyboxShader_->setInt("uSkybox", 0);
        skybox_->bind(0);
        if (const Mesh* cube = cache_.skyboxCube()) {
            cube->draw();
            ++drawCalls_;
        }
        glEnable(GL_CULL_FACE);
        glDepthFunc(GL_LESS);
    }

    // --- Saturn ring pass (textured, transparent, double-sided) -------------
    if (showRings_ && ringShader_ && ringShader_->valid()) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        ringShader_->use();
        ringShader_->setMat4("uView", view);
        ringShader_->setMat4("uProjection", proj);
        ringShader_->setVec3("uLightPos", light.position);
        ringShader_->setVec3("uLightColor", light.radiance());
        ringShader_->setInt("uRing", 0);
        scene_->forEach([&](const SceneNode& n) {
            if (!n.body.hasRing()) return;
            // The ring lies in the planet's tilted equatorial plane (no spin/scale).
            const glm::mat4 model =
                n.worldFrame *
                glm::rotate(glm::mat4(1.0f), n.body.spin.axialTiltRad, glm::vec3(0, 0, 1));
            ringShader_->setMat4("uModel", model);
            ringShader_->setMat3("uNormalMatrix", Transform::normalMatrix(model));
            if (n.body.ringTexture) n.body.ringTexture->bind(0);
            n.body.ringMesh->draw();
            ++drawCalls_;
        });
        glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // --- Orbit ring pass (faint, blended, no depth write) -------------------
    if (showOrbits_) {
        if (const Mesh* ring = cache_.orbitRing()) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            orbitShader_->use();
            orbitShader_->setMat4("uView", view);
            orbitShader_->setMat4("uProjection", proj);
            orbitShader_->setVec3("uColor", orbitColor_);
            orbitShader_->setFloat("uAlpha", orbitAlpha_);
            scene_->forEach([&](const SceneNode& n) {
                if (n.body.orbit.radius <= 1e-4f) return;
                // The ring is centred on the *parent's* frame (worldFrame minus this
                // body's own orbital offset), scaled to the orbit radius.
                const glm::mat4 parentFrame =
                    n.worldFrame * glm::translate(glm::mat4(1.0f), -n.body.orbitPosition());
                const glm::mat4 model =
                    parentFrame * glm::scale(glm::mat4(1.0f), glm::vec3(n.body.orbit.radius));
                orbitShader_->setMat4("uModel", model);
                ring->draw();
                ++drawCalls_;
            });
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }

    if (wireframe_) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // restore for ImGui
}

void Application::focusBody(const std::string& name) {
    // Snap the Easy-Controls camera onto a body: turn follow on and reset to a
    // pleasant three-quarter framing. drawScene() does the actual orbit each frame.
    followName_ = name;
    followEnabled_ = true;
    followAzimuth_ = 90.0f;
    followElevation_ = 18.0f;
    followDistance_ = 6.0f;
}

void Application::updateDemo(int frame) {
    // A choreographed, frame-numbered tour that shows off every headline feature. Each
    // "shot" follows a body (the existing follow-cam in drawScene does the placement) at
    // a chosen azimuth/elevation/distance, slowly rotating, with a caption + time scale.
    const float f = static_cast<float>(frame);
    wireframe_ = false; // sensible defaults each frame; a shot may flip these on
    lightingEnabled_ = true;
    demoShowPanel_ = false;

    auto shot = [&](const char* name, float az, float el, float dist, const char* cap) {
        followEnabled_ = true;
        followName_ = name;
        followAzimuth_ = az;
        followElevation_ = el;
        followDistance_ = dist;
        demoCaption_ = cap;
    };
    auto lerp = [](float a, float b, float t) { return a + (b - a) * t; };

    if (frame < 150) { // 0-5s: top-down over the inner system, orbit rings concentric
        time_.timeScale = 220.0f;
        shot("Sun", 60.0f + f * 0.25f, 60.0f, lerp(50.0f, 40.0f, f / 150.0f),
             "Helios - a real-time solar system");
    } else if (frame < 240) { // 5-8s: drop to the ecliptic, lit planets + orbit rings
        const float p = (f - 150.0f) / 90.0f;
        time_.timeScale = 160.0f;
        shot("Sun", 20.0f + (f - 150.0f) * 0.4f, 9.0f, lerp(34.0f, 27.0f, p),
             "Eight planets orbiting a glowing Sun");
    } else if (frame < 360) { // 8-12s: Earth - day/night, the Moon and the probe
        time_.timeScale = 50.0f;
        shot("Earth", 80.0f + (f - 240.0f) * 0.5f, 16.0f, 8.0f,
             "Earth: day & night, its Moon and a probe");
    } else if (frame < 420) { // 12-14s: same view in wireframe - the geometry
        time_.timeScale = 18.0f;
        shot("Earth", 80.0f + (f - 240.0f) * 0.5f, 16.0f, 7.0f, "Built from real-time geometry");
        wireframe_ = true;
    } else if (frame < 540) { // 14-18s: Saturn, zooming onto the ring
        const float p = (f - 420.0f) / 120.0f;
        time_.timeScale = 90.0f;
        shot("Saturn", 70.0f + (f - 420.0f) * 0.4f, 18.0f, lerp(7.0f, 4.5f, p),
             "Saturn and its transparent ring");
    } else if (frame < 600) { // 18-20s: Jupiter, the giant
        time_.timeScale = 90.0f;
        shot("Jupiter", 80.0f + (f - 540.0f) * 0.5f, 14.0f, 5.0f, "Jupiter, the giant");
    } else { // 20-24s: pull back out, and reveal the control panel
        const float p = (f - 600.0f) / 120.0f;
        time_.timeScale = 600.0f;
        shot("Sun", 40.0f + (f - 600.0f) * 0.5f, 46.0f, lerp(30.0f, 76.0f, p),
             "Fly anywhere - and control it all");
        demoShowPanel_ = true;
    }
}

void Application::drawDemoOverlay() {
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                                   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoFocusOnAppearing;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;

    // Brand, top-left.
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::SetNextWindowPos(ImVec2(18.0f, 12.0f), ImGuiCond_Always);
    ImGui::Begin("##brand", nullptr, flags);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Helios");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::End();

    // Per-shot caption, bottom-centre.
    ImGui::SetNextWindowBgAlpha(0.35f);
    ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y - 36.0f), ImGuiCond_Always,
                            ImVec2(0.5f, 1.0f));
    ImGui::Begin("##caption", nullptr, flags);
    ImGui::SetWindowFontScale(1.8f);
    ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.55f, 1.0f), "%s", demoCaption_.c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::End();
}

void Application::applyPreset(Preset p) {
    followEnabled_ = false; // a one-shot preset breaks any active follow
    switch (p) {
    case Preset::TopDown:
        // Look straight down the ecliptic from high above (FR-30). The tiny z
        // offset avoids a degenerate look-direction when aiming at the origin.
        camera_.lookAtTarget(glm::vec3(0.0f, 280.0f, 0.001f), glm::vec3(0.0f));
        break;
    case Preset::Ecliptic:
        // The scene's authored establishing shot, near the ecliptic plane.
        if (scene_) {
            const CameraConfig& c = scene_->camera;
            camera_.configure(c.position, c.yaw, c.pitch, c.fovY);
        }
        break;
    case Preset::EarthCloseup:
        if (scene_) {
            if (const SceneNode* n = scene_->find("Earth")) {
                const glm::vec3 target = n->worldPosition();
                const float r = std::max(n->body.renderRadius, 0.3f);
                camera_.lookAtTarget(target + glm::vec3(r * 3.0f, r * 1.5f, r * 5.0f), target);
            }
        }
        break;
    }
}

void Application::capturePPM(const std::string& path) const {
    const glm::ivec2 fb = window_.framebufferSize();
    if (fb.x <= 0 || fb.y <= 0) return;

    std::vector<unsigned char> pixels(static_cast<std::size_t>(fb.x) * fb.y * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, fb.x, fb.y, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        log::error("Capture: cannot write " + path);
        return;
    }
    out << "P6\n" << fb.x << ' ' << fb.y << "\n255\n";
    // GL origin is bottom-left; PPM is top-down, so emit rows in reverse.
    const int rowBytes = fb.x * 3;
    for (int y = fb.y - 1; y >= 0; --y)
        out.write(reinterpret_cast<const char*>(pixels.data() + y * rowBytes), rowBytes);
}

void Application::saveScreenshot(const std::string& path) const {
    capturePPM(path);
    const glm::ivec2 fb = window_.framebufferSize();
    log::info("Screenshot written: " + path + " (" + std::to_string(fb.x) + "x" +
              std::to_string(fb.y) + ")");
}

float Application::frameDt() const {
    return dtOverride_ > 0.0f ? dtOverride_ : clock_.deltaTime();
}

int Application::run() {
    // The authoritative frame loop (Doc 03 §5).
    int frame = 0;
    while (!window_.shouldClose()) {
        clock_.tick();        // 1. deltaTime (FR-21)
        window_.pollEvents(); // 2. events

        // Minimized window → zero framebuffer. Skip the frame entirely (ImGui's
        // NewFrame asserts on a zero DisplaySize); keep polling so we recover when
        // the window is restored. Robustness for NFR-08.
        const glm::ivec2 fb = window_.framebufferSize();
        if (fb.x <= 0 || fb.y <= 0) continue;

        input_.beginFrame(); // 3. input snapshot
        beginUiFrame();      // 4. ImGui new frame

        if (input_.isDown(GLFW_KEY_ESCAPE)) window_.requestClose();

#ifndef NDEBUG
        planetShader_->reloadIfChanged(); // hot-reload shaders in Debug
        sunShader_->reloadIfChanged();
        orbitShader_->reloadIfChanged();
        skyboxShader_->reloadIfChanged();
        ringShader_->reloadIfChanged();
#endif
        if (demo_)
            updateDemo(frame); // scripted tour drives the camera + time instead of input
        else
            updateCamera(frameDt());

        renderer_.beginFrame(fb); // viewport + clear + depth
        drawScene();              // sun + planet + skybox/ring/orbit passes

        drawUi(); // UI
        endUiFrame();

        const bool lastFrame = maxFrames_ > 0 && (frame + 1) >= maxFrames_;
        if (lastFrame && !screenshotPath_.empty())
            saveScreenshot(screenshotPath_); // read GL_BACK before the swap
        if (!recordDir_.empty()) {
            // Zero-padded so ffmpeg's image2 sequence sorts correctly.
            std::string n = std::to_string(frame);
            n = std::string(5 - std::min<std::size_t>(5, n.size()), '0') + n;
            capturePPM(recordDir_ + "/frame_" + n + ".ppm"); // GL_BACK, before swap
        }

        window_.swapBuffers(); // present

        if (lastFrame) {
            log::info("Reached --frames limit (" + std::to_string(maxFrames_) + "), exiting");
            break;
        }
        ++frame;
    }
    return 0;
}

} // namespace helios
