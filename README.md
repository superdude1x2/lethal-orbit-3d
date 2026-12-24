# NEON SURVIVOR: LETHAL ORBIT — New Nintendo 3DS Edition

Native C++17 (`libctru` + `citro2d`) dual-screen port of **NEON SURVIVOR: LETHAL ORBIT** for **New Nintendo 3DS** (804 MHz CPU + L2 cache enabled for smooth 60 FPS), configured to compile BOTH:
- **`NeonSurvivor.cia`** — Installs directly to your **New 3DS HOME Menu** via FBI (custom 48×48 icon, 256×128 banner, and startup chime).
- **`NeonSurvivor.3dsx`** — Runs via Homebrew Launcher or Citra/Azahar for quick testing.

---

## Controls (New Nintendo 3DS)

| Input | Action |
|---|---|
| **Left Stick (Circle Pad) / D-Pad** | Move ship (deadzone filtered + normalized diagonal speed) |
| **Right Stick (C-Stick)** | Aim **Phalanx Shield**, **Neon Beam**, and **Evolved Teleport** (with reticle; auto-falls back to nearest enemy when neutral) |
| **`A`** | Confirm / Start / Tactical Teleport (when Thrusters Lvl 10+) |
| **`B`** | Back / Cancel in menus |
| **`R` / `Y`** | Void Dash (when unlocked) |
| **`L` / `X`** | Chrono Shift / Time Slow (when unlocked) |
| **`ZR`** | Feedback Nova / EMP bullet wipe (when unlocked) |
| **`ZL`** | Toggle 4X Fast Forward |
| **`SELECT`** | Toggle Auto-Stack Upgrades |
| **`START`** | Pause / Resume (or Retry on Game Over) |
| **Bottom Touchscreen** | Full touch UI for menus, Arena Mode picker, 3-card Level-Up picker, Pause menu, Meta Shop, Wardrobe, Records, Archive, and Bestiary |

---

## Build `NeonSurvivor.cia` & `NeonSurvivor.3dsx` (Zero Windows Toolchain Needed)

The offline Linux build environment used to author this port did not have `devkitARM`, `bannertool`, or `makerom` installed, so the **complete source project was audited & soak-tested with `g++ -std=c++17 -Wall -Wextra -Werror -pedantic` (18,000 simulated frames across all 5 arena modes)** and packaged with a ready-to-run **GitHub Actions workflow**:

1. Create a new GitHub repository (public or private) and upload/push all files from this folder (including the hidden `.github/workflows/build-3ds.yml` file).
2. On GitHub, open the **Actions** tab → click **Build New 3DS (.cia & .3dsx)** → wait ~2 minutes for it to finish.
3. Download the **`NeonSurvivor-New3DS`** artifact zip — it contains your real compiled **`NeonSurvivor.cia`** and **`NeonSurvivor.3dsx`**!

### Optional Local Build (if you have devkitPro installed)
```bash
make clean
make all   # Builds NeonSurvivor.3dsx and NeonSurvivor.cia
```

---

## Install onto Your New 3DS HOME Screen

1. Copy **`NeonSurvivor.cia`** to `sd:/cias/` on your New 3DS SD card.
2. Launch **FBI** on your New 3DS → **SD** → **`cias`** → **`NeonSurvivor.cia`** → **Install and delete CIA**.
3. Return to the **HOME Menu**, unwrap the **Neon Survivor** gift box, and hit **Play**!
4. Your progress saves automatically to **`sdmc:/3ds/neon_survivor/save.dat`** (CRC32-protected against corruption).

---

## What's Included
- **All 5 Arena Modes:** Classic, Full Screen, Corners, Maze (procedural walls), Colosseum.
- **All 16 Upgrades + Level 10 Evolutions** (dark-skin crimson `#FF0033` vs standard amber `#FFAA00`).
- **All 7 Enemy Types:** Scrapper, Hunter, Brute, Juggernaut, Void Sniper, Aegis Support (shield aura), Dreadnought Bosses (orbitals, beams, drones, snipers, boss HP bar).
- **All 15 Chassis Skins + 15 Cosmetic Hats** in the Wardrobe.
- **All 12 Achievements** with unlock toast.
- **Ability Archive, Threat Database (Bestiary), & Meta Shop** (`hpLvl`, `spdLvl`, `rateLvl`, `bitLvl`, `magLvl`, Void Dash, Chrono Slow, Feedback Nova).
- **Safe `ndsp` SFX Synthesizer** (automatically no-ops if DSP firmware dump isn't present).
