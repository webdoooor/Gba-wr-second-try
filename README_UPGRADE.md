# MechArena3DS – Visual Upgrade Pass

This source update focuses on fixing the 3D depth setup and improving the arena, robot presentation, weapon feedback, and battle HUD.

## Main changes
- Reverse-Z perspective now matches `GPU_GEQUAL` and a zero depth clear. This is an important candidate fix for the previously blank 3D screen.
- The render target is selected before clearing each frame.
- Expanded arena geometry with green industrial floor accents, cover, pylons, and beacon details.
- Increased procedural vertex capacity.
- Added procedural body bob and shared twin weapon-mount geometry.
- Added two weapon slots, cooldown display, ability display, and Y-button slot switching.
- Improved projectile speed and explosion timing.

## Build and test
Push the source files to GitHub and run the `MechArena3DS Build` workflow. A successful build only proves compilation; test the `.3dsx` on your 3DS/emulator to verify visibility and performance.

## Storage budget
The 1 GB figure is treated as an asset-development ceiling, not a target file size. This pass adds procedural geometry rather than large uncompressed assets, which is more suitable for 3DS memory and performance limits.
