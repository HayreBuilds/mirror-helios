# 09 · Milestones & Team Allocation

## 1. Phased roadmap

Six milestones, each ending in a runnable build. Durations are relative "phases" — map them onto your
term calendar. The golden rule: **`main` always renders something.**

| Phase | Theme | Exit criterion (demoable) | Key requirements |
|---|---|---|---|
| **M0** | Foundation | Window opens, GL 4.6 context, black screen clears each frame, ImGui "hello" panel, FPS counter. | Window, Clock, Input, Renderer skeleton, FR-32/34 |
| **M1** | First light | One textured **UV-sphere** (Earth) rendered with a perspective camera you can fly around. | FR-09, FR-11, FR-12, FR-13, FR-27, FR-31 |
| **M2** | Lighting | Blinn-Phong with the Sun as a point light; visible day/night terminator + specular; emissive Sun. | FR-01, FR-14…FR-20 |
| **M3** | Motion & system | All 8 planets from `scene.json`, orbiting + spinning on `deltaTime`; time-scale/pause/reset; orbit rings. | FR-02…FR-04, FR-21…FR-26, FR-36 |
| **M4** | Atmosphere & polish | Skybox starfield, Moon (hierarchy), Saturn ring, MSAA, transparency, camera presets, full UI toggles. | FR-05, FR-06, FR-07, FR-30, FR-33, FR-35, G2/G4 |
| **M5** | Hardening & report | Performance pass (≥60 FPS), bug-fix, QA checklist green, written report + demo recording. | NFR-01…NFR-10, Doc 10 |

**Stretch (only after M5 is solid):** HDR/bloom Sun, instanced asteroid belt, Earth night-lights map.

## 2. Critical path & dependencies

```
M0 ──▶ M1 ──▶ M2 ──▶ M3 ──▶ M4 ──▶ M5
        │       │       │
   (Mesh+Camera │       │
    unblock     │       └─ SceneLoader unblocks data-driven content
    everything) └─ Shader/Material unblock all later visuals
```

- **M1 is the unblocker:** `Mesh`, `MeshFactory::makeUVSphere`, `Camera`, and `Shader` must land first;
  everyone else builds on them. Front-load these.
- `SceneLoader` (M3) lets the assets/data members work without touching engine code afterward.
- Skybox, rings, and UI (M4) are largely independent and can proceed in parallel once M2 lands.

## 3. Team allocation (6 members)

Ownership is **primary**, not exclusive — every feature is reviewed by someone else, and pairing is
encouraged on the M1 foundation.

| Member | ID | Primary ownership | Modules (Doc 05) | Requirements |
|---|---|---|---|---|
| **Hayredin Mohammed** | UGR/2361/16 | **Engine core & architecture (lead)** — frame loop, renderer, build, integration; reviews architecture PRs. | `Application`, `Renderer`, `Window`, `Clock`, CMake | FR-31/32/34, NFR-04, G2 |
| **Bemnet Tesfaye Gudissa** | UGR/3266/16 | **Geometry & meshes** — UV sphere, ring/annulus/skybox geometry, OBJ import. | `Mesh`, `MeshFactory`, `OBJLoader` | FR-04, FR-05, FR-07, FR-09, FR-10 |
| **Bethelhem Melaku Gebreyes** | UGR/9068/16 | **Lighting & shading** — all GLSL programs, Blinn-Phong, attenuation, emissive Sun, materials. | `Shader`, `Material`, `assets/shaders/*` | FR-01, FR-14…FR-20 |
| **Euel Mekonnen Lemma** | UGR/5972/16 | **Camera, input & animation** — free-fly camera, presets, time controller, orbital/spin update. | `Camera`, `Input`, `TimeController`, `CelestialBody::update` | FR-21…FR-28, FR-30 |
| **Lidiya Aramde** | UGR/7616/16 | **Scene data, textures & assets** — `scene.json`, loader, texture/cubemap pipeline, asset sourcing & credits. | `SceneLoader`, `Texture`, `Cubemap`, `scene.json`, `assets/` | FR-13, FR-26, FR-36, FR-37 |
| **Firdows Rahmeto Juhar** | UGR/5457/16 | **UI, skybox & QA** — ImGui panel, skybox pass, transparency, test suite, QA checklist, demo capture. | `UiPanel`, skybox rendering, `tests/` | FR-05, FR-29, FR-35, Doc 10 |

### Per-phase focus by member

| | M0 | M1 | M2 | M3 | M4 | M5 |
|---|---|---|---|---|---|---|
| Hayredin (core) | **lead** loop/renderer | integrate Mesh+Camera | wire lighting uniforms | scene update loop | render passes order | perf + integration |
| Bemnet (geometry) | — | **UV sphere** | normals correctness | orbit ring mesh | skybox cube, Saturn annulus | mesh LOD/perf |
| Bethelhem (shading) | — | basic textured shader | **Blinn-Phong + Sun** | per-material params | ring/skybox shaders | shader polish |
| Euel (camera/anim) | input plumbing | **free-fly camera** | viewPos for specular | **orbit/spin + time-scale** | camera presets | feel tuning |
| Lidiya (data/assets) | asset folders | first texture (Earth) | material data | **`scene.json` + loader** | full 8-planet data, ring/cubemap assets | data validation |
| Firdows (UI/QA) | **ImGui hello** | FPS/diag panel | lighting toggles | time controls UI | **skybox + transparency**, presets UI | **QA + demo + report** |

## 4. Working agreements

- **Daily-ish async standup** (chat): what I did / will do / blockers.
- **Integration owner:** Hayredin keeps `main` green and merges architecture-affecting PRs.
- **Shared-file etiquette:** `scene.json`, `Application.cpp`, top `CMakeLists.txt` change via small,
  announced PRs to avoid conflicts (Doc 08 §3).
- **Demo rehearsal** before submission: run the full acceptance script (Doc 02 §3) end to end.

## 5. Deliverables checklist (submission)

- [ ] Source repo builds on Linux + Windows (Doc 07).
- [ ] Running binary passing all acceptance criteria (Doc 02 §3).
- [ ] `scene.json` with all 8 planets + Moon + Saturn ring.
- [ ] Written project report (the assignment PDF, updated to reflect the final build).
- [ ] Short demo recording showing each rubric concept via the UI toggles.
- [ ] `CREDITS.md` with asset attributions.

Continue to **[10 · Testing & Quality Assurance](10-Testing-and-Quality-Assurance.md)**.
