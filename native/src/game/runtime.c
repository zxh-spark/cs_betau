#include "raylib.h"
#include "raymath.h"
#include "csbetau/game.h"
#include "csbetau/runtime.h"

// Temporary consolidated runtime implementation; this will be split further as fidelity work continues.

#include <math.h>
#include <stdio.h>
#include <string.h>

#define PLAYER_LOOK_PITCH_LIMIT 1.52f

static float Clamp01(float value)
{
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static float RandomRange(float minValue, float maxValue)
{
    return minValue + ((float)GetRandomValue(0, 10000) / 10000.0f) * (maxValue - minValue);
}

static void SetMessage(GameState *state, const char *text, float duration)
{
    snprintf(state->message, sizeof(state->message), "%s", text);
    state->messageTimer = duration;
}

static bool SphereIntersectsBox(Vector3 center, float radius, BoundingBox box)
{
    float x = Clamp(center.x, box.min.x, box.max.x);
    float y = Clamp(center.y, box.min.y, box.max.y);
    float z = Clamp(center.z, box.min.z, box.max.z);
    float dx = center.x - x;
    float dy = center.y - y;
    float dz = center.z - z;
    return (dx*dx + dy*dy + dz*dz) <= radius*radius;
}

static bool ClipSegmentAxis(float start, float delta, float minValue, float maxValue, float *tMin, float *tMax)
{
    if (fabsf(delta) < 0.0001f)
    {
        return start >= minValue && start <= maxValue;
    }

    float t1 = (minValue - start) / delta;
    float t2 = (maxValue - start) / delta;
    if (t1 > t2)
    {
        float swap = t1;
        t1 = t2;
        t2 = swap;
    }

    if (t1 > *tMin) *tMin = t1;
    if (t2 < *tMax) *tMax = t2;
    return *tMin <= *tMax;
}

static bool SegmentIntersectsBox(Vector3 start, Vector3 end, BoundingBox box)
{
    Vector3 delta = Vector3Subtract(end, start);
    float tMin = 0.0f;
    float tMax = 1.0f;

    return ClipSegmentAxis(start.x, delta.x, box.min.x, box.max.x, &tMin, &tMax) &&
           ClipSegmentAxis(start.y, delta.y, box.min.y, box.max.y, &tMin, &tMax) &&
           ClipSegmentAxis(start.z, delta.z, box.min.z, box.max.z, &tMin, &tMax);
}

static bool HasLineOfSight(GameState *state, Vector3 start, Vector3 end)
{
    for (int i = 0; i < state->wallCount; i++)
    {
        if (SegmentIntersectsBox(start, end, state->walls[i].box))
        {
            return false;
        }
    }

    return true;
}

static bool PositionBlocked(GameState *state, Vector3 position, float radius)
{
    if (position.x < 1.0f || position.z < 1.0f || position.x > MAP_SIZE - 1.0f || position.z > MAP_SIZE - 1.0f)
    {
        return true;
    }

    for (int i = 0; i < state->wallCount; i++)
    {
        if (SphereIntersectsBox(position, radius, state->walls[i].box))
        {
            return true;
        }
    }

    return false;
}

static Vector3 GetLookDirection(const Player *player)
{
    float cosPitch = cosf(player->pitch);
    Vector3 forward = {
        cosPitch * cosf(player->yaw),
        sinf(player->pitch),
        cosPitch * sinf(player->yaw)
    };
    return Vector3Normalize(forward);
}

static Weapon MakeWeapon(const char *name, int magSize, int reserveAmmo, float fireDelay, float spread, float projectileSpeed, int damage, Color accent, bool automatic)
{
    Weapon weapon = { 0 };
    weapon.name = name;
    weapon.magazineSize = magSize;
    weapon.reserveAmmo = reserveAmmo;
    weapon.fireDelay = fireDelay;
    weapon.spread = spread;
    weapon.projectileSpeed = projectileSpeed;
    weapon.damage = damage;
    weapon.accent = accent;
    weapon.automatic = automatic;
    return weapon;
}

static Weapon GetWeaponBySlot(int slot)
{
    if (slot == 1) return MakeWeapon("M4A1-S", 30, 90, 0.085f, 0.018f, 45.0f, 34, (Color){ 212, 178, 108, 255 }, true);
    if (slot == 2) return MakeWeapon("AK-47", 30, 90, 0.100f, 0.023f, 43.0f, 39, (Color){ 219, 153, 86, 255 }, true);
    return MakeWeapon("AWP", 10, 30, 1.000f, 0.006f, 62.0f, 100, (Color){ 145, 196, 167, 255 }, false);
}

static void SpawnParticles(GameState *state, Vector3 position, Color tint, int count)
{
    for (int i = 0; i < MAX_PARTICLES && count > 0; i++)
    {
        if (state->particles[i].active) continue;
        state->particles[i].active = true;
        state->particles[i].position = position;
        state->particles[i].velocity = (Vector3){
            RandomRange(-2.0f, 2.0f),
            RandomRange(0.8f, 3.0f),
            RandomRange(-2.0f, 2.0f)
        };
        state->particles[i].life = RandomRange(0.25f, 0.55f);
        state->particles[i].size = RandomRange(0.04f, 0.09f);
        state->particles[i].tint = tint;
        count--;
    }
}

static void SpawnProjectile(GameState *state, Vector3 position, Vector3 direction, float speed, float damage, float radius, Color tint)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (state->projectiles[i].active) continue;
        state->projectiles[i].active = true;
        state->projectiles[i].position = position;
        state->projectiles[i].velocity = Vector3Scale(Vector3Normalize(direction), speed);
        state->projectiles[i].radius = radius;
        state->projectiles[i].life = 2.0f;
        state->projectiles[i].damage = damage;
        state->projectiles[i].tint = tint;
        return;
    }
}

static void ResetRound(GameState *state)
{
    memset(state->enemies, 0, sizeof(state->enemies));
    memset(state->projectiles, 0, sizeof(state->projectiles));
    memset(state->particles, 0, sizeof(state->particles));

    state->player.position = (Vector3){ 31.0f, 0.0f, 58.0f };
    state->player.yaw = -1.57f;
    state->player.pitch = 0.0f;
    state->player.health = 100;
    state->player.armor = 100;
    state->player.ammo = 30;
    state->player.reserveAmmo = 90;
    state->player.fireCooldown = 0.0f;
    state->player.reloadTimer = 0.0f;
    state->player.recoilKick = 0.0f;
    state->player.weapon = GetWeaponBySlot(1);

    Vector3 spawns[MAX_ENEMIES] = {
        { 22.0f, 0.0f, 6.0f },  { 28.0f, 0.0f, 5.0f },  { 8.0f, 0.0f, 12.0f },
        { 25.0f, 0.0f, 17.0f }, { 31.0f, 0.0f, 27.0f }, { 42.0f, 0.0f, 19.0f },
        { 38.0f, 0.0f, 10.0f }, { 55.0f, 0.0f, 14.0f }, { 59.0f, 0.0f, 18.0f },
        { 52.0f, 0.0f, 23.0f }, { 55.0f, 0.0f, 31.0f }, { 45.0f, 0.0f, 41.0f }
    };

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        state->enemies[i].active = true;
        state->enemies[i].position = spawns[i];
        state->enemies[i].health = 100;
        state->enemies[i].thinkTimer = RandomRange(0.2f, 0.9f);
        state->enemies[i].fireTimer = RandomRange(0.6f, 1.3f);
        state->enemies[i].alertness = 0.0f;
        state->enemies[i].facingAngle = 0.0f;
    }

    state->screen = SCREEN_PLAYING;
    state->runningRound = true;
    state->kills = 0;
    state->cash = 8000;
    state->roundTime = 0.0f;
    SetMessage(state, "Round live", 2.0f);
}

static void CaptureMouse(GameState *state, bool capture)
{
    state->mouseCaptured = capture;
    if (capture)
    {
        DisableCursor();
    }
    else
    {
        EnableCursor();
    }
}

static void InitGame(GameState *state)
{
    memset(state, 0, sizeof(*state));
    state->screen = SCREEN_MAIN_MENU;
    state->menuSelection = 0;

    LoadRuntimeAssets(state);

    state->camera.position = (Vector3){ 3.0f, PLAYER_EYE_HEIGHT, 3.0f };
    state->camera.target = (Vector3){ 4.0f, PLAYER_EYE_HEIGHT, 3.0f };
    state->camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    state->camera.fovy = 80.0f;
    state->camera.projection = CAMERA_PERSPECTIVE;

    SetMessage(state, "Deploy or resume from the menu", 999.0f);
}

static void UpdateCameraFromPlayer(GameState *state)
{
    Vector3 forward = GetLookDirection(&state->player);
    state->camera.position = (Vector3){ state->player.position.x, PLAYER_EYE_HEIGHT, state->player.position.z };
    state->camera.target = Vector3Add(state->camera.position, forward);
}

static void StartReload(GameState *state)
{
    if (state->player.reloadTimer > 0.0f) return;
    if (state->player.ammo >= state->player.weapon.magazineSize) return;
    if (state->player.reserveAmmo <= 0) return;

    state->player.reloadTimer = 1.7f;
    SetMessage(state, "Reloading", 1.5f);
    PlayTone(state->audio.reload);
}

static void EquipWeapon(GameState *state, int slot)
{
    int oldReserve = state->player.reserveAmmo;
    state->player.weapon = GetWeaponBySlot(slot);
    state->player.ammo = state->player.weapon.magazineSize;
    state->player.reserveAmmo = oldReserve > state->player.weapon.reserveAmmo ? oldReserve : state->player.weapon.reserveAmmo;
    state->player.fireCooldown = 0.0f;
    state->player.reloadTimer = 0.0f;
    SetMessage(state, state->player.weapon.name, 1.2f);
}

static void CompleteReload(GameState *state)
{
    int need = state->player.weapon.magazineSize - state->player.ammo;
    int moved = need < state->player.reserveAmmo ? need : state->player.reserveAmmo;
    state->player.ammo += moved;
    state->player.reserveAmmo -= moved;
    SetMessage(state, "Reload complete", 1.4f);
}

static void FirePlayerWeapon(GameState *state)
{
    if (state->player.fireCooldown > 0.0f || state->player.reloadTimer > 0.0f) return;
    if (state->player.ammo <= 0)
    {
        SetMessage(state, "Magazine empty - press R", 1.6f);
        PlayTone(state->audio.menuMove);
        return;
    }

    state->player.ammo--;
    state->player.fireCooldown = state->player.weapon.fireDelay;
    state->player.recoilKick = 1.0f;

    Vector3 look = GetLookDirection(&state->player);
    Vector3 forward = Vector3Normalize((Vector3){
        look.x + RandomRange(-state->player.weapon.spread, state->player.weapon.spread),
        look.y + RandomRange(-state->player.weapon.spread * 0.65f, state->player.weapon.spread * 0.65f),
        look.z + RandomRange(-state->player.weapon.spread, state->player.weapon.spread)
    });

    Vector3 muzzle = Vector3Add(state->camera.position, Vector3Scale(forward, 0.5f));
    SpawnProjectile(state, muzzle, forward, state->player.weapon.projectileSpeed, (float)state->player.weapon.damage, 0.06f, state->player.weapon.accent);
    SpawnParticles(state, muzzle, (Color){ 255, 220, 140, 255 }, 6);

    if (strcmp(state->player.weapon.name, "AWP") == 0) PlayTone(state->audio.sniper);
    else PlayTone(state->audio.rifle);
}

static void UpdatePlayer(GameState *state, float dt)
{
    if (state->screen != SCREEN_PLAYING) return;

    Vector2 mouseDelta = GetMouseDelta();
    state->player.yaw += mouseDelta.x * 0.0020f;
    state->player.pitch -= mouseDelta.y * 0.0017f;
    if (state->player.pitch > PLAYER_LOOK_PITCH_LIMIT) state->player.pitch = PLAYER_LOOK_PITCH_LIMIT;
    if (state->player.pitch < -PLAYER_LOOK_PITCH_LIMIT) state->player.pitch = -PLAYER_LOOK_PITCH_LIMIT;
    state->player.recoilKick = Lerp(state->player.recoilKick, 0.0f, dt * 10.0f);

    if (IsKeyPressed(KEY_ONE)) EquipWeapon(state, 1);
    if (IsKeyPressed(KEY_TWO)) EquipWeapon(state, 2);
    if (IsKeyPressed(KEY_THREE)) EquipWeapon(state, 3);

    Vector3 forward = Vector3Normalize((Vector3){ cosf(state->player.yaw), 0.0f, sinf(state->player.yaw) });
    Vector3 right = Vector3Normalize((Vector3){ -forward.z, 0.0f, forward.x });
    Vector3 move = { 0 };

    if (IsKeyDown(KEY_W)) move = Vector3Add(move, forward);
    if (IsKeyDown(KEY_S)) move = Vector3Subtract(move, forward);
    if (IsKeyDown(KEY_D)) move = Vector3Add(move, right);
    if (IsKeyDown(KEY_A)) move = Vector3Subtract(move, right);

    if (Vector3Length(move) > 0.0f)
    {
        move = Vector3Normalize(move);
        float speed = IsKeyDown(KEY_LEFT_SHIFT) ? 6.2f : 4.2f;
        Vector3 candidate = Vector3Add(state->player.position, Vector3Scale(move, speed * dt));
        Vector3 stepX = (Vector3){ candidate.x, 0.0f, state->player.position.z };
        Vector3 stepZ = (Vector3){ state->player.position.x, 0.0f, candidate.z };
        if (!PositionBlocked(state, stepX, PLAYER_RADIUS)) state->player.position.x = stepX.x;
        if (!PositionBlocked(state, stepZ, PLAYER_RADIUS)) state->player.position.z = stepZ.z;
    }

    if (state->player.fireCooldown > 0.0f) state->player.fireCooldown -= dt;
    if (state->player.reloadTimer > 0.0f)
    {
        state->player.reloadTimer -= dt;
        if (state->player.reloadTimer <= 0.0f) CompleteReload(state);
    }

    bool triggerDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool triggerPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if ((state->player.weapon.automatic && triggerDown) || triggerPressed) FirePlayerWeapon(state);
}

static void UpdateEnemies(GameState *state, float dt)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy *enemy = &state->enemies[i];
        if (!enemy->active) continue;

        Vector3 toPlayer = Vector3Subtract(state->player.position, enemy->position);
        float distance = Vector3Length(toPlayer);
        Vector3 dir = distance > 0.001f ? Vector3Scale(toPlayer, 1.0f / distance) : (Vector3){ 0 };
        enemy->facingAngle = atan2f(dir.x, dir.z) * RAD2DEG;
        Vector3 enemyEye = Vector3Add(enemy->position, (Vector3){ 0.0f, 1.35f, 0.0f });
        Vector3 playerEye = Vector3Add(state->player.position, (Vector3){ 0.0f, PLAYER_EYE_HEIGHT, 0.0f });
        bool canSeePlayer = distance < 16.0f && HasLineOfSight(state, enemyEye, playerEye);

        enemy->thinkTimer -= dt;
        enemy->fireTimer -= dt;
        if (canSeePlayer && distance < 12.0f) enemy->alertness = Clamp01(enemy->alertness + dt * 1.8f);
        else enemy->alertness = Clamp01(enemy->alertness - dt * 0.5f);

        if (enemy->thinkTimer <= 0.0f)
        {
            enemy->thinkTimer = RandomRange(0.2f, 0.8f);
            if (canSeePlayer && distance > 3.2f)
            {
                Vector3 candidate = Vector3Add(enemy->position, Vector3Scale(dir, 1.9f * dt * 8.0f));
                if (!PositionBlocked(state, candidate, 0.32f)) enemy->position = candidate;
            }
        }

        if (canSeePlayer && distance < 14.0f && enemy->fireTimer <= 0.0f)
        {
            enemy->fireTimer = RandomRange(0.55f, 1.1f);
            Vector3 origin = Vector3Add(enemy->position, (Vector3){ 0.0f, 1.0f, 0.0f });
            Vector3 bulletDir = Vector3Normalize((Vector3){
                dir.x + RandomRange(-0.04f, 0.04f),
                0.0f,
                dir.z + RandomRange(-0.04f, 0.04f)
            });
            SpawnProjectile(state, origin, bulletDir, 23.0f, 11.0f, 0.05f, (Color){ 255, 120, 96, 255 });
            PlayTone(state->audio.enemy);
        }
    }
}

static void UpdateProjectiles(GameState *state, float dt)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        Projectile *projectile = &state->projectiles[i];
        if (!projectile->active) continue;

        projectile->life -= dt;
        if (projectile->life <= 0.0f)
        {
            projectile->active = false;
            continue;
        }

        Vector3 next = Vector3Add(projectile->position, Vector3Scale(projectile->velocity, dt));
        if (PositionBlocked(state, next, projectile->radius))
        {
            SpawnParticles(state, next, projectile->tint, 7);
            projectile->active = false;
            continue;
        }

        bool fromEnemy = projectile->damage < 20.0f;
        if (!fromEnemy)
        {
            for (int e = 0; e < MAX_ENEMIES; e++)
            {
                Enemy *enemy = &state->enemies[e];
                if (!enemy->active) continue;
                BoundingBox enemyBox = {
                    { enemy->position.x - 0.35f, 0.0f, enemy->position.z - 0.35f },
                    { enemy->position.x + 0.35f, 1.8f, enemy->position.z + 0.35f }
                };

                if (SphereIntersectsBox(next, projectile->radius, enemyBox))
                {
                    enemy->health -= (int)projectile->damage;
                    enemy->alertness = 1.0f;
                    SpawnParticles(state, next, (Color){ 255, 180, 150, 255 }, 10);
                    PlayTone(state->audio.hit);
                    if (enemy->health <= 0)
                    {
                        enemy->active = false;
                        state->kills++;
                        state->cash += 300;
                        SetMessage(state, "Enemy down", 1.2f);
                    }
                    projectile->active = false;
                    break;
                }
            }
        }
        else
        {
            BoundingBox playerBox = {
                { state->player.position.x - PLAYER_RADIUS, 0.0f, state->player.position.z - PLAYER_RADIUS },
                { state->player.position.x + PLAYER_RADIUS, PLAYER_HEIGHT, state->player.position.z + PLAYER_RADIUS }
            };

            if (SphereIntersectsBox(next, projectile->radius, playerBox))
            {
                int damage = (int)projectile->damage;
                int absorbed = state->player.armor > damage / 2 ? damage / 2 : state->player.armor;
                state->player.armor -= absorbed;
                state->player.health -= damage - absorbed;
                SpawnParticles(state, next, (Color){ 255, 90, 72, 255 }, 9);
                projectile->active = false;
                SetMessage(state, "Under fire", 0.9f);
                continue;
            }
        }

        projectile->position = next;
    }
}

static void UpdateParticles(GameState *state, float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particle *particle = &state->particles[i];
        if (!particle->active) continue;
        particle->life -= dt;
        if (particle->life <= 0.0f)
        {
            particle->active = false;
            continue;
        }
        particle->velocity.y -= 3.0f * dt;
        particle->position = Vector3Add(particle->position, Vector3Scale(particle->velocity, dt));
    }
}

static void UpdateRoundState(GameState *state)
{
    if (state->player.health <= 0)
    {
        state->screen = SCREEN_PAUSED;
        state->runningRound = false;
        CaptureMouse(state, false);
        SetMessage(state, "You died - resume restarts from menu", 999.0f);
        return;
    }

    if (ActiveEnemyCount(state) == 0)
    {
        state->screen = SCREEN_PAUSED;
        state->runningRound = false;
        CaptureMouse(state, false);
        SetMessage(state, "Area clear - resume to inspect or deploy again", 999.0f);
    }
}

static void UpdateMenu(GameState *state)
{
    int optionCount = state->runningRound ? 3 : 2;
    if (IsKeyPressed(KEY_DOWN))
    {
        state->menuSelection = (state->menuSelection + 1) % optionCount;
        PlayTone(state->audio.menuMove);
    }
    if (IsKeyPressed(KEY_UP))
    {
        state->menuSelection = (state->menuSelection + optionCount - 1) % optionCount;
        PlayTone(state->audio.menuMove);
    }

    if (!IsKeyPressed(KEY_ENTER)) return;

    PlayTone(state->audio.menuConfirm);
    if (state->runningRound)
    {
        if (state->menuSelection == 0)
        {
            state->screen = SCREEN_PLAYING;
            CaptureMouse(state, true);
            SetMessage(state, "Back in action", 1.2f);
        }
        else if (state->menuSelection == 1)
        {
            ResetRound(state);
            CaptureMouse(state, true);
        }
        else
        {
            CloseWindow();
        }
    }
    else
    {
        if (state->menuSelection == 0)
        {
            ResetRound(state);
            CaptureMouse(state, true);
        }
        else
        {
            CloseWindow();
        }
    }
}

int CsBetauRun(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1600, 900, "CS Betau Native");
    ToggleFullscreen();
    InitAudioDevice();
    SetTargetFPS(SCREEN_TARGET_FPS);

    GameState state;
    InitGame(&state);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (state.messageTimer > 0.0f && state.messageTimer < 900.0f) state.messageTimer -= dt;

        if (IsKeyPressed(KEY_ESCAPE))
        {
            if (state.screen == SCREEN_PLAYING)
            {
                state.screen = SCREEN_PAUSED;
                CaptureMouse(&state, false);
                SetMessage(&state, "Paused", 999.0f);
            }
            else if (state.screen == SCREEN_PAUSED)
            {
                state.screen = SCREEN_PLAYING;
                CaptureMouse(&state, true);
                SetMessage(&state, "Back in action", 1.4f);
            }
        }

        if (state.screen == SCREEN_MAIN_MENU || state.screen == SCREEN_PAUSED)
        {
            UpdateMenu(&state);
        }
        else if (state.screen == SCREEN_PLAYING)
        {
            state.roundTime += dt;
            if (IsKeyPressed(KEY_R)) StartReload(&state);
            UpdatePlayer(&state, dt);
            UpdateEnemies(&state, dt);
            UpdateProjectiles(&state, dt);
            UpdateParticles(&state, dt);
            UpdateRoundState(&state);
            UpdateCameraFromPlayer(&state);
        }

        BeginDrawing();
        ClearBackground((Color){ 159, 187, 206, 255 });

        if (state.screen == SCREEN_MAIN_MENU || state.screen == SCREEN_PAUSED)
        {
            DrawMenu(&state);
        }
        else
        {
            BeginMode3D(state.camera);
                DrawWorld(&state);
            EndMode3D();

            DrawCrosshair(&state);
            DrawWeaponView(&state);
            DrawHud(&state);
        }

        EndDrawing();
    }

    UnloadRuntimeAssets(&state);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}
