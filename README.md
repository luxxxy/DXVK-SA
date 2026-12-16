# Box64 0.4.4 SA1 for official Winlator

This branch builds an experimental component for the official GLIBC version of Winlator. It leaves the game and D3D9 DLL alone. Choose the component only on a compatible build with a Box64 file importer. The app-wide selector also affects other containers. Close all containers before switching versions and record the original selection.

Unzip the GitHub artifact once. In Winlator Settings, use the install-from-file option for Box64 Version, select the WCP file, choose 0.4.4-sa1 and save. Relaunch the same container. To undo, stop all containers and select the original 0.4.4. No APK replacement, system-directory changes or root access are needed.

## Experiment

This is a downstream, AI-assisted build, independent of upstream. The recipe applies a small patch to the ARM64 translator in Box64 v0.4.4. For eligible x86-32 direct memory accesses it emits the upper half of the address in a single MOVZ and passes the lower half as the scaled memory offset. The fast path checks width, range and alignment. Segmented and lock-tracked operations keep the original path. It uses the official Winlator component as the reference for the dynamic loader. The upstream version string may still say 0.4.4. Check the selected component in Settings.

The synthetic test uses a freestanding compatibility-mode instruction loop. This is a correctness test. Only a repeatable comparison on the same phone can establish a gameplay improvement. Keep the game, save, camera, Box64 preset, DXVK, affinity and thermal conditions consistent. Compare repeated passes, including a return to the original component. The earlier D3D9 build remains on the sa-0.6-cpu branch.
