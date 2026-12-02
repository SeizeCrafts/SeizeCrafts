#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/binding/GameSoundManager.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/GJGameLevel.hpp>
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

class $modify(GDPlusMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addPlusButton(this);
        return true;
    }
};

class $modify(GDPlusPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (Mod::get()->getSettingValue<bool>("pause-menu-btn")) {
            addPlusButton(this);
        }
    }
};

class $modify(GDPlusPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Mod::get()->getSettingValue<bool>("noclip")) {
            if (Mod::get()->getSettingValue<bool>("noclip-tint") && m_player1) {
                m_player1->setColor({255, 60, 60});
            }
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

        if (m_UILayer) {
            m_UILayer->setVisible(!mod->getSettingValue<bool>("hide-ui"));
        }
        if (m_attemptLabel) {
            m_attemptLabel->setVisible(!mod->getSettingValue<bool>("hide-attempts"));
        }
        if (m_progressBar) {
            m_progressBar->setVisible(!mod->getSettingValue<bool>("hide-progress-bar"));
        }
        if (m_percentageLabel) {
            m_percentageLabel->setVisible(!mod->getSettingValue<bool>("hide-percentage"));
        }
    }

    void togglePracticeMode(bool practice) {
        PlayLayer::togglePracticeMode(practice);
        if (practice && Mod::get()->getSettingValue<bool>("practice-music")) {
            GameSoundManager::sharedManager()->stopBackgroundMusic();
            this->startMusic();
        }
    }

    void levelComplete() {
        if (Mod::get()->getSettingValue<bool>("safe-mode")) {
            this->resetLevel();
            return;
        }
        PlayLayer::levelComplete();
    }
};

class $modify(GDPlusPlayerObject, PlayerObject) {
    void pushButton(PlayerButton btn) {
        if (Mod::get()->getSettingValue<bool>("jump-hack") && btn == PlayerButton::Jump) {
            m_isOnGround = true;
        }
        PlayerObject::pushButton(btn);
    }

    void update(float dt) {
        auto mod = Mod::get();
        if (mod->getSettingValue<bool>("force-mini")) {
            this->togglePlayerScale(true, false);
        } else if (mod->getSettingValue<bool>("force-normal-size")) {
            this->togglePlayerScale(false, false);
        }
        PlayerObject::update(dt);
    }
};

class $modify(GDPlusStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (Mod::get()->getSettingValue<bool>("unlock-all-icons")) {
            return true;
        }
        return GameStatsManager::isItemUnlocked(type, id);
    }
};

class $modify(GDPlusLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (Mod::get()->getSettingValue<bool>("copy-hack") && level) {
            level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }
};

class $modify(GDPlusAudioEngine, FMODAudioEngine) {
    void playEffect(gd::string path, float speed, float p2, float volume) {
        auto mod = Mod::get();
        if (mod->getSettingValue<bool>("mute-sfx")) {
            return;
        }
        if (mod->getSettingValue<bool>("mute-death-sfx") && path == "explode_11.ogg") {
            return;
        }
        float pitch = static_cast<float>(mod->getSettingValue<double>("pitch-shifter"));
        FMODAudioEngine::playEffect(path, speed * pitch, p2, volume);
    }
};
