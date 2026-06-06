#include "raylib.h"
#include "csbetau/game.h"

int ActiveEnemyCount(GameState *state)
{
    int count = 0;

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (state->enemies[i].active) count++;
    }

    return count;
}

void DrawHud(GameState *state)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    DrawRectangle(20, 20, 430, 96, Fade(BLACK, 0.42f));
    DrawRectangleLines(20, 20, 430, 96, Fade(RAYWHITE, 0.18f));
    DrawText("CS BETAU // raylib rewrite", 36, 32, 18, RAYWHITE);
    DrawText(TextFormat("HP %03i", state->player.health), 36, 58, 24, state->player.health > 35 ? (Color){ 116, 255, 171, 255 } : (Color){ 255, 120, 120, 255 });
    DrawText(TextFormat("AR %03i", state->player.armor), 158, 58, 24, state->player.armor > 35 ? (Color){ 116, 255, 171, 255 } : (Color){ 255, 120, 120, 255 });
    DrawText(TextFormat("%02i / %03i", state->player.ammo, state->player.reserveAmmo), 280, 58, 24, RAYWHITE);
    DrawText(state->player.weapon.name, 36, 86, 18, state->player.weapon.accent);

    DrawRectangle(sw - 240, 20, 220, 96, Fade(BLACK, 0.42f));
    DrawRectangleLines(sw - 240, 20, 220, 96, Fade(RAYWHITE, 0.18f));
    DrawText(TextFormat("$%i", state->cash), sw - 220, 34, 26, (Color){ 255, 214, 143, 255 });
    DrawText(TextFormat("Enemies %i", ActiveEnemyCount(state)), sw - 220, 68, 20, RAYWHITE);
    DrawText(TextFormat("Kills %i", state->kills), sw - 220, 90, 16, Fade(RAYWHITE, 0.8f));

    DrawRectangle(20, sh - 62, 760, 42, Fade(BLACK, 0.36f));
    DrawRectangleLines(20, sh - 62, 760, 42, Fade(RAYWHITE, 0.15f));
    DrawText("WASD move  Shift sprint  Mouse free look  1/2/3 switch weapon  Left click fire  R reload  Esc menu", 34, sh - 50, 18, RAYWHITE);

    if (state->messageTimer > 0.0f)
    {
        int width = MeasureText(state->message, 24) + 46;
        DrawRectangle((sw - width) / 2, 24, width, 44, Fade(BLACK, 0.42f));
        DrawRectangleLines((sw - width) / 2, 24, width, 44, Fade(RAYWHITE, 0.18f));
        DrawText(state->message, (sw - width) / 2 + 23, 36, 24, (Color){ 255, 232, 190, 255 });
    }
}

void DrawMenu(GameState *state)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    DrawRectangleGradientV(0, 0, sw, sh, (Color){ 84, 112, 138, 255 }, (Color){ 33, 37, 42, 255 });
    DrawRectangle(72, 80, 620, 250, Fade(BLACK, 0.30f));
    DrawRectangle(72, 350, 620, 220, Fade(BLACK, 0.35f));
    DrawRectangle(sw - 450, 140, 340, 240, Fade((Color){ 14, 18, 24, 255 }, 0.65f));

    DrawText("CS BETAU", 96, 110, 54, RAYWHITE);
    DrawText("Native 3D rebuild on raylib", 98, 172, 24, (Color){ 255, 219, 162, 255 });
    DrawText("Full-screen FPS camera, hidden cursor, pause menu, procedural materials and audio.", 98, 214, 20, Fade(RAYWHITE, 0.85f));
    DrawText("This path is the practical rewrite base for the current toolchain.", 98, 244, 20, Fade(RAYWHITE, 0.70f));

    DrawText(state->runningRound ? "PAUSE MENU" : "DEPLOY MENU", sw - 412, 170, 30, (Color){ 255, 219, 162, 255 });

    const char *items[3];
    int count = state->runningRound ? 3 : 2;
    items[0] = state->runningRound ? "RESUME" : "DEPLOY";
    items[1] = state->runningRound ? "RESTART ROUND" : "EXIT";
    items[2] = "EXIT";

    for (int i = 0; i < count; i++)
    {
        int y = 225 + i * 58;
        Color tint = state->menuSelection == i ? (Color){ 255, 219, 162, 255 } : RAYWHITE;
        DrawRectangle(sw - 416, y + 6, 10, 34, Fade(tint, state->menuSelection == i ? 0.95f : 0.35f));
        DrawText(items[i], sw - 388, y, 30, tint);
    }

    DrawText("Design Notes", 98, 378, 24, (Color){ 255, 219, 162, 255 });
    DrawText("1. Lightweight open-source base cloned from GitHub", 100, 420, 20, RAYWHITE);
    DrawText("2. Rewritten rendering/input loop around a true 3D runtime", 100, 452, 20, RAYWHITE);
    DrawText("3. Dust-II-inspired desert layout with long, mid, tunnels and dual sites", 100, 484, 20, RAYWHITE);
    DrawText("4. Hidden-cursor FPS control with full yaw plus pitch aiming and Esc recovery", 100, 516, 20, RAYWHITE);
}
