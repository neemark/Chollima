#pragma once
struct Shader {
    CCGLProgram *p = nullptr;
    GLint morph, history, echo, axisX, axisY, params, options, sampler, fade, hard, footprint;
    struct Strip {
        Ref<CCTexture2D> texture;
        unsigned revision = 0;
        int softness = -1;
        bool cycle = false, hard = false;
        int baseCount = 0, targetCount = 0;
        float colors[48]{}, second[48]{};
        bool bind(int c, bool cyclic) {
            if (!texture || revision != cfg.revision || cycle != cyclic) {
                auto &base = cfg.palette[c];
                auto &target = cfg.target[c];
                // Mode changes, global settings and edits to other layers can
                // increment the revision without changing this strip.
                if (texture && cycle == cyclic && hard == cfg.hard[c] && softness == cfg.softness[c] &&
                    baseCount == base.count && targetCount == target.count &&
                    std::equal(colors, colors + 4 * baseCount, base.stops) &&
                    std::equal(second, second + 4 * targetCount, target.stops)) {
                    revision = cfg.revision;
                    ccGLBindTexture2DN(1, texture->getName());
                    glActiveTexture(GL_TEXTURE0);
                    return true;
                }
                baseCount = base.count;
                targetCount = target.count;
                hard = cfg.hard[c];
                softness = cfg.softness[c];
                std::copy_n(base.stops, 4 * baseCount, colors);
                std::copy_n(target.stops, 4 * targetCount, second);
                gradientStrip::Pixels pixels;
                gradientStrip::build(pixels, base.stops, base.count, target.stops, target.count, cyclic,
                                     cfg.hard[c], softness);
                if (!texture) {
                    auto t = new CCTexture2D;
                    constexpr int w = gradientStrip::width;
                    if (!t->initWithData(pixels.data(), kCCTexture2DPixelFormat_RGBA8888, w, 2, {w, 2})) {
                        t->release();
                        return false;
                    }
                    ccTexParams params{GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_CLAMP_TO_EDGE};
                    t->setTexParameters(&params);
                    texture = t;
                    t->release();
                } else {
                    ccGLBindTexture2DN(1, texture->getName());
                    glActiveTexture(GL_TEXTURE1);
                    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, gradientStrip::width, 2, GL_RGBA,
                                    GL_UNSIGNED_BYTE, pixels.data());
                    glActiveTexture(GL_TEXTURE0);
                }
                revision = cfg.revision;
                cycle = cyclic;
            }
            ccGLBindTexture2DN(1, texture->getName());
            glActiveTexture(GL_TEXTURE0);
            return true;
        }
    } strips[3];
    bool tried = false;
    bool setup() {
        if (tried) return p != nullptr;
        tried = true;
        auto s = new CCGLProgram;
        if (!s->initWithVertexShaderByteArray(vs, fs)) {
            s->release();
            log::error("Chollima shader compilation failed");
            return false;
        }
        s->addAttribute("a_position", kCCVertexAttrib_Position);
        s->addAttribute("a_texCoord", kCCVertexAttrib_TexCoords);
        s->addAttribute("a_color", kCCVertexAttrib_Color);
        if (!s->link()) {
            s->release();
            log::error("Chollima shader link failed");
            return false;
        }
        s->updateUniforms();
        morph = s->getUniformLocationForName("uMorph");
        history = s->getUniformLocationForName("uHistory[0]");
        echo = s->getUniformLocationForName("uEcho");

        axisX = s->getUniformLocationForName("uAxisX");
        axisY = s->getUniformLocationForName("uAxisY");
        hard = s->getUniformLocationForName("uHard");
        footprint = s->getUniformLocationForName("uFootprint");
        params = s->getUniformLocationForName("uParams");
        fade = s->getUniformLocationForName("uFade");
        options = s->getUniformLocationForName("uOptions");
        sampler = s->getUniformLocationForName("uImage");
        p = s;
        log::info("Chollima shader ready");
        return true;
    }
} shader;
