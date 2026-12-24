#pragma once
#include "game_data.h"
#include <cstdint>

namespace ns {

struct InputState {
    float moveX = 0.0f;   // -1..1 (Circle Pad + D-Pad)
    float moveY = 0.0f;   // -1..1
    float aimX  = 0.0f;   // -1..1 (C-Stick)
    float aimY  = 0.0f;   // -1..1
    bool aimActive = false;

    bool pressedA      = false;
    bool pressedB      = false;
    bool pressedX      = false;
    bool pressedY      = false;
    bool pressedL      = false;
    bool pressedR      = false;
    bool pressedZL     = false;
    bool pressedZR     = false;
    bool pressedStart  = false;
    bool pressedSelect = false;
    bool pressedUp     = false;
    bool pressedDown   = false;
    bool pressedLeft   = false;
    bool pressedRight  = false;

    bool touchDown     = false;
    bool touchJustDown = false;
    int  touchX        = 0;
    int  touchY        = 0;
};

enum SfxEvent : uint32_t {
    SFX_NONE       = 0,
    SFX_SHOOT      = 1u << 0,
    SFX_HIT        = 1u << 1,
    SFX_KILL       = 1u << 2,
    SFX_GEM        = 1u << 3,
    SFX_LEVELUP    = 1u << 4,
    SFX_DASH       = 1u << 5,
    SFX_SLOW       = 1u << 6,
    SFX_EMP        = 1u << 7,
    SFX_BOSS       = 1u << 8,
    SFX_PLAYER_HIT = 1u << 9,
    SFX_UI_OK      = 1u << 10,
    SFX_UI_ERR     = 1u << 11,
    SFX_TELEPORT   = 1u << 12
};

struct Obstacle {
    float x, y, w, h;
};

struct Star {
    float x, y, speed, size;
    uint8_t bright;
};

struct Player {
    float x, y, vx, vy;
    float size;
    float accel;
    float drag;
    float fireRate;
    float fireTimer;
    float aimAngle;
    float beamAngle;
    float orbitAngle;
    float subOrbitAngle;
    float orbitalDist;
    float spinRate;
    float magnetRadius;
    float invulnTimer;
    float hitFlash;
    float dashTimer;
    float tpCooldown;
    int multishotCount;
    int magnetUpgrades;
};

struct Enemy {
    int type;
    float x, y, vx, vy;
    float size;
    float hp, maxHp;
    float speed;
    float fireTimer;
    float hitFlash;
    bool shielded;
    bool isBoss;
    // Boss extras
    int bossTier;
    int bossOrbitals;
    int bossSubShields;
    int bossMultishot;
    int bossBeamLevel;
    int bossDronesCount;
    int bossSnipers;
    float bossRegenRate;
    float bossOrbitAngle;
    float bossBeamAngle;
    float bossDroneTimer;
    float bossSniperTimer;
    char bossAbilText[48];
};

struct Bullet {
    float x, y, vx, vy;
    float size;
    float dmg;
    int life;
    bool homingBoss;
    bool reflected;
    ColorRGB color;
};

struct EnemyBullet {
    float x, y, vx, vy;
    float size;
    float dmg;
    int life;
    bool fromSniper;
};

struct Gem {
    float x, y, vx, vy;
    int xp;
    int bits;
    bool isBitOnly;
};

struct Particle {
    float x, y, vx, vy;
    float size;
    int life, maxLife;
    ColorRGB color;
};

struct Shockwave {
    float x, y;
    float radius, maxRadius;
    int life, maxLife;
    ColorRGB color;
};

struct FloatingText {
    float x, y, vy;
    int life, maxLife;
    char text[16];
    ColorRGB color;
};

struct Drone {
    float x, y, vx, vy;
    float offsetX, offsetY;
    float fireTimer, fireRate;
};

struct BossDrone {
    float x, y, vx, vy;
    int ownerBossIdx;
    float offsetX, offsetY;
    float hp, fireTimer;
};

struct VoidAnchor {
    float x, y;
    float radius;
    int life, maxLife;
};

struct GameSim {
    // Persistent save & 3 save slots
    SaveData save;
    SaveData slotPreviews[3];
    int activeSlot = 0;           // 0, 1, 2
    int saveSlotCursor = 0;       // 0..2
    int confirmDeleteSlot = -1;   // -1 = none, 0..2 = awaiting confirm
    int pendingSlotSwitch = -1;   // handled by main.cpp
    int pendingSlotDelete = -1;   // handled by main.cpp
    bool saveDirty = false;

    // UI state
    ScreenState state = STATE_TITLE;
    ArenaMode mode = MODE_CLASSIC;
    int menuCursor = 0;
    int levelUpCursor = 0;
    int levelUpChoices[3] = {0, 1, 2};
    int wardrobeTab = 0;      // 0=Skins, 1=Hats
    int wardrobeScroll = 0;
    int wardrobeCursor = 0;
    int archiveCursor = 0;
    int bestiaryCursor = 0;
    int achScroll = 0;
    int shopCursor = 0;
    int pauseCursor = 0;

    // Toast
    int toastAchIdx = -1;
    int toastTimer = 0;

    // Arena dimensions & camera
    float arenaW = CLASSIC_W;
    float arenaH = CLASSIC_H;
    float camX = 0.0f;
    float camY = 0.0f;

    // Run stats & timers
    bool autoStack = false;
    bool fastForward = false;
    int frames = 0;
    float runTimeSec = 0.0f;
    float hp = 100.0f;
    float maxHp = 100.0f;
    int level = 1;
    int32_t xp = 0;
    int32_t nextXp = 5;
    int32_t runKills = 0;
    int32_t runBits = 0;
    int32_t bossesSpawnedCount = 0;
    int32_t bossesDefeated = 0;
    int32_t nextBossThreshold = 60; // seconds! Boss 1 at 60s, Boss 2 at 120s, etc.
    uint32_t unlockedUpgradesMask = 0;
    int forceChoiceQueue[8] = {};
    int forceChoiceCount = 0;
    float spawnTimer = 0.0f;
    float anchorTimer = 0.0f;
    float regenRate = 0.0f;
    int orbitalsCount = 0;
    int subShieldCount = 0;
    int deflectorLevel = 0;
    int beamLevel = 0;
    int anchorLevel = 0;
    int inRunSpeedUpgrades = 0;
    int uLevels[NUM_UPGRADES] = {};

    // Active meta abilities cooldowns
    int dashCd = 0;   // max 180
    int slowCd = 0;   // max 900
    int slowActive = 0;
    int empCd = 0;    // max 1500

    // Juice
    float shake = 0.0f;
    int hitStop = 0;
    uint32_t sfxEvents = 0;
    uint32_t rngState = 0x1337C0DEu;

    // Player & entity pools
    Player player;
    Enemy enemies[MAX_ENEMIES];
    int enemyCount = 0;

    Bullet bullets[MAX_BULLETS];
    int bulletCount = 0;

    EnemyBullet enemyBullets[MAX_ENEMY_BULLETS];
    int enemyBulletCount = 0;

    Gem gems[MAX_GEMS];
    int gemCount = 0;

    Particle particles[MAX_PARTICLES];
    int particleCount = 0;

    Shockwave shockwaves[MAX_SHOCKWAVES];
    int shockwaveCount = 0;

    FloatingText floatingTexts[MAX_FLOATING_TEXT];
    int floatingTextCount = 0;

    Drone drones[MAX_DRONES];
    int droneCount = 0;

    BossDrone bossDrones[MAX_BOSS_DRONES];
    int bossDroneCount = 0;

    VoidAnchor anchors[MAX_ANCHORS];
    int anchorCount = 0;

    Obstacle obstacles[MAX_OBSTACLES];
    int obstacleCount = 0;

    Star stars[MAX_STARS];

    // Lifecycle
    void init(const SaveData& initialSave);
    void startRun();
    void setMode(ArenaMode m);
    void buildArena();
    void update(const InputState& in);

    // Economy / Meta actions
    bool buyMetaUpgrade(int type); // 0=hp, 1=spd, 2=rate, 3=bit, 4=mag
    bool buyAbility(int type);     // 0=dash(1000), 1=slow(250000), 2=emp(500000)
    bool selectOrBuySkin(int idx);
    bool selectOrBuyHat(int idx);
    void applyUpgrade(int upgId);
    void checkAchievements();
    void triggerLevelUp();
    void triggerGameOver();
    void resetSave();

    // Helpers
    float randf();
    int randInt(int minVal, int maxVal);
    static int getUpgradeUnlockBoss(int upgId);
    bool isUpgradeUnlocked(int upgId) const;
    bool isBossPresent() const;
    int getPrimaryBossIndex() const;
    void spawnParticles(float x, float y, int count, ColorRGB c, float speed = 2.2f);
    void addShockwave(float x, float y, float maxR, ColorRGB c);
    void addFloatingText(float x, float y, const char* text, ColorRGB c);
    void resolveCircleObstacles(float& x, float& y, float r);
    bool isInsideObstacle(float x, float y, float pad) const;
    void spawnEnemy(int forcedType = -1);
    void spawnBossWave();
    void killEnemy(int idx);

private:
    void stepSimulation(const InputState& in);
    void updateTitle(const InputState& in);
    void updateLevelUp(const InputState& in);
    void updatePaused(const InputState& in);
    void updateGameOver(const InputState& in);
    void updateWardrobe(const InputState& in);
    void updateAchievements(const InputState& in);
    void updateArchive(const InputState& in);
    void updateBestiary(const InputState& in);
    void updateSaves(const InputState& in);
    void updateBackgroundStars(float dt);
};

} // namespace ns
