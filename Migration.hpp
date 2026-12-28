#pragma once
// One-way ID migration. Never overwrite an existing Chollima setup.
static void importPreviousID(Mod *m) {
    namespace fs = std::filesystem;
    auto save = nativePath(m->getSaveDir().string());
    auto config = nativePath(m->getConfigDir().string());
    std::error_code ec;
    // Pick one profile so old photos and presets cannot be mixed.
    auto prev = save.parent_path() / "vxmdq.chromium";
    auto legacy = (fs::exists(prev / "saved.json", ec) || fs::exists(prev / "settings.json", ec))
                      ? "vxmdq.chromium"
                      : "vxmdq.chroma";
    auto copy = [&](fs::path const &dir, std::string const &file) {
        auto src = dir.parent_path() / legacy / file;
        if (!fs::is_regular_file(src, ec)) return false;
        fs::create_directories(dir, ec);
        auto copied = fs::copy_file(src, dir / file, fs::copy_options::skip_existing, ec);
        if (ec) log::warn("Could not import {}", file);
        return copied;
    };
    if (fs::exists(save / "saved.json", ec) || fs::exists(save / "settings.json", ec)) return;
    bool settings = copy(save, "settings.json");
    bool saved = copy(save, "saved.json");
    copy(config, "layer.png");
    for (int i = 0; i < slotCount; i++)
        for (int c = 0; c < 3; c++)
            copy(config, std::string(1, char('a' + i)) + "-" + std::to_string(c) + ".png");
    if ((settings || saved) && !m->loadData()) log::warn("Could not reload imported settings");
}
