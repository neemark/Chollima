#pragma once
#include <array>
#include <span>

using EchoTrace = std::array<float, 32>;
EchoTrace smoothTrace(EchoTrace const &input);
bool decodeTrace(std::span<const int> saved, EchoTrace &output);

class Motion {
  public:
    bool sample(double time, float vertical);
    EchoTrace const &raw() const { return samples; }
    EchoTrace &filtered() { return smoothed; }

  private:
    EchoTrace samples{}, smoothed{};
    double previous = -1;
    double remainder = 0;
};
