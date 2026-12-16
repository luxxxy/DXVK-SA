# DXVK SA 0.5 cache experiment

This is a modified build of [DXVK 1.10.3](https://github.com/doitsujin/dxvk/tree/v1.10.3) for the 32-bit Direct3D 9 version of San Andreas in Winlator. It contains no game files. The archive includes the upstream zlib/libpng license. Performance on a particular phone needs an on-device test.

## Install or restore

1. Close the game. Keep a backup of the current local `d3d9.dll` outside the game folder.
2. Copy only the supplied `d3d9.dll` next to `gta_sa.exe`. Keep your working Wine override and graphics settings.
3. With `DXVK_HUD=version,frametimes` the version should end in `SA-0.5-cache`. Existing HUD lists that contain both entries also work.
4. To roll back, exit and restore your previous local DLL. Leave Winlator's system directories alone.

## A quick measurement

Run through the slow area with the screen recorder off. After at least six seconds of gameplay there, take one screenshot with the cyan lines visible. Keep the same save, route, camera, resolution and device conditions when comparing two builds. The new data appears automatically whenever the DXVK frame-time graph is enabled. For ordinary play, remove `frametimes` from the HUD list to turn off both the graph and the extra measurements.

The readout covers up to ten consecutive periods of at least half a second each. It updates roughly twice per second. It starts over on a reset or a gap over two seconds. There is no new file logging or networking.

- **Seconds and FPS** give the rounded duration and the rate of completed D3D9 Present calls in this window. **Max** is the longest interval between calls. **>100** counts intervals over 100 ms out of the total.
- **Present** measures average time per frame in DXVK's PresentImage call, including image acquisition, display submission and latency waits. **CS** and **GPU wait** report average CPU time per frame in DXVK's command-stream synchronization and resource waits. These counters do not cover all processing or waits. Avoid adding them together.
- **Queue** estimates queue activity from DXVK's idle counter. It can include driver and scheduling delays. **Draws** is the average number of DXVK draw calls per frame including the HUD. **Pipes** counts new graphics pipelines during the whole sample.
- **Inverses saved** compares the average number of skipped matrix inversions to the number that the original fixed-function vertex constant update would perform per frame. Counts are rounded down.

## Source and verification

The patch keeps the 0.4 baseline state checks and 1 MiB temporary buffer. It reuses inverse view, world-view and normal matrices and transformed lights when their inputs match byte for byte. It always writes fresh constant-buffer slices. No changes were made to the game's simulation, graphics settings or sync policy.

The workflow checks the upstream revision, applies `patches/sa-0.5.patch`, runs `tests/sa.cpp` against DXVK's matrix implementation and a test light type, then builds a Win32 DLL and verifies its exports and version. The host tests do not exercise Vulkan, Android or the game.
