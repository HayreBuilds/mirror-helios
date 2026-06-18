# 01 · Vision & Project Charter

## 1. Vision statement

> Helios turns the abstract mathematics of celestial mechanics into something a person can *see, fly
> through, and feel*. It is a real-time, interactive heliocentric solar system in which the Sun is the
> single source of light, the eight planets orbit and spin on a faithful time-based clock, and the
> observer is free to roam the void — watching shadow lines sweep across worlds and planets slip
> behind the Sun.

The simulation exists to bridge **scientific data** and **human perception**: the same goal stated in
the assignment's Project Overview and Project Significance sections, now expressed as an engineering
mandate.

## 2. Problem statement

Static diagrams and tables convey numbers but not *scale and motion*. Learners struggle to internalize
the size of the Sun relative to its planets, the falloff of light across distance, and the clockwork of
orbital periods. Helios addresses this by rendering those relationships in motion, in real time, under a
physically-motivated lighting model.

## 3. Goals & success criteria

| # | Goal | Measurable success criterion |
|---|------|------------------------------|
| G1 | Render a recognizable, correct heliocentric system | Sun + 8 planets + orbit rings + starfield all visible and correctly ordered by distance. |
| G2 | Demonstrate the core CG concepts on the rubric | Perspective projection, per-fragment Blinn-Phong w/ specular, point-light attenuation, Z-buffer occlusion, and deltaTime animation are each visibly working and individually toggleable for the demo. |
| G3 | Be genuinely interactive | Free-fly camera (WASD + mouse), adjustable simulation time-scale, pause, and reset — all at ≥ 60 FPS on a mid-range laptop GPU. |
| G4 | Look premium | High-poly smooth spheres, real planetary textures, soft MSAA edges, glowing Sun, parallax starfield. No visible faceting at the default zoom. |
| G5 | Be data-driven & maintainable | All bodies, radii, distances, and speeds come from `scene.json`; adding a moon is a config edit, not a code change. |
| G6 | Be reproducible | A fresh clone builds with two commands on Linux and Windows. |

A demo that satisfies G1–G4 satisfies the assignment. G5–G6 are what make it *industry-grade*.

## 4. Scope

### 4.1 In scope (v1.0)

- The Sun as an emissive sphere acting as the scene's single point light at the origin.
- The eight planets as textured, lit, high-poly spheres with correct relative ordering.
- Axial rotation (spin) and orbital revolution, both time-based and independently speed-controlled.
- Faint transparent orbit rings on the ecliptic plane.
- A cubemap starfield background (stars / nebulae) with a sense of depth.
- Earth's Moon as the one demonstration of **hierarchical (parent-relative) transforms**.
- Saturn's ring as a textured transparent annulus (showcase element).
- Blinn-Phong lighting with diffuse + specular + distance attenuation; emissive Sun.
- Z-buffer depth testing and MSAA.
- Free-fly camera with keyboard/mouse; an ImGui control panel (time-scale, pause, toggles, camera presets).
- Data-driven scene from `scene.json`.

### 4.2 Stretch goals (only if v1.0 is solid)

- HDR + bloom for a true glowing Sun.
- A simple asteroid-belt particle band (instanced rendering).
- Per-planet "focus / follow" camera mode.
- Normal/specular maps for Earth (city lights on the night side).

### 4.3 Out of scope (explicitly deferred — mirrors the PDF "future work")

- Full N-body gravitational physics (orbits are kinematic, not dynamically integrated).
- Every natural moon, full asteroid/Kuiper populations, comet tails.
- Atmospheric light scattering, volumetric solar flares, relativistic effects.
- VR / networked / multi-user modes.

> Orbits are deliberately **kinematic** (positions computed from time via trig), not gravitationally
> simulated. This matches the assignment's Animation Mechanics section and keeps the project within a
> course timeline. See Doc 06 §4 for the orbital model.

## 5. Stakeholders

| Stakeholder | Interest |
|---|---|
| Instructor (Meseret G.) | Correct demonstration of CG concepts; clean code; clear report. |
| Team (6 members) | Fair work split; learning; a portfolio-quality result. |
| End user (demo audience) | An intuitive, beautiful, responsive exploration of the solar system. |

## 6. Constraints & assumptions

- **Platform:** Desktop (Linux primary, Windows supported). OpenGL 4.6 core profile available.
- **Hardware:** Mid-range discrete or integrated GPU from the last ~6 years; ≥ 8 GB RAM.
- **Timeline:** A single course term (see Doc 09 for the milestone breakdown).
- **Team:** 6 members, mixed experience; the architecture must allow parallel, low-conflict work.
- **Assets:** Planetary textures sourced from public-domain sets (e.g., NASA/Solar System Scope-style maps); see Doc 06 §6 for licensing notes.

## 7. Guiding principles

1. **Concepts visible, not hidden.** Where the rubric grades a concept, we implement and expose it ourselves.
2. **Data over code.** The look of the system lives in `scene.json`, not in `if`-statements.
3. **One source of light, one source of truth.** The Sun is the only light; `scene.json` is the only scene definition.
4. **Readable beats clever.** Six people maintain this; clarity wins.
5. **Always runnable.** `main` always builds and shows *something*; features land behind toggles.

Continue to **[02 · Software Requirements Specification](02-Software-Requirements-Specification.md)**.
