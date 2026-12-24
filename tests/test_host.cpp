#include "../src/game_data.h"
#include "../src/game_sim.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    using namespace ns;

    // 1. Test XP curve & Meta cost matching index.html
    assert(getRequiredXpForLevel(1) == 5);
    assert(getRequiredXpForLevel(10) == 68);
    assert(getRequiredXpForLevel(40) == 278);
    assert(getRequiredXpForLevel(41) > 278);
    assert(getMetaCost(0, 10) == 10);
    assert(getMetaCost(0, 30) == 30);

    // 2. Test dark-skin evolution colors
    assert(isDarkSkin(6) == true);   // STEALTH
    assert(isDarkSkin(13) == true);  // ABYSSAL
    assert(isDarkSkin(0) == false);  // DEFAULT
    assert(getEvoColor(6).r == 255 && getEvoColor(6).g == 0);
    assert(getEvoColor(0).r == 255 && getEvoColor(0).g == 170);

    // 3. Test CRC32 save/load roundtrip & corruption rejection
    const char* tmpPath = "/tmp/test_neon_save.dat";
    SaveData s1;
    initDefaultSave(s1);
    s1.bits = 123456;
    s1.statsKills = 777;
    s1.unlockedDash = 1;
    s1.equippedSkin = 4;
    assert(saveToFile(s1, tmpPath));

    SaveData s2;
    assert(loadFromFile(s2, tmpPath));
    assert(s2.bits == 123456);
    assert(s2.statsKills == 777);
    assert(s2.unlockedDash == 1);
    assert(s2.equippedSkin == 4);

    // Corrupt a byte and verify fallback
    FILE* f = std::fopen(tmpPath, "r+b");
    assert(f != nullptr);
    std::fseek(f, 12, SEEK_SET);
    unsigned char bad = 0xFF;
    std::fwrite(&bad, 1, 1, f);
    std::fclose(f);
    SaveData s3;
    assert(!loadFromFile(s3, tmpPath));
    assert(s3.bits == 0 && s3.equippedSkin == 0);

    // 4. Headless soak test across all 5 arena modes (18,000+ simulated frames!)
    GameSim sim;
    initDefaultSave(s1);
    s1.bits = 2000000;
    sim.init(s1);

    // Buy abilities & skins & hats
    assert(sim.buyAbility(0)); // DASH
    assert(sim.buyAbility(1)); // SLOW
    assert(sim.buyAbility(2)); // EMP
    assert(sim.buyMetaUpgrade(0));
    assert(sim.selectOrBuySkin(6));  // STEALTH
    assert(sim.selectOrBuyHat(13));  // CROWN
    assert(sim.save.equippedSkin == 6);
    assert(sim.save.equippedHat == 13);

    int totalFrames = 0;
    for (int m = 0; m < NUM_MODES; ++m) {
        sim.setMode(static_cast<ArenaMode>(m));
        sim.startRun();
        // Give upgrades including Level 10 evolutions!
        for (int u = 0; u < NUM_UPGRADES; ++u) {
            if (u == UPG_COMPACT_SHIELD) continue;
            sim.applyUpgrade(u);
        }
        for (int i = 0; i < 9; ++i) {
            sim.applyUpgrade(UPG_THRUSTERS);
            sim.applyUpgrade(UPG_PHALANX);
            sim.applyUpgrade(UPG_NEON_BEAM);
            sim.applyUpgrade(UPG_ORBITAL);
        }
        assert(sim.uLevels[UPG_THRUSTERS] >= 10);
        assert(sim.uLevels[UPG_PHALANX] >= 10);
        sim.spawnBossWave();
        assert(sim.isBossPresent());

        for (int f = 0; f < 3600; ++f) {
            InputState in;
            float ang = static_cast<float>(f) * 0.04f;
            in.moveX = std::cos(ang);
            in.moveY = std::sin(ang);
            in.aimActive = true;
            in.aimX = std::cos(-ang * 1.3f);
            in.aimY = std::sin(-ang * 1.3f);
            if (f == 120) in.pressedA = true;   // Test Evolved Teleport
            if (f == 240) in.pressedR = true;   // Test Void Dash
            if (f == 360) in.pressedL = true;   // Test Chrono Slow
            if (f == 480) in.pressedZR = true;  // Test EMP
            if (sim.state == STATE_LEVELUP) in.pressedA = true;
            if (sim.state == STATE_GAMEOVER) {
                sim.startRun();
                sim.hp = 9999.0f; sim.maxHp = 9999.0f;
            }
            sim.hp = sim.maxHp; // keep alive for full soak
            sim.update(in);

            assert(sim.enemyCount >= 0 && sim.enemyCount <= MAX_ENEMIES);
            assert(sim.bulletCount >= 0 && sim.bulletCount <= MAX_BULLETS);
            assert(sim.enemyBulletCount >= 0 && sim.enemyBulletCount <= MAX_ENEMY_BULLETS);
            assert(sim.gemCount >= 0 && sim.gemCount <= MAX_GEMS);
            assert(sim.particleCount >= 0 && sim.particleCount <= MAX_PARTICLES);
            assert(!std::isnan(sim.player.x) && !std::isnan(sim.player.y));
            totalFrames++;
        }
        std::printf("Mode %d (%s): OK (kills=%d, obs=%d, enemies=%d)\n",
                    m, kModeNames[m], sim.runKills, sim.obstacleCount, sim.enemyCount);
    }

    std::printf("ALL TESTS PASSED! Total simulated frames: %d\n", totalFrames);
    return 0;
}
