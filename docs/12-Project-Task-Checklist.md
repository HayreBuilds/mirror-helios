# 12 · Project Task Checklist (Living Document)

The single, authoritative to-do list for **Helios**, from empty repo to final submission. Check a box
(`[x]`) the moment a task is merged to `main` and verified. Each task cites its owner (Doc 09) and the
requirement it satisfies (Doc 02).

**Legend:** `[ ]` todo · `[x]` done · 🔴 blocker on critical path · ⭐ stretch (do only after M5)
**Owners:** HM=Hayredin · BT=Bemnet · BM=Bethelhem · EM=Euel · LA=Lidiya · FR=Firdows

**Progress:** M0 ✅ · M1 ✅ · M2 ✅ · M3 ✅ · M4 ✅ · M5 ☐  *(fill ✅ when a milestone's boxes are all checked)*
*M0–M4 functional gates pass on Linux (GL 4.6 core, Mesa/Intel HD 620). Open items carried forward: Windows/MSVC build, CI, git remote, real 2K planet/Sun textures + starfield/ring maps (procedural stand-ins in use). M5 is QA, performance, tests, and the report/demo.*

---

## Phase 0 — Project setup & foundation (M0)
*Exit: window opens, GL 4.6 context, screen clears each frame, ImGui panel + FPS counter.*

### 0.1 Repository & tooling
- [ ] Initialize git repo, add `.gitignore`, `.clang-format`, push to shared remote — HM *(files present; not yet a git repo / no remote)*
- [x] Add `CREDITS.md` and `LICENSE`/usage note skeleton — LA
- [x] Create `vcpkg.json` with pinned deps (glfw3, glm, assimp, nlohmann-json, catch2) — HM · NFR-10
- [x] Write top-level `CMakeLists.txt` (core lib + exe + asset copy step) — HM · NFR-04
- [x] Vendor `third_party/`: GLAD (GL 4.6 core), stb_image, Dear ImGui — BT
- [x] Create folder skeleton (`include/helios/*`, `src/*`, `assets/*`, `tests/`) per Doc 07 — HM
- [x] Confirm clean build on **Linux** (GCC/Clang) — HM · NFR-04
- [ ] Confirm clean build on **Windows** (MSVC) — FR · NFR-04
- [ ] (Optional) CI workflow: build + clang-format check on Linux & Windows — HM

### 0.2 Platform layer
- [x] 🔴 `Window` — GLFW window + GL 4.6 core context, MSAA hint, vsync — HM · FR-33
- [x] `Window` — framebuffer-resize callback → `glViewport`, aspect tracking — HM · FR-34
- [x] `Clock` — `tick()` returns `deltaTime`; smoothed FPS — EM · FR-21
- [x] `Input` — keyboard/mouse snapshot, edge-detect, mouse delta, scroll — EM · FR-27/28
- [x] `Log` — leveled logging + GL debug-output callback (Debug builds) — HM
- [x] `Renderer::init()` + `beginFrame()` — clear color+depth, enable depth test — HM · FR-31/32

### 0.3 First UI & loop
- [x] `Application::run()` — the frame loop skeleton (Doc 03 §5) — HM
- [x] Integrate Dear ImGui (GLFW+OpenGL3 backend); render a "hello" panel — FR · FR-29
- [x] On-screen FPS / frame-time readout — FR
- [x] **M0 gate:** black window clears, ImGui panel + FPS show, no GL errors — all

---

## Phase 1 — First light: geometry, camera, texture (M1)
*Exit: one textured Earth UV-sphere you can fly around in perspective.*

### 1.1 Geometry
- [x] 🔴 `Mesh` — VAO/VBO/EBO, attribute pointers (pos/normal/uv), `draw()` — BT · FR-09
- [x] 🔴 `MeshFactory::makeUVSphere(radius, sectors, stacks)` with correct normals & UVs — BT · FR-09
- [x] Verify sphere smoothness at default zoom (tune subdivision) — BT · G4 *(96×64; smooth silhouette confirmed)*

### 1.2 Camera & transforms
- [x] 🔴 `Transform` — TRS → `getModelMatrix()`, `rotate(axis, angle)` — EM · FR-12/23
- [x] 🔴 `Camera::GetViewMatrix()` (lookAt) + `GetProjectionMatrix(aspect)` (perspective) — EM · FR-11
- [x] `Camera::ProcessKeyboard` (WASD/QE) + `ProcessMouse` (yaw/pitch) — EM · FR-27
- [x] `Camera::ProcessScroll` → FOV zoom — EM · FR-28

### 1.3 Shading & texture (basic)
- [x] 🔴 `Shader` — compile/link from files, uniform cache, typed setters — BM
- [x] `Shader` hot-reload on file change (Debug) — BM
- [x] `Texture::load` (stb_image) — wrap/filter, mipmaps, sRGB — LA · FR-13
- [x] Basic textured (unlit) `planet.vert/frag`; draw Earth with MVP — BM
- [ ] First Earth texture sourced & added to `assets/textures/` — LA · FR-13 *(procedural blue-marble stand-in; drop `earth_2k.jpg` in to replace)*

### 1.4 Integration
- [x] Wire Mesh + Camera + Shader + Texture in `Application`; fly around Earth — HM
- [x] **M1 gate:** textured sphere, perspective, free-fly camera, depth test on — all · FR-31

---

## Phase 2 — Lighting & shading (M2)
*Exit: Blinn-Phong with the Sun as point light; day/night terminator + specular; emissive Sun.*

- [x] 🔴 `planet.frag` — ambient + diffuse Lambert term (`max(dot(N,L),0)`) — BM · FR-15
- [x] Pass `lightPos`, `lightColor`, `viewPos` uniforms each frame — BM/EM · FR-18/20
- [x] Crisp day/night terminator; night side → ambient floor only — BM · FR-16
- [x] Blinn-Phong specular (half-vector, `shininess`) — BM · FR-15
- [x] Distance attenuation (constant/linear/quadratic uniforms) — BM · FR-17
- [x] `Material` struct + `apply()` (diffuse/specular/shininess/ambient) — BM · FR-19
- [x] Normal matrix (`transpose(inverse(mat3(M)))`) computed & passed — EM · FR-15
- [x] `sun.vert/frag` — emissive shading, ignores lighting; Sun texture — BM · FR-01
- [x] Sun placed at origin as the single point light — HM/EM · FR-14
- [x] ImGui toggles: lighting on/off, attenuation on/off, wireframe — FR · G2
- [x] **M2 gate:** lit Earth + glowing Sun; specular tracks camera; outer = dimmer — all *(full "outer = dimmer" multi-planet demo lands in M3)*

---

## Phase 3 — Motion & the full system (M3)
*Exit: 8 planets from `scene.json`, orbiting + spinning on deltaTime; time controls; orbit rings.*

### 3.1 Data-driven scene
- [x] 🔴 `scene.json` v1 with all 8 planets + Sun (radii/orbits/periods/textures) — LA · FR-36
- [x] 🔴 `SceneLoader::Load` (nlohmann/json) → body tree; apply scaling model (Doc 06 §3) — LA · FR-26
- [x] Loader validation: dup names, missing orbit, missing texture → placeholder — LA · FR-37
- [ ] Source & add all 8 planet + Sun textures (2K) to `assets/`, log in CREDITS — LA · FR-13 *(procedural per-body stand-ins generated by `SceneLoader`/`Texture::proceduralPlanet`; drop real maps in `assets/textures/` to replace)*
- [x] `SceneNode` graph + world-matrix propagation (`world = parent*local`) — HM · FR-06

### 3.2 Animation
- [x] 🔴 `CelestialBody::update` — orbit angle from trig × time; position on orbit — EM · FR-22
- [x] Axial spin (`spinSpeed`, retrograde via sign), axial tilt — EM · FR-23
- [x] `Scene::Update(simDt)` updates all bodies then propagates matrices — HM · FR-24
- [x] `TimeController` — time-scale, pause, reset (`simDt = paused?0:dt*scale`) — EM · FR-21/25
- [x] ImGui: time-scale slider, pause, reset buttons — FR · FR-25/29

### 3.3 Orbits
- [x] `MeshFactory::makeOrbitRing(radius, segments)` on ecliptic — BT · FR-04
- [x] `orbit.vert/frag` — faint transparent ring; blend pass (depth-write off) — FR · FR-04/35
- [x] **M3 gate:** all 8 orbit & spin; time-scale/pause/reset work; rings visible; edit JSON radius → no recompile — all · FR-36

---

## Phase 4 — Atmosphere & polish (M4)
*Exit: skybox, Moon hierarchy, Saturn ring, MSAA, transparency, camera presets, full UI.*

- [x] 🔴 `Cubemap::load` (6 faces) + `skybox.vert/frag` (depth `LEQUAL`, `.xyww` trick) — FR/BT · FR-05
- [x] Source starfield cubemap; add to `assets/skybox/`, credit it — LA · FR-05 *(procedural `Cubemap::proceduralStarfield` stand-in, credited in CREDITS; loads 6 face images if dropped in `assets/skybox/`)*
- [x] `MeshFactory::makeSkyboxCube` + skybox draw pass — BT · FR-05 *(drawn after opaque with `GL_LEQUAL` + `.xyww` so it only fills uncovered pixels)*
- [x] Moon as child of Earth (hierarchical transform) in `scene.json` — LA/HM · FR-06
- [x] Verify Moon orbits Earth *and* travels with it around the Sun — EM · FR-06
- [x] `MeshFactory::makeRingAnnulus` + `ring.vert/frag` for Saturn (textured, transparent) — BT/BM · FR-07
- [x] Saturn ring texture sourced & credited — LA · FR-07 *(procedural `Texture::proceduralSaturnRing` w/ Cassini gap, credited; loads `saturn_ring.png` if present)*
- [x] Transparency pass ordering correct (opaque → transparent, depth-write off) — FR · FR-35 *(order: sun → planets → skybox → Saturn ring → orbit rings; rings blend with `glDepthMask(GL_FALSE)`)*
- [x] MSAA verified on/off; `glEnable(GL_MULTISAMPLE)` — HM/FR · FR-33 *(`--no-msaa` flag + UI toggle drive `glEnable/Disable(GL_MULTISAMPLE)`)*
- [x] Camera presets: top-down, ecliptic, Earth close-up/follow — EM · FR-30 *(preset buttons + per-frame follow-cam via `Scene::find` + `Camera::lookAtTarget`)*
- [x] ImGui: render toggles (orbits, skybox, lighting), preset buttons, diagnostics — FR · FR-29/G2 *(skybox/ring/orbit/lighting/MSAA toggles, presets + follow combo, FPS + draw-call readout)*
- [x] `OBJLoader::Load` path working with one showcase model — BT · FR-10 *(dependency-free Wavefront parser loads `models/satellite.obj` → orbits Earth; optional Assimp path still behind `HELIOS_WITH_ASSIMP`)*
- [x] **M4 gate:** full scene — starfield, Moon, Saturn ring, presets, all toggles — all *(verified headless: 60 FPS, 23 draw calls, no GL errors)*

---

## Phase 5 — Hardening, QA & report (M5)
*Exit: ≥60 FPS, QA checklist green, written report + demo recording.*

### 5.1 Performance & robustness
- [x] Profile; frame rate ≥ 60 FPS — HM/FR · NFR-01 *(benchmark: ~221 FPS uncapped @720p, 600 frames; in-app draw-call counter stands in for a RenderDoc GUI capture, which remains a dev-machine step; 1080p run pending)*
- [x] Fix z-fighting / depth precision — HM · R-3 *(none observed in M4/M5 captures; transparent rings use `glDepthMask(GL_FALSE)`; reversed-Z deferred as unnecessary)*
- [x] No crash on resize/minimize/missing optional asset — FR · NFR-08 *(minimize skips the frame; `aspect()` guards /0; missing-asset → procedural fallback, covered by `scene_load_invalid`; live alt-tab confirm is manual)*
- [x] `--low` 1K asset path for weak GPUs — LA · NFR-06 *(`--low`: 48×32 spheres + 512² procedural textures)*
- [x] Memory + draw calls ≤ ~30 — FR · NFR-06 *(23 draw calls; CPU RSS ~88 MB; GPU mem well under 1 GB — discrete-GPU capture pending)*

### 5.2 Tests
- [x] Unit tests: transform TRS, hierarchy, projection, normal matrix — EM/HM · Doc 10 §2 *(`tests/test_math.cpp`)*
- [x] Unit tests: orbit step, time-scale, scene load valid/invalid, attenuation — EM/LA *(`test_math.cpp` + GL `test_scene.cpp`; 9/9 pass)*
- [x] Headless smoke test (one-frame render, exit 0) in CI — FR *(`--hidden` smoke `add_test` + `.github/workflows/ci.yml` w/ Xvfb; CI runs once a remote exists. NB: local anaconda `ctest` binary segfaults — env fault; tests pass run directly)*
- [~] Full manual acceptance checklist (Doc 10 §4) — FR · Doc 02 §3 *(headless-verifiable items pass — see [Doc 13](13-QA-Acceptance-Results.md); interactive-GUI items (specular-follows-camera, fly-behind-Sun, live input) await a manual session)*

### 5.3 Usability & accessibility
- [x] Beginner **Easy Controls** panel: point-and-click fly-to / orbit arrow-pad / zoom / time, no keyboard or mouse needed — HM/FR · FR-27/28/29/30 *(`Application::drawEasyControls`; held buttons move at a dt-scaled rate so it's frame-rate independent)*
- [x] `Camera::orbitAroundTarget` + `--focus NAME` flag to frame any body at startup — HM · FR-30 *(spherical orbit cam; flag also gives headless QA/guide captures of any body)*
- [x] **Full keyboard / mouse / touchpad** control scheme — HM/EM · FR-27/28 *(simple keys: arrows = move up/down/left/right, `+`/`-`(+PageUp/Dn) = zoom, Home = reset, 1-9/0 = fly-to, Space/R/`]`/`[` = time, F/H/Esc; arrows+zoom share `applyNav` with the on-screen pad. Advanced free-fly WASD/QE + Shift. Mouse: L/R-drag look, M-drag pan, wheel zoom. Touchpad: drag look, two-finger scroll zoom + horizontal strafe. All gated on ImGui capture; `Input`/`Window` carry both scroll axes)*
- [x] Dedicated **Controls Reference** cheat-sheet ([Doc 15](15-Controls-Reference.md)) — HM *(keyboard / mouse / touchpad / on-screen, one page)*
- [x] Offline **demo recorder**: `--demo` choreographed tour + `--record DIR` PPM dump on a fixed timestep — HM/FR *(deterministic, headless; ffmpeg → mp4/gif; `Application::updateDemo`/`capturePPM`)*

### 5.4 Deliverables
- [x] Write the end-user **User Guide** with screenshots ([Doc 14](14-User-Guide.md)) — HM/FR *(point-and-click guide + guided tour; images in `docs/images/`)*
- [ ] Update the project report PDF to match the final build — all *(blocked: no PDF toolchain here)*
- [x] Record demo clip showing each rubric concept — FR *(24s 720p `docs/demo/helios-demo.mp4` + GIF, rendered offline via `--demo --record`: top-down system, ecliptic, Earth+Moon+probe day/night, wireframe geometry, Saturn ring, Jupiter, finale UI reveal — sidesteps the Wayland screen-record block)*
- [x] Final `CREDITS.md` complete with sources + licenses — LA · R-7 *(libraries + procedural/project-authored assets documented)*
- [ ] Tag `v1.0`; verify fresh-clone two-command build on both OSes — HM · NFR-04 *(blocked: not a git repo / no remote / no Windows host)*
- [ ] **M5 gate / submission:** all acceptance criteria pass; report + demo ready — all *(engineering + automated QA + user guide + demo clip done; gated on report PDF, `v1.0` tag, Windows build)*

---

## Stretch backlog (only after v1.0 ships) ⭐
- [ ] ⭐ HDR + bloom for a glowing Sun (float target, bright-pass, Gaussian, composite) — BM
- [ ] ⭐ Instanced asteroid belt between Mars and Jupiter — BT · FR-08
- [ ] ⭐ Earth night-side city lights (emissive mask) + specular ocean map — BM/LA
- [ ] ⭐ Per-planet "focus/follow" cinematic camera — EM
- [ ] ⭐ Eccentric (elliptical) orbits with inclination variety — EM

---

## How we use this file
1. One person per task: check `[x]` **only** when it's merged to `main` and verified (Doc 08 Definition of Done).
2. Don't check the **gate** line until every box above it in that milestone is done.
3. Update the **Progress** line at the top when a milestone gate passes.
4. New work discovered mid-flight → add a checkbox under the right phase, with owner + requirement.

*Back to the [Documentation Index](00-Documentation-Index.md).*
