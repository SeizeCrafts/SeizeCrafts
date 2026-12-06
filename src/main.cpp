#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>

using namespace geode::prelude;

// Helper function to show the one-time warning popup
void showSafeModeWarningOnce() {
    // Check if we already showed this warning before
    if (Mod::get()->getSavedValue<bool>("seen-safe-warning")) {
        return;
    }

    // Remember that we showed it so it only happens once
    Mod::get()->setSavedValue("seen-safe-warning", true);

    FLAlertLayer::create(
        "Warning",
        "Disabling this puts your leaderboard stats/place at risk.",
        "OK"
    )->show();
}

// Runs once when the mod loads to watch for setting toggles
$execute {
    listenForSettingChanges<bool>("auto-safe", [](bool value) {
        if (!value) {
            showSafeModeWarningOnce();
        }
    });

    listenForSettingChanges<bool>("safe-mode", [](bool value) {
        if (!value) {
            showSafeModeWarningOnce();
        }
    });
}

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
