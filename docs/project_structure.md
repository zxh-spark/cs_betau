# Project Structure

This project is being transitioned from a rapid executable-first prototype into a maintainable native game workspace.

## Current Layout

- `native/include/csbetau`
  - Public headers for the native runtime.
- `native/src/platform`
  - Thin platform entry points such as Windows startup.
- `native/src/game`
  - Current consolidated runtime implementation.
- `native/src/render`
  - Reserved for renderer/material/post-processing split-out.
- `native/src/core`
  - Reserved for math, config, asset, and utility modules.
- `build`
  - Local build scripts for the native runtime.
- `assets/characters`
  - Runtime character models used by the game.
- `assets/reference`
  - Research/reference HTML captures and asset sourcing notes.
- `legacy/winforms`
  - Archived earlier C# prototype code, not part of the active runtime.
- `engine/raylib`
  - Active native rendering/runtime dependency source.
- `engine/stride`
  - Downloaded reference engine source, not currently buildable in this environment.

## Near-Term Refactor Targets

1. Split `native/src/game/runtime.c` into:
   - `game_state.c`
   - `game_update.c`
   - `game_combat.c`
   - `arena_dust2_blockout.c`
   - `render_world.c`
   - `render_viewmodel.c`
   - `render_ui.c`
2. Replace procedural placeholder materials with authored texture sets.
3. Introduce a more explicit asset manifest for materials, models, and audio.
4. Add a higher-fidelity rendering roadmap:
   - normal/specular material workflow
   - baked/static lighting pass
   - skybox and fog tuning
   - weapon/viewmodel shading
   - environment set dressing
