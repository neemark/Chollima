#pragma once
#include "MorphClock.hpp"
MorphClock morphClock[3];
float advancePhase(int channel, int mode) {
    using Clock = std::chrono::steady_clock;
    static Clock::time_point last[3]{Clock::now(), Clock::now(), Clock::now()};
    static float colorPhase[3]{};
    auto &phase = mode == 4 ? photos[channel].phase : mode == 8 ? metal::phase[channel] : colorPhase[channel];
    // All pieces of a pose, both players and every preview share one
    // phase sample per channel per displayed frame.
    static unsigned sampled[3] = {~0u, ~0u, ~0u};
    auto frame = CCDirector::sharedDirector()->getTotalFrames();
    if (sampled[channel] == frame) return phase;
    sampled[channel] = frame;
    auto now = Clock::now();
    auto elapsed = std::chrono::duration<float>(now - last[channel]).count();
    last[channel] = now;
    float step = cfg.paused[channel] ? 0.f : std::min(elapsed, .25f) * cfg.speed[channel] / 60.f;
    phase = std::fmod(phase + step * (cfg.reverse != cfg.back[channel] ? -1.f : 1.f), 1.f);
    morphClock[channel].update(activeSlot, cfg.target[channel].index, step);
    return phase;
}
bool applyShader(CCSprite *sprite, Layer layer, CCAffineTransform const *batch = nullptr) {
    // The editor sample remains available while native glow is off.
    if (layer.channel == 2 && layer.form >= 0 && !GameManager::sharedState()->getPlayerGlow()) return false;
    int mode = layer.form < 0 ? previewMode(layer.channel) : cfg.mode[layer.channel];
    bool streak = !sprite;
    if (!mode || (layer.menu && !cfg.preview) ||
        (!streak && ((!batch && sprite->getBatchNode()) || !sprite->getTexture())))
        return false;
    auto sz = streak ? CCSize{1, 1} : sprite->getContentSize();
    if ((!batch && (sz.width <= 0 || sz.height <= 0)) || !shader.setup()) return false;
    auto &photo = photos[layer.channel];
    auto &image = photo.texture;
    if (mode == 4) {
        if (!photo.tried) {
            photo.tried = true;
            auto path = photoPath(layer.channel);
            if (!path.exists() && activeSlot == 0) path = Mod::get()->getConfigDir() / "layer.png";
            if (path.exists()) readPhoto(nativePath(path.string()), image);
        }
        if (!image) return false;
        ccGLBindTexture2DN(1, image->getName());
        glActiveTexture(GL_TEXTURE0);
    }
    float phaseValue = advancePhase(layer.channel, mode);
    auto &target = cfg.target[layer.channel];
    bool morph = target.count && effectTabs::gradient(mode);
    float amount = morph ? morphClock[layer.channel].amount : 0.f;
    if (cfg.steadyBall && layer.form == 2 && mode == 2) phaseValue = 0.f;
    auto p = shader.p;
    p->use();
    int c = layer.channel;
    if (mode != 4 && !shader.strips[c].bind(c, mode != 5)) return false;
    p->setUniformLocationWith1f(shader.morph, amount);
    if (mode == 4) {
        float ratio = image->getPixelsWide() / float(image->getPixelsHigh());
        p->setUniformLocationWith2f(shader.echo, std::min(1.f, 1.f / ratio), std::min(1.f, ratio));
    }
    if (mode == 8) {
        int shine = cfg.shine[c];
        static auto referenceTrace = metal::trace;
        p->setUniformLocationWith4fv(shader.history, referenceTrace.data(), 8);
        p->setUniformLocationWith2f(shader.echo, cfg.bands[c] * .01f,
                                    shine == 1   ? .65f
                                    : shine == 2 ? 1.f
                                                 : 1.35f);
    }
    if (mode == 7) {
        bool preview = layer.menu || layer.form < 0 || cfg.paused[c];
        auto &trace = cfg.pinned[c] ? cfg.stamp[c] : motion[layer.player].filtered();
        p->setUniformLocationWith4fv(shader.history, trace.data(), 8);
        p->setUniformLocationWith2f(shader.echo, cfg.reverse != cfg.back[c] ? -1.f : 1.f,
                                    preview && !cfg.pinned[c] ? 1.f : 0.f);
    }
    auto space = batch ? *batch : CCAffineTransform{1.f / sz.width, 0, 0, 1.f / sz.height, -.5f, -.5f};
    if (!batch && layer.track && (layer.form == 5 || layer.form == 6)) layer.track->mapPart(sprite, space);
    p->setUniformLocationWith3f(shader.axisX, space.a, space.c, space.tx);
    p->setUniformLocationWith3f(shader.axisY, space.b, space.d, space.ty);
    p->setUniformLocationWith4f(shader.params, phaseValue, cfg.angle[c] * .017453293f, 100.f / cfg.length[c],
                                float(layer.form == -1 && (mode == 2 || mode == 6) ? -mode : mode));
    float filter = 0;
    if (!streak && cfg.hard[c] && (layer.form < 0 || cfg.paused[c])) {
        auto director = CCDirector::sharedDirector();
        float screenScale = director->getWinSizeInPixels().width / director->getWinSize().width;
        float pixels = sz.width * std::abs(sprite->getScaleX()) * screenScale;
        filter = 1.f / std::max(32.f, pixels);
    }
    p->setUniformLocationWith1f(shader.footprint, filter);
    p->setUniformLocationWith1f(shader.hard, cfg.hard[c] ? 1.f : 0.f);
    p->setUniformLocationWith2f(shader.fade, (cfg.fade[c] && !cfg.hard[c]) ? 1.f : 0.f,
                                cfg.fadeAngle[layer.channel] * .017453293f);

    p->setUniformLocationWith4f(shader.options, cfg.sat,
                                (!streak && sprite->isOpacityModifyRGB()) ? 1.f : 0.f,
                                cfg.rotate[c] ? 1.f : 0.f,
                                streak ? -(cfg.gain + (batch ? 10.f : 0.f))
                                : (c == 0 && layer.track && (layer.form == 5 || layer.form == 6)) ? 1.f
                                                                                                  : 0.f);
    p->setUniformLocationWith1i(shader.sampler, 1);
    return true;
}
