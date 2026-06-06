#include "raylib.h"
#include "csbetau/game.h"

#include <math.h>

static float RandomRange(float minValue, float maxValue)
{
    return minValue + ((float)GetRandomValue(0, 10000) / 10000.0f) * (maxValue - minValue);
}

static Wave MakeToneWave(float freqA, float freqB, float seconds, float noiseAmount, float gain)
{
    int sampleRate = 22050;
    int sampleCount = (int)(seconds * sampleRate);
    short *samples = (short *)MemAlloc(sizeof(short) * sampleCount);

    for (int i = 0; i < sampleCount; i++)
    {
        float t = (float)i / (float)sampleRate;
        float env = 1.0f - ((float)i / (float)sampleCount);
        env *= env;
        float sample = sinf(2.0f * PI * freqA * t) * 0.65f + sinf(2.0f * PI * freqB * t) * 0.35f;
        sample += RandomRange(-noiseAmount, noiseAmount) * env;
        sample *= env * gain;
        if (sample > 1.0f) sample = 1.0f;
        if (sample < -1.0f) sample = -1.0f;
        samples[i] = (short)(sample * 32000.0f);
    }

    Wave wave = { 0 };
    wave.frameCount = sampleCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;
    return wave;
}

static AudioTone LoadTone(float freqA, float freqB, float seconds, float noiseAmount, float gain)
{
    AudioTone tone = { 0 };
    Wave wave = MakeToneWave(freqA, freqB, seconds, noiseAmount, gain);
    tone.sound = LoadSoundFromWave(wave);
    tone.valid = true;
    MemFree(wave.data);
    return tone;
}

void PlayTone(AudioTone tone)
{
    if (tone.valid) PlaySound(tone.sound);
}

void InitAudioPack(AudioPack *audio)
{
    audio->rifle = LoadTone(145.0f, 90.0f, 0.10f, 0.28f, 0.85f);
    audio->sniper = LoadTone(90.0f, 55.0f, 0.17f, 0.22f, 1.0f);
    audio->hit = LoadTone(780.0f, 1080.0f, 0.08f, 0.02f, 0.35f);
    audio->enemy = LoadTone(120.0f, 70.0f, 0.09f, 0.16f, 0.60f);
    audio->reload = LoadTone(320.0f, 420.0f, 0.11f, 0.03f, 0.28f);
    audio->menuMove = LoadTone(660.0f, 720.0f, 0.05f, 0.01f, 0.18f);
    audio->menuConfirm = LoadTone(540.0f, 860.0f, 0.10f, 0.01f, 0.28f);
}

void UnloadAudioPack(AudioPack *audio)
{
    if (audio->rifle.valid) UnloadSound(audio->rifle.sound);
    if (audio->sniper.valid) UnloadSound(audio->sniper.sound);
    if (audio->hit.valid) UnloadSound(audio->hit.sound);
    if (audio->enemy.valid) UnloadSound(audio->enemy.sound);
    if (audio->reload.valid) UnloadSound(audio->reload.sound);
    if (audio->menuMove.valid) UnloadSound(audio->menuMove.sound);
    if (audio->menuConfirm.valid) UnloadSound(audio->menuConfirm.sound);
}
