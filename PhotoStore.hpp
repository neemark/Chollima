#pragma once
struct Photo {
    float phase = 0.f;
    Ref<CCTexture2D> texture;
    bool tried = false;
};
Photo photos[3];

int pickedColor[3] = {-1, -1, -1};
auto photoPath(int channel) {
    return Mod::get()->getConfigDir() /
           ((std::string(1, char('a' + activeSlot)) + "-") + std::to_string(channel) + ".png");
}

std::filesystem::path nativePath(std::string const &utf8) {
#ifdef _WIN32
    return std::filesystem::u8path(utf8);
#else
    return std::filesystem::path(utf8);
#endif
}
bool readPhoto(std::filesystem::path const &path, Ref<CCTexture2D> &image, ByteVector *imported = nullptr) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    auto size = in.tellg();
    if (size < 8 || size > 32 * 1024 * 1024) return false;
    ByteVector bytes(static_cast<size_t>(size));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char *>(bytes.data()), bytes.size())) return false;
    auto header = photoHeader::read(bytes);
    if (!header.valid()) return false;
    CCImage decoded;
    auto format = bytes[0] == 0xff ? CCImage::kFmtJpg : CCImage::kFmtPng;
    if (!decoded.initWithImageData(bytes.data(), int(bytes.size()), format)) return false;
    if (decoded.getWidth() != header.width || decoded.getHeight() != header.height) return false;
    auto tex = new CCTexture2D;
    bool ok = tex->initWithImage(&decoded);
    if (ok) {
        image = tex;
        if (imported) *imported = std::move(bytes);
    }
    tex->release();
    return ok;
}
