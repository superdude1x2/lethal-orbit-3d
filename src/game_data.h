#pragma once
#include <cstdint>
#include <cstddef>

namespace ns {

// Screen dimensions
constexpr float TOP_W = 400.0f;
constexpr float TOP_H = 240.0f;
constexpr float BOT_W = 320.0f;
constexpr float BOT_H = 240.0f;

// Virtual arena sizes (Top screen camera follows player smoothly in large modes)
constexpr float CLASSIC_W   = 400.0f;
constexpr float CLASSIC_H   = 240.0f;
constexpr float LARGE_W     = 760.0f;
constexpr float LARGE_H     = 480.0f;
constexpr float COLOSSEUM_W = 540.0f;
constexpr float COLOSSEUM_H = 340.0f;

// Fixed pool caps (zero heap fragmentation on New 3DS!)
constexpr int MAX_ENEMIES        = 128;
constexpr int MAX_BULLETS        = 160;
constexpr int MAX_ENEMY_BULLETS  = 160;
constexpr int MAX_GEMS           = 200;
constexpr int MAX_PARTICLES      = 180;
constexpr int MAX_SHOCKWAVES     = 24;
constexpr int MAX_FLOATING_TEXT  = 24;
constexpr int MAX_DRONES         = 16;
constexpr int MAX_BOSS_DRONES    = 32;
constexpr int MAX_ANCHORS        = 8;
constexpr int MAX_OBSTACLES      = 96;
constexpr int MAX_STARS          = 64;

constexpr int NUM_SKINS        = 15;
constexpr int NUM_HATS         = 15;
constexpr int NUM_UPGRADES     = 16;
constexpr int NUM_BESTIARY     = 7;
constexpr int NUM_ACHIEVEMENTS = 12;
constexpr int NUM_MODES        = 5;

constexpr uint32_t SAVE_MAGIC   = 0x4E533344u; // "NS3D"
constexpr uint32_t SAVE_VERSION = 2u;

struct ColorRGB {
    uint8_t r, g, b;
};

enum ArenaMode : int {
    MODE_CLASSIC    = 0,
    MODE_FULLSCREEN = 1,
    MODE_CORNERS    = 2,
    MODE_MAZE       = 3,
    MODE_COLOSSEUM  = 4
};

enum UpgradeId : int {
    UPG_REPAIR = 0,
    UPG_PLATING,
    UPG_THRUSTERS,
    UPG_OVERCLOCK,
    UPG_MULTISHOT,
    UPG_EXPAND,
    UPG_ORBITAL,
    UPG_MAGNET,
    UPG_SPIN,
    UPG_PHALANX,
    UPG_SUB_SHIELD,
    UPG_DRONE,
    UPG_NEON_BEAM,
    UPG_NANO_REGEN,
    UPG_VOID_ANCHOR,
    UPG_COMPACT_SHIELD
};

enum EnemyType : int {
    ENEMY_SCRAPPER = 0,
    ENEMY_HUNTER,
    ENEMY_BRUTE,
    ENEMY_JUGGERNAUT,
    ENEMY_VOID_CALLER,
    ENEMY_AEGIS,
    ENEMY_DREADNOUGHT
};

enum ScreenState : int {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_LEVELUP,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_WARDROBE,
    STATE_ACHIEVEMENTS,
    STATE_ARCHIVE,
    STATE_BESTIARY,
    STATE_SAVES
};

struct SkinDef {
    const char* id;
    const char* name;
    int32_t cost;
    ColorRGB core;
    ColorRGB glow;
    ColorRGB thrust;
    ColorRGB rim;
};

struct HatDef {
    const char* id;
    const char* name;
    int32_t cost;
};

struct UpgradeDef {
    const char* shortName;
    const char* fullName;
    const char* desc;
    const char* evoDesc;
    bool hasEvo;
};

struct BestiaryDef {
    const char* name;
    const char* hpLabel;
    const char* spdLabel;
    const char* behLabel;
    const char* desc;
    ColorRGB color;
};

struct AchievementDef {
    const char* id;
    const char* name;
    const char* desc;
    int32_t target;
};

// Persistent save data (plain POD, fixed layout + CRC32)
struct SaveData {
    uint32_t magic;
    uint32_t version;
    int32_t bits;
    int32_t hpLvl;
    int32_t spdLvl;
    int32_t rateLvl;
    int32_t bitLvl;
    int32_t magLvl;
    int32_t statsKills;
    int32_t statsBits;
    int32_t statsMaxSurvive;
    int32_t statsBosses;
    int32_t statsEvos;
    uint32_t achMask;
    uint32_t unlockedSkinsMask;
    int32_t equippedSkin;
    uint32_t unlockedHatsMask;
    int32_t equippedHat;
    uint8_t unlockedDash;
    uint8_t unlockedSlow;
    uint8_t unlockedEmp;
    uint8_t preferredMode;
    uint32_t seenAbilsMask;
    uint32_t seenEnemiesMask;
    uint32_t enemyKills[NUM_BESTIARY];
    uint32_t crc32;
};

// Canonical tables
extern const char* const kModeNames[NUM_MODES];
extern const SkinDef kSkins[NUM_SKINS];
extern const HatDef kHats[NUM_HATS];
extern const UpgradeDef kUpgrades[NUM_UPGRADES];
extern const BestiaryDef kBestiary[NUM_BESTIARY];
extern const AchievementDef kAchievements[NUM_ACHIEVEMENTS];

// Pure helpers matching index.html verbatim
int32_t getRequiredXpForLevel(int level);
int32_t getMetaCost(int lvl, int baseCost);
bool isDarkSkin(int skinIdx);
ColorRGB getEvoColor(int skinIdx);
ColorRGB getEvoLight(int skinIdx);
int32_t getAchievementProgress(const SaveData& s, int idx);

// Checksummed save helpers
uint32_t computeSaveCrc(const SaveData& s);
void initDefaultSave(SaveData& s);
bool validateSave(const SaveData& s);
bool saveToFile(const SaveData& s, const char* path);
bool loadFromFile(SaveData& s, const char* path);

} // namespace ns
