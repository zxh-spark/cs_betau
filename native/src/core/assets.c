#include "raylib.h"
#include "raymath.h"
#include "csbetau/game.h"

#include <stddef.h>

static Image CreateCheckerMaterial(int size, Color a, Color b, Color c)
{
    Image image = GenImageColor(size, size, a);
    Color *pixels = (Color *)image.data;

    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            int idx = y * size + x;
            int block = ((x / 16) + (y / 16)) % 2;
            Color base = block == 0 ? a : b;
            int grain = ((x * 13 + y * 17) % 19) - 9;
            int r = Clamp(base.r + grain, 0, 255);
            int g = Clamp(base.g + grain, 0, 255);
            int bl = Clamp(base.b + grain, 0, 255);
            pixels[idx] = (Color){ (unsigned char)r, (unsigned char)g, (unsigned char)bl, 255 };

            if ((x % 32 == 0) || (y % 32 == 0))
            {
                pixels[idx] = c;
            }
        }
    }

    return image;
}

static Texture2D CreateTextureFromImage(Image image)
{
    Texture2D texture = LoadTextureFromImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
    UnloadImage(image);
    return texture;
}

void LoadRuntimeAssets(GameState *state)
{
    Image concrete = CreateCheckerMaterial(256, (Color){ 186, 182, 176, 255 }, (Color){ 166, 162, 156, 255 }, (Color){ 138, 134, 128, 255 });
    Image metal = CreateCheckerMaterial(256, (Color){ 158, 169, 178, 255 }, (Color){ 128, 138, 146, 255 }, (Color){ 208, 214, 219, 255 });
    Image crate = CreateCheckerMaterial(256, (Color){ 169, 122, 72, 255 }, (Color){ 148, 104, 61, 255 }, (Color){ 97, 67, 38, 255 });
    Image floor = CreateCheckerMaterial(256, (Color){ 173, 162, 145, 255 }, (Color){ 153, 143, 128, 255 }, (Color){ 119, 112, 99, 255 });
    Image emissive = GenImageColor(64, 64, (Color){ 255, 244, 214, 255 });
    Image tactical = CreateCheckerMaterial(256, (Color){ 84, 96, 102, 255 }, (Color){ 58, 66, 72, 255 }, (Color){ 126, 138, 106, 255 });

    state->concreteTexture = CreateTextureFromImage(concrete);
    state->metalTexture = CreateTextureFromImage(metal);
    state->crateTexture = CreateTextureFromImage(crate);
    state->floorTexture = CreateTextureFromImage(floor);
    state->emissiveTexture = CreateTextureFromImage(emissive);
    state->tacticalTexture = CreateTextureFromImage(tactical);

    BuildArena(state);
    InitAudioPack(&state->audio);
    state->enemyModelLoaded = false;
    state->enemyAnimations = NULL;
    state->enemyAnimationCount = 0;
    state->enemyAnimationFrame = 0.0f;
    state->enemyModelScale = 1.0f;
    state->enemyModelYOffset = 0.0f;
    state->enemyModelYawOffset = 180.0f;

    state->enemyModel = LoadModel(ENEMY_MODEL_PATH);
    if (state->enemyModel.meshCount > 0)
    {
        state->enemyModelLoaded = true;
        state->enemyModelScale = 0.95f;
        state->enemyModelYOffset = 0.0f;
        state->enemyModel.transform = MatrixMultiply(MatrixRotateY(PI), state->enemyModel.transform);

        for (int i = 0; i < state->enemyModel.materialCount; i++)
        {
            state->enemyModel.materials[i].maps[MATERIAL_MAP_ALBEDO].color = WHITE;
            SetMaterialTexture(&state->enemyModel.materials[i], MATERIAL_MAP_ALBEDO, state->tacticalTexture);
        }
    }
}

void UnloadRuntimeAssets(GameState *state)
{
    UnloadTexture(state->concreteTexture);
    UnloadTexture(state->metalTexture);
    UnloadTexture(state->crateTexture);
    UnloadTexture(state->floorTexture);
    UnloadTexture(state->emissiveTexture);
    UnloadTexture(state->tacticalTexture);

    if (state->enemyAnimations != NULL) UnloadModelAnimations(state->enemyAnimations, state->enemyAnimationCount);
    if (state->enemyModelLoaded) UnloadModel(state->enemyModel);

    UnloadAudioPack(&state->audio);
}
