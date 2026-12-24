#include "game_data.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace ns {

const char* const kModeNames[NUM_MODES] = {
    "CLASSIC",
    "FULL SCREEN",
    "CORNERS",
    "MAZE",
    "COLOSSEUM"
};

const SkinDef kSkins[NUM_SKINS] = {
    { "DEFAULT",       "Default Blue",     0,       {224,238,255}, {100,180,255}, { 68,136,255}, {255,255,255} },
    { "CRIMSON",       "Crimson Red",      5000,    {255,224,224}, {255,100,100}, {255, 68, 68}, {255,170,170} },
    { "EMERALD",       "Emerald Green",    5000,    {224,255,224}, {100,255,100}, { 68,255, 68}, {170,255,170} },
    { "GOLD",          "Royal Gold",       25000,   {255,255,224}, {255,255,100}, {255,255, 68}, {255,255,170} },
    { "AMETHYST",      "Amethyst Purple",  45000,   {240,224,255}, {180,  0,255}, {170,  0,255}, {238,187,255} },
    { "NEBULA",        "Deep Nebula",      75000,   { 42,  0, 79}, {255,  0,255}, {255,  0,255}, {255,136,255} },
    { "STEALTH",       "Stealth Black",    100000,  { 20, 20, 24}, {255,  0,  0}, {255,  0,  0}, {140, 20, 20} },
    { "INFERNO",       "Blazing Inferno",  150000,  {255,255,255}, {255, 50,  0}, {255,170,  0}, {255, 85,  0} },
    { "SOLAR",         "Solar Flare",      200000,  {255,238,221}, {255,150,  0}, {255,136,  0}, {255,221,170} },
    { "GHOST",         "Phantom White",    250000,  {255,255,255}, {220,235,255}, {221,221,221}, {255,255,255} },
    { "CYBERPUNK",     "Neon Cyberpunk",   350000,  {255,255,  0}, {255,  0,128}, {255,  0,128}, {255,  0,255} },
    { "MATRIX",        "Matrix Glitch",    500000,  {  0, 34,  0}, {  0,255,  0}, {  0,255,  0}, {  0,170,  0} },
    { "GLACIER",       "Absolute Glacier", 750000,  {224,255,255}, {200,255,255}, {255,255,255}, {204,255,255} },
    { "ABYSSAL",       "Abyssal Void",     1000000, {  6,  6, 12}, { 80, 40,140}, { 30, 10, 60}, { 60, 60, 90} },
    { "BOUNTY_HUNTER", "Bounty Hunter",    1500000, {255,102,  0}, {  0,255,100}, {  0,255,136}, {204, 34,  0} }
};

const HatDef kHats[NUM_HATS] = {
    { "NONE",        "No Hat",          0 },
    { "TOP_HAT",     "Retro Top Hat",   5000 },
    { "PIRATE",      "Pirate Captain",  10000 },
    { "VIKING",      "Viking Helm",     25000 },
    { "CAT_EARS",    "Neko Visor",      50000 },
    { "WIZARD",      "Star Wizard",     75000 },
    { "CHEF",        "Sous Chef",       100000 },
    { "SOMBRERO",    "Space Sombrero",  150000 },
    { "BEANIE",      "Propeller Beanie",200000 },
    { "HALO",        "Cyber Halo",      250000 },
    { "SAMURAI",     "Shogun Kabuto",   350000 },
    { "ASTRONAUT",   "Astro Dome",      500000 },
    { "DEMON",       "Abyssal Horns",   750000 },
    { "CROWN",       "Neon Crown",      850000 },
    { "MILLIONAIRE", "The Millionaire", 1000000 }
};

const UpgradeDef kUpgrades[NUM_UPGRADES] = {
    { "REPAIR",    "STRUCTURAL REPAIR",   "Heal +50 Integrity.",                    "N/A",                                  false },
    { "PLATING",   "HULL PLATING",        "Max HP +20 & heal +20.",                 "Adds reflective armor aura.",          true  },
    { "THRUSTERS", "OVERDRIVE THRUSTERS", "Acceleration +15%.",                     "Unlocks [A] Tactical Teleport.",       true  },
    { "OVERCLOCK", "SYSTEM OVERCLOCK",    "Fire rate +20% this run.",               "Shots lock-on to Boss targets.",       true  },
    { "MULTISHOT", "KINETIC CLUSTER",     "Extra lateral auto-lock bullet.",        "Bullets deal 3x damage.",              true  },
    { "EXPAND",    "GRAV EXPANSION",      "Orbitals push further out.",             "Orbitals can insta-crush foes.",       true  },
    { "ORBITAL",   "ORBITAL BLADES",      "Add an extra energy blade.",             "Blades orbit faster & deal 3x dmg.",   true  },
    { "MAGNET",    "MAGNETIC FIELD",      "Pickup gravity radius +30px.",           "Global pickup + passive XP gain.",     true  },
    { "SPIN",      "CENTRIFUGE DRIVE",    "Blade loop speed +30%.",                 "Orbitals deflect enemy shots.",        true  },
    { "PHALANX",   "PHALANX SHIELD",      "Directional shield (C-Stick aim).",      "Reflects shots back at enemies.",      true  },
    { "SUB-SHIELD","SUB-SHIELD",          "Fast inner counter-rotating node.",      "Barriers deal 3x damage.",             true  },
    { "DRONE",     "INTERCEPTOR DRONE",   "Deploy companion gun drone.",            "Drones deal 3x damage.",               true  },
    { "NEON BEAM", "NEON BEAM",           "C-Stick aimed energy pointer.",          "Beam deals 3x damage & thickens.",     true  },
    { "NANO-REGEN","NANO-REGEN",          "Hull auto-repair +1.0 HP/s.",            "Doubles active regen speed.",          true  },
    { "VOID ANCHOR","VOID ANCHOR",        "Singularity every 12s pulls foes.",      "Crushes basic enemies instantly.",     true  },
    { "COMPACT",   "COMPACT SHIELDING",   "Hitbox -18%. Costs -10 Max HP.",         "N/A",                                  false }
};

const BestiaryDef kBestiary[NUM_BESTIARY] = {
    { "SCRAPPER",     "LOW",    "MED",    "SWARM",   "Basic pursuing drone. Dangerous in swarms.",     {255, 80,100} },
    { "HUNTER",       "MED",    "HIGH",   "PURSUE",  "Fast interceptor chassis that rushes in.",       {255,140, 40} },
    { "BRUTE",        "HIGH",   "LOW",    "TANK",    "Heavy armor plating resists kinetic fire.",      {180, 60,255} },
    { "JUGGERNAUT",   "V.HIGH", "V.LOW",  "SIEGE",   "Massive armored crawler with huge HP.",          {255, 40,140} },
    { "VOID SNIPER",  "LOW",    "STATIC", "RANGED",  "Tracks player and fires fast void rounds.",      {190,  0,255} },
    { "AEGIS SUPPORT","HIGH",   "MED",    "SHIELD",  "Projects shield aura onto nearby drones.",       {  0,220,255} },
    { "DREADNOUGHT",  "BOSS",   "VARIES", "COMPLEX", "Apex boss with shields, beams & drones.",        {255, 20, 60} }
};

const AchievementDef kAchievements[NUM_ACHIEVEMENTS] = {
    { "KILL_100",    "First Blood",     "Destroy 100 hostiles.",           100 },
    { "KILL_5000",   "Exterminator",    "Destroy 5,000 hostiles.",         5000 },
    { "KILL_50000",  "Genocide",        "Destroy 50,000 hostiles.",        50000 },
    { "SURVIVE_300", "Endurance",       "Survive 300s in one run.",        300 },
    { "SURVIVE_600", "Void Walker",     "Survive 600s in one run.",        600 },
    { "BOSS_1",      "Giant Slayer",    "Defeat 1 Dreadnought Boss.",      1 },
    { "BOSS_10",     "Apex Predator",   "Defeat 10 Dreadnought Bosses.",   10 },
    { "BITS_10K",    "Sub-Space Miner", "Collect 10,000 total Bits.",      10000 },
    { "BITS_1M",     "The 1%",          "Collect 1,000,000 total Bits.",   1000000 },
    { "EVO_1",       "Maximum Power",   "Evolve a weapon to Level 10.",    1 },
    { "SKINS_5",     "Fashionable",     "Unlock 5 Chassis Skins.",         5 },
    { "SKINS_ALL",   "Completionist",   "Unlock all 15 Chassis Skins.",    15 }
};

int32_t getRequiredXpForLevel(int level) {
    if (level <= 40) {
        return 5 + (level - 1) * 7;
    }
    int delta = level - 40;
    double baseXPAt40 = 5.0 + (40 - 1) * 7.0;
    return static_cast<int32_t>(std::floor(baseXPAt40 + std::pow(1.35, delta) * 35.0 + delta * 150.0));
}

int32_t getMetaCost(int lvl, int baseCost) {
    return static_cast<int32_t>(std::floor(baseCost + (lvl * 25.0) + std::pow(static_cast<double>(lvl), 1.8) * 2.0));
}

bool isDarkSkin(int skinIdx) {
    // STEALTH = 6, ABYSSAL = 13
    return skinIdx == 6 || skinIdx == 13;
}

ColorRGB getEvoColor(int skinIdx) {
    return isDarkSkin(skinIdx) ? ColorRGB{255, 0, 51} : ColorRGB{255, 170, 0};
}

ColorRGB getEvoLight(int skinIdx) {
    return isDarkSkin(skinIdx) ? ColorRGB{255, 153, 170} : ColorRGB{255, 255, 170};
}

static int countBitsU32(uint32_t v) {
    int c = 0;
    while (v) {
        v &= (v - 1u);
        c++;
    }
    return c;
}

int32_t getAchievementProgress(const SaveData& s, int idx) {
    switch (idx) {
        case 0: case 1: case 2: return s.statsKills;
        case 3: case 4:         return s.statsMaxSurvive;
        case 5: case 6:         return s.statsBosses;
        case 7: case 8:         return s.statsBits;
        case 9:                 return s.statsEvos;
        case 10: case 11:       return countBitsU32(s.unlockedSkinsMask & ((1u << NUM_SKINS) - 1u));
        default:                return 0;
    }
}

uint32_t computeSaveCrc(const SaveData& s) {
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&s);
    const size_t len = offsetof(SaveData, crc32);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= bytes[i];
        for (int b = 0; b < 8; ++b) {
            if (crc & 1u) crc = (crc >> 1) ^ 0xEDB88320u;
            else          crc >>= 1;
        }
    }
    return ~crc;
}

void initDefaultSave(SaveData& s) {
    std::memset(&s, 0, sizeof(s));
    s.magic = SAVE_MAGIC;
    s.version = SAVE_VERSION;
    s.unlockedSkinsMask = 1u; // DEFAULT
    s.unlockedHatsMask = 1u;  // NONE
    s.equippedSkin = 0;
    s.equippedHat = 0;
    s.preferredMode = MODE_CLASSIC;
    s.crc32 = computeSaveCrc(s);
}

bool validateSave(const SaveData& s) {
    if (s.magic != SAVE_MAGIC) return false;
    if (s.version != SAVE_VERSION) return false;
    if (s.crc32 != computeSaveCrc(s)) return false;
    if (s.equippedSkin < 0 || s.equippedSkin >= NUM_SKINS) return false;
    if (s.equippedHat < 0 || s.equippedHat >= NUM_HATS) return false;
    if (s.preferredMode >= NUM_MODES) return false;
    return true;
}

static void ensureParentDir(const char* path) {
    // Best-effort mkdir for each '/' segment (handles sdmc:/3ds/neon_survivor/save.dat)
    char tmp[256];
    std::strncpy(tmp, path, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    char* start = std::strchr(tmp, ':');
    start = start ? (start + 1) : tmp;
    if (*start == '/') ++start;
    for (char* p = start; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0777);
            *p = '/';
        }
    }
}

bool saveToFile(const SaveData& s, const char* path) {
    ensureParentDir(path);
    SaveData copy = s;
    copy.magic = SAVE_MAGIC;
    copy.version = SAVE_VERSION;
    copy.crc32 = computeSaveCrc(copy);
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    size_t written = std::fwrite(&copy, sizeof(SaveData), 1, f);
    std::fclose(f);
    return written == 1;
}

namespace {
struct SaveDataV1 {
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
    uint32_t crc32;
};

static uint32_t computeV1Crc(const SaveDataV1& s) {
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&s);
    const size_t len = offsetof(SaveDataV1, crc32);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= bytes[i];
        for (int b = 0; b < 8; ++b) {
            if (crc & 1u) crc = (crc >> 1) ^ 0xEDB88320u;
            else          crc >>= 1;
        }
    }
    return ~crc;
}
} // namespace

bool loadFromFile(SaveData& s, const char* path) {
    FILE* f = std::fopen(path, "rb");
    if (!f) {
        initDefaultSave(s);
        return false;
    }
    uint8_t raw[sizeof(SaveData)];
    std::memset(raw, 0, sizeof(raw));
    size_t bytesRead = std::fread(raw, 1, sizeof(SaveData), f);
    std::fclose(f);

    if (bytesRead == sizeof(SaveData)) {
        SaveData tmp;
        std::memcpy(&tmp, raw, sizeof(SaveData));
        if (validateSave(tmp)) {
            s = tmp;
            return true;
        }
    } else if (bytesRead == sizeof(SaveDataV1)) {
        SaveDataV1 v1;
        std::memcpy(&v1, raw, sizeof(SaveDataV1));
        if (v1.magic == SAVE_MAGIC && v1.version == 1u && v1.crc32 == computeV1Crc(v1) &&
            v1.equippedSkin >= 0 && v1.equippedSkin < NUM_SKINS &&
            v1.equippedHat >= 0 && v1.equippedHat < NUM_HATS &&
            v1.preferredMode < NUM_MODES) {
            initDefaultSave(s);
            s.bits = v1.bits;
            s.hpLvl = v1.hpLvl;
            s.spdLvl = v1.spdLvl;
            s.rateLvl = v1.rateLvl;
            s.bitLvl = v1.bitLvl;
            s.magLvl = v1.magLvl;
            s.statsKills = v1.statsKills;
            s.statsBits = v1.statsBits;
            s.statsMaxSurvive = v1.statsMaxSurvive;
            s.statsBosses = v1.statsBosses;
            s.statsEvos = v1.statsEvos;
            s.achMask = v1.achMask;
            s.unlockedSkinsMask = v1.unlockedSkinsMask;
            s.equippedSkin = v1.equippedSkin;
            s.unlockedHatsMask = v1.unlockedHatsMask;
            s.equippedHat = v1.equippedHat;
            s.unlockedDash = v1.unlockedDash;
            s.unlockedSlow = v1.unlockedSlow;
            s.unlockedEmp = v1.unlockedEmp;
            s.preferredMode = v1.preferredMode;
            s.seenAbilsMask = v1.seenAbilsMask;
            s.seenEnemiesMask = v1.seenEnemiesMask;
            // Preserve Dreadnought unlock if player already defeated a boss on v1 save
            if (v1.statsBosses > 0) {
                s.enemyKills[ENEMY_DREADNOUGHT] = static_cast<uint32_t>(v1.statsBosses);
            }
            s.crc32 = computeSaveCrc(s);
            return true;
        }
    }

    initDefaultSave(s);
    return false;
}

} // namespace ns
