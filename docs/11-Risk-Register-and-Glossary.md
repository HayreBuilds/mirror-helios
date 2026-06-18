# 11 · Risk Register & Glossary

## 1. Risk register

Likelihood (L) and Impact (I) are Low/Med/High. Risks are ordered by exposure.

| ID | Risk | L | I | Mitigation | Owner |
|---|---|---|---|---|---|
| **R-1** | **Scale dilemma** — true scales make planets invisible; arbitrary scales look fake or break depth. | High | High | Documented non-linear scaling model (Doc 06 §3) with all constants in `scene.json`; tune live; state the trade-off in the report/UI. | Lidiya / Euel |
| **R-2** | **Toolchain friction** — GLFW/GLAD/Assimp/vcpkg setup differs across 6 machines (Linux/Windows). | High | Med | Two acquisition paths (vcpkg *and* FetchContent); pinned versions; a written setup guide (Doc 07 §4); CI build on both OSes. | Hayredin |
| **R-3** | **Depth precision / z-fighting** at large `zFar` (planets behind Sun flicker; ring z-fights surface). | Med | High | Keep `zNear` as large as close-ups allow; reversed-Z option (Doc 04 §6); render rings with depth-write off; verify in RenderDoc. | Hayredin / Bemnet |
| **R-4** | **Lighting looks flat/wrong** — normals incorrect, terminator harsh, specular missing. | Med | Med | Unit-test the normal matrix; shader hot-reload for fast iteration; reference images; isolate in M2 before adding motion. | Bethelhem |
| **R-5** | **Performance below 60 FPS** with high-poly spheres + 2K textures on weak GPUs. | Med | Med | Performance budget + escape hatches (Doc 10 §5): lower subdivision, mipmaps, `--low` assets, instancing, culling. | Firdows / Hayredin |
| **R-6** | **Merge conflicts / integration drag** with 6 people on a shared codebase. | Med | Med | Module ownership split (Doc 09); small PRs; shared-file etiquette; integration owner keeps `main` green. | Hayredin |
| **R-7** | **Asset licensing** — using non-free textures by accident. | Low | High | Public-domain/CC0 only; every asset logged in `CREDITS.md` with source + license (Doc 06 §6). | Lidiya |
| **R-8** | **Scope creep** — chasing moons/asteroids/PBR before the core works. | Med | Med | Strict in-scope/out-of-scope (Doc 01 §4); stretch goals gated behind a solid M5; rubric checklist drives priority. | Hayredin (lead) |
| **R-9** | **Transparency artifacts** — orbit rings / Saturn ring blend incorrectly (order, sorting). | Med | Low | Opaque-before-transparent pass; depth-test on / depth-write off; documented render-state table (Doc 04 §8). | Firdows |
| **R-10** | **Time/uneven contribution** across a 6-person student team. | Med | Med | Clear per-member ownership + per-phase tasks (Doc 09 §3); async standups; reviewable PRs make contribution visible. | All |

## 2. Assumptions to re-validate

- Target machines actually expose OpenGL 4.6 core (fallback path to 3.3 kept ready).
- Public-domain 2K texture sets are obtainable for all 8 planets + Sun + a starfield cubemap.
- The term timeline accommodates 6 milestones; if compressed, M4 stretch items drop first.

## 3. Glossary

| Term | Meaning |
|---|---|
| **Attenuation** | Reduction of light intensity with distance; here `1/(c + l·d + q·d²)` (FR-17). |
| **Blinn-Phong** | A per-fragment lighting model using a *half-vector* between light and view for the specular term; cheaper, smoother than classic Phong. |
| **Cubemap** | A texture of 6 square faces forming a box; sampled by direction — used for the skybox (FR-05). |
| **deltaTime (`dt`)** | Seconds elapsed since the previous frame; multiplying motion by it makes speed frame-rate independent (FR-21). |
| **Ecliptic** | The plane of the planets' orbits; our orbit rings lie near `y=0`. |
| **EBO / VBO / VAO** | OpenGL buffer objects: element (index) buffer, vertex buffer, and the vertex-array binding that ties attributes together. |
| **Emissive** | A surface that emits its own light regardless of scene lighting — the Sun (FR-01). |
| **Field of view (FOV)** | The angular extent the camera sees; smaller = zoomed in (FR-28). |
| **GLAD** | A loader that fetches modern OpenGL function pointers at runtime. |
| **GLFW** | Cross-platform library for windows, GL contexts, and input. |
| **GLM** | OpenGL Mathematics — a header-only C++ vector/matrix library mirroring GLSL types. |
| **GLSL** | OpenGL Shading Language; the code that runs on the GPU (our `.vert`/`.frag` files). |
| **Heliocentric** | Sun-centered model of the solar system — the project's premise. |
| **Hierarchical transform** | A child's world matrix = parent's world × child's local; lets the Moon follow Earth (FR-06). |
| **Kinematic orbit** | Position computed directly from time via trig, not from integrating gravity (Doc 06 §4). |
| **Model / View / Projection (MVP)** | The three matrices transforming a vertex from object space to clip space (Doc 04 §2). |
| **MSAA** | Multi-Sample Anti-Aliasing; smooths edges by sampling coverage multiple times per pixel (FR-33). |
| **Normal matrix** | `transpose(inverse(mat3(model)))`; transforms normals correctly under non-uniform scale. |
| **Perspective projection** | Projection where distant objects shrink, giving depth (FR-11). |
| **Point light** | A light emitting equally in all directions from a position, with attenuation — the Sun (FR-14). |
| **Skybox** | A large box/cubemap drawn around the camera to represent the distant background (FR-05). |
| **Specular highlight** | The bright reflective spot on a glossy surface; depends on view direction (FR-18). |
| **Terminator** | The day/night boundary line on a lit sphere (FR-16). |
| **UV sphere** | A sphere meshed by latitude (stacks) and longitude (sectors) with matching UV coords (FR-09). |
| **Z-buffer / depth test** | Per-pixel depth comparison that hides farther surfaces behind nearer ones (FR-31). |
| **z-fighting** | Flickering where two surfaces have nearly equal depth and the buffer can't decide which is in front (R-3). |

---

*End of blueprint. Return to the [Documentation Index](00-Documentation-Index.md) or the
[README](../README.md). On instructor/team sign-off (Doc 00 §Sign-off), implementation begins at
milestone **M0** (Doc 09).*
