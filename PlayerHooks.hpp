#pragma once
class $modify(ChollimaAttempt, PlayLayer) {
    void onQuit() {
        if (haveTrace) Mod::get()->setSavedValue("echo-last-run", encodedTrace());
        PlayLayer::onQuit();
    }
    void resetLevel() {
        motion[0] = {};
        motion[1] = {};
        PlayLayer::resetLevel();
    }
};
int playerForm(PlayerObject *p) {
    return p->m_isShip     ? 1
           : p->m_isBall   ? 2
           : p->m_isBird   ? 3
           : p->m_isDart   ? 4
           : p->m_isRobot  ? 5
           : p->m_isSpider ? 6
           : p->m_isSwing  ? 7
                           : 0;
}
class $modify(ChollimaPlayer, PlayerObject) {
    struct Fields {
        Track t;
        unsigned ticks = 0;
        PortalWatch portal;
        int ids[8]{};
    };
    void updatePlayerFrame(int id) {
        PlayerObject::updatePlayerFrame(id);
        m_fields->ids[0] = id;
    }
    void updatePlayerShipFrame(int id) {
        PlayerObject::updatePlayerShipFrame(id);
        m_fields->ids[1] = id;
    }
    void updatePlayerRollFrame(int id) {
        PlayerObject::updatePlayerRollFrame(id);
        m_fields->ids[2] = id;
    }
    void updatePlayerBirdFrame(int id) {
        PlayerObject::updatePlayerBirdFrame(id);
        m_fields->ids[3] = id;
    }
    void updatePlayerDartFrame(int id) {
        PlayerObject::updatePlayerDartFrame(id);
        m_fields->ids[4] = id;
    }
    void createRobot(int id) {
        PlayerObject::createRobot(id);
        m_fields->ids[5] = id;
    }
    void createSpider(int id) {
        PlayerObject::createSpider(id);
        m_fields->ids[6] = id;
    }
    void updatePlayerSwingFrame(int id) {
        PlayerObject::updatePlayerSwingFrame(id);
        m_fields->ids[7] = id;
    }
    void updatePlayerJetpackFrame(int id) {
        PlayerObject::updatePlayerJetpackFrame(id);
        m_fields->ids[1] = id;
    }
    void update(float dt) {
        PlayerObject::update(dt);
        auto &t = m_fields->t;
        auto play = PlayLayer::get();
        if (!cfg.on || !play || (this != play->m_player1 && this != play->m_player2)) {
            m_fields->portal.pending = false;
            if (!t.held.empty() || t.poseRoot) t.clear();
            return;
        }
        t.player = this == play->m_player2 ? 1 : 0;
        if (!m_isDead) {
            auto &history = motion[t.player];
            if (history.sample(play->m_gameState.m_levelTime, float(m_yVelocity)) && !t.player) {
                if (!haveTrace) log::info("Echo received gameplay samples");
                lastTrace = history.raw();
                haveTrace = true;
            }
        }
        int f = playerForm(this);
        t.iconID = m_fields->ids[f];
        CCNode *pose = f == 5   ? static_cast<CCNode *>(m_robotSprite)
                       : f == 6 ? static_cast<CCNode *>(m_spiderSprite)
                                : nullptr;
        if (!cfg.forms[f] || !cfg.excluded[f].allows(t.iconID) ||
            (!cfg.mode[0] && !cfg.mode[1] && !cfg.mode[2])) {
            m_fields->portal.pending = false;
            if (!t.held.empty() || t.poseRoot) t.clear();
            return;
        }
        if (!pose || m_isDead)
            m_fields->portal.pending = false;
        else if (m_fields->portal.check(CCDirector::sharedDirector()->getTotalFrames(),
                                        t.form != f || t.poseRoot != pose, true)) {
            auto batch = f == 5 ? m_robotBatchNode : m_spiderBatchNode;
            restorePoseOnEntry(pose, batch, true, m_isDead, m_isHidden, isVisible());
        }
        if (t.form == f && t.poseRoot == pose && !t.held.empty() && (!pose || (m_fields->ticks++ % 15) != 0))
            return;
        t.clear();
        t.form = f;
        t.playerRoot = this;
        t.add(m_iconSprite, 0, false);
        t.add(m_iconSpriteSecondary, 1, false);
        t.add(m_iconGlow, 2, false);
        t.add(m_vehicleSprite, 0, false);
        t.add(m_vehicleSpriteSecondary, 1, false);
        t.add(m_vehicleGlow, 2, false);
        if (f == 5) t.parts(m_robotSprite, false);
        if (f == 6) t.parts(m_spiderSprite, false);
    }
};
class $modify(ChollimaPreview, SimplePlayer) {
    struct Fields {
        Track t;
        IconType type = IconType::Cube;
    };
    void updatePlayerFrame(int id, IconType type) {
        SimplePlayer::updatePlayerFrame(id, type);
        m_fields->type = type;
        m_fields->t.iconID = id;
        if (!m_fields->t.held.empty()) bindLayers(type);
    }
    void bindMenuIcon() {
        auto type = m_fields->type;
        if (m_robotSprite && m_robotSprite->isVisible())
            type = IconType::Robot;
        else if (m_spiderSprite && m_spiderSprite->isVisible())
            type = IconType::Spider;
        bindLayers(type);
    }
    void bindLayers(IconType type) {
        auto &t = m_fields->t;
        int form = type == IconType::Jetpack ? 1 : static_cast<int>(type);
        if (t.form == form && form != 5 && form != 6 && t.held.size() == 3 &&
            t.held[0].data() == m_firstLayer && t.held[1].data() == m_secondLayer &&
            t.held[2].data() == m_outlineSprite)
            return;
        t.clear();
        t.form = form;
        if (t.form < 0 || t.form >= 8) return;
        t.add(m_firstLayer, 0, true);
        t.add(m_secondLayer, 1, true);
        t.add(m_outlineSprite, 2, true);
        if (t.form == 5) t.parts(m_robotSprite, true);
        if (t.form == 6) t.parts(m_spiderSprite, true);
    }
};
// More Icons can rebuild the preview parts after updatePlayerFrame returns.
class $modify(ChollimaProfile, ProfilePage) {
    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;
        // The icon row may appear before the network response or be rebuilt later.
        if (m_ownProfile) {
            syncIcons(0.f);
            schedule(schedule_selector(ChollimaProfile::syncIcons), .1f);
        }
        return true;
    }
    void syncIcons(float) {
        if (m_ownProfile && m_mainLayer) bindIcons(m_mainLayer);
    }
    void bindIcons(CCNode *node) {
        if (node == m_list || !node->isVisible() || typeinfo_cast<FLAlertLayer *>(node)) return;
        if (auto player = typeinfo_cast<SimplePlayer *>(node)) {
            static_cast<ChollimaPreview *>(player)->bindMenuIcon();
            return;
        }
        if (node->getChildrenCount())
            for (auto child : CCArrayExt<CCNode *>(node->getChildren()))
                bindIcons(child);
    }
};
