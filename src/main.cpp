#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include "ModMenu.hpp"

using namespace geode::prelude;

void addPlusButton(CCLayer* layer) {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("show-floating-btn")) return;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    float scale = static_cast<float>(mod->getSettingValue<double>("btn-scale"));
    float opacity = static_cast<float>(mod->getSettingValue<double>("btn-opacity"));

    auto plusIcon = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
    plusIcon->setScale(scale);
    plusIcon->setOpacity(static_cast<GLubyte>(opacity * 255.f));

    auto btn = CCMenuItemExt::createSpriteExtra(plusIcon, [](CCObject*) {
        ModMenu::create()->show();
    });
    btn->setID("areskai2026-plus-btn"_spr);

    auto menu = CCMenu::create();
    menu->setPosition({36.f, winSize.height - 36.f});
    menu->setZOrder(999);
    menu->addChild(btn);
    layer->addChild(menu);
}

class $modify(ModMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addPlusButton(this);
        return true;
    }
};

class $modify(ModPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (Mod::get()->getSettingValue<bool>("pause-menu-btn")) {
            addPlusButton(this);
        }
    }
};

class $modify(ModPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Mod::get()->getSettingValue<bool>("noclip")) {
            return;
        }
        PlayLayer::destroyPlayer(player, obj);
    }

    void update(float dt) {
        auto mod = Mod::get();
        if (mod->getSettingValue<bool>("freeze-player")) {
            return;
        }

        float speed = static_cast<float>(mod->getSettingValue<double>("speedhack"));
        PlayLayer::update(dt * speed);

        if (mod->getSettingValue<bool>("instant-complete")) {
            mod->setSettingValue<bool>("instant-complete", false);
            this->playEndAnimationToPos({0.f, 0.f});
        }
    }

    void togglePracticeMode(bool practice) {
        PlayLayer::togglePracticeMode(practice);
        if (practice && Mod::get()->getSettingValue<bool>("practice-music")) {
            GameSoundManager::sharedManager()->stopBackgroundMusic();
            this->startMusic();
        }
    }
};

class $modify(ModPlayerObject, PlayerObject) {
    void pushButton(PlayerButton btn) {
        if (Mod::get()->getSettingValue<bool>("jump-hack") && btn == PlayerButton::Jump) {
            m_isOnGround = true;
        }
        PlayerObject::pushButton(btn);
    }
};

class $modify(ModStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (Mod::get()->getSettingValue<bool>("unlock-all-icons")) {
            return true;
        }
        return GameStatsManager::isItemUnlocked(type, id);
    }
};
