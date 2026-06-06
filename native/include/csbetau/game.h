#ifndef CSBETAU_GAME_H
#define CSBETAU_GAME_H

#include "csbetau/config.h"
#include "csbetau/types.h"

void InitAudioPack(AudioPack *audio);
void UnloadAudioPack(AudioPack *audio);
void PlayTone(AudioTone tone);

void LoadRuntimeAssets(GameState *state);
void UnloadRuntimeAssets(GameState *state);

void BuildArena(GameState *state);

int ActiveEnemyCount(GameState *state);
void DrawWorld(GameState *state);
void DrawWeaponView(GameState *state);
void DrawCrosshair(GameState *state);
void DrawHud(GameState *state);
void DrawMenu(GameState *state);

#endif
