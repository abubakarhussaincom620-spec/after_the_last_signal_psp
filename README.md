# AFTER THE LAST SIGNAL — PSP / PPSSPP (Milestone 1 Source)

A genuine **C / PSPSDK / PSP GU / GUM** homebrew foundation for Sony PSP and **PPSSPP**, built from scratch for **Milestone 1** (Apartment 3B interior + visible Greyhaven coastal street outside + Ethan third-person controller + interaction + pause menu + `ms0:/` save/load).

> **Honest Build Status:** The sandbox environment used to generate this source did **not** have `psp-gcc`, `pspsdk`, `mksfo`, `pack-pbp`, or `PPSSPP` installed, and had no outbound internet access. Therefore, **no `EBOOT.PBP` binary has been compiled or tested in PPSSPP yet.** All non-PSP core logic (world, collision, player gait/stamina, lamp flicker, procedural textures, save checksum & file roundtrip) was compiled and verified with host `gcc` via `tests/host_check.c`.

## Milestone 1 Contents
- Title screen over slow cinematic camera orbit inside Ethan's apartment
- Articulated low-poly **Ethan** with distance-driven walk/run animation (no foot sliding) & boots darker than trousers
- Third-person spring-follow camera (`L`/`R` orbit) with 50-degree natural FOV and subtle movement sway
- Apartment 3B interior (two-tone weathered plaster, worn floorboards, window cutout, furniture, warm failing lamp, daylight floor patch, contact shadows)
- Visible **Greyhaven** exterior through the north window (overcast sky gradient, native PSP fog haze, wet asphalt, faded lane markings, 5 building facades with lit/dark windows, street lamps, subtle rain streaks)
- 4 interactive story beats (`Nancy's note`, `Emergency radio`, `Window look`, `Deadbolted door`)
- Pause menu with **Save Game / Load Game** using `ms0:/PSP/SAVEDATA/ATLS00001/SAVE.DAT` + FNV-1a checksum

## PSP Controls
- **Analog nub:** Move Ethan
- **Square (hold):** Sprint (uses stamina)
- **L / R triggers:** Orbit camera
- **Cross (`X`):** Interact / Confirm
- **Circle (`O`):** Load Save (Title) / Close / Back
- **D-pad Up/Down:** Navigate Pause Menu
- **Start:** Pause / Resume

## Building `EBOOT.PBP` in the Cloud (Zero Android SDK Installs)
This project includes `.github/workflows/build-psp.yml`, which compiles a real `EBOOT.PBP` inside the official `pspdev/pspdev:latest` Docker container on GitHub Actions.

1. Create a new GitHub repository and upload/push this project folder (keeping `.github/workflows/build-psp.yml`).
2. Open the **Actions** tab in GitHub on your phone browser and run **Build PSP EBOOT.PBP** (it also runs automatically on push to `main`).
3. Download the **AfterTheLastSignal-PSP-EBOOT** artifact ZIP.
4. Extract it so the file sits at:
   `PSP/GAME/AfterTheLastSignal/EBOOT.PBP`
5. Copy that folder into your PPSSPP `memstick/PSP/GAME/` directory and launch **AFTER THE LAST SIGNAL**.

## Local Host Logic Verification (Optional)
```bash
gcc -Wall -Wextra -std=c99 -O2 -Isrc tests/host_check.c src/world.c src/player.c src/save.c src/textures.c -lm -o host_check && ./host_check
```

## Known Limitations (Milestone 1)
- No audio playback yet (scheduled for Stage 5/6)
- No zombies or exterior street navigation yet (apartment + visible Greyhaven block only)
- Procedural 64x64 linear RGBA textures (swizzling & `.png`/atlas pipeline planned as world grows)
- PSP-side `psp-gcc` compilation and PPSSPP runtime FPS still need to be verified via the included GitHub Actions build.
