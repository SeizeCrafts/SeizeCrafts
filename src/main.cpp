#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CreatorLayer.hpp>

using namespace geode::prelude;

// 1. Safe Mode Hook (PlayLayer)
class $modify(MyPlayLayer, PlayLayer) {
    void levelComplete() {
        if (Mod::get()->getSettingValue<bool>("safe-mode")) {
            this->m_isTestMode = true;
        }
        PlayLayer::levelComplete();
    }
};

// 2. Practice Music & Music Customizer Hook (GameStatsManager)
class $modify(MyGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int key) {
        if (type == UnlockType::GJItem) {
            // Practice Music Hack (Item ID 17)
            if (key == 17 && Mod::get()->getSettingValue<bool>("practice-music")) {
                return true;
            }
            // Music Customizer (Item ID 16)
            if (key == 16 && Mod::get()->getSettingValue<bool>("music-customizer")) {
                return true;
            }
        }
        return GameStatsManager::isItemUnlocked(type, key);
    }
};

// 3. Early Versus Hook (CreatorLayer)
class $modify(MyCreatorLayer, CreatorLayer) {
    void onVersus(CCObject* sender) {
        if (Mod::get()->getSettingValue<bool>("early-versus")) {
            CCDirector::sharedDirector()->replaceScene(
                CCTransitionFade::create(0.5f, VersusLobbyLayer::scene())
            );
            return;
        }
        CreatorLayer::onVersus(sender);
    }
};
