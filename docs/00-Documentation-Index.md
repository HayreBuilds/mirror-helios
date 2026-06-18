# 00 · Documentation Index

This is the entry point for the **Helios** engineering blueprint. The blueprint is the complete,
reviewed specification that must be approved before implementation begins.

## Reading order

1. **[01 · Vision & Project Charter](01-Vision-and-Project-Charter.md)** — the *why* and the boundaries.
2. **[02 · Software Requirements Specification](02-Software-Requirements-Specification.md)** — the *what*, as numbered, testable requirements.
3. **[03 · System Architecture](03-System-Architecture.md)** — the *how*, at the structural level.
4. **[04 · Rendering Pipeline & Shaders](04-Rendering-Pipeline-and-Shaders.md)** — the GPU-side design.
5. **[05 · Module Specifications](05-Module-Specifications.md)** — the CPU-side design, class by class.
6. **[06 · Data Model & Scene Configuration](06-Data-Model-and-Scene-Configuration.md)** — the numbers and the config schema.
7. **[07 · Project Structure & Build System](07-Project-Structure-and-Build-System.md)** — how the repo and build are organized.
8. **[08 · Coding Standards & Git Workflow](08-Coding-Standards-and-Git-Workflow.md)** — how we write and merge code.
9. **[09 · Milestones & Team Allocation](09-Milestones-and-Team-Allocation.md)** — the plan and the people.
10. **[10 · Testing & Quality Assurance](10-Testing-and-Quality-Assurance.md)** — how we prove it works.
11. **[11 · Risk Register & Glossary](11-Risk-Register-and-Glossary.md)** — what could go wrong, and definitions.
12. **[12 · Project Task Checklist](12-Project-Task-Checklist.md)** — the living to-do list, M0→submission; tick boxes as we build.
13. **[13 · QA & Acceptance Results](13-QA-Acceptance-Results.md)** — the test plan run against the build; what passed and what is environment-blocked.
14. **[14 · User Guide](14-User-Guide.md)** — the end-user manual: the point-and-click **Easy Controls**, keyboard/mouse, and a guided tour.
15. **[15 · Controls Reference](15-Controls-Reference.md)** — one-page cheat-sheet for keyboard, mouse, and touchpad.

## Document conventions

- **Requirement IDs** — `FR-xx` (functional), `NFR-xx` (non-functional). Defined in Doc 02; referenced everywhere else.
- **Traceability** — every requirement traces back to a clause in the original assignment PDF and forward to a module in Doc 05 and a test in Doc 10.
- **MUST / SHOULD / MAY** — used per [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119) to grade obligation.
- **Code identifiers** — `Camera::GetProjectionMatrix()` style, matching the assignment's proposed methodology.
- **Status tags** — 🔵 Draft · 🟡 In review · 🟢 Approved. This blueprint is 🟡 until instructor/team sign-off.

## Mapping to the assignment PDF

The original report defines the product across five sections and four feature tables. This blueprint
preserves and operationalizes every one of those items:

| Assignment PDF section | Becomes (in this blueprint) |
|---|---|
| §1 Project Overview | Doc 01 Vision & Charter |
| §2 Key Visual Elements (Sun, planets, orbits, starfield) | Doc 02 FR-01…FR-08; Doc 06 data model |
| §3.1 Geometry & Projection (+ table) | Doc 04 §2 pipeline; Doc 05 `Mesh`, `Camera`, `OBJLoader`, `Transform`, `Texture` |
| §3.2 Lighting & Shading (+ table) | Doc 04 §4 lighting model; Doc 05 `Shader`, `Material` |
| §3.3 Animation Mechanics (+ table) | Doc 03 §5 frame loop; Doc 05 `Scene`, `SceneLoader`, `Camera` |
| §3.4 Layering & Depth / Z-Buffer (+ table) | Doc 04 §6 depth & MSAA |
| §4 Project Significance | Doc 01 §3 goals & success criteria |
| §5 Conclusion (+ future work) | Doc 01 §6 out-of-scope / future roadmap |

## Sign-off

| Reviewer | Role | Status | Date |
|---|---|---|---|
| Team (all 6) | Authors | 🟡 In review | — |
| Meseret G. | Instructor | ☐ Pending | — |

Nothing in `src/` is committed until this table reads 🟢 across the team row.
