#pragma once

#include "PaletteArt.hpp"
namespace paletteBar {
inline CCSprite *makeSprite(int w, int h, std::vector<badge::Ink> pixels) {
    auto tex = new CCTexture2D;
    tex->autorelease();
    if (!tex->initWithData(pixels.data(), kCCTexture2DPixelFormat_RGBA8888, w * 4, h * 4,
                           {float(w * 4), float(h * 4)}))
        return nullptr;
    auto s = CCSprite::createWithTexture(tex);
    if (!s || !s->getContentWidth()) return nullptr;
    s->setScale(w / s->getContentWidth());
    s->setPosition({w * .5f, h * .5f});
    return s;
}
inline CCSprite *face(int w, int h, bool active = false) {
    return makeSprite(w, h, badge::render(w, h, active));
}
} // namespace paletteBar
class $modify(ChollimaPalette, CharacterColorPage) {
  public:
    struct Fields {

        int firstMode = 0;
        CCNode *swatch = nullptr;
        CCSprite *fill = nullptr;
        Track preview;
        int bound = -1;
#ifdef GEODE_IS_ANDROID
        CCSprite *outline = nullptr;
        std::vector<CCNode *> hidden;
#else
        std::vector<std::pair<CCNode *, CCPoint>> moved;
#endif
        bool changing = false;
        int pendingTint[2] = {-1, -1};
    };
#ifdef CHOLLIMA_TEST_PAGE
    Fields fields;
    Fields *m_fields = &fields;
#endif
    int channel() { return std::clamp(m_colorMode - m_fields->firstMode, 0, 2); }
    bool init() {
        if (!CharacterColorPage::init()) return false;
        m_fields->firstMode = m_colorMode;
        if (m_mainLayer) makeSwatch();
        syncIcons(0.f);
        schedule(schedule_selector(ChollimaPalette::syncIcons), .1f);
        return true;
    }
    void onMode(CCObject *sender) {
        restoreCursors();
        m_fields->changing = true;
        CharacterColorPage::onMode(sender);
        m_fields->changing = false;
        // The three native tabs are ordered Col1, Col2, Glow. Resolve the
        // game's mode base from the clicked tab, including one-based tags.
        if (m_modeButtons && m_modeButtons->count() == 3) {
            for (int i = 0; i < 3; i++)
                if (m_modeButtons->objectAtIndex(i) == sender) m_fields->firstMode = m_colorMode - i;
        }
        syncIcons(0.f);
    }
#ifdef GEODE_IS_ANDROID
    void restoreCursors() {
        if (m_fields->outline) m_fields->outline->setVisible(false);
        auto &hidden = m_fields->hidden;
        if (m_cursors && !hidden.empty()) {
            for (auto item : CCArrayExt<CCObject *>(m_cursors)) {
                auto cursor = typeinfo_cast<CCNode *>(item);
                if (cursor && std::find(hidden.begin(), hidden.end(), cursor) != hidden.end())
                    cursor->setVisible(true);
            }
        }
        hidden.clear();
    }
    void syncSelection() {
        if (m_fields->changing) return;
        int c = channel();
        auto outline = m_fields->outline;
        if (!outline || !cfg.on || !cfg.mode[c] || (c == 2 && !GameManager::sharedState()->getPlayerGlow())) {
            restoreCursors();
            return;
        }
        // The swatch owns the outline even if GD has no visible native cursor.
        outline->setVisible(true);
        if (!m_cursors) return;
        auto &hidden = m_fields->hidden;
        for (auto item : CCArrayExt<CCObject *>(m_cursors)) {
            auto cursor = typeinfo_cast<CCNode *>(item);
            if (!cursor || !cursor->isVisible()) continue;
            if (std::find(hidden.begin(), hidden.end(), cursor) == hidden.end()) hidden.push_back(cursor);
            cursor->setVisible(false);
        }
    }
#else
    void restoreCursors() {
        auto &moved = m_fields->moved;
        if (m_cursors && !moved.empty()) {
            for (auto item : CCArrayExt<CCObject *>(m_cursors))
                for (auto &[node, original] : moved)
                    if (item == node) node->setPosition(original);
        }
        moved.clear();
    }
    void syncSelection() {
        if (m_fields->changing) return;
        auto swatch = m_fields->swatch;
        if (!swatch || !m_cursors || !cfg.on || !cfg.mode[channel()] ||
            (channel() == 2 && !GameManager::sharedState()->getPlayerGlow())) {
            restoreCursors();
            return;
        }
        // Keep the stock colour ID intact. Only redirect the visible selection
        // graphics, retaining relative offsets if the frame has multiple pieces.
        auto &moved = m_fields->moved;
        if (!moved.empty()) return;
        CCPoint center{0, 0};
        for (auto item : CCArrayExt<CCObject *>(m_cursors)) {
            auto cursor = typeinfo_cast<CCNode *>(item);
            if (!cursor || !cursor->isVisible() || !cursor->getParent()) continue;
            auto pos = cursor->getPosition();
            auto world = cursor->getParent()->convertToWorldSpace(pos);
            center.x += world.x;
            center.y += world.y;
            moved.emplace_back(cursor, pos);
        }
        if (moved.empty()) return;
        auto target = swatch->getParent()->convertToWorldSpace(swatch->getPosition());
        for (auto &[node, pos] : moved) {
            auto parent = node->getParent();
            auto world = parent->convertToWorldSpace(pos);
            world.x += target.x - center.x / moved.size();
            world.y += target.y - center.y / moved.size();
            node->setPosition(parent->convertToNodeSpace(world));
        }
    }
#endif
    void toggleGlow(CCObject *sender) {
        restoreCursors();
        m_fields->changing = true;
        CharacterColorPage::toggleGlow(sender);
        m_fields->changing = false;
        syncIcons(0);
    }
    void restoreTint(int c, int id) {
        if (!m_playerObjects || c < 0 || c > 1 || id < 0 || cfg.mode[c]) return;
        auto rgb = GameManager::sharedState()->colorForIdx(id);
        for (auto item : CCArrayExt<CCObject *>(m_playerObjects)) {
            if (auto icon = typeinfo_cast<SimplePlayer *>(item)) {
                if (c == 0)
                    icon->setColor(rgb);
                else
                    icon->setSecondColor(rgb);
            }
        }
    }
    void acceptNative(int c, int id) {
        if (cfg.mode[c]) chooseEffect(c, 0);
        updateIconColors();
        if (c < 2) {
            restoreTint(c, id);
            // Reconcile once after queued Garage callbacks have finished.
            m_fields->pendingTint[c] = id;
        }
    }
    void onPlayerColor(CCObject *sender) {
        int c = channel();
        int before = activeColorForMode(m_colorMode);
        auto button = typeinfo_cast<CCNode *>(sender);
        bool same = (button && button->getTag() == before) ||
                    (sender && m_colorButtons && m_colorButtons->objectForKey(before) == sender);
        restoreCursors();
        auto rememberColor = [c](int index) {
            auto rgb = GameManager::sharedState()->colorForIdx(index);
            pickedColor[c] = (int(rgb.r) << 16) | (int(rgb.g) << 8) | int(rgb.b);
        };
        // The game still holds this native colour under the effect. Calling
        // its handler here would treat the first tap as a request for info.
        if (same && cfg.on && cfg.mode[c]) {
            rememberColor(before);
            acceptNative(c, before);
            return;
        }
        m_fields->changing = true;
        CharacterColorPage::onPlayerColor(sender);
        m_fields->changing = false;
        // A locked colour leaves the selection unchanged.
        int after = activeColorForMode(m_colorMode);
        if (same || before != after) rememberColor(after);
        if (before != after || (same && cfg.mode[c]))
            acceptNative(c, after);
        else
            syncIcons(0);
    }
    void makeSwatch() {
        using namespace paletteBar;
        auto size = CCDirector::sharedDirector()->getWinSize();
        // All items live in the stock menu so its modal touch priority is retained.
        auto menu = m_buttonMenu;
        if (!menu) {
            menu = CCMenu::create();
            menu->setID("palette-bar"_spr);
            menu->setPosition({size.width * .5f, size.height * .5f});
            m_mainLayer->addChild(menu, 12);
        }
        // White is at (+54,-126) in the 320-point layout. Leave one
        // standard grid step between centers so its selection rim remains clear.
        auto point = menu->convertToNodeSpace(
            m_mainLayer->convertToWorldSpace({size.width * .5f + 30.f, size.height * .5f - 126.f}));
        auto fill = face(21, 21, true);
        if (!fill) return;
        auto icon = CCSprite::create();
        icon->setContentSize({21, 21});
        icon->addChild(fill);
#ifdef GEODE_IS_ANDROID
        // Use the game's own corner cursor, including any texture pack override.
        // Keep it above the swatch even when GD resets the stock cursor position.
        auto rim = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        if (rim && rim->getContentWidth() > 0) {
            float width = 24.f;
            if (m_cursors)
                for (auto item : CCArrayExt<CCObject *>(m_cursors)) {
                    auto cursor = typeinfo_cast<CCSprite *>(item);
                    if (!cursor || !cursor->isVisible()) continue;
                    float size = cursor->getContentWidth() * std::abs(cursor->getScaleX());
                    if (size >= 21.f && size <= 26.f) {
                        width = size;
                        break;
                    }
                }
            rim->setScale(width / rim->getContentWidth());
            rim->setPosition({10.5f, 10.5f});
            rim->setVisible(false);
            icon->addChild(rim, 2);
            m_fields->outline = rim;
        }
#endif
        m_fields->fill = fill;
        auto swatch = CCMenuItemSpriteExtra::create(icon, this, menu_selector(ChollimaPalette::onSwatch));
        swatch->setID("rainbow-swatch"_spr);
        swatch->setPosition(point);
        menu->addChild(swatch, 12);
        m_fields->swatch = swatch;

        auto gear = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!gear || !gear->getContentWidth()) return;
        gear->setScale(18.f / gear->getContentWidth());
        gear->setPosition({10, 10});
        auto target = CCSprite::create();
        target->setContentSize({20, 20});
        target->addChild(gear);
        auto settings = CCMenuItemSpriteExtra::create(target, this, menu_selector(ChollimaPalette::onEditor));
        settings->setID("rainbow-settings"_spr);
        settings->setPosition({point.x - 24.f, point.y});
        menu->addChild(settings, 12);
    }
    void onEditor(CCObject *) {
        if (auto panel = ChollimaPanel::create(channel())) panel->show();
    }
    void onSwatch(CCObject *) {
        int c = channel();
        bool needsGlow = c == 2 && !GameManager::sharedState()->getPlayerGlow();

        if (needsGlow && m_glowToggler) m_glowToggler->activate();

        if (!cfg.on || !cfg.mode[c]) {
            chooseEffect(c, previewMode(c));
        }
        syncIcons(0);
    }
    void updateIconColors() {
        restoreCursors();
        CharacterColorPage::updateIconColors();
        syncIcons(0.f);
    }
    void syncIcons(float dt) {
        if (dt > 0)
            for (int c = 0; c < 2; ++c) {
                int id = m_fields->pendingTint[c];
                m_fields->pendingTint[c] = -1;
                if (id >= 0 && activeColorForMode(m_fields->firstMode + c) == id) restoreTint(c, id);
            }
        if (m_fields->fill && m_fields->bound != channel()) {
            auto &track = m_fields->preview;
            track.clear();
            track.form = -2;
            track.add(m_fields->fill, channel(), false);
            m_fields->bound = channel();
        }
        syncSelection();
        if (!m_playerObjects) return;
        int index = 0;
        for (auto item : CCArrayExt<CCObject *>(m_playerObjects)) {
            if (auto player = typeinfo_cast<SimplePlayer *>(item)) {
                auto preview = static_cast<ChollimaPreview *>(player);
                // More Icons may supply a custom ball without calling the
                // vanilla frame setter. The stock row's third slot is the ball.
                if (index == 2 && m_playerObjects->count() == 8)
                    preview->bindLayers(IconType::Ball);
                else
                    preview->bindMenuIcon();
            }
            ++index;
        }
    }
};
