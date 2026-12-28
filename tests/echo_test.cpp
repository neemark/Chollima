#include "Echo.hpp"
#include "EffectSchema.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    for (int id = 0; id < 9; ++id)
        assert(looks::parseMode(looks::modes[id]) == (id == 3 ? 1 : id));
    assert(looks::parseMode("unknown") == 0);
    EchoTrace trace{};
    int stored[32] = {-5000, 5000, 500};
    assert(!decodeTrace(std::span(stored, 31), trace));
    assert(decodeTrace(stored, trace));
    assert(trace[0] == -1 && trace[1] == 1 && trace[2] == .5f);
    trace.fill(.5f);
    assert(smoothTrace(trace) == trace);
    for (int fps : {24, 30, 60, 120, 144, 240}) {
        Motion m;
        int ticks = 0;
        for (int i = 0; i <= fps; ++i)
            ticks += m.sample(double(i) / fps, 5);
        assert(ticks == 24 && m.raw()[7] == 0 && m.raw()[8] > 0);
        auto copy = m.raw();
        assert(!m.sample(1, 9) && m.raw() == copy);
        assert(!m.sample(NAN, 5) && !m.sample(2, NAN));
        assert(!m.sample(0, 0) && m.raw() == EchoTrace{} && m.filtered() == EchoTrace{});
        assert(m.sample(10, 4) && m.raw()[27] == 0 && m.raw()[28] > 0);
    }
    std::cout << "Echo FPS, reset, invalid data and mode mapping OK" << std::endl;
}
