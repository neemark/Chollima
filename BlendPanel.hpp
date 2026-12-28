#pragma once
class BlendPanel final : public Popup {
    int c = 0;
    Slider *blend = nullptr, *bands = nullptr;
    CCLabelBMFont *amount = nullptr, *density = nullptr;
    std::function<void()> changed;
    void updateValues(CCObject *) {
        int value = int(std::lround(100 * blend->getValue()));
        int stripes = bands ? 25 + int(std::lround(275 * bands->getValue())) : cfg.bands[c];
        auto m = Mod::get();
        auto k = shineKey(activeSlot, c);
        m->setSavedValue("hard-" + std::to_string(c), !value);
        m->setSavedValue("blend-" + k, value ? value : 100);
        m->setSavedValue("bands-" + k, stripes);
        amount->setString((value ? "Softness " + std::to_string(value) + "%" : std::string("Hard")).c_str());
        if (density) density->setString(("Stripes " + std::to_string(stripes) + "%").c_str());
        reload();
        changed();
    }
    bool setup(bool metal) {
        float h = metal ? 172 : 114;
        if (!Popup::init(264, h, "GJ_square02.png")) return false;
        setTitle(metal ? "Metal" : "Blend", "goldFont.fnt", .54f, 18);
        auto row = [&](CCLabelBMFont *&text, float y, float value) {
            text = CCLabelBMFont::create("", "bigFont.fnt");
            text->setPosition({132, y});
            text->setScale(.36f);
            m_mainLayer->addChild(text);
            auto slider = Slider::create(this, menu_selector(BlendPanel::updateValues), .94f);
            slider->setPosition({132, y - 26});
            m_mainLayer->addChild(slider, 4);
            slider->setValue(value);
            slider->updateBar();
            return slider;
        };
        blend = row(amount, h - 55, cfg.softness[c] * .01f);
        if (metal) bands = row(density, h - 113, (cfg.bands[c] - 25) / 275.f);
        updateValues(nullptr);
        return true;
    }

  public:
    static void open(int channel, bool metal, std::function<void()> callback) {
        auto panel = new BlendPanel;
        panel->c = channel;
        panel->changed = std::move(callback);
        if (!panel->setup(metal)) {
            delete panel;
            return;
        }
        panel->autorelease();
        panel->show();
    }
};
