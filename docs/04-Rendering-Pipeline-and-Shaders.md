# 04 · Rendering Pipeline & Shaders

This document specifies the GPU-side design: the OpenGL state machine, every shader program, the
lighting mathematics, and the depth/anti-aliasing setup. It is the technical heart of the rubric.

## 1. Context & global GL state

Requested at window creation (`Window`):

| Setting | Value | Requirement |
|---|---|---|
| OpenGL profile | Core, 4.6 (fallback 3.3) | — |
| MSAA samples | `glfwWindowHint(GLFW_SAMPLES, 4)` | FR-33 |
| Depth bits | 24 | FR-31 |
| sRGB framebuffer | enabled (`GL_FRAMEBUFFER_SRGB`) | gamma-correct output |
| Debug context | enabled in Debug builds (`GL_DEBUG_OUTPUT`) | diagnostics |

Per-frame state set by `Renderer::beginFrame()`:

```cpp
glViewport(0, 0, fbWidth, fbHeight);          // FR-34, tracks resize
glClearColor(0.0f, 0.0f, 0.0f, 1.0f);         // the void
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);  // FR-32
glEnable(GL_DEPTH_TEST);                       // FR-31
glDepthFunc(GL_LESS);                          // FR-31
glEnable(GL_MULTISAMPLE);                       // FR-33
glEnable(GL_CULL_FACE); glCullFace(GL_BACK);   // perf; spheres are closed
```

## 2. Coordinate spaces & matrices (documented from first principles)

We use GLM types but the team must understand each transform. The standard chain:

```
v_clip = P · V · M · v_local
```

- **Model `M`** (`Transform::getModelMatrix`): `M = T · R · S`. Translation to orbital position,
  rotation for axial spin + orbital phase, scale for the body radius. For a child node,
  `M_world = M_parent · M_local` (FR-06).
- **View `V`** (`Camera::GetViewMatrix`): inverse of the camera's world transform. We build it with
  `glm::lookAt(eye, eye + front, up)`. Conceptually it re-expresses the world in camera space.
- **Projection `P`** (`Camera::GetProjectionMatrix`, FR-11):
  `P = glm::perspective(fovY, aspect, zNear, zFar)`. Documented form of the perspective matrix:

```
        ⎡ f/aspect   0      0                         0                      ⎤
P =     ⎢   0        f      0                         0                      ⎥   ,  f = cot(fovY/2)
        ⎢   0        0   (zf+zn)/(zn−zf)   (2·zf·zn)/(zn−zf)                  ⎥
        ⎣   0        0     −1                          0                      ⎦
```

This is what produces perspective foreshortening (distant planets shrink) — the depth-cue the PDF §3.1
calls out. Defaults: `fovY = 45°`, `aspect = fbWidth/fbHeight`, `zNear = 0.1`, `zFar = 10000` (the
scene is large; see Doc 06 §3 on the scaling model and depth precision).

**Normal matrix:** lighting needs normals in world space, corrected for non-uniform scale:
`N = transpose(inverse(mat3(M)))`. Computed on CPU and passed as a uniform to avoid per-fragment cost.

## 3. Shader program inventory

| Program | Vertex | Fragment | Used by | Requirements |
|---|---|---|---|---|
| `planet` | `planet.vert` | `planet.frag` | All 8 planets, the Moon | FR-15…FR-20 |
| `sun` | `sun.vert` | `sun.frag` | The Sun (emissive) | FR-01 |
| `skybox` | `skybox.vert` | `skybox.frag` | Starfield cubemap | FR-05 |
| `orbit` | `orbit.vert` | `orbit.frag` | Orbit rings (transparent lines) | FR-04, FR-35 |
| `ring` | `ring.vert` | `ring.frag` | Saturn's ring (transparent, lit) | FR-07, FR-35 |

All programs share a common vertex layout where applicable:
`location 0 = position (vec3)`, `1 = normal (vec3)`, `2 = texcoord (vec2)`.

## 4. Lighting model — Blinn-Phong (the core)

### 4.1 Inputs (uniforms)

| Uniform | Type | Meaning | PDF method |
|---|---|---|---|
| `lightPos` | vec3 | Sun position (world origin) | `setVec3("lightPos")` |
| `lightColor` | vec3 | Sun RGB color/intensity | `setVec3("lightColor")` |
| `viewPos` | vec3 | Camera world position | `setVec3("viewPos")` |
| `attenuation.constant/linear/quadratic` | float×3 | Distance falloff | `setFloat("constant/…")` |
| `material.diffuse` | sampler2D | Surface texture | `Texture::load` |
| `material.specularStrength` | float | Specular intensity | `Material::apply` |
| `material.shininess` | float | Specular exponent | `Material::apply` |
| `material.ambient` | float | Small night-side floor | `Material::apply` |

### 4.2 Per-fragment computation (`planet.frag`, conceptual)

```glsl
vec3  N        = normalize(fragNormal);
vec3  L        = normalize(lightPos - fragPos);
vec3  Vd       = normalize(viewPos  - fragPos);
vec3  H        = normalize(L + Vd);            // Blinn half-vector

float dist     = length(lightPos - fragPos);
float atten    = 1.0 / (att.constant + att.linear*dist + att.quadratic*dist*dist);  // FR-17

vec3  texColor = texture(material.diffuse, fragUV).rgb;

vec3  ambient  = material.ambient * texColor;                          // night floor (FR-16)
float diff     = max(dot(N, L), 0.0);                                  // FR-15
vec3  diffuse  = diff * texColor * lightColor;
float spec     = pow(max(dot(N, H), 0.0), material.shininess);         // FR-15
vec3  specular = material.specularStrength * spec * lightColor;

vec3  color    = ambient + atten * (diffuse + specular);               // FR-17, FR-20
FragColor      = vec4(color, 1.0);
```

**Day/night terminator (FR-16):** `diff = max(dot(N,L),0)` drives the bright side to full and the far
side to `ambient` only — a crisp, absolute shadow line, exactly the "airless" look the PDF §2.3 wants.

**Specular materials (FR-19):** Earth's oceans / Europa's ice get high `specularStrength` + high
`shininess`; rocky bodies get low values. Values live in `scene.json` (Doc 06).

### 4.3 The Sun (`sun.frag`, emissive — FR-01)

The Sun ignores lighting entirely; it *is* the light. It samples its texture and multiplies by an
emissive boost so it reads as glowing:

```glsl
vec3 base = texture(sunTex, fragUV).rgb;
FragColor = vec4(base * emissiveStrength, 1.0);   // optionally fed to a bloom pass (stretch)
```

A subtle Fresnel rim (`pow(1 - dot(N,V), p)`) may be added for a corona hint. HDR + bloom is the
stretch path (Doc 01 §4.2): render emissive to a float target, bright-pass, separable Gaussian blur,
additive composite.

## 5. Skybox / starfield (FR-05)

A unit cube rendered around the camera, sampling a cubemap with the view direction.

- **Vertex:** strip translation out of the view matrix (`mat4(mat3(view))`) so the box follows the
  camera and never gets closer; output `gl_Position = (P * V_rot * pos).xyww` so `z/w = 1` (max depth).
- **Depth:** draw first with `glDepthFunc(GL_LEQUAL)` and depth-write off, so all later geometry passes
  the depth test in front of it. Restore `GL_LESS` afterward.
- **Asset:** 6 faces (`px,nx,py,ny,pz,nz`) of a high-resolution star/nebula map (Doc 06 §6).

This delivers the parallax-rich, infinite-depth backdrop the PDF §2.3 describes.

## 6. Depth, occlusion & anti-aliasing (PDF §3.4)

| Concern | Mechanism | Requirement |
|---|---|---|
| Hidden-surface removal | Z-buffer: `GL_DEPTH_TEST` + `GL_LESS` | FR-31 |
| Per-frame depth reset | `glClear(GL_DEPTH_BUFFER_BIT)` | FR-32 |
| Planet-behind-Sun occultation | Correct depth values from the perspective `P` | FR-31 (acceptance #3) |
| Edge smoothing | 4× MSAA (`GLFW_SAMPLES`, `GL_MULTISAMPLE`) | FR-33 |
| Resize correctness | `glViewport` on framebuffer-size callback | FR-34 |
| Depth precision at huge `zFar` | Logarithmic-friendly range + reversed-Z optional | NFR (Doc 11 risk R-3) |

> **Depth precision note:** with `zNear=0.1` and `zFar=10000`, naive depth wastes precision near the
> far plane. Mitigations (in priority order): keep `zNear` as large as the close-up view allows; group
> rendering by depth range; optionally adopt **reversed-Z** (`glClipControl(…, GL_ZERO_TO_ONE)`,
> clear depth to 0, `GL_GREATER`). Flagged as risk R-3 in Doc 11.

## 7. Transparency: orbit rings & Saturn's ring (FR-04, FR-07, FR-35)

Drawn in a dedicated pass after opaque geometry:

```cpp
glEnable(GL_BLEND);
glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
glDepthMask(GL_FALSE);            // test against depth, but don't write it
// ... draw orbit rings (thin alpha lines) and Saturn's annulus ...
glDepthMask(GL_TRUE);
glDisable(GL_BLEND);
```

- **Orbit ring** = a line loop / thin triangle strip of `N` segments on the ecliptic (`y=0`), generated
  by `MeshFactory::makeOrbitRing(radius, segments)`. Low alpha (~0.25) for the "faint" look (PDF §2.2).
- **Saturn's ring** = a textured annulus (inner/outer radius) parented to Saturn; uses the `ring`
  program with alpha from the ring texture and a softened diffuse term.

## 8. Render-state summary table (quick reference)

| Pass | Depth test | Depth write | Blend | Cull | Program |
|---|---|---|---|---|---|
| Skybox | LEQUAL | off | off | off | `skybox` |
| Sun | LESS | on | off | back | `sun` |
| Planets / Moon | LESS | on | off | back | `planet` |
| Orbit rings | LESS | off | SRC_ALPHA | off | `orbit` |
| Saturn ring | LESS | off | SRC_ALPHA | off | `ring` |
| ImGui | (managed by ImGui backend) | — | on | — | — |

## 9. Shader management & hot-reload (developer quality-of-life)

- Shaders live as plain `.vert`/`.frag` files under `assets/shaders/` (Doc 07), loaded at runtime.
- `Shader` compiles, links, and **logs full info logs** on failure with the file name and line.
- Debug builds watch shader mtimes and **hot-reload** on change — fast iteration on the lighting look
  without restarting. Release builds load once.

Continue to **[05 · Module Specifications](05-Module-Specifications.md)**.
