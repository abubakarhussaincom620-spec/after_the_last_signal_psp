# Art-Direction Translation: `Make-It-Realistic.txt` -> PSP GU/GUM C

This document translates the **visual art-direction ideas** from `Make-It-Realistic.txt` into genuine **Sony PSP hardware-compatible** C fixed-function rendering (`pspgu` / `pspgum`). All Three.js, HTML, CSS, JavaScript, WebGL, shader-pass, and browser instructions are ignored.

## Hardware Reality (PSP / PPSSPP)
- Display: **480x272** (16:9), double-buffered 32-bit `GU_PSM_8888` + 16-bit Z-buffer in EDRAM
- GPU: **Fixed-function Graphics Engine** (no GLSL/HLSL, no SSR, no real-time shadow maps, no SSAO, no AgX tone mapping)
- CPU/Memory: 333 MHz Allegrex MIPS, ~32 MB main RAM (~24 MB usable on PSP-1000, ~56 MB on PSP-2000/3000)
- Strategy: Push contrast, silhouette readability, muted color harmony, baked grime, native hardware fog, and low-cost procedural textures.

## Idea-by-Idea Mapping

| Art-Direction Concept (`Make-It-Realistic.txt`) | PSP-Compatible C Implementation in This Project |
|---|---|
| **One dominant light, weak ambient** (`#1`, `#2`) | `sceGuLight(0, GU_DIRECTIONAL, ...)` muted late-afternoon amber sun + weak cool `sceGuAmbient(COL_AMBIENT_INDOOR)` so rooms have clear bright/dark sides. |
| **Failing lamp curve** (`#8`) | `world_update()` drives a non-sine periodic burst flicker shared by both the lamp mesh color and `GU_LIGHT1` (`GU_POINTLIGHT`). |
| **Muted natural palette** (Rules) | `src/palette.h` keeps outdoor asphalt (`86,86,84`), grass (`74,88,48`), brick (`116,82,70`), and aged plaster desaturated with zero neon tones or pure `#FFFFFF` walls. |
| **Contact shade** (`#7`) | Procedural 64x64 radial alpha-falloff blob (`textures.c: shadow`) rendered under Ethan's boots and major furniture with `GU_BLEND` + depth-write disabled. |
| **Atmospheric depth fog** (`#14`, `#18`) | Native PSP hardware `sceGuEnable(GU_FOG)` + `sceGuFog(near, far, COL_FOG_COASTAL)` matched to the sky horizon gradient so distant buildings melt naturally into coastal haze. |
| **Two-tone weathered walls & grime** (`#32`, `#38`) | Procedural 64x64 `plaster` texture (dark skirting, lower oil-paint dado, thin dividing stripe, aged upper plaster) plus dark floor-corner vertex colors. |
| **Worn wood & cracked asphalt** (`#21`, `#39`, `#41`) | Procedural 64x64 `wood` (plank seams, subtle tonal shift) and `asphalt` (grit, cracks, darker wheel lanes). |
| **Window daylight patch** (`#6`) | Soft additive daylight quad projected across the apartment floorboards aligned with the real north window cutout. |
| **Walk with weight** (`#62`) | `player.c` advances `walk_cycle` strictly from actual collided distance travelled (`actual_step / step_len`), preventing foot sliding, with blended idle/walk/run lean and breath. |
| **Natural lens & handheld camera** (`#84`, `#85`) | `CAM_FOV_DEG = 50.0f` (`sceGumPerspective`) with spring-follow damping and subtle low-frequency movement micro-sway. |
| **Quiet cinematic UI** (`#100`) | Built-in crisp 3x5 GU bitmap font, thin health/stamina bars, subtle translucent backdrops, and slow camera orbit title screen over the live 3D scene. |

## What Is Intentionally Left Out (PSP Limits)
- Screen-space ambient occlusion (SSAO) and screen-space planar puddle reflections (SSR)
- High-resolution HDR skyboxes / real-time environment cube maps
- Full PBR GGX microfacet shaders and post-process bloom / depth-of-field / motion blur
- Sculpted high-poly SDF characters (replaced with clean, articulated low-poly hierarchical box/limb rig)
