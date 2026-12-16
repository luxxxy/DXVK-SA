# DXVK 1.10.3 SA 0.7 Lean

Experimental 32-bit D3D9 build for Winlator. Close the game. Back up the current local d3d9.dll outside the game directory, then put the new d3d9.dll beside gta_sa.exe. Keep the existing Wine override, renderer, resolution, affinity and Box64 version. Do not copy this DLL into a Windows system folder. Restore the backed-up DLL with the game closed to undo this test.

Use DXVK_HUD=version,fps to check the SA-0.7-lean label. For a fair comparison use the same HUD on both builds, the same saved game and camera, and repeat the same route after warm-up with screen recording off. Compare 0.6, 0.7, then 0.6 again. Optional version,frametimes enables the 0.5 rolling statistics on this build. The 0.6 sampling thread and per-call profiling hooks are absent.

This branch starts from SA 0.5. It tracks bound vertex streams instead of walking all 16 slots per draw and skips duplicate fixed-function shader commands when the complete shader key is unchanged. The cache is invalidated on program changes, reset and temporary pixel-shader unbinds. It also consumes pending programmable vertex shader restoration after a transformed draw. It does not change the game's settings, remove objects or skip draw calls.

The workflow applies both patches to pinned DXVK 1.10.3, tests cache and stream logic, and checks rendered pixels with the actual Win32 DLL on Wine and software Vulkan. It does not benchmark Android or include any game content. The original zlib/libpng license is included.
