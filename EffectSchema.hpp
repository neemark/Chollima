#pragma once
#include <string_view>
namespace looks {
constexpr char const *keys[] = {"primary", "secondary", "glow"};
constexpr char const *modes[] = {"Off",           "Rainbow",       "HSV Wheel", "Rainbow", "Texture",
                                 "Static Square", "Static Circle", "Echo",      "Metal"};
constexpr int parseMode(std::string_view value) {
    for (int i = 0; i < 9; ++i)
        if (value == modes[i]) return i;
    return 0;
}
} // namespace looks
