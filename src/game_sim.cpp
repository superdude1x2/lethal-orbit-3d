#include "game_sim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ns {

static constexpr float kPi = 3.14159265358979323846f;
static constexpr float kTwoPi = 6.28318530717958647692f;

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float wrapAngleDiff(float target, float current) {
    float diff = target - current;
    while (diff > kPi) diff -= kTwoPi;
    while (diff < -kPi) diff += kTwoPi;
    return diff;
}

static float distPointToSegment(float px, float py, float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float lenSq = dx * dx + dy * dy;
    if (lenSq <= 0.0001f) {
        return std::sqrt((px - x1) * (px - x1) + (py - y1) * (py - y1));
    }
    float t = clampf(((px - x1) * dx + (py - y1) * dy) / lenSq, 0.0f, 1.0f);
    float cx = x1 + t * dx;
    float cy = y1 + t * dy;
    return std::sqrt((px - cx) * (px - cx) + (py - cy) * (py - cy));
}

float GameSim::randf() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return static_cast<float>(rngState & 0x00FFFFFFu) / 16777216.0f;
}

int GameSim::randInt(int minVal, int maxVal) {
    if (maxVal <= minVal) return minVal;
    return minVal + static_cast<int>(randf() * static_cast<float>(maxVal - minVal + 1));
}

void GameSim::init(const SaveData& initialSave) {
    save = initialSave;
    slotPreviews[activeSlot] = initialSave;
    saveDirty = false;
    mode = (save.preferredMode < NUM_MODES) ? static_cast<ArenaMode>(save.preferredMode) : MODE_CLASSIC;
    state = STATE_TITLE;
    menuCursor = 0;
    toastAchIdx = -1;
    toastTimer = 0;

    for (int i = 0; i < MAX_STARS; ++i) {
        stars[i].x = randf() * TOP_W;
        stars[i].y = randf() * TOP_H;
        stars[i].speed = 0.2f + randf() * 0.9f;
        stars[i].size = (i % 7 == 0) ? 2.0f : 1.0f;
        stars[i].bright = static_cast<uint8_t>(90 + randInt(0, 155));
    }

    buildArena();
    player.x = arenaW * 0.5f;
    player.y = arenaH * 0.5f;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.size = 7.5f;
    player.aimAngle = -kPi * 0.5f;
    player.beamAngle = -kPi * 0.5f;
    player.orbitAngle = 0.0f;
    player.subOrbitAngle = 0.0f;
}

void GameSim::setMode(ArenaMode m) {
    mode = m;
    save.preferredMode = static_cast<uint8_t>(m);
    saveDirty = true;
    buildArena();
}

void GameSim::buildArena() {
    obstacleCount = 0;
    if (mode == MODE_CLASSIC) {
        arenaW = CLASSIC_W;
        arenaH = CLASSIC_H;
    } else if (mode == MODE_COLOSSEUM) {
        arenaW = COLOSSEUM_W;
        arenaH = COLOSSEUM_H;
        // Symmetric colosseum pillars
        const float px[4] = {130.0f, 410.0f, 130.0f, 410.0f};
        const float py[4] = { 90.0f,  90.0f, 250.0f, 250.0f};
        for (int i = 0; i < 4; ++i) {
            obstacles[obstacleCount++] = {px[i] - 18.0f, py[i] - 18.0f, 36.0f, 36.0f};
        }
        obstacles[obstacleCount++] = {arenaW * 0.5f - 16.0f, arenaH * 0.5f - 70.0f, 32.0f, 16.0f};
        obstacles[obstacleCount++] = {arenaW * 0.5f - 16.0f, arenaH * 0.5f + 54.0f, 32.0f, 16.0f};
    } else if (mode == MODE_FULLSCREEN) {
        arenaW = LARGE_W;
        arenaH = LARGE_H;
    } else if (mode == MODE_CORNERS) {
        arenaW = LARGE_W;
        arenaH = LARGE_H;
        float t = 18.0f;
        float len = 105.0f;
        float m = 72.0f;
        // Top-left L
        obstacles[obstacleCount++] = {m, m, len, t};
        obstacles[obstacleCount++] = {m, m, t, len};
        // Top-right L
        obstacles[obstacleCount++] = {arenaW - m - len, m, len, t};
        obstacles[obstacleCount++] = {arenaW - m - t, m, t, len};
        // Bottom-left L
        obstacles[obstacleCount++] = {m, arenaH - m - t, len, t};
        obstacles[obstacleCount++] = {m, arenaH - m - len, t, len};
        // Bottom-right L
        obstacles[obstacleCount++] = {arenaW - m - len, arenaH - m - t, len, t};
        obstacles[obstacleCount++] = {arenaW - m - t, arenaH - m - len, t, len};
    } else { // MODE_MAZE
        arenaW = LARGE_W;
        arenaH = LARGE_H;
        const int cols = 5;
        const int rows = 3;
        const float cellW = arenaW / cols;
        const float cellH = arenaH / rows;
        const float wallT = 10.0f;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                // Keep center cell open for spawn
                if (r == 1 && c == 2) continue;
                float cx = c * cellW;
                float cy = r * cellH;
                if (c < cols - 1 && randf() < 0.42f && obstacleCount < MAX_OBSTACLES) {
                    obstacles[obstacleCount++] = {cx + cellW - wallT * 0.5f, cy + 28.0f, wallT, cellH - 56.0f};
                }
                if (r < rows - 1 && randf() < 0.42f && obstacleCount < MAX_OBSTACLES) {
                    obstacles[obstacleCount++] = {cx + 28.0f, cy + cellH - wallT * 0.5f, cellW - 56.0f, wallT};
                }
            }
        }
    }
    camX = clampf(arenaW * 0.5f - TOP_W * 0.5f, 0.0f, std::max(0.0f, arenaW - TOP_W));
    camY = clampf(arenaH * 0.5f - TOP_H * 0.5f, 0.0f, std::max(0.0f, arenaH - TOP_H));
}

int GameSim::getUpgradeUnlockBoss(int upgId) {
    switch (upgId) {
        case UPG_SUB_SHIELD:     return 1;
        case UPG_DRONE:          return 2;
        case UPG_NEON_BEAM:      return 3;
        case UPG_NANO_REGEN:     return 4;
        case UPG_COMPACT_SHIELD: return 5;
        case UPG_VOID_ANCHOR:    return 7;
        case UPG_PHALANX:        return 9;
        default:                 return 0; // Base 9 upgrades available from Level 1!
    }
}

bool GameSim::isUpgradeUnlocked(int upgId) const {
    if (upgId < 0 || upgId >= NUM_UPGRADES) return false;
    int req = getUpgradeUnlockBoss(upgId);
    if (req == 0) return true;
    return (unlockedUpgradesMask & (1u << upgId)) != 0 || bossesDefeated >= req;
}

void GameSim::startRun() {
    buildArena();
    enemyCount = 0;
    bulletCount = 0;
    enemyBulletCount = 0;
    gemCount = 0;
    particleCount = 0;
    shockwaveCount = 0;
    floatingTextCount = 0;
    droneCount = 0;
    bossDroneCount = 0;
    anchorCount = 0;

    std::memset(uLevels, 0, sizeof(uLevels));
    frames = 0;
    runTimeSec = 0.0f;
    runKills = 0;
    runBits = 0;
    bossesSpawnedCount = 0;
    bossesDefeated = 0;
    nextBossThreshold = 60; // Boss 1 at 60s!
    unlockedUpgradesMask = 0;
    for (int u = 0; u < NUM_UPGRADES; ++u) {
        if (getUpgradeUnlockBoss(u) == 0) unlockedUpgradesMask |= (1u << u);
    }
    forceChoiceCount = 0;
    spawnTimer = 21.0f; // ~20% faster initial spawn (25.0 / 1.20)
    anchorTimer = 0.0f;
    regenRate = 0.0f;
    orbitalsCount = 0;
    subShieldCount = 0;
    deflectorLevel = 0;
    beamLevel = 0;
    anchorLevel = 0;
    inRunSpeedUpgrades = 0;

    level = 1;
    xp = 0;
    nextXp = getRequiredXpForLevel(1);
    maxHp = 100.0f + save.hpLvl * 20.0f;
    hp = maxHp;

    dashCd = 0;
    slowCd = 0;
    slowActive = 0;
    empCd = 0;
    shake = 0.0f;
    hitStop = 0;

    player.x = arenaW * 0.5f;
    player.y = arenaH * 0.5f;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.size = 7.5f;
    player.accel = 0.28f + save.spdLvl * 0.03f;
    player.drag = 0.87f;
    player.fireRate = std::max(12.0f, 88.0f * std::pow(0.90f, static_cast<float>(save.rateLvl))); // 75% slower base (4x cooldown)
    player.fireTimer = 0.0f;
    player.aimAngle = -kPi * 0.5f;
    player.beamAngle = -kPi * 0.5f;
    player.orbitAngle = 0.0f;
    player.subOrbitAngle = 0.0f;
    player.orbitalDist = 28.0f;
    player.spinRate = 0.07f;
    player.magnetRadius = 4.5f + save.magLvl * 2.2f; // 70% smaller for 400x240, meta sets baseline!
    player.invulnTimer = 45.0f;
    player.hitFlash = 0.0f;
    player.dashTimer = 0.0f;
    player.tpCooldown = 0.0f;
    player.multishotCount = 0;
    player.magnetUpgrades = 0;

    camX = clampf(player.x - TOP_W * 0.5f, 0.0f, std::max(0.0f, arenaW - TOP_W));
    camY = clampf(player.y - TOP_H * 0.5f, 0.0f, std::max(0.0f, arenaH - TOP_H));

    state = STATE_PLAYING;
    sfxEvents |= SFX_UI_OK;
}

bool GameSim::isBossPresent() const {
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].isBoss) return true;
    }
    return false;
}

int GameSim::getPrimaryBossIndex() const {
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].isBoss) return i;
    }
    return -1;
}

void GameSim::spawnParticles(float x, float y, int count, ColorRGB c, float speed) {
    for (int i = 0; i < count; ++i) {
        if (particleCount >= MAX_PARTICLES) return;
        float ang = randf() * kTwoPi;
        float spd = (0.4f + randf() * 0.9f) * speed;
        Particle& p = particles[particleCount++];
        p.x = x;
        p.y = y;
        p.vx = std::cos(ang) * spd;
        p.vy = std::sin(ang) * spd;
        p.size = 1.5f + randf() * 2.0f;
        p.maxLife = 16 + randInt(0, 14);
        p.life = p.maxLife;
        p.color = c;
    }
}

void GameSim::addShockwave(float x, float y, float maxR, ColorRGB c) {
    if (shockwaveCount >= MAX_SHOCKWAVES) return;
    Shockwave& sw = shockwaves[shockwaveCount++];
    sw.x = x;
    sw.y = y;
    sw.radius = 4.0f;
    sw.maxRadius = maxR;
    sw.maxLife = 22;
    sw.life = 22;
    sw.color = c;
}

void GameSim::addFloatingText(float x, float y, const char* text, ColorRGB c) {
    if (floatingTextCount >= MAX_FLOATING_TEXT) return;
    FloatingText& ft = floatingTexts[floatingTextCount++];
    ft.x = x;
    ft.y = y;
    ft.vy = -0.65f;
    ft.maxLife = 36;
    ft.life = 36;
    ft.color = c;
    std::strncpy(ft.text, text, sizeof(ft.text) - 1);
    ft.text[sizeof(ft.text) - 1] = '\0';
}

bool GameSim::isInsideObstacle(float x, float y, float pad) const {
    for (int i = 0; i < obstacleCount; ++i) {
        const Obstacle& o = obstacles[i];
        if (x + pad > o.x && x - pad < o.x + o.w && y + pad > o.y && y - pad < o.y + o.h) {
            return true;
        }
    }
    return false;
}

void GameSim::resolveCircleObstacles(float& x, float& y, float r) {
    for (int i = 0; i < obstacleCount; ++i) {
        const Obstacle& o = obstacles[i];
        float cx = clampf(x, o.x, o.x + o.w);
        float cy = clampf(y, o.y, o.y + o.h);
        float dx = x - cx;
        float dy = y - cy;
        float dSq = dx * dx + dy * dy;
        if (dSq < r * r) {
            if (dSq > 0.0001f) {
                float d = std::sqrt(dSq);
                float push = r - d;
                x += (dx / d) * push;
                y += (dy / d) * push;
            } else {
                // Inside rect; push out shortest edge
                float left = x - o.x;
                float right = (o.x + o.w) - x;
                float top = y - o.y;
                float bottom = (o.y + o.h) - y;
                float m = std::min(std::min(left, right), std::min(top, bottom));
                if (m == left) x = o.x - r;
                else if (m == right) x = o.x + o.w + r;
                else if (m == top) y = o.y - r;
                else y = o.y + o.h + r;
            }
        }
    }
    x = clampf(x, r + 2.0f, arenaW - r - 2.0f);
    y = clampf(y, r + 2.0f, arenaH - r - 2.0f);
}

void GameSim::spawnEnemy(int forcedType) {
    if (enemyCount >= MAX_ENEMIES) return;
    int type = forcedType;
    if (type < 0) {
        // Slow progression: introduce a new enemy type every 2-3 bosses defeated!
        float roll = randf();
        if (bossesDefeated >= 12 && roll < 0.08f) type = ENEMY_AEGIS;
        else if (bossesDefeated >= 9 && roll < 0.20f) type = ENEMY_JUGGERNAUT;
        else if (bossesDefeated >= 6 && roll < 0.34f) type = ENEMY_VOID_CALLER;
        else if (bossesDefeated >= 4 && roll < 0.50f) type = ENEMY_BRUTE;
        else if (bossesDefeated >= 2 && roll < 0.72f) type = ENEMY_HUNTER;
        else type = ENEMY_SCRAPPER;
    }

    // Pick spawn position away from player
    float sx = 20.0f, sy = 20.0f;
    for (int tries = 0; tries < 10; ++tries) {
        float ang = randf() * kTwoPi;
        float dist = 160.0f + randf() * 90.0f;
        sx = clampf(player.x + std::cos(ang) * dist, 14.0f, arenaW - 14.0f);
        sy = clampf(player.y + std::sin(ang) * dist, 14.0f, arenaH - 14.0f);
        if (!isInsideObstacle(sx, sy, 12.0f)) break;
    }

    float timeScale = 1.0f + runTimeSec * 0.012f;
    Enemy& e = enemies[enemyCount++];
    std::memset(&e, 0, sizeof(Enemy));
    e.type = type;
    e.x = sx;
    e.y = sy;
    e.isBoss = false;
    e.fireTimer = 60.0f + randf() * 60.0f;

    switch (type) {
        case ENEMY_SCRAPPER:
            e.size = 6.5f; e.maxHp = 10.0f * timeScale; e.speed = 1.05f; break;
        case ENEMY_HUNTER:
            e.size = 7.0f; e.maxHp = 18.0f * timeScale; e.speed = 1.55f; break;
        case ENEMY_BRUTE:
            e.size = 11.0f; e.maxHp = 52.0f * timeScale; e.speed = 0.68f; break;
        case ENEMY_JUGGERNAUT:
            e.size = 15.0f; e.maxHp = 120.0f * timeScale; e.speed = 0.48f; break;
        case ENEMY_VOID_CALLER:
            e.size = 8.0f; e.maxHp = 22.0f * timeScale; e.speed = 0.72f; break;
        case ENEMY_AEGIS:
            e.size = 10.5f; e.maxHp = 65.0f * timeScale; e.speed = 0.78f; break;
        default:
            e.size = 6.5f; e.maxHp = 10.0f * timeScale; e.speed = 1.0f; break;
    }
    e.hp = e.maxHp;
    save.seenEnemiesMask |= (1u << type);
}

void GameSim::spawnBossWave() {
    bossesSpawnedCount++;
    int tier = bossesSpawnedCount;
    nextBossThreshold = (bossesSpawnedCount + 1) * 60;
    int numBosses = 1 + (tier >= 5 ? (1 + (tier - 5) / 3) : 0); // Monotonic: 1..1..2..2..2..3..
    for (int b = 0; b < numBosses; ++b) {
        if (enemyCount >= MAX_ENEMIES) return;
        float ang = randf() * kTwoPi;
        // Spawn right near the edge of the visible 400x240 screen so it enters immediately!
        float sx = clampf(camX + TOP_W * 0.5f + std::cos(ang) * 165.0f, 28.0f, arenaW - 28.0f);
        float sy = clampf(camY + TOP_H * 0.5f + std::sin(ang) * 105.0f, 28.0f, arenaH - 28.0f);

        Enemy& e = enemies[enemyCount++];
        std::memset(&e, 0, sizeof(Enemy));
        e.type = ENEMY_DREADNOUGHT;
        e.isBoss = true;
        e.bossTier = tier;
        e.x = sx;
        e.y = sy;
        e.size = 20.0f;
        e.maxHp = 500.0f + tier * 380.0f;
        e.hp = e.maxHp;
        e.speed = 0.55f + std::min(0.45f, tier * 0.04f);
        e.fireTimer = 45.0f;
        e.bossOrbitals = 0;
        e.bossSubShields = 0;
        e.bossMultishot = 1;
        e.bossBeamLevel = 0;
        e.bossDronesCount = 0;
        e.bossSnipers = 0;
        e.bossRegenRate = 0.0f;
        e.bossDroneTimer = 180.0f;
        e.bossSniperTimer = 155.0f; // ~10% slower spawn rate (140 * 1.11)
        std::strncpy(e.bossAbilText, "STANDARD", sizeof(e.bossAbilText) - 1);
        e.bossAbilText[sizeof(e.bossAbilText) - 1] = '\0';

        if (tier >= 4) {
            // Smooth ramping: Boss 4-6 = 1 ability, 7-9 = 2, 10-12 = 3, etc.
            int numAbils = std::min(7, 1 + (tier - 4) / 3);
            int power = 1 + (tier - 4) / 2;
            static const char* const kAbilNames[7] = {
                "ORB", "SHD", "MLT", "BEAM", "DRN", "RGN", "VOID"
            };
            bool picked[7] = {};
            char tagBuf[48];
            std::size_t pos = 0;
            tagBuf[0] = '\0';
            for (int k = 0; k < numAbils; ++k) {
                int idx = randInt(0, 6);
                while (picked[idx]) idx = (idx + 1) % 7;
                picked[idx] = true;
                switch (idx) {
                    case 0: e.bossOrbitals    = std::min(6, 2 + power / 2); break;
                    case 1: e.bossSubShields  = std::min(4, 1 + power / 2); break;
                    case 2: e.bossMultishot   = std::min(6, 2 + power / 2); break;
                    case 3: e.bossBeamLevel   = std::min(4, 1 + power / 3); break;
                    case 4: e.bossDronesCount = std::min(4, 1 + power / 2); break;
                    case 5: e.bossRegenRate   = 0.35f * power; break;
                    case 6: e.bossSnipers     = std::min(3, 1 + power / 3); break;
                }
                int written = std::snprintf(tagBuf + pos, sizeof(tagBuf) - pos,
                                            "%s%s", (k > 0 ? "+" : ""), kAbilNames[idx]);
                if (written > 0 && pos + static_cast<std::size_t>(written) < sizeof(tagBuf)) {
                    pos += static_cast<std::size_t>(written);
                }
            }
            std::memcpy(e.bossAbilText, tagBuf, pos + 1);
        }
        save.seenEnemiesMask |= (1u << ENEMY_DREADNOUGHT);
        addShockwave(sx, sy, 85.0f, {255, 20, 60});
    }
    addFloatingText(player.x, player.y - 24.0f, "BOSS DETECTED!", {255, 34, 85});
    shake = 10.0f;
    sfxEvents |= SFX_BOSS;
}

void GameSim::killEnemy(int idx) {
    if (idx < 0 || idx >= enemyCount) return;
    Enemy e = enemies[idx];
    enemies[idx] = enemies[--enemyCount];

    runKills++;
    save.statsKills++;
    if (e.type >= 0 && e.type < NUM_BESTIARY) {
        save.enemyKills[e.type]++;
    }
    saveDirty = true;

    ColorRGB c = kBestiary[e.type].color;
    spawnParticles(e.x, e.y, e.isBoss ? 28 : 8, c, e.isBoss ? 3.5f : 2.1f);
    sfxEvents |= SFX_KILL;

    int bitBonus = static_cast<int>(1 + save.bitLvl);
    int xpVal = 1;
    int bitsVal = bitBonus;
    if (e.type == ENEMY_HUNTER) { xpVal = 2; bitsVal = bitBonus * 2; }
    else if (e.type == ENEMY_BRUTE) { xpVal = 4; bitsVal = bitBonus * 4; }
    else if (e.type == ENEMY_JUGGERNAUT) { xpVal = 9; bitsVal = bitBonus * 8; }
    else if (e.type == ENEMY_VOID_CALLER) { xpVal = 3; bitsVal = bitBonus * 3; }
    else if (e.type == ENEMY_AEGIS) { xpVal = 6; bitsVal = bitBonus * 6; }
    else if (e.isBoss) {
        xpVal = 45 + e.bossTier * 20;
        bitsVal = bitBonus * (80 + e.bossTier * 60);
        bossesDefeated++;
        save.statsBosses++;
        nextBossThreshold = std::max<int32_t>(static_cast<int32_t>(runTimeSec) + 35, (bossesSpawnedCount + 1) * 60);
        for (int u = 0; u < NUM_UPGRADES; ++u) {
            if (getUpgradeUnlockBoss(u) == bossesDefeated) {
                unlockedUpgradesMask |= (1u << u);
                if (forceChoiceCount < 8) forceChoiceQueue[forceChoiceCount++] = u;
            }
        }
        addShockwave(e.x, e.y, 110.0f, {255, 170, 0});
        addFloatingText(e.x, e.y, "BOSS DOWN!", {255, 220, 60});
        shake = 12.0f;
        hitStop = 5;
        checkAchievements();
    }

    if (gemCount < MAX_GEMS) {
        Gem& g = gems[gemCount++];
        g.x = e.x;
        g.y = e.y;
        g.vx = (randf() - 0.5f) * 1.4f;
        g.vy = (randf() - 0.5f) * 1.4f;
        g.xp = xpVal;
        g.bits = bitsVal;
        g.isBitOnly = false;
    } else {
        xp += xpVal;
        runBits += bitsVal;
        save.bits += bitsVal;
        save.statsBits += bitsVal;
    }
}

void GameSim::applyUpgrade(int upgId) {
    if (upgId < 0 || upgId >= NUM_UPGRADES) return;
    uLevels[upgId]++;
    save.seenAbilsMask |= (1u << upgId);
    saveDirty = true;

    if (uLevels[upgId] == 10 && kUpgrades[upgId].hasEvo) {
        save.statsEvos++;
        addFloatingText(player.x, player.y - 18.0f, "EVOLVED!", getEvoColor(save.equippedSkin));
        addShockwave(player.x, player.y, 70.0f, getEvoColor(save.equippedSkin));
        checkAchievements();
    }

    switch (upgId) {
        case UPG_REPAIR:
            hp = std::min(maxHp, hp + 50.0f);
            break;
        case UPG_PLATING:
            maxHp += 20.0f;
            hp += 20.0f;
            break;
        case UPG_THRUSTERS:
            inRunSpeedUpgrades++;
            break;
        case UPG_OVERCLOCK:
            player.fireRate = std::max(8.0f, player.fireRate * 0.78f);
            break;
        case UPG_MULTISHOT:
            player.multishotCount++;
            break;
        case UPG_EXPAND:
            player.orbitalDist += 11.0f;
            break;
        case UPG_ORBITAL:
            orbitalsCount++;
            break;
        case UPG_MAGNET:
            player.magnetRadius += 4.5f;
            player.magnetUpgrades++;
            if (player.magnetUpgrades >= 10) player.magnetRadius = 1600.0f;
            break;
        case UPG_SPIN:
            player.spinRate += 0.021f;
            break;
        case UPG_PHALANX:
            deflectorLevel++;
            break;
        case UPG_SUB_SHIELD:
            subShieldCount++;
            break;
        case UPG_DRONE:
            if (droneCount < MAX_DRONES) {
                Drone& d = drones[droneCount++];
                d.x = player.x;
                d.y = player.y;
                d.vx = 0.0f;
                d.vy = 0.0f;
                d.offsetX = (randf() - 0.5f) * 44.0f;
                d.offsetY = (randf() - 0.5f) * 44.0f;
                d.fireTimer = randf() * 20.0f;
                d.fireRate = std::max(18.0f, 54.0f - droneCount * 3.0f);
            }
            break;
        case UPG_NEON_BEAM:
            if (beamLevel == 0) player.beamAngle = player.aimAngle;
            beamLevel++;
            break;
        case UPG_NANO_REGEN:
            regenRate += 1.0f;
            break;
        case UPG_VOID_ANCHOR:
            anchorLevel++;
            break;
        case UPG_COMPACT_SHIELD:
            player.size = std::max(2.4f, player.size * 0.72f); // Noticeable shrink on hitbox & visual!
            maxHp = std::max(10.0f, maxHp - 10.0f);
            hp = std::min(hp, maxHp);
            break;
    }
    sfxEvents |= SFX_UI_OK;
}

void GameSim::triggerLevelUp() {
    level++;
    xp -= nextXp;
    if (xp < 0) xp = 0;
    nextXp = getRequiredXpForLevel(level);
    sfxEvents |= SFX_LEVELUP;

    // Build unlocked pool (9 base upgrades + any boss-unlocked upgrades!)
    int pool[NUM_UPGRADES];
    int poolCount = 0;
    for (int u = 0; u < NUM_UPGRADES; ++u) {
        if (isUpgradeUnlocked(u)) pool[poolCount++] = u;
    }
    if (poolCount == 0) { pool[0] = UPG_REPAIR; poolCount = 1; }

    bool used[NUM_UPGRADES] = {};
    int filled = 0;
    // Force-offer newly unlocked boss upgrades first!
    while (filled < 3 && forceChoiceCount > 0) {
        int fUpg = forceChoiceQueue[0];
        for (int k = 1; k < forceChoiceCount; ++k) forceChoiceQueue[k - 1] = forceChoiceQueue[k];
        forceChoiceCount--;
        if (!used[fUpg]) {
            used[fUpg] = true;
            levelUpChoices[filled++] = fUpg;
        }
    }
    for (; filled < 3; ++filled) {
        int pick = pool[randInt(0, poolCount - 1)];
        int tries = 0;
        while (used[pick] && tries < 32) {
            pick = pool[(randInt(0, poolCount - 1)) % poolCount];
            tries++;
        }
        used[pick] = true;
        levelUpChoices[filled] = pick;
    }

    if (autoStack) {
        // Smart auto-stack: prefer already-owned upgrade under L10, else first choice
        int chosen = levelUpChoices[0];
        for (int i = 0; i < 3; ++i) {
            int id = levelUpChoices[i];
            if (uLevels[id] > 0 && uLevels[id] < 10) {
                chosen = id;
                break;
            }
        }
        applyUpgrade(chosen);
        addFloatingText(player.x, player.y - 14.0f, kUpgrades[chosen].shortName, {0, 245, 255});
    } else {
        levelUpCursor = 0;
        state = STATE_LEVELUP;
    }
}

void GameSim::triggerGameOver() {
    int survSec = static_cast<int>(runTimeSec);
    if (survSec > save.statsMaxSurvive) save.statsMaxSurvive = survSec;
    checkAchievements();
    saveDirty = true;
    shopCursor = 0;
    state = STATE_GAMEOVER;
    sfxEvents |= SFX_PLAYER_HIT;
}

void GameSim::checkAchievements() {
    for (int i = 0; i < NUM_ACHIEVEMENTS; ++i) {
        if ((save.achMask & (1u << i)) == 0) {
            if (getAchievementProgress(save, i) >= kAchievements[i].target) {
                save.achMask |= (1u << i);
                toastAchIdx = i;
                toastTimer = 210;
                saveDirty = true;
            }
        }
    }
}

bool GameSim::buyMetaUpgrade(int type) {
    int base = (type == 3) ? 30 : ((type == 4) ? 25 : 10);
    int32_t* lvlPtr = nullptr;
    switch (type) {
        case 0: lvlPtr = &save.hpLvl; break;
        case 1: lvlPtr = &save.spdLvl; break;
        case 2: lvlPtr = &save.rateLvl; break;
        case 3: lvlPtr = &save.bitLvl; break;
        case 4: lvlPtr = &save.magLvl; break;
        default: return false;
    }
    int32_t cost = getMetaCost(*lvlPtr, base);
    if (save.bits >= cost) {
        save.bits -= cost;
        (*lvlPtr)++;
        saveDirty = true;
        sfxEvents |= SFX_UI_OK;
        return true;
    }
    sfxEvents |= SFX_UI_ERR;
    return false;
}

bool GameSim::buyAbility(int type) {
    if (type == 0 && !save.unlockedDash && save.bits >= 1000) {
        save.bits -= 1000; save.unlockedDash = 1; saveDirty = true; sfxEvents |= SFX_UI_OK; return true;
    }
    if (type == 1 && !save.unlockedSlow && save.bits >= 250000) {
        save.bits -= 250000; save.unlockedSlow = 1; saveDirty = true; sfxEvents |= SFX_UI_OK; return true;
    }
    if (type == 2 && !save.unlockedEmp && save.bits >= 500000) {
        save.bits -= 500000; save.unlockedEmp = 1; saveDirty = true; sfxEvents |= SFX_UI_OK; return true;
    }
    sfxEvents |= SFX_UI_ERR;
    return false;
}

bool GameSim::selectOrBuySkin(int idx) {
    if (idx < 0 || idx >= NUM_SKINS) return false;
    uint32_t bit = 1u << idx;
    if (save.unlockedSkinsMask & bit) {
        save.equippedSkin = idx;
        saveDirty = true;
        sfxEvents |= SFX_UI_OK;
        return true;
    }
    if (save.bits >= kSkins[idx].cost) {
        save.bits -= kSkins[idx].cost;
        save.unlockedSkinsMask |= bit;
        save.equippedSkin = idx;
        checkAchievements();
        saveDirty = true;
        sfxEvents |= SFX_UI_OK;
        return true;
    }
    sfxEvents |= SFX_UI_ERR;
    return false;
}

bool GameSim::selectOrBuyHat(int idx) {
    if (idx < 0 || idx >= NUM_HATS) return false;
    uint32_t bit = 1u << idx;
    if (save.unlockedHatsMask & bit) {
        save.equippedHat = idx;
        saveDirty = true;
        sfxEvents |= SFX_UI_OK;
        return true;
    }
    if (save.bits >= kHats[idx].cost) {
        save.bits -= kHats[idx].cost;
        save.unlockedHatsMask |= bit;
        save.equippedHat = idx;
        saveDirty = true;
        sfxEvents |= SFX_UI_OK;
        return true;
    }
    sfxEvents |= SFX_UI_ERR;
    return false;
}

void GameSim::resetSave() {
    initDefaultSave(save);
    mode = MODE_CLASSIC;
    saveDirty = true;
    sfxEvents |= SFX_UI_ERR;
}

void GameSim::updateBackgroundStars(float dt) {
    for (int i = 0; i < MAX_STARS; ++i) {
        stars[i].y += stars[i].speed * dt;
        if (stars[i].y > TOP_H) {
            stars[i].y = 0.0f;
            stars[i].x = randf() * TOP_W;
        }
    }
}

void GameSim::update(const InputState& in) {
    sfxEvents = SFX_NONE;
    if (toastTimer > 0) {
        toastTimer--;
        if (toastTimer == 0) toastAchIdx = -1;
    }

    switch (state) {
        case STATE_TITLE:        updateBackgroundStars(0.5f); updateTitle(in); break;
        case STATE_PLAYING: {
            if (in.pressedStart) {
                pauseCursor = 0;
                state = STATE_PAUSED;
                sfxEvents |= SFX_UI_OK;
                return;
            }
            if (in.pressedSelect) {
                autoStack = !autoStack;
                addFloatingText(player.x, player.y - 16.0f, autoStack ? "AUTO-STACK ON" : "AUTO-STACK OFF", {0, 245, 255});
                sfxEvents |= SFX_UI_OK;
            }
            if (in.pressedZL) {
                fastForward = !fastForward;
                addFloatingText(player.x, player.y - 26.0f, fastForward ? "4X SPEED ON" : "1X SPEED", {255, 200, 0});
                sfxEvents |= SFX_UI_OK;
            }
            int steps = fastForward ? 4 : 1;
            for (int s = 0; s < steps && state == STATE_PLAYING; ++s) {
                stepSimulation(in);
            }
            break;
        }
        case STATE_LEVELUP:      updateLevelUp(in); break;
        case STATE_PAUSED:       updatePaused(in); break;
        case STATE_GAMEOVER:     updateGameOver(in); break;
        case STATE_WARDROBE:     updateBackgroundStars(0.3f); updateWardrobe(in); break;
        case STATE_ACHIEVEMENTS: updateBackgroundStars(0.3f); updateAchievements(in); break;
        case STATE_ARCHIVE:      updateBackgroundStars(0.3f); updateArchive(in); break;
        case STATE_BESTIARY:     updateBackgroundStars(0.3f); updateBestiary(in); break;
        case STATE_SAVES:        updateBackgroundStars(0.3f); updateSaves(in); break;
    }
}

void GameSim::updateTitle(const InputState& in) {
    player.orbitAngle += 0.04f;
    // Title cursor layout: 0=Mode, 1=Play, 2=Wardrobe, 3=Records, 4=Archive, 5=Bestiary, 6=AutoStack, 7=Reset
    if (menuCursor < 0 || menuCursor > 7) menuCursor = 1;
    if (in.pressedUp) {
        if (menuCursor == 1) menuCursor = 0;
        else if (menuCursor == 2 || menuCursor == 3) menuCursor = 1;
        else if (menuCursor == 4 || menuCursor == 5) menuCursor -= 2;
        else if (menuCursor == 6 || menuCursor == 7) menuCursor -= 2;
        else menuCursor = 6;
    }
    if (in.pressedDown) {
        if (menuCursor == 0) menuCursor = 1;
        else if (menuCursor == 1) menuCursor = 2;
        else if (menuCursor == 2 || menuCursor == 3) menuCursor += 2;
        else if (menuCursor == 4 || menuCursor == 5) menuCursor += 2;
        else menuCursor = 0;
    }
    if (in.pressedLeft) {
        if (menuCursor == 0) { setMode(static_cast<ArenaMode>((mode + NUM_MODES - 1) % NUM_MODES)); sfxEvents |= SFX_UI_OK; }
        else if (menuCursor == 3 || menuCursor == 5 || menuCursor == 7) menuCursor--;
        else if (menuCursor == 1) { setMode(static_cast<ArenaMode>((mode + NUM_MODES - 1) % NUM_MODES)); sfxEvents |= SFX_UI_OK; }
    }
    if (in.pressedRight) {
        if (menuCursor == 0) { setMode(static_cast<ArenaMode>((mode + 1) % NUM_MODES)); sfxEvents |= SFX_UI_OK; }
        else if (menuCursor == 2 || menuCursor == 4 || menuCursor == 6) menuCursor++;
        else if (menuCursor == 1) { setMode(static_cast<ArenaMode>((mode + 1) % NUM_MODES)); sfxEvents |= SFX_UI_OK; }
    }

    if (in.touchJustDown) {
        int tx = in.touchX, ty = in.touchY;
        if (ty >= 48 && ty <= 74) {
            menuCursor = 0;
            if (tx < 60) setMode(static_cast<ArenaMode>((mode + NUM_MODES - 1) % NUM_MODES));
            else setMode(static_cast<ArenaMode>((mode + 1) % NUM_MODES));
            sfxEvents |= SFX_UI_OK;
            return;
        }
        if (tx >= 24 && tx <= 296 && ty >= 82 && ty <= 120) {
            menuCursor = 1;
            startRun();
            return;
        }
        if (ty >= 128 && ty <= 162) {
            if (tx < 160) { menuCursor = 2; state = STATE_WARDROBE; wardrobeTab = 0; wardrobeScroll = 0; wardrobeCursor = 0; }
            else          { menuCursor = 3; state = STATE_ACHIEVEMENTS; achScroll = 0; }
            sfxEvents |= SFX_UI_OK;
            return;
        }
        if (ty >= 168 && ty <= 202) {
            if (tx < 160) { menuCursor = 4; state = STATE_ARCHIVE; archiveCursor = 0; }
            else          { menuCursor = 5; state = STATE_BESTIARY; bestiaryCursor = 0; }
            sfxEvents |= SFX_UI_OK;
            return;
        }
        if (ty >= 208 && ty <= 236) {
            if (tx < 160) { menuCursor = 6; autoStack = !autoStack; sfxEvents |= SFX_UI_OK; }
            else          { menuCursor = 7; state = STATE_SAVES; saveSlotCursor = activeSlot; confirmDeleteSlot = -1; sfxEvents |= SFX_UI_OK; }
            return;
        }
    }

    if (in.pressedStart) { startRun(); return; }
    if (in.pressedA) {
        switch (menuCursor) {
            case 0: setMode(static_cast<ArenaMode>((mode + 1) % NUM_MODES)); sfxEvents |= SFX_UI_OK; break;
            case 1: startRun(); break;
            case 2: state = STATE_WARDROBE; wardrobeTab = 0; wardrobeScroll = 0; wardrobeCursor = 0; sfxEvents |= SFX_UI_OK; break;
            case 3: state = STATE_ACHIEVEMENTS; achScroll = 0; sfxEvents |= SFX_UI_OK; break;
            case 4: state = STATE_ARCHIVE; archiveCursor = 0; sfxEvents |= SFX_UI_OK; break;
            case 5: state = STATE_BESTIARY; bestiaryCursor = 0; sfxEvents |= SFX_UI_OK; break;
            case 6: autoStack = !autoStack; sfxEvents |= SFX_UI_OK; break;
            case 7: state = STATE_SAVES; saveSlotCursor = activeSlot; confirmDeleteSlot = -1; sfxEvents |= SFX_UI_OK; break;
        }
    }
}

void GameSim::updateLevelUp(const InputState& in) {
    if (in.pressedUp || in.pressedLeft)    levelUpCursor = (levelUpCursor + 2) % 3;
    if (in.pressedDown || in.pressedRight) levelUpCursor = (levelUpCursor + 1) % 3;
    if (in.touchJustDown) {
        for (int i = 0; i < 3; ++i) {
            int y0 = 38 + i * 64;
            if (in.touchX >= 14 && in.touchX <= 306 && in.touchY >= y0 && in.touchY <= y0 + 56) {
                levelUpCursor = i;
                applyUpgrade(levelUpChoices[i]);
                state = STATE_PLAYING;
                return;
            }
        }
    }
    if (in.pressedA) {
        applyUpgrade(levelUpChoices[levelUpCursor]);
        state = STATE_PLAYING;
    }
}

void GameSim::updatePaused(const InputState& in) {
    if (in.pressedStart || in.pressedB) {
        state = STATE_PLAYING;
        sfxEvents |= SFX_UI_OK;
        return;
    }
    if (in.pressedUp)   pauseCursor = (pauseCursor + 2) % 3;
    if (in.pressedDown) pauseCursor = (pauseCursor + 1) % 3;
    if (in.touchJustDown) {
        if (in.touchY >= 60 && in.touchY <= 102) { state = STATE_PLAYING; sfxEvents |= SFX_UI_OK; return; }
        if (in.touchY >= 112 && in.touchY <= 154) { autoStack = !autoStack; sfxEvents |= SFX_UI_OK; return; }
        if (in.touchY >= 164 && in.touchY <= 206) { triggerGameOver(); return; }
    }
    if (in.pressedA) {
        if (pauseCursor == 0) state = STATE_PLAYING;
        else if (pauseCursor == 1) autoStack = !autoStack;
        else triggerGameOver();
        sfxEvents |= SFX_UI_OK;
    }
}

void GameSim::updateGameOver(const InputState& in) {
    // 0:HULL 1:SPD 2:RATE | 3:BITS 4:MAG | 5:DASH 6:SLOW 7:NOVA | 8:RETRY 9:TITLE
    if (shopCursor < 0 || shopCursor > 9) shopCursor = 8;
    if (in.pressedUp) {
        if (shopCursor >= 8) shopCursor = (shopCursor == 8) ? 5 : 7;
        else if (shopCursor >= 5) shopCursor = (shopCursor == 5) ? 3 : 4;
        else if (shopCursor >= 3) shopCursor = (shopCursor == 3) ? 0 : 2;
        else shopCursor = 8;
    }
    if (in.pressedDown) {
        if (shopCursor <= 2) shopCursor = (shopCursor == 0) ? 3 : 4;
        else if (shopCursor <= 4) shopCursor = (shopCursor == 3) ? 5 : 7;
        else if (shopCursor <= 7) shopCursor = (shopCursor == 5) ? 8 : 9;
        else shopCursor = 0;
    }
    if (in.pressedLeft) {
        if (shopCursor == 1 || shopCursor == 2 || shopCursor == 4 || shopCursor == 6 || shopCursor == 7 || shopCursor == 9) shopCursor--;
    }
    if (in.pressedRight) {
        if (shopCursor == 0 || shopCursor == 1 || shopCursor == 3 || shopCursor == 5 || shopCursor == 6 || shopCursor == 8) shopCursor++;
    }
    if (in.pressedB) {
        state = STATE_TITLE;
        sfxEvents |= SFX_UI_OK;
        return;
    }
    if (in.touchJustDown) {
        int tx = in.touchX, ty = in.touchY;
        if (ty >= 48 && ty <= 82) {
            shopCursor = (tx < 108) ? 0 : ((tx < 212) ? 1 : 2);
            buyMetaUpgrade(shopCursor);
            return;
        }
        if (ty >= 88 && ty <= 122) {
            shopCursor = (tx < 160) ? 3 : 4;
            buyMetaUpgrade(shopCursor);
            return;
        }
        if (ty >= 130 && ty <= 164) {
            shopCursor = (tx < 108) ? 5 : ((tx < 212) ? 6 : 7);
            buyAbility(shopCursor - 5);
            return;
        }
        if (ty >= 178 && ty <= 224) {
            if (tx < 160) { shopCursor = 8; startRun(); }
            else { shopCursor = 9; state = STATE_TITLE; sfxEvents |= SFX_UI_OK; }
            return;
        }
    }
    if (in.pressedA) {
        if (shopCursor < 5) buyMetaUpgrade(shopCursor);
        else if (shopCursor < 8) buyAbility(shopCursor - 5);
        else if (shopCursor == 8) startRun();
        else { state = STATE_TITLE; sfxEvents |= SFX_UI_OK; }
    }
    if (in.pressedStart) startRun();
}

void GameSim::updateWardrobe(const InputState& in) {
    if (in.pressedB) { state = STATE_TITLE; sfxEvents |= SFX_UI_OK; return; }
    if (in.pressedL || in.pressedLeft)  { wardrobeTab = 0; wardrobeScroll = 0; wardrobeCursor = 0; sfxEvents |= SFX_UI_OK; }
    if (in.pressedR || in.pressedRight) { wardrobeTab = 1; wardrobeScroll = 0; wardrobeCursor = 0; sfxEvents |= SFX_UI_OK; }
    int count = (wardrobeTab == 0) ? NUM_SKINS : NUM_HATS;
    if (in.pressedUp && wardrobeCursor > 0) {
        wardrobeCursor--;
        if (wardrobeCursor < wardrobeScroll) wardrobeScroll = wardrobeCursor;
    }
    if (in.pressedDown && wardrobeCursor < count - 1) {
        wardrobeCursor++;
        if (wardrobeCursor >= wardrobeScroll + 5) wardrobeScroll = wardrobeCursor - 4;
    }
    if (in.touchJustDown) {
        int tx = in.touchX, ty = in.touchY;
        if (ty < 36) {
            if (tx < 105) { wardrobeTab = 0; wardrobeScroll = 0; wardrobeCursor = 0; }
            else if (tx < 215) { wardrobeTab = 1; wardrobeScroll = 0; wardrobeCursor = 0; }
            else { state = STATE_TITLE; }
            sfxEvents |= SFX_UI_OK;
            return;
        }
        for (int i = 0; i < 5; ++i) {
            int y0 = 42 + i * 36;
            if (ty >= y0 && ty <= y0 + 32) {
                int idx = wardrobeScroll + i;
                if (idx < count) {
                    wardrobeCursor = idx;
                    if (wardrobeTab == 0) selectOrBuySkin(idx);
                    else selectOrBuyHat(idx);
                }
                return;
            }
        }
    }
    if (in.pressedA) {
        if (wardrobeTab == 0) selectOrBuySkin(wardrobeCursor);
        else selectOrBuyHat(wardrobeCursor);
    }
}

void GameSim::updateAchievements(const InputState& in) {
    if (in.pressedB || in.pressedA) { state = STATE_TITLE; sfxEvents |= SFX_UI_OK; return; }
    if (in.pressedUp && achScroll > 0) achScroll--;
    if (in.pressedDown && achScroll < NUM_ACHIEVEMENTS - 5) achScroll++;
    if (in.touchJustDown && in.touchY < 34) {
        state = STATE_TITLE;
        sfxEvents |= SFX_UI_OK;
    }
}

void GameSim::updateArchive(const InputState& in) {
    if (in.pressedB) { state = STATE_TITLE; sfxEvents |= SFX_UI_OK; return; }
    if (in.pressedUp)   archiveCursor = (archiveCursor + NUM_UPGRADES - 1) % NUM_UPGRADES;
    if (in.pressedDown) archiveCursor = (archiveCursor + 1) % NUM_UPGRADES;
    if (in.touchJustDown && in.touchY < 34) {
        state = STATE_TITLE;
        sfxEvents |= SFX_UI_OK;
    }
}

void GameSim::updateBestiary(const InputState& in) {
    if (in.pressedB) { state = STATE_TITLE; sfxEvents |= SFX_UI_OK; return; }
    if (in.pressedUp)   bestiaryCursor = (bestiaryCursor + NUM_BESTIARY - 1) % NUM_BESTIARY;
    if (in.pressedDown) bestiaryCursor = (bestiaryCursor + 1) % NUM_BESTIARY;
    if (in.touchJustDown && in.touchY < 34) {
        state = STATE_TITLE;
        sfxEvents |= SFX_UI_OK;
    }
}

void GameSim::updateSaves(const InputState& in) {
    if (in.pressedB) {
        confirmDeleteSlot = -1;
        state = STATE_TITLE;
        sfxEvents |= SFX_UI_OK;
        return;
    }
    if (in.pressedUp)   { saveSlotCursor = (saveSlotCursor + 2) % 3; confirmDeleteSlot = -1; }
    if (in.pressedDown) { saveSlotCursor = (saveSlotCursor + 1) % 3; confirmDeleteSlot = -1; }

    if (in.touchJustDown) {
        int tx = in.touchX, ty = in.touchY;
        if (ty < 34 && tx > 210) {
            confirmDeleteSlot = -1;
            state = STATE_TITLE;
            sfxEvents |= SFX_UI_OK;
            return;
        }
        // 3 slot rows: y = 44 + i*50 (height 44)
        for (int i = 0; i < 3; ++i) {
            int y0 = 44 + i * 50;
            if (ty >= y0 && ty <= y0 + 44) {
                saveSlotCursor = i;
                if (tx >= 224) {
                    // Delete button tapped
                    if (confirmDeleteSlot == i) {
                        pendingSlotDelete = i;
                        confirmDeleteSlot = -1;
                        sfxEvents |= SFX_UI_ERR;
                    } else {
                        confirmDeleteSlot = i;
                        sfxEvents |= SFX_UI_OK;
                    }
                } else {
                    // Switch active slot
                    pendingSlotSwitch = i;
                    confirmDeleteSlot = -1;
                    sfxEvents |= SFX_UI_OK;
                }
                return;
            }
        }
        // Bottom action strip: [SWITCH] [DELETE]
        if (ty >= 200 && ty <= 232) {
            if (tx < 160) {
                pendingSlotSwitch = saveSlotCursor;
                confirmDeleteSlot = -1;
                sfxEvents |= SFX_UI_OK;
            } else {
                if (confirmDeleteSlot == saveSlotCursor) {
                    pendingSlotDelete = saveSlotCursor;
                    confirmDeleteSlot = -1;
                    sfxEvents |= SFX_UI_ERR;
                } else {
                    confirmDeleteSlot = saveSlotCursor;
                    sfxEvents |= SFX_UI_OK;
                }
            }
            return;
        }
    }

    if (in.pressedA) {
        pendingSlotSwitch = saveSlotCursor;
        confirmDeleteSlot = -1;
        sfxEvents |= SFX_UI_OK;
    }
    if (in.pressedX) {
        if (confirmDeleteSlot == saveSlotCursor) {
            pendingSlotDelete = saveSlotCursor;
            confirmDeleteSlot = -1;
            sfxEvents |= SFX_UI_ERR;
        } else {
            confirmDeleteSlot = saveSlotCursor;
            sfxEvents |= SFX_UI_OK;
        }
    }
}

void GameSim::stepSimulation(const InputState& in) {
    if (hitStop > 0) { hitStop--; return; }
    frames++;

    float timeMul = 1.0f;
    if (slowActive > 0) {
        slowActive--;
        timeMul = 0.35f;
    }
    if (dashCd > 0) dashCd--;
    if (slowCd > 0) slowCd--;
    if (empCd > 0) empCd--;
    if (player.invulnTimer > 0.0f) player.invulnTimer--;
    if (player.hitFlash > 0.0f) player.hitFlash--;
    if (player.dashTimer > 0.0f) player.dashTimer--;
    if (player.tpCooldown > 0.0f) player.tpCooldown--;
    if (shake > 0.0f) shake = std::max(0.0f, shake * 0.86f - 0.1f);

    runTimeSec += (1.0f / 60.0f);
    updateBackgroundStars(0.75f * timeMul);

    // Passive regen
    if (regenRate > 0.0f) {
        float effRegen = (uLevels[UPG_NANO_REGEN] >= 10) ? regenRate * 2.0f : regenRate;
        hp = std::min(maxHp, hp + effRegen / 60.0f);
    }
    // Evolved magnet passive XP
    if (uLevels[UPG_MAGNET] >= 10 && frames % 45 == 0) {
        xp += 1;
        if (xp >= nextXp) triggerLevelUp();
    }

    // Active meta abilities
    if ((in.pressedR || in.pressedY) && save.unlockedDash && dashCd == 0) {
        float dx = in.moveX, dy = in.moveY;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.1f) { dx = std::cos(player.aimAngle); dy = std::sin(player.aimAngle); }
        else { dx /= len; dy /= len; }
        player.vx += dx * 9.5f;
        player.vy += dy * 9.5f;
        player.invulnTimer = std::max(player.invulnTimer, 18.0f);
        player.dashTimer = 14.0f;
        dashCd = 180;
        addShockwave(player.x, player.y, 38.0f, {0, 245, 255});
        sfxEvents |= SFX_DASH;
    }
    if ((in.pressedL || in.pressedX) && save.unlockedSlow && slowCd == 0) {
        slowActive = 210;
        slowCd = 900;
        addShockwave(player.x, player.y, 120.0f, {180, 0, 255});
        sfxEvents |= SFX_SLOW;
    }
    if (in.pressedZR && save.unlockedEmp && empCd == 0) {
        empCd = 1500;
        enemyBulletCount = 0;
        addShockwave(player.x, player.y, 240.0f, {255, 220, 60});
        for (int i = enemyCount - 1; i >= 0; --i) {
            enemies[i].hp -= enemies[i].isBoss ? 120.0f : 9999.0f;
            if (enemies[i].hp <= 0.0f) killEnemy(i);
        }
        shake = 10.0f;
        sfxEvents |= SFX_EMP;
    }

    // Evolved Thrusters Teleport on [A]
    if (in.pressedA && uLevels[UPG_THRUSTERS] >= 10 && player.tpCooldown <= 0.0f) {
        float tx = player.x + std::cos(player.aimAngle) * 78.0f;
        float ty = player.y + std::sin(player.aimAngle) * 78.0f;
        resolveCircleObstacles(tx, ty, player.size);
        spawnParticles(player.x, player.y, 10, getEvoColor(save.equippedSkin), 2.5f);
        player.x = tx;
        player.y = ty;
        player.invulnTimer = std::max(player.invulnTimer, 20.0f);
        player.tpCooldown = 90.0f;
        addShockwave(player.x, player.y, 32.0f, getEvoColor(save.equippedSkin));
        sfxEvents |= SFX_TELEPORT;
    }

    // Movement (Left Circle Pad + D-Pad, already deadzoned & normalized)
    float accel = player.accel + inRunSpeedUpgrades * 0.03f + (uLevels[UPG_THRUSTERS] >= 10 ? 0.25f : 0.0f);
    player.vx += in.moveX * accel;
    player.vy += in.moveY * accel;
    player.vx *= player.drag;
    player.vy *= player.drag;
    player.x += player.vx;
    player.y += player.vy;
    resolveCircleObstacles(player.x, player.y, player.size);

    // Camera follow smoothly inside arena
    float targetCamX = clampf(player.x - TOP_W * 0.5f, 0.0f, std::max(0.0f, arenaW - TOP_W));
    float targetCamY = clampf(player.y - TOP_H * 0.5f, 0.0f, std::max(0.0f, arenaH - TOP_H));
    camX += (targetCamX - camX) * 0.14f;
    camY += (targetCamY - camY) * 0.14f;

    // Aiming (Right C-Stick takes priority; fallback to nearest enemy or movement vector!)
    if (in.aimActive) {
        player.aimAngle = std::atan2(in.aimY, in.aimX);
    } else if (enemyCount > 0) {
        int best = 0;
        float bestD = 1e9f;
        for (int i = 0; i < enemyCount; ++i) {
            float dx = enemies[i].x - player.x;
            float dy = enemies[i].y - player.y;
            float d = dx * dx + dy * dy;
            if (d < bestD) { bestD = d; best = i; }
        }
        player.aimAngle = std::atan2(enemies[best].y - player.y, enemies[best].x - player.x);
    } else if (std::fabs(in.moveX) > 0.15f || std::fabs(in.moveY) > 0.15f) {
        player.aimAngle = std::atan2(in.moveY, in.moveX);
    }

    // Orbitals & sub-shields
    float spinBoost = (uLevels[UPG_ORBITAL] >= 10) ? 1.5f : 1.0f;
    player.orbitAngle += player.spinRate * spinBoost;
    player.subOrbitAngle -= player.spinRate * 1.65f;

    // Player auto-fire
    player.fireTimer -= 1.0f;
    if (player.fireTimer <= 0.0f && enemyCount > 0) {
        player.fireTimer = player.fireRate;
        int shots = 1 + player.multishotCount;
        float baseAng = player.aimAngle;
        bool bossLock = (uLevels[UPG_OVERCLOCK] >= 10) && isBossPresent();
        if (bossLock) {
            int bi = getPrimaryBossIndex();
            baseAng = std::atan2(enemies[bi].y - player.y, enemies[bi].x - player.x);
        }
        bool evoMulti = (uLevels[UPG_MULTISHOT] >= 10);
        ColorRGB bCol = evoMulti ? getEvoColor(save.equippedSkin) : ColorRGB{0, 245, 255};
        for (int s = 0; s < shots && bulletCount < MAX_BULLETS; ++s) {
            float spread = (s - (shots - 1) * 0.5f) * 0.14f;
            float a = baseAng + spread;
            Bullet& b = bullets[bulletCount++];
            b.x = player.x + std::cos(a) * 10.0f;
            b.y = player.y + std::sin(a) * 10.0f;
            b.vx = std::cos(a) * 5.8f;
            b.vy = std::sin(a) * 5.8f;
            b.size = evoMulti ? 3.5f : 2.5f;
            b.dmg = evoMulti ? 36.0f : 12.0f;
            b.life = 80;
            b.homingBoss = bossLock;
            b.reflected = false;
            b.color = bCol;
        }
        sfxEvents |= SFX_SHOOT;
    }

    // Companion drones: autonomously seek nearest enemy slowly (lazy drift toward player if none!)
    for (int i = 0; i < droneCount; ++i) {
        Drone& d = drones[i];
        int best = -1;
        float bestD = 1e9f;
        for (int e = 0; e < enemyCount; ++e) {
            float dx = enemies[e].x - d.x;
            float dy = enemies[e].y - d.y;
            float ds = dx * dx + dy * dy;
            if (ds < bestD) { bestD = ds; best = e; }
        }
        float tx = player.x + d.offsetX;
        float ty = player.y + d.offsetY;
        if (best >= 0) {
            tx = enemies[best].x;
            ty = enemies[best].y;
        }
        float dx = tx - d.x;
        float dy = ty - d.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist > 1.0f) {
            float maxSpd = (best >= 0) ? 1.15f : 0.75f;
            float targetVx = (dx / dist) * maxSpd;
            float targetVy = (dy / dist) * maxSpd;
            d.vx += (targetVx - d.vx) * 0.06f;
            d.vy += (targetVy - d.vy) * 0.06f;
        }
        d.x = clampf(d.x + d.vx, 4.0f, arenaW - 4.0f);
        d.y = clampf(d.y + d.vy, 4.0f, arenaH - 4.0f);

        d.fireTimer -= 1.0f;
        if (d.fireTimer <= 0.0f && best >= 0 && bulletCount < MAX_BULLETS) {
            d.fireTimer = d.fireRate;
            float a = std::atan2(enemies[best].y - d.y, enemies[best].x - d.x);
            bool evo = (uLevels[UPG_DRONE] >= 10);
            Bullet& b = bullets[bulletCount++];
            b.x = d.x; b.y = d.y;
            b.vx = std::cos(a) * 5.2f; b.vy = std::sin(a) * 5.2f;
            b.size = 2.2f;
            b.dmg = evo ? 27.0f : 9.0f;
            b.life = 70;
            b.homingBoss = false;
            b.reflected = false;
            b.color = evo ? getEvoColor(save.equippedSkin) : ColorRGB{120, 255, 180};
        }
    }

    // Neon Beam (tracks C-Stick smoothly)
    if (beamLevel > 0) {
        float diff = wrapAngleDiff(player.aimAngle, player.beamAngle);
        player.beamAngle += diff * 0.14f;
        bool evo = (uLevels[UPG_NEON_BEAM] >= 10);
        float len = 135.0f + beamLevel * 12.0f;
        float bx2 = player.x + std::cos(player.beamAngle) * len;
        float by2 = player.y + std::sin(player.beamAngle) * len;
        float dps = (0.45f + beamLevel * 0.25f) * (evo ? 3.0f : 1.0f);
        float width = evo ? 10.0f : 6.0f;
        for (int i = enemyCount - 1; i >= 0; --i) {
            Enemy& e = enemies[i];
            if (distPointToSegment(e.x, e.y, player.x, player.y, bx2, by2) <= e.size + width) {
                e.hp -= dps;
                e.hitFlash = 3.0f;
                if (e.hp <= 0.0f) killEnemy(i);
            }
        }
    }

    // Void Anchors
    if (anchorLevel > 0) {
        anchorTimer += 1.0f;
        if (anchorTimer >= 720.0f && anchorCount < MAX_ANCHORS) {
            anchorTimer = 0.0f;
            VoidAnchor& va = anchors[anchorCount++];
            va.x = player.x + std::cos(player.aimAngle) * 55.0f;
            va.y = player.y + std::sin(player.aimAngle) * 55.0f;
            va.radius = 52.0f + anchorLevel * 6.0f;
            va.maxLife = 240;
            va.life = 240;
        }
    }
    bool evoAnchor = (uLevels[UPG_VOID_ANCHOR] >= 10);
    for (int a = anchorCount - 1; a >= 0; --a) {
        VoidAnchor& va = anchors[a];
        va.life--;
        for (int i = enemyCount - 1; i >= 0; --i) {
            Enemy& e = enemies[i];
            float dx = va.x - e.x;
            float dy = va.y - e.y;
            float d = std::sqrt(dx * dx + dy * dy);
            if (d < va.radius && d > 1.0f) {
                float pull = e.isBoss ? 0.2f : 1.15f;
                e.x += (dx / d) * pull;
                e.y += (dy / d) * pull;
                e.hp -= evoAnchor ? 0.7f : 0.25f;
                if (evoAnchor && !e.isBoss && d < 12.0f && randf() < 0.04f) e.hp = 0.0f;
                if (e.hp <= 0.0f) killEnemy(i);
            }
        }
        if (va.life <= 0) anchors[a] = anchors[--anchorCount];
    }

    // Enemy spawning
    if (isBossPresent()) {
        // Normal enemy spawning is PAUSED while a boss is alive!
        // Only the boss's Void Caller ability (bossSnipers > 0) can summon Void Snipers.
    } else if (static_cast<int32_t>(runTimeSec) >= nextBossThreshold) {
        spawnBossWave();
    } else {
        spawnTimer -= timeMul;
        if (spawnTimer <= 0.0f) {
            float rate = std::max(15.0f, (58.0f - bossesDefeated * 3.0f) / 1.20f); // ~20% faster spawn rate
            spawnTimer = rate;
            int burst = (bossesDefeated >= 3) ? 2 : 1;
            for (int b = 0; b < burst; ++b) spawnEnemy();
        }
    }

    // Update bullets
    for (int i = bulletCount - 1; i >= 0; --i) {
        Bullet& b = bullets[i];
        if (b.homingBoss) {
            int bi = getPrimaryBossIndex();
            if (bi >= 0) {
                float ang = std::atan2(enemies[bi].y - b.y, enemies[bi].x - b.x);
                b.vx = b.vx * 0.9f + std::cos(ang) * 0.6f;
                b.vy = b.vy * 0.9f + std::sin(ang) * 0.6f;
            }
        }
        b.x += b.vx;
        b.y += b.vy;
        b.life--;
        if (b.life <= 0 || b.x < 0 || b.x > arenaW || b.y < 0 || b.y > arenaH || isInsideObstacle(b.x, b.y, b.size)) {
            bullets[i] = bullets[--bulletCount];
            continue;
        }
        bool hit = false;
        for (int e = enemyCount - 1; e >= 0; --e) {
            Enemy& en = enemies[e];
            float dx = b.x - en.x;
            float dy = b.y - en.y;
            float rr = b.size + en.size;
            if (dx * dx + dy * dy <= rr * rr) {
                float mult = en.shielded ? 0.45f : 1.0f;
                en.hp -= b.dmg * mult;
                en.hitFlash = 4.0f;
                spawnParticles(b.x, b.y, 2, b.color, 1.5f);
                sfxEvents |= SFX_HIT;
                if (en.hp <= 0.0f) killEnemy(e);
                hit = true;
                break;
            }
        }
        if (hit) bullets[i] = bullets[--bulletCount];
    }

    // Update enemies & Aegis shield aura & Boss logic
    for (int i = 0; i < enemyCount; ++i) enemies[i].shielded = false;
    for (int i = 0; i < enemyCount; ++i) {
        if (enemies[i].type == ENEMY_AEGIS) {
            for (int j = 0; j < enemyCount; ++j) {
                if (i == j || enemies[j].isBoss) continue;
                float dx = enemies[j].x - enemies[i].x;
                float dy = enemies[j].y - enemies[i].y;
                if (dx * dx + dy * dy < 68.0f * 68.0f) enemies[j].shielded = true;
            }
        }
    }

    for (int i = enemyCount - 1; i >= 0; --i) {
        Enemy& e = enemies[i];
        if (e.hitFlash > 0.0f) e.hitFlash--;
        float dx = player.x - e.x;
        float dy = player.y - e.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (e.speed > 0.0f && dist > 1.0f) {
            float nx = dx / dist;
            float ny = dy / dist;
            if (e.type == ENEMY_VOID_CALLER) {
                const float prefDist = 115.0f;
                float radial = 0.0f;
                if (dist > prefDist + 16.0f)      radial =  1.0f; // Close in when too far
                else if (dist < prefDist - 16.0f) radial = -1.0f; // Back off when too close
                float strafe = (i & 1) ? 0.55f : -0.55f;
                e.x += (nx * radial - ny * strafe) * e.speed * timeMul;
                e.y += (ny * radial + nx * strafe) * e.speed * timeMul;
                e.x = clampf(e.x, e.size + 4.0f, arenaW - e.size - 4.0f);
                e.y = clampf(e.y, e.size + 4.0f, arenaH - e.size - 4.0f);
            } else {
                e.x += nx * e.speed * timeMul;
                e.y += ny * e.speed * timeMul;
            }
            resolveCircleObstacles(e.x, e.y, e.size);
        }

        // Void Sniper firing
        if (e.type == ENEMY_VOID_CALLER) {
            e.fireTimer -= timeMul;
            if (e.fireTimer <= 0.0f && enemyBulletCount < MAX_ENEMY_BULLETS) {
                e.fireTimer = 128.0f; // ~10% slower fire rate (115 * 1.11)
                float a = std::atan2(dy, dx);
                EnemyBullet& eb = enemyBullets[enemyBulletCount++];
                eb.x = e.x; eb.y = e.y;
                eb.vx = std::cos(a) * 2.8f;
                eb.vy = std::sin(a) * 2.8f;
                eb.size = 3.0f; eb.dmg = 12.0f; eb.life = 180; eb.fromSniper = true;
            }
        }

        // Boss AI
        if (e.isBoss) {
            e.hp = std::min(e.maxHp, e.hp + e.bossRegenRate / 60.0f * timeMul);
            e.bossOrbitAngle += 0.045f * timeMul;
            e.bossBeamAngle += 0.015f * timeMul;
            e.fireTimer -= timeMul;
            if (e.fireTimer <= 0.0f) {
                e.fireTimer = 65.0f;
                float a = std::atan2(dy, dx);
                for (int s = 0; s < e.bossMultishot && enemyBulletCount < MAX_ENEMY_BULLETS; ++s) {
                    float sp = (s - (e.bossMultishot - 1) * 0.5f) * 0.22f;
                    EnemyBullet& eb = enemyBullets[enemyBulletCount++];
                    eb.x = e.x; eb.y = e.y;
                    eb.vx = std::cos(a + sp) * 2.3f;
                    eb.vy = std::sin(a + sp) * 2.3f;
                    eb.size = 3.6f; eb.dmg = 14.0f; eb.life = 200; eb.fromSniper = false;
                }
            }
            if (e.bossDronesCount > 0) {
                e.bossDroneTimer -= timeMul;
                if (e.bossDroneTimer <= 0.0f && bossDroneCount < MAX_BOSS_DRONES) {
                    e.bossDroneTimer = 300.0f;
                    BossDrone& bd = bossDrones[bossDroneCount++];
                    bd.x = e.x; bd.y = e.y; bd.vx = 0; bd.vy = 0;
                    bd.ownerBossIdx = i;
                    bd.offsetX = (randf() - 0.5f) * 60.0f;
                    bd.offsetY = (randf() - 0.5f) * 60.0f;
                    bd.hp = 25.0f + e.bossTier * 8.0f;
                    bd.fireTimer = 80.0f;
                }
            }
            if (e.bossSnipers > 0) {
                e.bossSniperTimer -= timeMul;
                if (e.bossSniperTimer <= 0.0f && enemyCount < MAX_ENEMIES - 1) {
                    e.bossSniperTimer = 466.0f; // ~10% slower spawn rate (420 * 1.11)
                    spawnEnemy(ENEMY_VOID_CALLER);
                }
            }
        }

        // Orbital blade & Sub-shield collision
        bool destroyed = false;
        bool evoOrb = (uLevels[UPG_ORBITAL] >= 10);
        bool evoExp = (uLevels[UPG_EXPAND] >= 10);
        for (int o = 0; o < orbitalsCount; ++o) {
            float oa = player.orbitAngle + (kTwoPi / orbitalsCount) * o;
            float ox = player.x + std::cos(oa) * player.orbitalDist;
            float oy = player.y + std::sin(oa) * player.orbitalDist;
            float rSum = e.size + 6.0f;
            if ((ox - e.x) * (ox - e.x) + (oy - e.y) * (oy - e.y) <= rSum * rSum) {
                e.hp -= evoOrb ? 4.2f : 1.4f;
                if (evoExp && !e.isBoss && randf() < 0.03f) e.hp = 0.0f;
                e.hitFlash = 3.0f;
                if (e.hp <= 0.0f) { killEnemy(i); destroyed = true; break; }
            }
        }
        if (destroyed) continue;

        bool evoSub = (uLevels[UPG_SUB_SHIELD] >= 10);
        for (int s = 0; s < subShieldCount; ++s) {
            float sa = player.subOrbitAngle + (kTwoPi / subShieldCount) * s;
            float sx = player.x + std::cos(sa) * 18.0f;
            float sy = player.y + std::sin(sa) * 18.0f;
            float rSum = e.size + 4.5f;
            if ((sx - e.x) * (sx - e.x) + (sy - e.y) * (sy - e.y) <= rSum * rSum) {
                e.hp -= evoSub ? 3.6f : 1.2f;
                e.hitFlash = 3.0f;
                if (e.hp <= 0.0f) { killEnemy(i); destroyed = true; break; }
            }
        }
        if (destroyed) continue;

        // Player contact damage
        float hitR = player.size + e.size - 1.5f;
        if (dist <= hitR && player.invulnTimer <= 0.0f) {
            float dmg = e.isBoss ? 22.0f : (e.type == ENEMY_JUGGERNAUT ? 18.0f : 10.0f);
            hp -= dmg;
            player.invulnTimer = 38.0f;
            player.hitFlash = 10.0f;
            shake = 6.0f;
            sfxEvents |= SFX_PLAYER_HIT;
            if (hp <= 0.0f) {
                hp = 0.0f;
                triggerGameOver();
                return;
            }
        }
    }

    // Update boss drones (fixed atan2(dy, dx)!)
    for (int i = bossDroneCount - 1; i >= 0; --i) {
        BossDrone& bd = bossDrones[i];
        int bi = getPrimaryBossIndex();
        if (bi < 0) { bossDrones[i] = bossDrones[--bossDroneCount]; continue; }
        float tx = enemies[bi].x + bd.offsetX;
        float ty = enemies[bi].y + bd.offsetY;
        float ang = std::atan2(ty - bd.y, tx - bd.x);
        bd.vx = bd.vx * 0.9f + std::cos(ang) * 0.25f;
        bd.vy = bd.vy * 0.9f + std::sin(ang) * 0.25f;
        bd.x += bd.vx * timeMul;
        bd.y += bd.vy * timeMul;
        bd.fireTimer -= timeMul;
        if (bd.fireTimer <= 0.0f && enemyBulletCount < MAX_ENEMY_BULLETS) {
            bd.fireTimer = 110.0f;
            float pa = std::atan2(player.y - bd.y, player.x - bd.x);
            EnemyBullet& eb = enemyBullets[enemyBulletCount++];
            eb.x = bd.x; eb.y = bd.y;
            eb.vx = std::cos(pa) * 2.1f; eb.vy = std::sin(pa) * 2.1f;
            eb.size = 2.5f; eb.dmg = 8.0f; eb.life = 150; eb.fromSniper = false;
        }
    }

    // Update enemy bullets (with Phalanx directional shield & Spin orbital deflection!)
    bool evoPhalanx = (uLevels[UPG_PHALANX] >= 10);
    bool evoSpin = (uLevels[UPG_SPIN] >= 10);
    for (int i = enemyBulletCount - 1; i >= 0; --i) {
        EnemyBullet& eb = enemyBullets[i];
        eb.x += eb.vx * timeMul;
        eb.y += eb.vy * timeMul;
        eb.life--;
        if (eb.life <= 0 || eb.x < 0 || eb.x > arenaW || eb.y < 0 || eb.y > arenaH || isInsideObstacle(eb.x, eb.y, eb.size)) {
            enemyBullets[i] = enemyBullets[--enemyBulletCount];
            continue;
        }
        float dx = eb.x - player.x;
        float dy = eb.y - player.y;
        float d = std::sqrt(dx * dx + dy * dy);

        // Phalanx directional shield check (INVERTED 180 deg on back side relative to Beam/aim!)
        float shipScale = player.size / 7.5f;
        float phMin = 12.0f * shipScale;
        float phMax = 28.0f * shipScale;
        if (deflectorLevel > 0 && d > phMin && d < phMax) {
            float bAng = std::atan2(dy, dx);
            float shieldAng = player.aimAngle + 3.14159265f;
            float halfArc = 0.52f + std::min(0.65f, deflectorLevel * 0.07f);
            if (std::fabs(wrapAngleDiff(bAng, shieldAng)) <= halfArc) {
                if (evoPhalanx && bulletCount < MAX_BULLETS) {
                    Bullet& rb = bullets[bulletCount++];
                    rb.x = eb.x; rb.y = eb.y;
                    rb.vx = -eb.vx * 1.9f; rb.vy = -eb.vy * 1.9f;
                    rb.size = 3.2f; rb.dmg = 28.0f; rb.life = 70;
                    rb.homingBoss = false; rb.reflected = true;
                    rb.color = getEvoColor(save.equippedSkin);
                }
                spawnParticles(eb.x, eb.y, 3, {0, 245, 255}, 1.8f);
                enemyBullets[i] = enemyBullets[--enemyBulletCount];
                continue;
            }
        }

        // Evolved spin orbitals deflect bullets
        if (evoSpin && orbitalsCount > 0) {
            bool deflected = false;
            for (int o = 0; o < orbitalsCount; ++o) {
                float oa = player.orbitAngle + (kTwoPi / orbitalsCount) * o;
                float ox = player.x + std::cos(oa) * player.orbitalDist;
                float oy = player.y + std::sin(oa) * player.orbitalDist;
                if ((ox - eb.x) * (ox - eb.x) + (oy - eb.y) * (oy - eb.y) <= 9.0f * 9.0f) {
                    deflected = true;
                    break;
                }
            }
            if (deflected) {
                enemyBullets[i] = enemyBullets[--enemyBulletCount];
                continue;
            }
        }

        if (d <= player.size + eb.size && player.invulnTimer <= 0.0f) {
            hp -= eb.dmg;
            player.invulnTimer = 30.0f;
            player.hitFlash = 8.0f;
            shake = 5.0f;
            enemyBullets[i] = enemyBullets[--enemyBulletCount];
            sfxEvents |= SFX_PLAYER_HIT;
            if (hp <= 0.0f) {
                hp = 0.0f;
                triggerGameOver();
                return;
            }
        }
    }

    // Update gems
    for (int i = gemCount - 1; i >= 0; --i) {
        Gem& g = gems[i];
        float dx = player.x - g.x;
        float dy = player.y - g.y;
        float d = std::sqrt(dx * dx + dy * dy);
        if (d < player.magnetRadius && d > 0.1f) {
            float pull = 3.8f + (1.0f - d / std::max(1.0f, player.magnetRadius)) * 3.5f;
            g.x += (dx / d) * pull;
            g.y += (dy / d) * pull;
        } else {
            g.x += g.vx; g.y += g.vy;
            g.vx *= 0.9f; g.vy *= 0.9f;
        }
        if (d <= player.size + 8.0f) {
            xp += g.xp;
            runBits += g.bits;
            save.bits += g.bits;
            save.statsBits += g.bits;
            saveDirty = true;
            gems[i] = gems[--gemCount];
            sfxEvents |= SFX_GEM;
            if (xp >= nextXp && state == STATE_PLAYING) {
                triggerLevelUp();
            }
        }
    }

    // Update particles, shockwaves, floating text
    for (int i = particleCount - 1; i >= 0; --i) {
        Particle& p = particles[i];
        p.x += p.vx; p.y += p.vy;
        p.vx *= 0.94f; p.vy *= 0.94f;
        if (--p.life <= 0) particles[i] = particles[--particleCount];
    }
    for (int i = shockwaveCount - 1; i >= 0; --i) {
        Shockwave& sw = shockwaves[i];
        sw.life--;
        float t = 1.0f - static_cast<float>(sw.life) / std::max(1, sw.maxLife);
        sw.radius = sw.maxRadius * t;
        if (sw.life <= 0) shockwaves[i] = shockwaves[--shockwaveCount];
    }
    for (int i = floatingTextCount - 1; i >= 0; --i) {
        FloatingText& ft = floatingTexts[i];
        ft.y += ft.vy;
        if (--ft.life <= 0) floatingTexts[i] = floatingTexts[--floatingTextCount];
    }
}

} // namespace ns
