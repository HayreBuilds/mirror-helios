# 06 · Data Model & Scene Configuration

This document defines the numbers behind the simulation and the schema of `scene.json`, the single
source of truth for content (FR-36).

## 1. The scaling problem

Real solar-system values are unusable directly: the Sun's radius is ~109× Earth's, and Neptune is
~30 AU out. Rendering true-to-scale would make planets sub-pixel dots separated by empty screens. We
therefore use a **deliberate, documented non-linear scaling** — honest about the trade-off, which the
PDF itself acknowledges ("shows precise distances… through human perspective").

Three independent scales:

| Quantity | Real range | Render strategy |
|---|---|---|
| **Body radius** | Sun 696,000 km → Mercury 2,440 km | Compress with a power curve so planets stay visible without dwarfing each other; Sun scaled *down* relative to true ratio. |
| **Orbit radius** | 0.39 AU → 30 AU | Map to scene units on a gentle curve so outer planets are reachable but ordering is preserved (FR-03). |
| **Time** | 88 days → 165 years (orbital periods) | Map periods to angular speeds, then multiply by user `timeScale` (FR-22, FR-25). |

> **Design stance:** scientific *ordering and relative character* are preserved; absolute ratios are
> intentionally compressed. This is stated openly in the report and in the ImGui "About" box so the
> demo is not misleading.

## 2. Planetary reference data (real values, for derivation)

Used to *derive* render parameters; not consumed directly at runtime.

| Body | Equatorial radius (km) | Mean orbit (AU) | Orbital period (yr) | Sidereal rotation (days) | Axial tilt (°) |
|---|---|---|---|---|---|
| Sun | 696,000 | — | — | ~25.4 | 7.25 |
| Mercury | 2,440 | 0.387 | 0.241 | 58.6 | 0.03 |
| Venus | 6,052 | 0.723 | 0.615 | −243 (retrograde) | 177.4 |
| Earth | 6,371 | 1.000 | 1.000 | 0.997 | 23.44 |
| └ Moon | 1,737 | 0.00257 (from Earth) | 0.0748 | 27.3 | 6.68 |
| Mars | 3,390 | 1.524 | 1.881 | 1.026 | 25.19 |
| Jupiter | 69,911 | 5.203 | 11.86 | 0.414 | 3.13 |
| Saturn | 58,232 | 9.537 | 29.45 | 0.444 | 26.73 |
| Uranus | 25,362 | 19.19 | 84.02 | −0.718 (retrograde) | 97.77 |
| Neptune | 24,622 | 30.07 | 164.8 | 0.671 | 28.32 |

*Sources: NASA planetary fact sheets. Retrograde rotations (Venus, Uranus) are represented by a
negative `spinSpeed` so the demo shows them correctly.*

## 3. Render-scale model (the formulas)

Let render units be arbitrary "scene units" (su). Suggested mappings (tunable in `scene.json`):

- **Radius:** `R_render = k_r * (R_km / R_earth_km) ^ 0.4`, with `R_earth_render = 1.0 su`, `k_r ≈ 1.0`.
  The Sun is then *capped* (e.g. `R_render ≈ 12 su`) so it dominates without filling the screen
  (PDF §2.1) — its true ratio would be ~109 su.
- **Orbit radius:** `D_render = k_d * (D_AU) ^ 0.8`, with `k_d ≈ 30`. Mercury ≈ 14 su, Neptune ≈ 460 su.
  Keeps ordering (FR-03) while staying flyable.
- **Orbital speed:** `omega = (2π / period_years) * baseAngularRate * timeScale`. With
  `baseAngularRate ≈ 0.2 rad/s` at `timeScale=1`, Earth completes a visible orbit in a few seconds;
  inner planets clearly faster than outer (Kepler-like feel) (FR-22).
- **Spin speed:** `spin = (2π / rotation_days) * baseSpinRate`. Sign carries retrograde.
- **Camera far plane:** must exceed the outermost orbit + margin; with Neptune ≈ 460 su, `zFar=10000`
  is comfortable (see Doc 04 §6 depth-precision note).

These constants (`k_r`, `k_d`, caps, base rates) all live in `scene.json → meta` so the look is tunable
without recompiling.

## 4. Orbital motion model (kinematic, not gravitational)

Per planet, per update (`CelestialBody::update`, FR-22):

```
orbitAngle += orbit.orbitalSpeed * simDt
localPos    = ( D_render * cos(orbitAngle),
                D_render * sin(orbitAngle) * sin(inclination),
                D_render * sin(orbitAngle) * cos(inclination) )
spinAngle  += spin.spinSpeed * simDt
local = T(localPos) · R_y(spinAngle) · R(axialTilt) · S(R_render)
world = parentWorld · local            // Moon: parent = Earth (FR-06)
```

Optional eccentricity (stretch): replace the circle with an ellipse
`x = a(cos E − e)`, `z = b sin E`. v1 uses near-circular orbits with slight inclination for visual depth.

## 5. `scene.json` schema (FR-36)

Authoritative schema. Loaded by `SceneLoader::Load`. All distances/sizes are in **scene units** unless a
field name says otherwise; the loader can also accept real units + the §3 formulas via `"derive": true`.

```jsonc
{
  "meta": {
    "name": "Helios Solar System v1",
    "scale": { "radiusK": 1.0, "radiusExp": 0.4, "sunRadiusCap": 12.0,
               "orbitK": 30.0, "orbitExp": 0.8,
               "baseAngularRate": 0.2, "baseSpinRate": 0.05 },
    "background": {
      "cubemap": ["skybox/px.png","skybox/nx.png","skybox/py.png",
                  "skybox/ny.png","skybox/pz.png","skybox/nz.png"]
    }
  },

  "camera": {
    "position": [0, 40, 120], "yaw": -90, "pitch": -15,
    "fovY": 45, "near": 0.1, "far": 10000, "speed": 30,
    "presets": {
      "topdown":  { "position": [0, 500, 0],  "pitch": -89 },
      "ecliptic": { "position": [0, 20, 220],  "pitch": -5 },
      "earth":    { "follow": "Earth", "distance": 6 }
    }
  },

  "light": {
    "position": [0, 0, 0],
    "color": [1.0, 0.96, 0.88],
    "attenuation": { "constant": 1.0, "linear": 0.0007, "quadratic": 0.0000009 }
  },

  "bodies": [
    {
      "name": "Sun",
      "emissive": true,
      "radiusKm": 696000, "deriveRadius": true,
      "texture": "textures/sun.jpg",
      "material": { "emissiveStrength": 1.6 },
      "spin": { "rotationDays": 25.4, "axisTiltDeg": 7.25 }
    },
    {
      "name": "Earth",
      "radiusKm": 6371, "orbitAU": 1.0, "periodYears": 1.0,
      "deriveRadius": true, "deriveOrbit": true,
      "inclinationDeg": 0.0, "phaseDeg": 0,
      "texture": "textures/earth_day.jpg",
      "material": { "specularStrength": 0.6, "shininess": 64, "ambient": 0.03 },
      "spin": { "rotationDays": 0.997, "axisTiltDeg": 23.44 },
      "children": [
        {
          "name": "Moon",
          "radiusKm": 1737, "orbitFromParentSu": 4.0, "periodYears": 0.0748,
          "deriveRadius": true,
          "texture": "textures/moon.jpg",
          "material": { "specularStrength": 0.05, "shininess": 8 },
          "spin": { "rotationDays": 27.3, "axisTiltDeg": 6.68 }
        }
      ]
    },
    {
      "name": "Saturn",
      "radiusKm": 58232, "orbitAU": 9.537, "periodYears": 29.45,
      "deriveRadius": true, "deriveOrbit": true,
      "texture": "textures/saturn.jpg",
      "material": { "specularStrength": 0.2, "shininess": 24 },
      "spin": { "rotationDays": 0.444, "axisTiltDeg": 26.73 },
      "ring": { "innerSu": 1.4, "outerSu": 2.6, "texture": "textures/saturn_ring.png" }
    }
    /* … Mercury, Venus, Mars, Jupiter, Uranus, Neptune follow the same shape … */
  ]
}
```

### 5.1 Field reference

| Field | Type | Required | Notes |
|---|---|---|---|
| `meta.scale.*` | number | yes | §3 constants; tune the whole look here. |
| `meta.background.cubemap` | string[6] | yes | Skybox faces order: px,nx,py,ny,pz,nz (FR-05). |
| `camera.*` | mixed | yes | Initial camera + presets (FR-30). |
| `light.position/color` | number[] | yes | Single point light = Sun (FR-14, FR-20). |
| `light.attenuation` | object | yes | constant/linear/quadratic (FR-17). |
| `bodies[].name` | string | yes | Unique; used in UI + follow camera. |
| `bodies[].emissive` | bool | no | Sun only (FR-01). |
| `bodies[].radiusKm` / `orbitAU` / `periodYears` | number | yes* | Real values; converted via §3 when `derive*` true. |
| `bodies[].orbitFromParentSu` | number | no | For moons (direct scene-unit orbit). |
| `bodies[].inclinationDeg` / `phaseDeg` | number | no | Orbital plane tilt + start offset. |
| `bodies[].texture` | string | yes | Surface map (FR-13). |
| `bodies[].material.*` | mixed | no | specularStrength/shininess/ambient/emissiveStrength (FR-19). |
| `bodies[].spin.*` | mixed | yes | rotationDays (sign=direction), axisTiltDeg (FR-23). |
| `bodies[].ring` | object | no | Saturn ring annulus (FR-07). |
| `bodies[].children[]` | body[] | no | Hierarchical (Moon under Earth) (FR-06). |

### 5.2 Validation rules (FR-37)

The loader MUST:
- Reject duplicate body names; reject a body with neither `orbitAU` nor `orbitFromParentSu` (unless Sun).
- Warn and fall back to a magenta "missing" texture if a texture path is absent (so the scene still renders).
- Clamp `timeScale`, `fovY`, near/far to sane ranges.
- Log the parsed body tree at startup for verification.

## 6. Asset manifest & licensing

| Asset type | Source | License posture |
|---|---|---|
| Planet/sun surface maps (2K) | Public-domain NASA imagery / Solar System Scope texture set | Free for educational use; attribute in `CREDITS.md`. |
| Starfield cubemap | Public-domain / CC0 space HDRI converted to cubemap | Attribute source. |
| Saturn ring texture | CC0 ring map | Attribute. |
| Fonts (ImGui) | Default ImGui font / an OFL font | OFL. |

All assets live under `assets/` (Doc 07) and are listed in `assets/CREDITS.md` with source URLs and
licenses. **No copyrighted game/film assets.** Target 2K textures by default (NFR-06); a 1K set is kept
for low-memory machines.

Continue to **[07 · Project Structure & Build System](07-Project-Structure-and-Build-System.md)**.
