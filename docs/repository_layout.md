# Repository Layout

This repository keeps the playable artifacts, native prototype, Unreal project, source assets, and third-party engine checkouts in separate top-level areas.

## Top-Level Areas

- `assets/` stores imported character, weapon, reference, and manifest files used by the prototypes.
- `build/` stores project build scripts. Generated build output should stay out of Git unless it is intentionally versioned.
- `docs/` stores project notes, structure documentation, and rendering roadmap material.
- `engine/` contains third-party engine dependencies as Git submodules.
- `legacy/` preserves older prototype code that is useful for reference but is not the active implementation.
- `native/` contains the C native prototype, split into public headers and implementation areas.
- `unreal/CSBetauUE/` contains the Unreal Engine project, source code, imported assets, config, and helper scripts.
- Root-level `.exe` files are current packaged/manual test builds kept for quick local validation.

## Submodules

The following paths are intentionally tracked as submodules:

- `assets/KayKit-Character-Pack-Adventures-1.0`
- `engine/raylib`
- `engine/stride`

After cloning, initialize them with:

```powershell
git submodule update --init --recursive
```

## Working Rules

- Keep source code in `native/`, `unreal/CSBetauUE/Source/`, or `legacy/` depending on the implementation line.
- Keep durable project notes in `docs/`.
- Keep large generated folders such as Unreal `Binaries/`, `Intermediate/`, `Saved/`, and `DerivedDataCache/` untracked.
- Put new reusable assets under `assets/` and update `assets/manifest.json` when the asset is part of the active prototype.
