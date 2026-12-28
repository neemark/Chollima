# Chollima 1.17.0 review guide

Development included substantial AI-generated code, including this refactor. The previous submission was rejected for Vibecode. These notes describe the implementation and test limits for human review.

## Follow one color from the Garage to the player

1. PaletteBar.hpp handles the native picker. A locked color leaves the current effect unchanged. An accepted native selection clears the effect for that channel. Check the delayed tint refresh against other Garage mods.
2. EffectSelection.hpp remembers the last effect separately from the active one. EffectSchema.hpp keeps the persisted strings stable. Mode 3 is a retired alias for Rainbow.
3. Settings.hpp reads global controls, channel values, the selected slot and its morph target in order. LayerPalette.hpp stores colors and widths. Migration.hpp imports one earlier profile only when no current settings or save exists.
4. PlayerHooks.hpp binds sprites to channels. SpriteBindings.hpp maintains the sprite lookup. SpriteDraw.hpp temporarily switches programs for an active layer and restores the original. Batch.hpp handles multipart sprites. NativeTrails.hpp handles independent trail settings.
5. Echo.cpp records 32 samples at 24 Hz, limits catch-up to 200 ms and resets on clock rewind. Imprint.hpp saves the trace in thousandths. RenderPass.hpp passes eight vec4 uniforms to Shaders.hpp. Echo maps one history across the projected square and uses length for wave spacing.

## Run checks from this source archive

From a Visual Studio x64 developer PowerShell at the extracted root, run ./tests/review.ps1. It compiles the motion, migration, palette and desktop shader tests with assertions enabled. Use a desktop with an OpenGL context. The tests use mock Geode objects for persistence and UI. They do not measure gameplay FPS, emulate an Android GPU or prove compatibility with other mods.

## Manual checks before submission

Test a fresh profile and an existing profile. Verify saved presets across a restart. Try native colors and locked colors on each layer. Check a jump at 61 degrees and 60 percent length, retry, pause, dual mode, robot and spider forms. Verify fixed-color trails are unchanged. Compare frame times on Windows and a physical ARM64 device. Record the devices, Geode versions, competing color mods and the observed results.
