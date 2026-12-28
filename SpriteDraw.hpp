#pragma once
class $modify(ChollimaDraw, CCSprite) {
    void draw() {
        if (layers().empty()) return CCSprite::draw();
        auto it = layers().find(this);
        if (it == layers().end()) return CCSprite::draw();
        auto layer = it->second;
        if (!layer.track && !cfg.ghosts) return CCSprite::draw();
        if (layer.form >= 0 &&
            (!cfg.on || !cfg.mode[layer.channel] || (layer.track && !layer.track->enabled())))
            return CCSprite::draw();
        bool locked = false;
        if (layer.track && layer.form == 2 && cfg.steadyBall && cfg.forms[2] && !layer.menu) {
            // Counter the player's visual rotation only while this layer is drawn.
            // Never write back to PlayerObject physics or animation state.
            auto root = layer.track->playerRoot;
            CCAffineTransform t{1, 0, 0, 1, 0, 0};
            for (CCNode *n = this; n; n = n->getParent()) {
                t = CCAffineTransformConcat(t, n->nodeToParentTransform());
                if (n != root) continue;
                float sign = t.a * t.d < t.b * t.c ? -1.f : 1.f;
                float angle = -std::atan2(t.b, t.a) * 57.2957795f * sign;
                if (std::isfinite(angle) && std::abs(angle) > .001f) {
                    auto center = getAnchorPointInPoints();
                    kmGLPushMatrix();
                    kmGLTranslatef(center.x, center.y, 0);
                    kmGLRotatef(angle, 0, 0, 1);
                    kmGLTranslatef(-center.x, -center.y, 0);
                    locked = true;
                }
                break;
            }
        }
        if (applyShader(this, layer)) {
            Ref<CCGLProgram> original = getShaderProgram();
            setShaderProgram(shader.p);
            CCSprite::draw();
            setShaderProgram(original.data());
        } else
            CCSprite::draw();
        if (locked) kmGLPopMatrix();
    }
};
#include <Geode/modify/CCMotionStreak.hpp>
#include <Geode/modify/GhostTrailEffect.hpp>
#include <Geode/modify/CCDrawNode.hpp>
