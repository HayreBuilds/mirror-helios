# 10 · Testing & Quality Assurance

A graphics app is mostly verified by **looking at it**, but the deterministic parts (math, parsing,
state) are unit-tested, and the visual parts have a disciplined manual checklist. This document defines
both, plus the performance budget.

## 1. Test strategy overview

| Layer | What | How |
|---|---|---|
| Unit | Pure logic: transforms, projection, orbital math, JSON parsing. | Catch2 tests in `tests/`, run in CI. |
| Smoke | App launches, renders one frame headless, exits 0. | Offscreen/EGL or hidden-window one-frame run in CI. |
| Visual / manual | Lighting, occlusion, animation, UI. | The acceptance checklist (§4), run before each milestone demo. |
| Performance | FPS, frame-time, memory. | In-app diagnostics + `--vsync 0` benchmark runs. |

## 2. Unit tests (deterministic — CI-gated)

| Test | Asserts | Guards |
|---|---|---|
| `transform_trs` | `getModelMatrix()` for known TRS equals a hand-computed matrix. | FR-12 |
| `transform_hierarchy` | `world = parent * local`; Moon placed relative to Earth resolves to expected world pos. | FR-06 |
| `projection_matrix` | `GetProjectionMatrix` matches `glm::perspective` and maps a known point to expected clip coords. | FR-11 |
| `normal_matrix` | `transpose(inverse(mat3(M)))` keeps normals unit after non-uniform scale. | FR-15 |
| `orbit_step` | After `dt`, `orbitAngle` and computed position advance by the expected amount; speed ∝ config. | FR-22 |
| `time_scale` | `TimeController::apply` yields `0` when paused, scales otherwise; `reset` zeroes angles. | FR-21, FR-25 |
| `scene_load_valid` | A known-good `scene.json` produces the expected body tree, counts, and parent links. | FR-26, FR-36 |
| `scene_load_invalid` | Duplicate names / missing orbit → clear error; missing texture → placeholder, no crash. | FR-37 |
| `attenuation` | Attenuation factor decreases monotonically with distance for given constants. | FR-17 |

> These run without a GL context (math/parse are pure), so CI needs no GPU.

## 3. Smoke test (CI)

`tests/smoke/` launches the app with a hidden window (or EGL offscreen), renders **one** frame against
a minimal scene, checks `glGetError()` is clean and the program exits 0. Catches build-but-crash
regressions (shader compile failures, missing assets) without a human.

## 4. Manual acceptance checklist (per-milestone demo gate)

Run top to bottom; every box must be ticked before a milestone is "done."

### Rendering & geometry
- [ ] Sun renders at center, clearly glowing (emissive), not shaded dark on any side. *(FR-01)*
- [ ] All 8 planets visible, each with a distinct texture and plausible relative size. *(FR-02)*
- [ ] Planets are correctly ordered by distance; none overlaps wrongly. *(FR-03)*
- [ ] Spheres look smooth (no obvious faceting) at default zoom. *(FR-09, G4)*
- [ ] Faint orbit rings visible on the ecliptic. *(FR-04)*
- [ ] Starfield surrounds the scene and stays "infinitely far" as you move. *(FR-05)*

### Lighting
- [ ] Each planet has a bright day side and a dark night side with a crisp terminator. *(FR-15, FR-16)*
- [ ] A specular highlight appears on shiny bodies and **moves as the camera moves**. *(FR-18)*
- [ ] Outer planets are visibly dimmer than inner ones (attenuation). *(FR-17)*

### Depth & occlusion
- [ ] Fly so a planet passes **behind the Sun** — it is correctly hidden, then reappears. *(FR-31)*
- [ ] No z-fighting/flicker on planet surfaces or rings. *(FR-31, R-3)*
- [ ] Edges are smooth (MSAA on) vs. jagged when toggled off. *(FR-33)*

### Animation & interaction
- [ ] Planets orbit and spin continuously and smoothly. *(FR-22, FR-23)*
- [ ] Increasing time-scale speeds **all** orbits together; pause freezes; reset restores start. *(FR-21, FR-25)*
- [ ] Motion speed is unchanged whether FPS is 60 or 144 (frame-rate independent). *(FR-21)*
- [ ] Moon orbits Earth and travels around the Sun *with* Earth. *(FR-06)*
- [ ] WASD/QE + mouse fly the camera; scroll zooms; presets jump to top-down/ecliptic/Earth. *(FR-27, FR-28, FR-30)*

### UI & robustness
- [ ] ImGui panel controls time-scale, pause/reset, and each render toggle. *(FR-29, G2)*
- [ ] Resizing/maximizing/minimizing the window never crashes; aspect stays correct. *(FR-34, NFR-08)*
- [ ] Editing a radius in `scene.json` and relaunching changes the orbit — no rebuild. *(FR-36)*
- [ ] Removing an optional texture shows a placeholder, not a crash. *(FR-37)*

## 5. Performance budget (NFR-01…NFR-06)

| Metric | Budget | How measured |
|---|---|---|
| Frame rate @ 1080p, full scene | ≥ 60 FPS | in-app counter, `--vsync 0` |
| 99th-pct frame time | ≤ 25 ms | frame-time histogram in ImGui |
| Startup to first frame | ≤ 3 s | timestamped log |
| Peak GPU memory | ≤ 1 GB (2K textures) | GPU tooling (nvidia-smi / RenderDoc) |
| Draw calls / frame | ≤ ~30 (bodies + rings + skybox + UI) | RenderDoc capture |

**If over budget:** lower sphere subdivision; mipmap + compress textures; instance the orbit rings;
use the `--low` 1K asset set; cull off-screen bodies.

## 6. Tooling

- **RenderDoc** — frame capture to inspect draw calls, depth buffer, and the occlusion/transparency
  passes. The fastest way to debug "why is this planet drawn over the Sun?"
- **GL debug output** — `GL_DEBUG_OUTPUT` callback wired into `Log` (Debug builds) surfaces GL errors
  with source/severity immediately.
- **Sanitizers** — `-fsanitize=address,undefined` on Linux Debug builds to catch memory/UB early.
- **clang-format / -Wall -Wextra** in CI (Doc 08) — style and warning gate.

## 7. Bug triage

| Severity | Definition | Action |
|---|---|---|
| S1 Blocker | Crash, won't build, or a MUST requirement broken. | Fix before any new feature; blocks the milestone. |
| S2 Major | Visible wrong behavior, SHOULD requirement broken. | Fix within the milestone. |
| S3 Minor | Cosmetic / edge case. | Backlog; fix in M5 polish if time allows. |

Continue to **[11 · Risk Register & Glossary](11-Risk-Register-and-Glossary.md)**.
