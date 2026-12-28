# Chollima

Give **Color 1**, **Color 2** and **Glow** their own gradients. Keep one layer still, animate another, or let the colors follow your jumps. Your changes are visible only on your device.

## Start in the Garage

Open the color picker and choose **Col1**, **Col2** or **Glow**. Tap the **gear** beside the animated square to edit that layer. Tap the square to apply it. Choose a regular color to switch back.

## Build a gradient

Pick a palette or make your own with **2 to 12 colors**. Tap a color to select it, then tap it again to edit. Use **+** to insert a color after the selection and **-** to remove the outlined color.

- **Square** runs the colors across your icon. **Circle** wraps them around its center.
- **Echo** follows your movement. Tap **Imprint** after a run to keep its pattern.
- **Metal** adds shifting reflections. Try **Original** for silver, then **Resume** to animate it.
- **RGB** blends your palette into a second one and back.

You can also use a local PNG or JPEG as the color pattern with **Photo**.

## Keep your favorite looks

**Slot** saves up to six complete setups. To save an effect with its colors, open **Presets > My Presets**, enter a name and tap **Save**.

In **Settings**, choose which forms use Chollima and whether your colors extend to ghosts and tintable trails.


## Color tools

New RGB presets also keep a copy of the target palette from another slot. Save colors and widths in **Palettes > My Palettes** or a full gradient in **Presets > My Presets**. Copy HEX colors with **Palettes > Copy** and import them via **My Palettes > Paste HEX**. Tap **Smooth** or **Hard** to adjust transitions and Metal stripe density. In Settings you can adjust trail brightness and disable wave coloring independently.


## Choose what changes

In **Settings**, use **Icon forms** to disable a whole form. Under **Exclude specific icon IDs**, enter numbers like **1, 7, 42** for that form. Clear the field to remove the exclusions. Regular trails, wave trails and ghosts have independent switches in **Trails and ghosts**.

## Building

This revision targets Geometry Dash 2.2091 and Geode SDK 6.1.0.
Set GEODE_SDK and use the Geode CLI with the platform toolchain.
Build Windows x64 with MSVC or Android arm64-v8a with the Android NDK.
The test binaries used MSVC 14.44 and NDK r29.
This project uses C++23. Build the Chollima target in Release mode.

The mod ID is vxmdq.chollima. User images and saved presets stay on the device.
Developed with AI assistance. See ARCHITECTURE.md for code provenance, test instructions and limitations.
