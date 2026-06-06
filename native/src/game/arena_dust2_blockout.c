#include "csbetau/game.h"

#include <stdbool.h>

#define DUST2_GRID_SIZE 64

static void AddWall(GameState *state, float x, float y, float z, float width, float height, float depth, SurfaceType surface)
{
    if (state->wallCount >= MAX_WALLS) return;

    BoxObstacle *wall = &state->walls[state->wallCount++];
    wall->box.min = (Vector3){ x - width * 0.5f, y, z - depth * 0.5f };
    wall->box.max = (Vector3){ x + width * 0.5f, y + height, z + depth * 0.5f };
    wall->surface = surface;
}

static void CarveRect(bool walkable[DUST2_GRID_SIZE][DUST2_GRID_SIZE], int minX, int minZ, int maxX, int maxZ)
{
    if (minX < 1) minX = 1;
    if (minZ < 1) minZ = 1;
    if (maxX > DUST2_GRID_SIZE - 1) maxX = DUST2_GRID_SIZE - 1;
    if (maxZ > DUST2_GRID_SIZE - 1) maxZ = DUST2_GRID_SIZE - 1;

    for (int z = minZ; z < maxZ; z++)
    {
        for (int x = minX; x < maxX; x++)
        {
            walkable[z][x] = true;
        }
    }
}

static SurfaceType SurfaceForCell(int x, int z)
{
    if ((x >= 46 && z <= 22) || (x <= 16 && z <= 18)) return SURFACE_ACCENT;
    if ((x >= 26 && x <= 47 && z >= 16 && z <= 34) || (x >= 6 && x <= 18 && z >= 38 && z <= 47)) return SURFACE_METAL;
    if ((x >= 18 && x <= 32 && z <= 16) || (x >= 47 && z >= 8 && z <= 22)) return SURFACE_CRATE;
    return SURFACE_CONCRETE;
}

static void EmitGridWalls(GameState *state, bool walkable[DUST2_GRID_SIZE][DUST2_GRID_SIZE])
{
    for (int z = 0; z < DUST2_GRID_SIZE; z++)
    {
        int x = 0;
        while (x < DUST2_GRID_SIZE)
        {
            if (walkable[z][x])
            {
                x++;
                continue;
            }

            int start = x;
            while (x < DUST2_GRID_SIZE && !walkable[z][x]) x++;

            int width = x - start;
            int midX = start + width / 2;
            AddWall(state, (float)start + (float)width * 0.5f, 0.0f, (float)z + 0.5f, (float)width, 3.2f, 1.0f, SurfaceForCell(midX, z));
        }
    }
}

static void AddDust2Landmarks(GameState *state)
{
    // Long doors and the A-long choke.
    AddWall(state, 7.2f, 0.0f, 41.4f, 0.7f, 3.4f, 4.6f, SURFACE_METAL);
    AddWall(state, 14.2f, 0.0f, 41.4f, 0.7f, 3.4f, 4.6f, SURFACE_METAL);
    AddWall(state, 8.0f, 0.0f, 13.2f, 2.2f, 1.2f, 2.4f, SURFACE_CRATE);
    AddWall(state, 12.5f, 0.0f, 14.2f, 2.0f, 1.0f, 1.8f, SURFACE_CRATE);

    // A site platform, ramp boxes, goose, and short barrels.
    AddWall(state, 18.5f, 0.0f, 7.2f, 3.6f, 1.4f, 2.6f, SURFACE_CRATE);
    AddWall(state, 23.2f, 0.0f, 5.8f, 2.4f, 1.8f, 2.4f, SURFACE_CRATE);
    AddWall(state, 27.8f, 0.0f, 4.8f, 1.4f, 2.2f, 3.8f, SURFACE_ACCENT);
    AddWall(state, 25.5f, 0.0f, 13.8f, 3.8f, 1.0f, 1.4f, SURFACE_CRATE);
    AddWall(state, 21.4f, 0.0f, 17.2f, 1.2f, 1.1f, 2.0f, SURFACE_METAL);

    // Xbox and mid doors.
    AddWall(state, 31.0f, 0.0f, 28.4f, 3.4f, 1.25f, 2.2f, SURFACE_CRATE);
    AddWall(state, 39.5f, 0.0f, 21.6f, 3.0f, 3.4f, 0.7f, SURFACE_METAL);
    AddWall(state, 45.0f, 0.0f, 21.6f, 3.0f, 3.4f, 0.7f, SURFACE_METAL);

    // B doors, window-side boxes, and default plant boxes.
    AddWall(state, 47.5f, 0.0f, 14.0f, 0.8f, 3.4f, 2.8f, SURFACE_METAL);
    AddWall(state, 47.5f, 0.0f, 18.8f, 0.8f, 3.4f, 2.8f, SURFACE_METAL);
    AddWall(state, 52.0f, 0.0f, 12.2f, 3.0f, 1.3f, 2.6f, SURFACE_CRATE);
    AddWall(state, 57.0f, 0.0f, 16.0f, 2.6f, 1.7f, 3.0f, SURFACE_CRATE);
    AddWall(state, 50.4f, 0.0f, 20.7f, 2.0f, 1.1f, 1.6f, SURFACE_CRATE);

    // Tunnel choke detail.
    AddWall(state, 50.4f, 0.0f, 35.5f, 2.8f, 1.2f, 1.8f, SURFACE_CRATE);
    AddWall(state, 55.0f, 0.0f, 29.2f, 1.4f, 1.0f, 2.6f, SURFACE_CRATE);
}

void BuildArena(GameState *state)
{
    bool walkable[DUST2_GRID_SIZE][DUST2_GRID_SIZE] = { 0 };
    state->wallCount = 0;

    // T side.
    CarveRect(walkable, 22, 52, 41, 62); // T Spawn
    CarveRect(walkable, 12, 46, 30, 57); // outside long / T-side long approach
    CarveRect(walkable, 29, 36, 41, 54); // T ramp to top mid
    CarveRect(walkable, 42, 45, 59, 59); // outside tunnels

    // Long A.
    CarveRect(walkable, 6, 38, 18, 48);  // Long Doors
    CarveRect(walkable, 5, 16, 14, 42);  // Long A corridor
    CarveRect(walkable, 3, 8, 17, 18);   // Pit / long corner
    CarveRect(walkable, 13, 8, 29, 17);  // A ramp from long

    // A site and short.
    CarveRect(walkable, 15, 3, 32, 12);  // A Site
    CarveRect(walkable, 24, 2, 32, 8);   // goose/back A
    CarveRect(walkable, 20, 12, 33, 20); // A short
    CarveRect(walkable, 23, 18, 37, 27); // catwalk
    CarveRect(walkable, 28, 8, 37, 18);  // CT ramp/elevator toward A

    // Mid, doors, and CT split.
    CarveRect(walkable, 27, 24, 45, 37); // Top mid and Xbox
    CarveRect(walkable, 37, 16, 48, 27); // mid doors
    CarveRect(walkable, 31, 6, 46, 16);  // CT Spawn
    CarveRect(walkable, 40, 10, 51, 18); // CT to B

    // Tunnels and B.
    CarveRect(walkable, 40, 35, 53, 48); // lower tunnels
    CarveRect(walkable, 48, 24, 60, 38); // upper tunnels
    CarveRect(walkable, 47, 18, 57, 27); // B tunnel exit
    CarveRect(walkable, 47, 8, 62, 21);  // B Site

    EmitGridWalls(state, walkable);
    AddDust2Landmarks(state);
}
