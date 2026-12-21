#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <algorithm>

using namespace geode::prelude;

static bool cheatsActive() {
    auto mod = Mod::get();
    return mod->getSettingValue<bool>("noclip")
        || mod->getSettingValue<double>("speed") != 1.0;
}

// Noclip + Safe Mode
class $modify(MegaPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) override {
        if (Mod::get()->getSettingValue<bool>("noclip")) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void levelComplete() {
        if (Mod::get()->getSettingValue<bool>("safe-mode") && cheatsActive()) {
            FLAlertLayer::create(
                "Safe Mode", "Completion blocked: cheats are active.", "OK")->show();
            this->resetLevel();
            return;
        }
        PlayLayer::levelComplete();
    }
};

// Speedhack: scale scheduler delta
class $modify(SpeedScheduler, CCScheduler) {
    void update(float dt) override {
        float s = static_cast<float>(Mod::get()->getSettingValue<double>("speed"));
        CCScheduler::update(dt * s);
    }
};

// Unlock all icons / colors (client-side)
class $modify(MegaGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (Mod::get()->getSettingValue<bool>("unlock-all")) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int key, UnlockType type) {
        if (Mod::get()->getSettingValue<bool>("unlock-all")) return true;
        return GameManager::isColorUnlocked(key, type);
    }
};

// Pause menu: noclip toggle + speed controls
class $modify(MegaPauseLayer, PauseLayer) {
    struct Fields {
        CCLabelBMFont* speedLabel = nullptr;
    };

    void customSetup() override {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });

        auto noclip = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(MegaPauseLayer::onNoclip), 0.6f);
        noclip->toggle(Mod::get()->getSettingValue<bool>("noclip"));
        noclip->setPosition({ 40.f, win.height - 40.f });
        menu->addChild(noclip);

        auto minus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("-"), this, menu_selector(MegaPauseLayer::onSpeedDown));
        minus->setPosition({ 30.f, win.height - 85.f });
        menu->addChild(minus);

        auto plus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("+"), this, menu_selector(MegaPauseLayer::onSpeedUp));
        plus->setPosition({ 150.f, win.height - 85.f });
        menu->addChild(plus);

        auto speed = Mod::get()->getSettingValue<double>("speed");
        auto label = CCLabelBMFont::create(fmt::format("Speed {:.2f}", speed).c_str(), "bigFont.fnt");
        label->setScale(0.4f);
        label->setPosition({ 90.f, win.height - 85.f });
        this->addChild(label);
        m_fields->speedLabel = label;

        this->addChild(menu);
    }

    void changeSpeed(double delta) {
        auto v = Mod::get()->getSettingValue<double>("speed") + delta;
        v = std::clamp(v, 0.1, 5.0);
        Mod::get()->setSettingValue<double>("speed", v);
        if (m_fields->speedLabel) {
            m_fields->speedLabel->setString(fmt::format("Speed {:.2f}", v).c_str());
        }
    }

    void onSpeedUp(CCObject*) { changeSpeed(0.1); }
    void onSpeedDown(CCObject*) { changeSpeed(-0.1); }

    void onNoclip(CCObject*) {
        auto v = Mod::get()->getSettingValue<bool>("noclip");
        Mod::get()->setSettingValue<bool>("noclip", !v);
    }
};
