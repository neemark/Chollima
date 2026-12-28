#pragma once
Motion motion[2];
EchoTrace lastTrace{};
bool haveTrace = false;
std::vector<int> encodedTrace() {
    std::vector<int> values;
    values.reserve(lastTrace.size());
    for (float sample : lastTrace)
        values.push_back(int(std::round(sample * 1000)));
    return values;
}
void saveImprint(int channel) {
    auto suffix = "-" + std::to_string(channel);
    auto values = encodedTrace();
    // On a fresh install freeze the visible preview until gameplay is available.
    if (!haveTrace) {
        float phase = advancePhase(channel, 7);
        for (int i = 0; i < 32; ++i)
            values[i] = int(std::round(720.f * std::sin(6.2831853f * (i * 1.35f / 31.f - phase))));
    }
    Mod::get()->setSavedValue("stamp" + suffix, values);
    Mod::get()->setSavedValue("pinned" + suffix, true);
}
