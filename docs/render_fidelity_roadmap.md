# Render Fidelity Roadmap

## Objective

Move `cs_betau` from a single-file prototype toward a native shooter project with clearer asset ownership, better rendering upgrade paths, and a maintainable gameplay/runtime split.

## Phase 1

- Keep the current `raylib` runtime as the executable base.
- Split runtime responsibilities into `core`, `game`, `render`, and `platform`.
- Track active runtime assets in a checked-in manifest.
- Preserve the current Dust-II-inspired blockout and hidden-cursor FPS control loop while refactoring.

## Phase 2

- Replace procedural placeholder surfaces with authored texture sets grouped by material family.
- Introduce map art layers separate from collision/blockout geometry.
- Define import rules for character scale, facing, and material overrides so replacement models do not collapse or render black.
- Add ambient, weapon, and impact audio banks with consistent loudness and naming.

## Phase 3

- Add stronger lighting direction with authored sky treatment, baked occlusion cues, and emissive landmarks.
- Move prop rendering, material lookup, and map chunks into independent render modules.
- Prepare the runtime for richer effects such as decals, muzzle flashes, and surface-specific hit responses.
