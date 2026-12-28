# 1.17.0

- Separate motion sampling, settings, rendering and Garage controls.
- Reset Echo history when the level clock rewinds.

# 1.16.4

- Renamed the mod to Chollima. Existing settings, palettes and photos are imported on first use.
- Echo maps each jump once across the icon at any angle and length.
- Refresh Garage previews after switching from a custom effect to a regular colour.

# 1.16.3

- New RGB presets keep a copy of the second palette and its widths when the source slot changes.
- Check PNG and JPEG dimensions before decoding and save the validated file using a temporary copy.
- Skip inactive player layers. Auto leaves regular trails alone when their native tint is unavailable.

# 1.16.2

- Exclude individual icon IDs for each form. Regular trails, wave trails and ghost snapshots can stay on when the icon effect is off.

# 1.16.1

- Smooth hard edges at display resolution in the editor, including paused Echo and Metal.
- Add first-launch migration for settings, palettes and photos from earlier builds.

# v1.16.0

- Save named palettes and full presets, including colors and widths. Copy and paste HEX colors.
- Tap Smooth or Hard for variable softness. Metal also has a stripe density slider.
- Pause freezes live Echo. Wave trails and trail brightness have separate controls.

# 1.15.3

- Use the Garage's own selection corners and cursor size on Android.

# 1.15.2

- Show a dedicated selection outline on the active Chollima swatch on Android.

# 1.15.1

- Cache gradient colors and blend palette rows on the GPU.
- Avoid rebuilding the editor while dragging sliders.
- Skip repeated Garage preview bindings for unchanged icons.

# 1.15.0

- Preview your colors as soon as the Garage opens.
- Save named gradient settings and reuse them with another palette.
- Insert colors after the selected swatch or append them with no selection.
- Smooth Echo near the corners of rotated gradients.
- Keep the color editor independent of menu themes, shop artwork and editor textures.
