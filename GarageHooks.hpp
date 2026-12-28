#pragma once
class $modify(ChollimaGarage, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;
        bindPreview();
        schedule(schedule_selector(ChollimaGarage::syncPreview), 0.1f);

        return true;
    }
    void syncPreview(float) { bindPreview(); }
    void bindPreview() {
        if (!m_playerObject) return;
        auto p = static_cast<ChollimaPreview *>(m_playerObject);
        if (p->m_robotSprite && p->m_robotSprite->isVisible())
            p->bindLayers(IconType::Robot);
        else if (p->m_spiderSprite && p->m_spiderSprite->isVisible())
            p->bindLayers(IconType::Spider);
        else
            p->bindLayers(m_iconType);
    }
};
