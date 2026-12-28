#pragma once
inline bool importPhotoFile(int channel, std::filesystem::path const &src) {
    auto dest = photoPath(channel);
    auto &photo = photos[channel];
    Ref<CCTexture2D> image;
    ByteVector bytes;
    if (!readPhoto(src, image, &bytes)) {
        FLAlertLayer::create("Chollima", "Choose a PNG or JPEG up to 32 MB and 8192 pixels per side.", "OK")
            ->show();
        return false;
    }
    std::error_code ec;
    if (!std::filesystem::equivalent(src, nativePath(dest.string()), ec) &&
        !geode::utils::file::writeBinarySafe(dest, bytes)) {
        FLAlertLayer::create("Chollima", "Could not save your photo.", "OK")->show();
        return false;
    }
    photo.texture = image;
    photo.tried = true;
    Mod::get()->setSavedValue("pause-" + std::to_string(channel), true);
    photo.phase = 0.f;
    editEffect(channel, 4);
    return true;
}
#ifdef _WIN32
inline bool importPhoto(int channel) {
    auto lib = LoadLibraryW(L"comdlg32.dll");
    if (!lib) return false;
    auto open = reinterpret_cast<decltype(&GetOpenFileNameW)>(GetProcAddress(lib, "GetOpenFileNameW"));
    wchar_t fileName[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = GetActiveWindow();
    dialog.lpstrFilter = L"Images (PNG, JPEG)\0*.png;*.jpg;*.jpeg\0\0";
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = 32768;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
    bool picked = open && open(&dialog);
    FreeLibrary(lib);
    if (!picked) return false;
    return importPhotoFile(channel, std::filesystem::path(fileName));
}
#endif
