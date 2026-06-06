#ifndef CSBETAU_TYPES_H
#define CSBETAU_TYPES_H

#include "csbetau/config.h"
#include "raylib.h"

#include <stdbool.h>

typedef enum GameScreen
{
    SCREEN_MAIN_MENU = 0,
    SCREEN_PLAYING,
    SCREEN_PAUSED
} GameScreen;

typedef enum SurfaceType
{
    SURFACE_CONCRETE = 0,
    SURFACE_METAL,
    SURFACE_CRATE,
    SURFACE_ACCENT
} SurfaceType;

typedef struct BoxObstacle
{
    BoundingBox box;
    SurfaceType surface;
} BoxObstacle;

typedef struct Projectile
{
    bool active;
    Vector3 position;
    Vector3 velocity;
    float radius;
    float life;
    float damage;
    Color tint;
} Projectile;

typedef struct Particle
{
    bool active;
    Vector3 position;
    Vector3 velocity;
    float life;
    float size;
    Color tint;
} Particle;

typedef struct Weapon
{
    const char *name;
    int magazineSize;
    int reserveAmmo;
    float fireDelay;
    float spread;
    float projectileSpeed;
    int damage;
    Color accent;
    bool automatic;
} Weapon;

typedef struct Player
{
    Vector3 position;
    float yaw;
    float pitch;
    int health;
    int armor;
    int ammo;
    int reserveAmmo;
    float fireCooldown;
    float reloadTimer;
    float recoilKick;
    Weapon weapon;
} Player;

typedef struct Enemy
{
    bool active;
    Vector3 position;
    Vector3 velocity;
    int health;
    float thinkTimer;
    float fireTimer;
    float alertness;
    float facingAngle;
} Enemy;

typedef struct AudioTone
{
    Sound sound;
    bool valid;
} AudioTone;

typedef struct AudioPack
{
    AudioTone rifle;
    AudioTone sniper;
    AudioTone hit;
    AudioTone enemy;
    AudioTone reload;
    AudioTone menuMove;
    AudioTone menuConfirm;
} AudioPack;

typedef struct GameState
{
    GameScreen screen;
    bool mouseCaptured;
    bool pendingFire;
    bool pendingReload;
    bool pendingResume;
    int menuSelection;
    bool runningRound;
    int kills;
    int cash;
    float roundTime;
    float messageTimer;
    char message[96];
    Camera3D camera;
    Player player;
    Enemy enemies[MAX_ENEMIES];
    Projectile projectiles[MAX_PROJECTILES];
    Particle particles[MAX_PARTICLES];
    BoxObstacle walls[MAX_WALLS];
    int wallCount;
    Texture2D concreteTexture;
    Texture2D metalTexture;
    Texture2D crateTexture;
    Texture2D floorTexture;
    Texture2D emissiveTexture;
    Texture2D tacticalTexture;
    AudioPack audio;
    Model enemyModel;
    bool enemyModelLoaded;
    ModelAnimation *enemyAnimations;
    int enemyAnimationCount;
    float enemyAnimationFrame;
    float enemyModelScale;
    float enemyModelYOffset;
    float enemyModelYawOffset;
} GameState;

#endif
