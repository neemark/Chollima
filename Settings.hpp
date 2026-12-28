#pragma once
void loadChannel(Mod *m, int j) {
    cfg.fade[j] = m->getSavedValue<bool>("fade-" + std::to_string(j), false);
    cfg.fadeAngle[j] = m->getSavedValue<int>("fade-angle-" + std::to_string(j), 0);

    auto suffix = "-" + std::to_string(j);
    auto saved = m->getSavedValue<std::vector<int>>("stamp" + suffix);
    cfg.pinned[j] = decodeTrace(saved, cfg.stamp[j]) && m->getSavedValue<bool>("pinned" + suffix, false);
    if (cfg.pinned[j]) cfg.stamp[j] = smoothTrace(cfg.stamp[j]);
    cfg.back[j] = m->getSavedValue<bool>("reverse" + suffix, false);
    cfg.hard[j] = m->getSavedValue<bool>("hard" + suffix, false);
    cfg.rotate[j] = m->getSavedValue<bool>("photo-rotate" + suffix, false);
    cfg.paused[j] = m->getSavedValue<bool>("pause" + suffix, false);
    cfg.angle[j] = std::clamp(
        m->getSavedValue<int>("angle" + suffix, int(m->getSettingValue<int64_t>("angle"))), 0, 360);
    cfg.speed[j] = std::clamp(
        m->getSavedValue<int>("speed" + suffix, int(m->getSettingValue<int64_t>("speed"))), 0, 120);
    cfg.length[j] = std::clamp(
        m->getSavedValue<int>("length" + suffix, int(m->getSettingValue<int64_t>("scale"))), 20, 300);
}
void loadSlot(Mod *m, int c) {
    auto k = shineKey(activeSlot, c);
    cfg.softness[c] = cfg.hard[c] ? 0 : std::clamp(m->getSavedValue<int>("blend-" + k, 100), 1, 100);
    cfg.bands[c] = std::clamp(m->getSavedValue<int>("bands-" + k, 100), 25, 300);
    cfg.shine[c] = std::clamp(m->getSavedValue<int>(k, 2), 1, 3);
    cfg.palette[c] = LayerPalette::read(activeSlot, c);
    auto key = std::string("last-") + char('a' + activeSlot) + "-" + std::to_string(c);
    cfg.lastMode[c] = effectTabs::migrate(std::clamp(m->getSavedValue<int>(key, 2), 1, 8));
}
void loadMorphTarget(Mod *m, int c) {
    auto &dst = cfg.target[c];
    dst = Target{};
    int index = m->getSavedValue<int>("morph-" + std::to_string(c), -1);
    if (index == savedRamp::id) {
        savedRamp::load(m->getSavedValue<savedRamp::Data>(savedRamp::key(activeSlot, c)), dst);
        return;
    }
    if (index < 0 || index >= slotCount + 9 || index == activeSlot) return;
    bool preset = index >= slotCount;
    auto prefix = std::string("look-") + char('a' + index) + "-";
    if (!preset && !m->getSavedValue<bool>(prefix + "exists", false)) return;
    dst.index = index;
    auto source = preset ? LayerPalette{} : LayerPalette::read(index, c);
    auto colors = palettes::get(preset ? palettes::presetId(index - slotCount) : 0);
    dst.count = preset ? colors.count : source.count;
    for (int i = 0; i < dst.count; i++) {
        int rgb = preset ? colors.colors[i] : source.rgb[i];
        for (int j = 0; j < 3; j++)
            dst.stops[4 * i + j] = ((rgb >> (16 - j * 8)) & 255) / 255.f;
        dst.stops[4 * i + 3] = preset ? 1.f : .01f * source.weight[i];
    }
}
void reload() {
    auto m = Mod::get();
    cfg.on = m->getSettingValue<bool>("enabled");
    cfg.preview = m->getSettingValue<bool>("preview");
    cfg.steadyBall = m->getSettingValue<bool>("steady-ball");
    for (int c = 0; c < 3; c++)
        cfg.mode[c] = looks::parseMode(m->getSettingValue<std::string>(looks::keys[c]));
    int i = 0;
    for (auto key : {"cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"}) {
        cfg.excluded[i].set(m->getSettingValue<std::string>(std::string("skip-") + key));
        cfg.forms[i++] = m->getSettingValue<bool>(key);
    }
    cfg.reverse = m->getSettingValue<bool>("reverse");
    cfg.ghosts = m->getSettingValue<bool>("ghost-color");
    cfg.waveTrail = m->getSettingValue<bool>("wave-trail");
    cfg.gain = m->getSettingValue<int64_t>("trail-brightness") * .01f;
    cfg.trails = m->getSettingValue<bool>("trail-color");
    auto source = m->getSettingValue<std::string>("trail-source");
    cfg.autoTrail = source == "Auto";
    cfg.trailChannel = source == "Col1"   ? 0
                       : source == "Col2" ? 1
                       : source == "Glow" ? 2
                       : cfg.mode[0]      ? 0
                       : cfg.mode[1]      ? 1
                       : cfg.mode[2]      ? 2
                                          : -1;
    cfg.sat = m->getSettingValue<int64_t>("saturation") * .01f;

    ++cfg.revision;
    activeSlot =
        std::clamp(m->getSavedValue<int>("active-slot", m->getSavedValue<bool>("look-b", false) ? 1 : 0), 0,
                   slotCount - 1);
    for (int c = 0; c < 3; c++) {
        loadChannel(m, c);
        loadSlot(m, c);
        loadMorphTarget(m, c);
    }
}
