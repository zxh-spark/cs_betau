#include "raylib.h"
#include "raymath.h"
#include "csbetau/game.h"

static float Clamp01(float value)
{
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static bool InRect(int x, int z, int minX, int minZ, int maxX, int maxZ)
{
    return x >= minX && x < maxX && z >= minZ && z < maxZ;
}

static void DrawObstacle(BoxObstacle obstacle)
{
    Vector3 size = {
        obstacle.box.max.x - obstacle.box.min.x,
        obstacle.box.max.y - obstacle.box.min.y,
        obstacle.box.max.z - obstacle.box.min.z
    };
    Vector3 center = {
        obstacle.box.min.x + size.x * 0.5f,
        obstacle.box.min.y + size.y * 0.5f,
        obstacle.box.min.z + size.z * 0.5f
    };

    Color tint = (Color){ 202, 192, 170, 255 };
    Color edge = (Color){ 157, 145, 121, 255 };
    if (obstacle.surface == SURFACE_METAL)
    {
        tint = (Color){ 124, 135, 148, 255 };
        edge = (Color){ 86, 97, 110, 255 };
    }
    else if (obstacle.surface == SURFACE_CRATE)
    {
        tint = (Color){ 162, 119, 73, 255 };
        edge = (Color){ 107, 73, 41, 255 };
    }
    else if (obstacle.surface == SURFACE_ACCENT)
    {
        tint = (Color){ 225, 190, 132, 255 };
        edge = (Color){ 182, 145, 92, 255 };
    }

    DrawCube(center, size.x, size.y, size.z, tint);
    DrawCubeWires(center, size.x, size.y, size.z, Fade(edge, 0.75f));
    DrawCubeWires(center, size.x * 0.92f, size.y * 0.92f, size.z * 0.92f, Fade(WHITE, 0.12f));

    if (size.y > 2.0f)
    {
        DrawCube((Vector3){ center.x, obstacle.box.min.y + size.y * 0.15f, center.z }, size.x * 1.01f, 0.10f, size.z * 1.01f, Fade(edge, 0.55f));
        DrawCube((Vector3){ center.x, obstacle.box.min.y + size.y * 0.78f, center.z }, size.x * 1.01f, 0.10f, size.z * 1.01f, Fade(WHITE, 0.08f));
    }
}

static void DrawFloor(GameState *state)
{
    (void)state;
    DrawPlane((Vector3){ MAP_SIZE * 0.5f, 0.0f, MAP_SIZE * 0.5f }, (Vector2){ MAP_SIZE, MAP_SIZE }, (Color){ 208, 194, 164, 255 });

    for (int z = 0; z < (int)MAP_SIZE; z++)
    {
        for (int x = 0; x < (int)MAP_SIZE; x++)
        {
            Vector3 pos = { x + 0.5f, 0.01f, z + 0.5f };
            bool tSpawn = InRect(x, z, 22, 52, 41, 62);
            bool longA = InRect(x, z, 5, 16, 14, 42) || InRect(x, z, 6, 38, 18, 48) || InRect(x, z, 3, 8, 17, 18);
            bool aSite = InRect(x, z, 15, 3, 32, 12) || InRect(x, z, 13, 8, 29, 17);
            bool catwalk = InRect(x, z, 20, 12, 37, 27);
            bool mid = InRect(x, z, 27, 24, 45, 37) || InRect(x, z, 29, 36, 41, 54) || InRect(x, z, 37, 16, 48, 27);
            bool ctSpawn = InRect(x, z, 31, 6, 46, 16) || InRect(x, z, 40, 10, 51, 18);
            bool tunnels = InRect(x, z, 40, 35, 53, 48) || InRect(x, z, 48, 24, 60, 38) || InRect(x, z, 42, 45, 59, 59);
            bool bSite = InRect(x, z, 47, 8, 62, 21) || InRect(x, z, 47, 18, 57, 27);

            Color tint = ((x + z) % 2 == 0) ? (Color){ 191, 178, 149, 255 } : (Color){ 179, 166, 138, 255 };
            if (longA || mid || tunnels) tint = ((x + z) % 2 == 0) ? (Color){ 166, 154, 126, 255 } : (Color){ 154, 143, 116, 255 };
            if (catwalk) tint = ((x + z) % 2 == 0) ? (Color){ 176, 166, 138, 255 } : (Color){ 161, 151, 124, 255 };
            if (ctSpawn) tint = ((x + z) % 2 == 0) ? (Color){ 181, 171, 150, 255 } : (Color){ 166, 156, 136, 255 };
            if (tSpawn) tint = ((x + z) % 2 == 0) ? (Color){ 176, 150, 116, 255 } : (Color){ 160, 136, 104, 255 };
            if (aSite) tint = ((x + z) % 2 == 0) ? (Color){ 196, 173, 130, 255 } : (Color){ 184, 160, 118, 255 };
            if (bSite) tint = ((x + z) % 2 == 0) ? (Color){ 188, 168, 132, 255 } : (Color){ 176, 156, 121, 255 };

            if ((x == 17 || x == 29) && z >= 4 && z <= 11) tint = (Color){ 185, 72, 58, 255 };
            if ((z == 4 || z == 11) && x >= 17 && x <= 29) tint = (Color){ 185, 72, 58, 255 };
            if ((x == 49 || x == 60) && z >= 10 && z <= 19) tint = (Color){ 76, 116, 186, 255 };
            if ((z == 10 || z == 19) && x >= 49 && x <= 60) tint = (Color){ 76, 116, 186, 255 };

            DrawCube(pos, 1.0f, 0.02f, 1.0f, tint);
        }
    }
}

static void DrawEnemyModel(GameState *state, Enemy enemy)
{
    if (state->enemyModelLoaded)
    {
        Vector3 drawPos = { enemy.position.x, state->enemyModelYOffset, enemy.position.z };
        Color tint = ColorLerp((Color){ 255, 255, 255, 255 }, (Color){ 255, 214, 188, 255 }, enemy.alertness * 0.18f);
        DrawModelEx(state->enemyModel, drawPos, (Vector3){ 0.0f, 1.0f, 0.0f }, enemy.facingAngle + state->enemyModelYawOffset, (Vector3){ state->enemyModelScale, state->enemyModelScale, state->enemyModelScale }, tint);
        return;
    }

    Color enemyTint = ColorLerp((Color){ 124, 76, 72, 255 }, (Color){ 214, 108, 94, 255 }, enemy.alertness);
    DrawCube((Vector3){ enemy.position.x, 0.9f, enemy.position.z }, 0.7f, 1.8f, 0.7f, enemyTint);
    DrawCube((Vector3){ enemy.position.x, 1.45f, enemy.position.z }, 0.46f, 0.26f, 0.46f, (Color){ 188, 213, 222, 255 });
}

static void DrawSkyAndLights(GameState *state)
{
    DrawSphere((Vector3){ 48.0f, 22.0f, 8.0f }, 1.5f, (Color){ 255, 242, 216, 255 });
    DrawBillboard(state->camera, state->emissiveTexture, (Vector3){ 48.0f, 22.0f, 8.0f }, 6.0f, Fade((Color){ 255, 245, 220, 255 }, 0.35f));
}

void DrawWorld(GameState *state)
{
    DrawFloor(state);
    DrawSkyAndLights(state);

    for (int i = 0; i < state->wallCount; i++) DrawObstacle(state->walls[i]);

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!state->enemies[i].active) continue;
        DrawEnemyModel(state, state->enemies[i]);
    }

    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (state->projectiles[i].active) DrawSphere(state->projectiles[i].position, state->projectiles[i].radius, state->projectiles[i].tint);
    }

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (state->particles[i].active) DrawSphere(state->particles[i].position, state->particles[i].size, Fade(state->particles[i].tint, Clamp01(state->particles[i].life * 2.0f)));
    }
}
