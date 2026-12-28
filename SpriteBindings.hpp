#pragma once
struct Track;
struct Layer {
    int channel, form;
    bool menu;
    int player;
    Track *track;
};
using Map = std::unordered_map<CCSprite *, Layer>;
Map &layers() {
    static auto map = new Map;
    return *map;
}
struct Track {
    inline static unsigned poseCount = 0;
    Track() = default;
    Track(Track const &) = delete;
    Track &operator=(Track const &) = delete;
    std::vector<Ref<CCSprite>> held;
    CCNode *poseRoot = nullptr;
    CCNode *playerRoot = nullptr;
    PoseBounds bounds;
    unsigned poseFrame = ~0u;
    bool toRoot(CCNode *s, CCAffineTransform &m) const {
        m = {1, 0, 0, 1, 0, 0};
        while (s && s != poseRoot) {
            if (!s->isVisible()) return false;
            m = CCAffineTransformConcat(m, s->nodeToParentTransform());
            s = s->getParent();
        }
        return s && s == poseRoot;
    }
    void mapPart(CCSprite *sprite, CCAffineTransform &result) {
        CCAffineTransform m;
        if (!poseRoot || !toRoot(sprite, m)) return;
        auto frame = CCDirector::sharedDirector()->getTotalFrames();
        if (frame != poseFrame) {
            poseFrame = frame;
            bounds = {};
            for (auto &ref : held) {
                auto part = ref.data();
                CCAffineTransform transform;
                if (!toRoot(part, transform)) continue;
                auto size = part->getContentSize();
                if (size.width <= 0 || size.height <= 0) continue;
                for (float x : {0.f, size.width})
                    for (float y : {0.f, size.height}) {
                        auto p = CCPointApplyAffineTransform(CCPoint(x, y), transform);
                        bounds.include(p.x, p.y);
                    }
            }
        }
        if (bounds.valid()) result = bounds.normalize(m);
    }
    int form = -1, player = 0, iconID = 0;
    bool enabled() const {
        return form < 0 || (form < 8 && cfg.forms[form] && cfg.excluded[form].allows(iconID));
    }
    void clear() {
        for (auto &s : held) {
            auto it = layers().find(s.data());
            if (it != layers().end() && it->second.track == this) layers().erase(it);
        }
        if (poseRoot) --poseCount;
        held.clear();
        poseRoot = playerRoot = nullptr;
        poseFrame = ~0u;
    }
    ~Track() { clear(); }
    void add(CCSprite *s, int channel, bool menu) {
        if (!s) return;
        held.emplace_back(s);
        layers()[s] = {channel, form, menu, player, this};
    }
    void glow(CCNode *n, bool menu) {
        if (!n) return;
        if (auto s = typeinfo_cast<CCSprite *>(n)) add(s, 2, menu);
        if (!n->getChildrenCount()) return;
        for (auto c : CCArrayExt<CCNode *>(n->getChildren()))
            glow(c, menu);
    }
    void parts(GJRobotSprite *r, bool menu) {
        if (!r) return;
        if (!poseRoot) ++poseCount;
        poseRoot = r;
        if (r->m_paSprite && r->m_paSprite->m_spriteParts)
            for (auto part : CCArrayExt<CCObject *>(r->m_paSprite->m_spriteParts))
                add(typeinfo_cast<CCSprite *>(part), 0, menu);
        if (r->m_secondArray)
            for (auto part : CCArrayExt<CCObject *>(r->m_secondArray))
                add(typeinfo_cast<CCSprite *>(part), 1, menu);
        glow(r->m_glowSprite, menu);
    }
};