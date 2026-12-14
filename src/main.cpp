#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class HoldSpamButton : public CCMenuItemSpriteExtra {
public:
    std::function<void(bool)> m_onHoldChanged;
    bool m_isHeld = false;

    static HoldSpamButton* create(CCNode* normal, CCNode* selected, std::function<void(bool)> onHoldChanged) {
        auto ret = new HoldSpamButton();
        if (ret && ret->init(normal, selected, nullptr, nullptr)) {
            ret->m_onHoldChanged = std::move(onHoldChanged);
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void selected() override {
        CCMenuItemSpriteExtra::selected();
        if (!m_isHeld) {
            m_isHeld = true;
            if (m_onHoldChanged) m_onHoldChanged(true);
        }
    }

    void unselected() override {
        CCMenuItemSpriteExtra::unselected();
        if (m_isHeld) {
            m_isHeld = false;
            if (m_onHoldChanged) m_onHoldChanged(false);
        }
    }
};

class SpamSettingsPopup : public Popup {
protected:
    bool setup() override {
        this->setTitle("Spam Ayarları");

        auto mod = Mod::get();
        float interval = mod->getSavedValue<double>("spam-interval", 0.05);
        float scale = mod->getSavedValue<double>("button-scale", 1.0);
        float posX = mod->getSavedValue<double>("button-x", 120.0);
        float posY = mod->getSavedValue<double>("button-y", 80.0);

        auto label = CCLabelBMFont::create(
            fmt::format("Periyot: {:.2fs | Boyut: {:.1f}x\nKonum: ({:.0f}, {:.0f})", interval, scale, posX, posY).c_str(),
            "bigFont.fnt"
        );
        label->setScale(0.35f);
        label->setPosition(m_mainLayer->getContentSize() / 2.f);
        m_mainLayer->addChild(label);

        return true;
    }

public:
    static SpamSettingsPopup* create() {
        auto ret = new SpamSettingsPopup();
        if (ret && ret->initAnchored(300.f, 200.f, "GJ_square01.png")) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    struct Fields {
        bool m_spamActive = false;
        float m_timer = 0.f;
        bool m_pressState = false;
        HoldSpamButton* m_spamBtn = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        auto mod = Mod::get();
        float scale = mod->getSavedValue<double>("button-scale", 1.0);
        float posX = mod->getSavedValue<double>("button-x", 120.0);
        float posY = mod->getSavedValue<double>("button-y", 80.0);

        auto bg = CCSprite::create("GJ_button_01.png");
        bg->setScale(scale);

        auto txt = CCLabelBMFont::create("SPAM", "bigFont.fnt");
        txt->setScale(0.45f * scale);
        txt->setPosition(bg->getContentSize() / 2.f);
        bg->addChild(txt);

        auto selBg = CCSprite::create("GJ_button_01.png");
        selBg->setScale(scale);
        selBg->setColor({180, 180, 180});

        auto btn = HoldSpamButton::create(bg, selBg, [this](bool held) {
            auto f = m_fields.self();
            f->m_spamActive = held;
            f->m_timer = 0.f;
            if (!held && f->m_pressState) {
                f->m_pressState = false;
                this->releaseButton(1, true);
            }
        });

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("wavespam-menu"_spr);

        btn->setPosition({posX, posY});
        btn->setID("wavespam-hold-btn"_spr);
        menu->addChild(btn);
        this->addChild(menu, 100);

        m_fields->m_spamBtn = btn;
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);
        auto f = m_fields.self();
        if (!f->m_spamActive) return;

        float interval = static_cast<float>(Mod::get()->getSavedValue<double>("spam-interval", 0.05));
        if (interval < 0.01f) interval = 0.01f;

        f->m_timer += dt;
        while (f->m_timer >= interval) {
            f->m_timer -= interval;
            f->m_pressState = !f->m_pressState;
            if (f->m_pressState) {
                this->pushButton(1, true);
            } else {
                this->releaseButton(1, true);
            }
        }
    }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!spr) spr = CCSprite::create("GJ_button_01.png");
        spr->setScale(0.75f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyPauseLayer::onSpamSettings)
        );

        auto menu = this->getChildByID("right-button-menu");
        if (!menu) {
            menu = CCMenu::create();
            menu->setPosition({CCDirector::sharedDirector()->getWinSize().width - 40.f, 120.f});
            this->addChild(menu, 20);
        }
        menu->addChild(btn);
        menu->updateLayout();
    }

    void onSpamSettings(CCObject*) {
        if (auto popup = SpamSettingsPopup::create()) {
            popup->show();
        }
    }
};
