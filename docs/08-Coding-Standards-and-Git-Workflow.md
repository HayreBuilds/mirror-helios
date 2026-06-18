# 08 · Coding Standards & Git Workflow

Six people share this codebase. These rules exist to keep it readable and merge-friendly, not to be
bureaucratic. When in doubt, **match the surrounding code**.

## 1. Language & style

- **Standard:** C++17. No compiler-specific extensions.
- **Formatting:** `clang-format` (config below) runs before every commit; CI fails on unformatted code.
- **Warnings:** `-Wall -Wextra -Wpedantic` (GCC/Clang) / `/W4 /permissive-` (MSVC), treated as errors in CI.
- **Naming:**
  | Kind | Convention | Example |
  |---|---|---|
  | Types / classes | `PascalCase` | `CelestialBody`, `SceneLoader` |
  | Functions / methods | `camelCase` (or `PascalCase` for the PDF-named API like `GetProjectionMatrix`) | `update()`, `GetViewMatrix()` |
  | Variables | `camelCase` | `orbitAngle` |
  | Private members | trailing underscore | `program_`, `position_` |
  | Constants / enums | `PascalCase` / `kCamelCase` | `CameraPreset::TopDown` |
  | Files | match the primary type | `Camera.hpp` / `Camera.cpp` |
- **Headers:** `#pragma once`. Include what you use. Forward-declare to cut compile time.
- **Memory:** RAII everywhere. `std::unique_ptr` for ownership (e.g., `SceneNode` children); raw
  pointers/references for non-owning views only. No naked `new`/`delete`. GL handles wrapped in RAII
  classes (`Mesh`, `Texture`, `Shader`) that delete on destruction.
- **Const-correctness:** methods that don't mutate are `const`; pass large objects by `const&`.
- **Error handling:** throw on programmer/setup errors (bad shader, missing mandatory config); log +
  graceful fallback for recoverable content issues (missing optional texture → magenta placeholder, FR-37).
- **No magic numbers in logic:** tunables go to `scene.json` or named constants, not literals in loops.

### `.clang-format` (baseline)
```yaml
BasedOnStyle: Google
IndentWidth: 4
ColumnLimit: 100
PointerAlignment: Left
AllowShortFunctionsOnASingleLine: Inline
SortIncludes: true
```

## 2. Comments & documentation

- Each public header gets a short doc comment: what the class is for and which requirement(s) it serves.
- Explain **why**, not **what** — the code already says what. Call out non-obvious GL state and math.
- Keep comment density consistent with neighbors; don't narrate trivial lines.

## 3. Git workflow

- **Branching:** trunk-based with short-lived feature branches.
  - `main` always builds and runs (NFR-04, principle "always runnable").
  - Branch names: `feat/<area>-<short>`, `fix/<short>`, `docs/<short>`. e.g. `feat/lighting-blinn-phong`.
- **No direct pushes to `main`.** Everything lands via Pull Request.
- **Commits:** [Conventional Commits](https://www.conventionalcommits.org/):
  `feat(render): add Blinn-Phong specular term`, `fix(scene): correct moon parent transform`,
  `docs(srs): clarify FR-17`. Imperative mood, present tense, scoped.
- **PRs:**
  - Small and focused (ideally one module/requirement).
  - Description links the requirement IDs it implements (e.g., "Implements FR-15, FR-18").
  - At least **one reviewer** approval before merge; the engine-core lead reviews architecture-touching PRs.
  - CI green (build + format + tests) required.
  - Squash-merge to keep `main` history linear and readable.
- **Conflict avoidance:** the module split (Doc 09) is designed so people mostly touch different files;
  shared files (`scene.json`, `Application.cpp`, top `CMakeLists.txt`) change through small coordinated PRs.

## 4. Definition of Done (per requirement)

A requirement is "done" when:
1. Code is merged to `main` and builds warning-free on Linux + Windows.
2. It is demonstrably working in the running app (screenshot or short clip in the PR).
3. Its acceptance check (Doc 02 §3 / Doc 10) passes.
4. Any new tunable is reflected in `scene.json` and documented.
5. A reviewer has approved.

## 5. Code review checklist

- [ ] Does it implement the cited requirement, fully?
- [ ] Are GL state changes balanced (every `glEnable` paired/restored where needed)?
- [ ] Are GPU resources released (no leaks of VAO/VBO/textures/programs)?
- [ ] Frame-rate independence preserved (uses `simDt`, not raw frame counts)?
- [ ] Names clear, no magic numbers, const-correct?
- [ ] Does `main` still run after this change?

Continue to **[09 · Milestones & Team Allocation](09-Milestones-and-Team-Allocation.md)**.
