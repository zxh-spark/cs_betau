# CS Betau

This workspace is now organized as a native game project instead of an executable-first prototype.

## Active Runtime

- Native runtime entry: `native/src/platform/main_windows.c`
- Native game runtime: `native/src/game/runtime.c`
- Public runtime header: `native/include/csbetau/runtime.h`
- Build script: `build/build_native.ps1`
- Active character asset: `assets/characters/quaternius_swat.glb`

## Project Areas

- `native`
  - Active C runtime and platform entrypoints.
- `assets`
  - Runtime assets plus sourced reference material.
- `build`
  - Local build automation for the native target.
- `docs`
  - Project structure and upcoming fidelity roadmap.
- `legacy/winforms`
  - Archived C# prototype code, no longer the active runtime.
- `engine/raylib`
  - Current native rendering/runtime dependency.
- `engine/stride`
  - Reference engine source kept for future architecture ideas.

## Build

Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\build\build_native.ps1
```

Default output:

- `cs_betau_native.exe`

## Rendering Direction

The current runtime is still using a consolidated gameplay file, but the project structure now supports moving toward:

- authored environment materials instead of procedural placeholders
- stronger separation between game logic and rendering
- viewmodel and world-model specific rendering passes
- more CS-like environment readability and lighting
- better long-term asset management

See:

- `docs/project_structure.md`
