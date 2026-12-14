#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

namespace {
    float getPosX() {
        return Mod::get()->getSavedValue<double>("btn_x", 120.0);
    }
    void setPosX(float v) {
        Mod::get()->setSavedValue<double>("btn_x", static_cast<double>(v));
    }

    float getPosY() {
        return Mod::get()->getSavedValue<double>("btn_y", 90.0);
    }
    void setPosY(float v) {
        Mod::get()->setSavedValue<double>("btn_y", static_cast<double>(v));
    }

    float getScaleVal() {
        return Mod::get()->getSavedValue<double>("btn_scale", 1.0);
    }
    void setScaleVal(float v) {
        Mod::get()->setSavedValue<double>("btn_scale", std::clamp(static_cast<double>(v), 0.3, 3.0));
    }

    // Spam periyodu (saniye cinsinden, örn. 0.05 = 50 ms)
    float getIntervalVal() {
        return Mod::get()->getSavedValue<double>("spam_interval", 0.05);
    }
    void setIntervalVal(float v) {
        Mod::get()->setSavedValue<double>("spam_interval", std::clamp(static_cast<double>(v), 0.01, 1.0));
    }
}

// Dokunmatik basılı tutmayı algılayan özel katman/buton alanı
class HoldSpamButton : public CCLayerColor {
public:
    bool m_isHolding = false;
    float m_elapsed = 0.f;
    bool m_pressState = false;
    PlayLayer* m_playLayer = nullptr;

    static HoldSpamButton* create(PlayLayer* pl) {
        auto ret = new HoldSpamButton();
        if (ret && ret->initWithColor({0, 220, 120, 95}, 64.f, 64.f)) {
            ret->m_playLayer = pl;
            ret->autorelease();
            ret->setTouchEnabled(true);
            ret->setTouchMode(kCCTouchesOneByOne);
            ret->setTouchPriority(-500);
            ret->setAnchorPoint({0.5f, 0.5f});
            ret->ignoreAnchorPointForPosition(false);

            auto label = CCLabelBMFont::create("SPAM", "bigFont.fnt");
            label->setScale(0.45f);
            label->setPosition({ret->getContentSize().width / 2.f, ret->getContentSize().height / 2.f});
            ret->addChild(label);

            ret->applySavedTransform();
            ret->scheduleUpdate();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void applySavedTransform() {
        this->setPosition({getPosX(), getPosY()});
        this->setScale(getScaleVal());
    }

    void sendInput(bool down) {
        if (!m_playLayer) return;
        // Player 1 zıplama / basma sinyali (playerButton: true = Jump)
        m_playLayer->handleButton(down, 1, true);
    }

    void stopSpam() {
        if (m_isHolding) {
            m_isHolding = false;
            m_elapsed = 0.f;
            sendInput(false);
            m_pressState = false;
            this->setColor({0, 220, 120, 95});
        }
    }

    void update(float dt) override {
        if (!m_isHolding || !m_playLayer) return;

        float interval = std::max(0.01f, getIntervalVal());
        m_elapsed += dt;

        if (m_elapsed >= interval) {
            m_elapsed = 0.f;
            // Ardışık tık hissi için kısa bas-bırak döngüsü
            m_pressState = !m_pressState;
            sendInput(m_pressState);
        }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!this->isVisible()) return false;
        CCPoint localPos = this->convertToNodeSpace(touch->getLocation());
        CCSize s = this->getContentSize();
        CCRect bounds(0, 0, s.width, s.height);

        if (bounds.containsPoint(localPos)) {
            m_isHolding = true;
            m_elapsed = getIntervalVal(); // İlk dokunuşta anında tetikle
            m_pressState = true;
            sendInput(true);
            this->setColor({255, 180, 0, 140});
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!m_isHolding) return;
        CCPoint localPos = this->convertToNodeSpace(touch->getLocation());
        CCSize s = this->getContentSize();
        CCRect bounds(-16.f, -16.f, s.width + 32.f, s.height + 32.f);
        if (!bounds.containsPoint(localPos)) {
            stopSpam();
        }
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        stopSpam();
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        stopSpam();
    }
};

// Durdurma ekranından açılan ayar penceresi
class SpamSettingsPopup : public Popup<> {
protected:
    CCLabelBMFont* m_xLabel = nullptr;
    CCLabelBMFont* m_yLabel = nullptr;
    CCLabelBMFont* m_scaleLabel = nullptr;
    CCLabelBMFont* m_intervalLabel = nullptr;

    void refreshLabels() {
        if (m_xLabel) m_xLabel->setString(fmt::format("X: {:.0f}", getPosX()).c_str());
        if (m_yLabel) m_yLabel->setString(fmt::format("Y: {:.0f}", getPosY()).c_str());
        if (m_scaleLabel) m_scaleLabel->setString(fmt::format("Boyut: {:.2f}", getScaleVal()).c_str());
        if (m_intervalLabel) m_intervalLabel->setString(fmt::format("Periyot: {:.2f}s", getIntervalVal()).c_str());
    }

    bool setup() override {
        this->setTitle("Spam Ayarlari");
        auto winSize = m_mainLayer->getContentSize();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto addRow = [&](float yPos, const std::string& initialText, CCLabelBMFont*& outLabel,
                             std::function<void()> onMinus, std::function<void()> onPlus) {
            outLabel = CCLabelBMFont::create(initialText.c_str(), "bigFont.fnt");
            outLabel->setScale(0.45f);
            outLabel->setPosition({winSize.width / 2.f, yPos});
            m_mainLayer->addChild(outLabel);

            auto minusSpr = CCSprite::createWithSpriteFrameName("edit_leftBtn_001.png");
            if (!minusSpr) minusSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
            auto minusBtn = CCMenuItemSpriteExtra::create(minusSpr, this, menu_selector(SpamSettingsPopup::onDummy));
            minusBtn->setPosition({winSize.width / 2.f - 95.f, yPos});
            minusBtn->setCallback([this, onMinus](CCObject*) {
                onMinus();
                refreshLabels();
            });
            menu->addChild(minusBtn);

            auto plusSpr = CCSprite::createWithSpriteFrameName("edit_rightBtn_001.png");
            if (!plusSpr) plusSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
            if (plusSpr) plusSpr->setFlipX(true);
            auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(SpamSettingsPopup::onDummy));
            plusBtn->setPosition({winSize.width / 2.f + 95.f, yPos});
            plusBtn->setCallback([this, onPlus](CCObject*) {
                onPlus();
                refreshLabels();
            });
            menu->addChild(plusBtn);
        };

        float topY = winSize.height - 55.f;
        float stepY = 38.f;

        addRow(topY, "", m_xLabel,
               [] { setPosX(getPosX() - 15.f); },
               [] { setPosX(getPosX() + 15.f); });

        addRow(topY - stepY, "", m_yLabel,
               [] { setPosY(getPosY() - 15.f); },
               [] { setPosY(getPosY() + 15.f); });

        addRow(topY - stepY * 2, "", m_scaleLabel,
               [] { setScaleVal(getScaleVal() - 0.1f); },
               [] { setScaleVal(getScaleVal() + 0.1f); });

        addRow(topY - stepY * 3, "", m_intervalLabel,
               [] { setIntervalVal(getIntervalVal() - 0.01f); },
               [] { setIntervalVal(getIntervalVal() + 0.01f); });

        refreshLabels();
        return true;
    }

    void onDummy(CCObject*) {}

public:
    static SpamSettingsPopup* create() {
        auto ret = new SpamSettingsPopup();
        if (ret && ret->initAnchored(300.f, 230.f, "GJ_square01.png")) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    struct Fields {
        HoldSpamButton* m_spamBtn = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto btn = HoldSpamButton::create(this);
        if (btn) {
            // UI katmanının üstünde görünmesi için yüksek z-order
            this->addChild(btn, 100);
            m_fields->m_spamBtn = btn;
        }
        return true;
    }

    void onQuit() {
        if (m_fields->m_spamBtn) {
            m_fields->m_spamBtn->stopSpam();
        }
        PlayLayer::onQuit();
    }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!spr) {
            spr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        }
        spr->setScale(0.75f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyPauseLayer::onOpenSpamSettings)
        );

        // Sağ menü veya alt menüye ekle
        if (auto rightMenu = this->getChildByID("right-button-menu")) {
            rightMenu->addChild(btn);
            rightMenu->updateLayout();
        } else if (auto menu = this->getChildByID("bottom-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto fallbackMenu = CCMenu::create();
            fallbackMenu->setPosition({0.f, 0.f});
            btn->setPosition({60.f, 60.f});
            fallbackMenu->addChild(btn);
            this->addChild(fallbackMenu, 20);
        }
    }

    void onOpenSpamSettings(CCObject*) {
        if (auto popup = SpamSettingsPopup::create()) {
            popup->show();
        }
    }
};
