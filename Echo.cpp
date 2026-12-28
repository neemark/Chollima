#include "Echo.hpp"
#include <algorithm>
#include <cmath>

bool decodeTrace(std::span<const int> saved, EchoTrace &output) {
    if (saved.size() != output.size()) return false;
    std::transform(saved.begin(), saved.end(), output.begin(),
                   [](int value) { return std::clamp(value, -1000, 1000) * .001f; });
    return true;
}

EchoTrace smoothTrace(EchoTrace const &input) {
    constexpr int kernel[] = {1, 6, 15, 20, 15, 6, 1};
    EchoTrace result{};
    for (int i = 0; i < int(input.size()); ++i) {
        for (int k = -3; k <= 3; ++k)
            result[i] += kernel[k + 3] * input[std::clamp(i + k, 0, int(input.size()) - 1)];
        result[i] /= 64.f;
    }
    return result;
}

bool Motion::sample(double time, float vertical) {
    if (!std::isfinite(time) || !std::isfinite(vertical)) return false;
    if (previous < 0 || time < previous) {
        *this = Motion{};
        previous = time;
        return false;
    }
    // Record 24 samples per second. Limit catch-up after a stall.
    remainder += std::min(time - previous, .2) * 24;
    previous = time;
    int count = int(remainder + 1e-9);
    if (!count) return false;
    remainder -= count;
    std::move(samples.begin() + count, samples.end(), samples.begin());
    std::fill(samples.end() - count, samples.end(), std::tanh(vertical * .14f));
    smoothed = smoothTrace(samples);
    return true;
}
