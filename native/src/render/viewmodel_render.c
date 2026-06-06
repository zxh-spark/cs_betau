#include "raylib.h"
#include "csbetau/game.h"

#include <math.h>
#include <string.h>

void DrawWeaponView(GameState *state)
{
    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();
    float recoil = state->player.recoilKick * 18.0f;
    float sway = sinf((float)GetTime() * 6.0f) * 2.0f;

    Color sleeve = (Color){ 74, 86, 94, 255 };
    Color glove = (Color){ 38, 44, 49, 255 };
    Color skin = (Color){ 202, 170, 142, 255 };
    Color steel = (Color){ 63, 71, 79, 255 };
    Color steelHi = (Color){ 88, 98, 107, 255 };

    Vector2 leftElbow = { width * 0.57f + sway, height - 10.0f + recoil };
    Vector2 leftHand = { width * 0.63f + sway, height - 66.0f + recoil };
    Vector2 rightElbow = { width * 0.90f + sway, height - 8.0f + recoil };
    Vector2 rightHand = { width * 0.78f + sway, height - 82.0f + recoil };

    DrawTriangle((Vector2){ leftElbow.x - 20.0f, leftElbow.y }, (Vector2){ leftHand.x - 18.0f, leftHand.y + 18.0f }, (Vector2){ leftHand.x + 10.0f, leftHand.y + 6.0f }, sleeve);
    DrawTriangle((Vector2){ leftElbow.x + 12.0f, leftElbow.y - 8.0f }, (Vector2){ leftElbow.x - 20.0f, leftElbow.y }, (Vector2){ leftHand.x + 10.0f, leftHand.y + 6.0f }, sleeve);
    DrawCircleV(leftHand, 16.0f, glove);
    DrawCircleV((Vector2){ leftHand.x + 4.0f, leftHand.y - 2.0f }, 9.0f, skin);

    DrawTriangle((Vector2){ rightElbow.x + 18.0f, rightElbow.y }, (Vector2){ rightHand.x + 18.0f, rightHand.y + 12.0f }, (Vector2){ rightHand.x - 16.0f, rightHand.y + 8.0f }, sleeve);
    DrawTriangle((Vector2){ rightElbow.x - 18.0f, rightElbow.y - 8.0f }, (Vector2){ rightElbow.x + 18.0f, rightElbow.y }, (Vector2){ rightHand.x - 16.0f, rightHand.y + 8.0f }, sleeve);
    DrawCircleV(rightHand, 17.0f, glove);
    DrawCircleV((Vector2){ rightHand.x - 2.0f, rightHand.y - 4.0f }, 9.0f, skin);

    if (strcmp(state->player.weapon.name, "M4A1-S") == 0)
    {
        DrawRectangle((int)(width * 0.61f + sway), (int)(height - 104.0f + recoil), 238, 24, steel);
        DrawRectangle((int)(width * 0.83f + sway), (int)(height - 100.0f + recoil), 108, 10, steelHi);
        DrawRectangle((int)(width * 0.69f + sway), (int)(height - 132.0f + recoil), 62, 16, steelHi);
        DrawRectangle((int)(width * 0.71f + sway), (int)(height - 79.0f + recoil), 32, 54, (Color){ 44, 48, 52, 255 });
        DrawRectangle((int)(width * 0.75f + sway), (int)(height - 92.0f + recoil), 70, 8, state->player.weapon.accent);
    }
    else if (strcmp(state->player.weapon.name, "AK-47") == 0)
    {
        DrawRectangle((int)(width * 0.60f + sway), (int)(height - 104.0f + recoil), 228, 24, steel);
        DrawTriangle((Vector2){ width * 0.77f + sway, height - 76.0f + recoil }, (Vector2){ width * 0.81f + sway, height - 16.0f + recoil }, (Vector2){ width * 0.72f + sway, height - 34.0f + recoil }, (Color){ 104, 70, 46, 255 });
        DrawRectangle((int)(width * 0.66f + sway), (int)(height - 132.0f + recoil), 54, 14, steelHi);
        DrawRectangle((int)(width * 0.73f + sway), (int)(height - 92.0f + recoil), 64, 8, state->player.weapon.accent);
        DrawRectangle((int)(width * 0.58f + sway), (int)(height - 98.0f + recoil), 40, 14, (Color){ 114, 78, 54, 255 });
    }
    else
    {
        DrawRectangle((int)(width * 0.55f + sway), (int)(height - 120.0f + recoil), 320, 18, steel);
        DrawRectangle((int)(width * 0.68f + sway), (int)(height - 145.0f + recoil), 104, 18, steelHi);
        DrawRectangle((int)(width * 0.72f + sway), (int)(height - 100.0f + recoil), 38, 58, (Color){ 48, 54, 60, 255 });
        DrawRectangle((int)(width * 0.59f + sway), (int)(height - 102.0f + recoil), 48, 16, (Color){ 82, 58, 42, 255 });
        DrawRectangle((int)(width * 0.78f + sway), (int)(height - 96.0f + recoil), 78, 8, state->player.weapon.accent);
    }

    DrawRectangle((int)(width * 0.61f + sway), (int)(height - 108.0f + recoil), 28, 8, Fade(WHITE, 0.16f));
}

void DrawCrosshair(GameState *state)
{
    float cx = (float)GetScreenWidth() * 0.5f;
    float cy = (float)GetScreenHeight() * 0.5f;
    float spread = 8.0f + state->player.weapon.spread * 500.0f + state->player.recoilKick * 8.0f;
    Color tint = (Color){ 240, 240, 240, 235 };
    DrawLineEx((Vector2){ cx - spread, cy }, (Vector2){ cx - 3.0f, cy }, 2.0f, tint);
    DrawLineEx((Vector2){ cx + 3.0f, cy }, (Vector2){ cx + spread, cy }, 2.0f, tint);
    DrawLineEx((Vector2){ cx, cy - spread }, (Vector2){ cx, cy - 3.0f }, 2.0f, tint);
    DrawLineEx((Vector2){ cx, cy + 3.0f }, (Vector2){ cx, cy + spread }, 2.0f, tint);
}
