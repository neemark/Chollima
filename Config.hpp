#pragma once
struct Target {
    int index = -1, count = 0;
    float stops[48]{};
};
std::string shineKey(int slot, int channel) {
    return "shine-" + std::to_string(slot) + "-" + std::to_string(channel);
}
struct Config {
    IconFilter excluded[8];
    bool waveTrail = true;
    float gain = 1.f;
    int softness[3]{}, bands[3]{}, shine[3]{}, trailChannel = -1;
    bool ghosts = false, trails = false, autoTrail = true;
    Target target[3];
    bool on = false, preview = false, forms[8]{}, steadyBall = true;
    int lastMode[3]{}, mode[3]{}, fadeAngle[3]{};
    bool fade[3]{};
    LayerPalette palette[3];
    bool pinned[3]{};
    EchoTrace stamp[3]{};

    unsigned revision = 0;
    int speed[3]{}, angle[3]{}, length[3]{};
    float sat = 1;
    bool reverse = false, back[3]{}, paused[3]{}, rotate[3]{}, hard[3]{};
} cfg;
