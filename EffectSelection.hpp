#pragma once
inline std::string lastEffectKey(int c) {
    return (std::string("last-") + char('a' + activeSlot) + "-") + std::to_string(c);
}
inline void chooseEffect(int channel, int mode) {
    auto m = Mod::get();
    if (!mode && cfg.mode[channel]) m->setSavedValue(lastEffectKey(channel), cfg.mode[channel]);
    if (mode && cfg.mode[channel] == 4 && mode != 4)
        m->setSavedValue("pause-" + std::to_string(channel), false);
    if (mode && !cfg.on) m->setSettingValue<bool>("enabled", true);
    m->setSettingValue<std::string>(looks::keys[channel], std::string(looks::modes[mode]));
    reload();
}

// The editor and the Garage swatch show the same saved effect even when
// the game is using a regular colour. Only the swatch enables Chollima.
inline int previewMode(int c) { return cfg.mode[c] ? cfg.mode[c] : cfg.lastMode[c]; }
inline void editEffect(int channel, int mode) {
    auto m = Mod::get();
    if (previewMode(channel) == 4 && mode != 4) m->setSavedValue("pause-" + std::to_string(channel), false);
    m->setSavedValue(lastEffectKey(channel), mode);
    if (cfg.mode[channel])
        m->setSettingValue<std::string>(looks::keys[channel], std::string(looks::modes[mode]));
    reload();
}
