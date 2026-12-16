# DXVK SA 0.6 CPU profiler

This experimental Win32 D3D9 DLL adds diagnostics to the 0.5 cache build of [DXVK 1.10.3](https://github.com/doitsujin/dxvk/tree/v1.10.3). Rendering settings, the 1 MiB temporary buffer and transform cache are unchanged. This branch is for measurements. Sampling and extra HUD text can affect FPS. No game files are included. The package includes the upstream zlib/libpng license.

## One screenshot

1. Close the game and move your existing local `d3d9.dll` to a backup folder. Copy only the supplied `d3d9.dll` beside `gta_sa.exe`. Leave system DLLs and your Wine override alone.
2. Keep the same Winlator settings. Your existing DXVK HUD works if it includes `version` and `frametimes`. Otherwise use `DXVK_HUD=version,frametimes`. Check the HUD ends in `SA-0.6-cpu`.
3. With the screen recorder off, run toward the footbridge for about 15 seconds. Take one screenshot of the full HUD during a slowdown. The rows cover roughly the preceding five seconds. A gap over two seconds resets the window.
4. After the test, exit and restore your 0.5 DLL for normal play. Omitting `frametimes` disables the observer and CPU readings in 0.6.

## Read the overlay

- **CPU/frame** shows average kernel plus user CPU milliseconds per frame on the thread calling Present (Main) and DXVK's command-stream thread (Worker). These times overlap. Main includes the game, translation and DXVK calls. Missing, frozen, reversed or implausible thread clocks display `n/a`. Wine implementations and timer precision may vary.
- **Wall%** estimates where the presenting thread was during elapsed time, including descheduling and waits. Read across each row. **All** covers the whole window. **Slow** includes only intervals over 100 ms. Percentages round independently. Dashes mean fewer than 40 observations for that row.
- **Out** covers time outside the marked methods, including game logic, the emulator, sleeps and unmarked calls. **Draw** covers draw calls, their preparation and vertex processing. **State** includes state changes and other device-locked calls. **Data** includes resource creation, mapping, copies and preloads. **Pres** covers the swap-chain Present call. A nested call keeps its outermost category. These shares are approximate and cannot isolate Box64 or hardware throttling.
- **Slow** counts long frames and their samples (ticks) out of the totals. A sleeping observer checks one numeric marker every 3 to 6 ms plus scheduling delays. Sampling can miss very short calls. No stacks, user content, network traffic or extra log files are collected by the profiler.
- **Present** measures time in PresentImage. **CS wait** and **GPU** are CPU waits for command processing and resource synchronization. These do not cover all waits. **Queue** estimates device queue activity from DXVK's idle counter. **Draws** includes the HUD. **Pipes** counts new graphics pipelines.

## Verification

The workflow pins DXVK, applies the 0.5 and 0.6 patches in order, exercises the cache, timer, observer and display logic, and verifies the 32-bit exports and build ID. The Wine smoke test uses a synthetic triangle, a device reset and deliberate delays outside D3D9 on a software Vulkan driver. Its frame rate is unrelated to performance in Winlator on a phone.
