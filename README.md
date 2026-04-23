# Helios — Real-Time Solar System Simulation

> A high-fidelity, real-time 3D simulation of the heliocentric solar system, built in modern
> **C++17 / OpenGL 4.6** with physically-motivated lighting, time-based orbital mechanics, and
> an interactive free-fly camera.

**Course:** Computer Graphics · **Institution:** Addis Ababa University
**Instructor:** Meseret G.

---

## Demo

![Helios demo — solar system, Earth & Moon, Saturn's ring, and the control panel](docs/demo/helios-demo.gif)

▶️ **Full-quality clip:** [`docs/demo/helios-demo.mp4`](docs/demo/helios-demo.mp4) (24 s, 720p). The tour is
rendered offline and reproducible — regenerate it any time with:

```bash
./build/helios --demo --record /tmp/demo --frames 720 --width 1280 --height 720
ffmpeg -framerate 30 -i /tmp/demo/frame_%05d.ppm -c:v libx264 -pix_fmt yuv420p -crf 20 docs/demo/helios-demo.mp4
```

---

## 1. What this is

Helios renders the Sun and the eight planets as textured, high-polygon spheres orbiting a single
point-light star, against a high-resolution starfield skybox. It demonstrates the full classical
real-time rendering pipeline taught in a Computer Graphics course:

- Perspective projection and view transforms (GLM, but matrices derived and documented from first principles)
- Per-fragment **Blinn-Phong** lighting with distance attenuation and specular highlights
- Emissive shading for the Sun
- **Z-buffer** depth testing for correct occlusion (planet transit / occultation behind the Sun)
- Time-based (`deltaTime`) animation of orbital revolution and axial rotation
- Cubemap skybox, transparent orbit rings, and MSAA anti-aliasing
- A data-driven scene loaded from an external JSON configuration

This repository currently contains the **engineering blueprint only** — the complete requirements
and technical design that must be reviewed and approved *before* any code is written. No source
code exists yet by design.

## 2. Technology stack (locked)

| Concern             | Choice                                  | Why |
|---------------------|-----------------------------------------|-----|
| Language            | C++17                                   | Matches the assignment's proposed C++ methodology; manual control of the GL pipeline. |
| Graphics API        | OpenGL 4.6 Core Profile                 | Demonstrates the exact low-level concepts on the rubric (shaders, depth test, attenuation). |
| Windowing / input   | GLFW 3.4                                | Cross-platform window, context, and keyboard/mouse events. |
| GL function loader  | GLAD 2 (core 4.6)                       | Loads modern GL entry points. |
| Math                | GLM 1.0                                 | Vectors/matrices; we still document the math by hand (balanced rubric). |
| Model import        | Assimp 5                               | Optional high-fidelity OBJ/GLTF assets (`OBJLoader::Load`). |
| Image / texture     | stb_image                               | Loads planetary surface textures and cubemap faces. |
| GUI / debug         | Dear ImGui 1.90 (docking)               | Runtime controls: time-scale, camera, toggles. |
| Build               | CMake ≥ 3.20 + vcpkg (or FetchContent)  | Reproducible cross-platform builds. |
| Config / data       | nlohmann/json                           | Data-driven `scene.json` (`SceneLoader::Load`). |

> Rubric posture: **Balanced.** Core CG concepts (projection, GLSL Phong/specular, attenuation,
> Z-buffer, deltaTime loop) are hand-written and documented; mature libraries are used only for
> plumbing (window, math types, image decode, model parse).

## 3. Documentation map

Read in order. Each document is self-contained and cross-linked.

| # | Document | Purpose |
|---|----------|---------|
| 00 | [Documentation Index](docs/00-Documentation-Index.md) | Reading guide, conventions, status. |
| 01 | [Vision & Project Charter](docs/01-Vision-and-Project-Charter.md) | Why we build it, scope, success criteria. |
| 02 | [Software Requirements Specification](docs/02-Software-Requirements-Specification.md) | Functional & non-functional requirements (FR/NFR) traced to the assignment. |
| 03 | [System Architecture](docs/03-System-Architecture.md) | Layers, components, data flow, the frame loop. |
| 04 | [Rendering Pipeline & Shaders](docs/04-Rendering-Pipeline-and-Shaders.md) | GL pipeline, GLSL programs, lighting math, depth/MSAA. |
| 05 | [Module Specifications](docs/05-Module-Specifications.md) | Class-by-class API specs (maps to the PDF method tables). |
| 06 | [Data Model & Scene Configuration](docs/06-Data-Model-and-Scene-Configuration.md) | Planetary data, scaling model, `scene.json` schema. |
| 07 | [Project Structure & Build System](docs/07-Project-Structure-and-Build-System.md) | Folder layout, CMake, dependencies, platform setup. |
| 08 | [Coding Standards & Git Workflow](docs/08-Coding-Standards-and-Git-Workflow.md) | Style, reviews, branching, commits. |
| 09 | [Milestones & Team Allocation](docs/09-Milestones-and-Team-Allocation.md) | Phased roadmap, the 6-person work split. |
| 10 | [Testing & Quality Assurance](docs/10-Testing-and-Quality-Assurance.md) | Test strategy, acceptance checklist, performance budgets. |
| 11 | [Risk Register & Glossary](docs/11-Risk-Register-and-Glossary.md) | Risks/mitigations, terminology. |
| 12 | [Project Task Checklist](docs/12-Project-Task-Checklist.md) | **Living to-do list** — M0→submission; we tick boxes as we build. |

## 4. Status

| Phase | State |
|-------|-------|
| Blueprint / documentation | **In review** (this deliverable) |
| Implementation | Not started — blocked on blueprint sign-off |

## 5. Team

| Name | ID | Primary area (see Doc 09) |
|------|----|--------|
| Bethelhem Melaku Gebreyes | UGR/9068/16 | Lighting & shading |
| Bemnet Tesfaye Gudissa | UGR/3266/16 | Geometry & mesh generation |
| Hayredin Mohammed | UGR/2361/16 | Engine core & architecture (lead) |
| Euel Mekonnen Lemma | UGR/5972/16 | Camera, input & animation |
| Lidiya Aramde | UGR/7616/16 | Scene data, textures & assets |
| Firdows Rahmeto Juhar | UGR/5457/16 | UI, skybox & QA |

*Roles are primary ownership, not exclusive; all members review across areas.*

---

*Helios blueprint — prepared as the pre-implementation engineering baseline. See
[docs/00-Documentation-Index.md](docs/00-Documentation-Index.md) to begin.*
