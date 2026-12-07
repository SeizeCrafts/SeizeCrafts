#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

// Global SEIZECRAFTS VS match state
bool g_vsModeEnabled = false;
int g_p1Deaths = 0;
int g_p2Deaths = 0;

// Helper 1: One-time Safe Mode warning
void showSafeModeWarningOnce() {
    if (Mod::get()->getSavedValue<bool>("seen-safe-warning")) {
        return;
    }
    Mod::get()->setSavedValue("seen-safe-warning", true);

    FLAlertLayer::create(
        "Warning",
        "Disabling this puts your leaderboard stats/place at risk.",
        "OK"
    )->show();
}

// Helper 2: Convert rank ID (1..11) to Difficulty Rank Name
std::string getRankName(int rank) {
    switch (rank) {
        case 1: return "Auto";
        case 2: return "Easy";
        case 3: return "Normal";
        case 4: return "Hard";
        case 5: return "Harder";
        case 6: return "Insane";
        case 7: return "Easy Demon";
        case 8: return "Medium Demon";
        case 9: return "Hard Demon";
        case 10: return "Insane Demon";
        case 11: return "Extreme Demon";
        default: return "Auto";
    }
}

// Helper 3: Detect a level's difficulty rank (1..11)
int getLevelRank(GJGameLevel* level) {
    if (level->m_autoLevel) return 1;
    if (level->m_demon) {
        switch (level->m_demonDifficulty) {
            case 3: return 7;  // Easy Demon
            case 4: return 8;  // Medium Demon
            case 5: return 10; // Insane Demon
            case 6: return 11; // Extreme Demon
            default: return 9; // Hard Demon
        }
    }
    int diff = static_cast<int>(level->getAverageDifficulty());
    if (diff >= 1 && diff <= 5) return diff + 1;
    return 1;
}

// Helper 4: Finisher text based on equipped shop finisher
std::string getFinisherText() {
    std::string finisher = Mod::get()->getSavedValue<std::string>("equipped-finisher", "Default");
    if (finisher == "Lightning") return "\n[FINISHER: ZEUS LIGHTNING STRIKE!]";
    if (finisher == "Explosion") return "\n[FINISHER: SUPERNOVA OBLITERATION!]";
    if (finisher == "Shadow") return "\n[FINISHER: SHADOW REALM BANISHMENT!]";
    return "\n[FINISHER: CLASSIC KO!]";
}

// Helper 5: Buy or equip an Aura / Finisher with Gold
void buyOrEquipItem(std::string saveKey, std::string equipKey, std::string itemName, int cost) {
    int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
    bool owned = Mod::get()->getSavedValue<bool>(saveKey, false);

    if (owned) {
        Mod::get()->setSavedValue(equipKey, itemName);
        FLAlertLayer::create("VS Shop", "Equipped <cg>" + itemName + "</c>!", "Nice!")->show();
        return;
    }

    if (gold < cost) {
        FLAlertLayer::create(
            "Not Enough Gold",
            "You need <cy>" + std::to_string(cost) + " Gold</c> for <cg>" + itemName +
            "</c>.\nYou currently have <cy>" + std::to_string(gold) + " Gold</c>.",
            "OK"
        )->show();
        return;
    }

    gold -= cost;
    Mod::get()->setSavedValue("vs-gold", gold);
    Mod::get()->setSavedValue(saveKey, true);
    Mod::get()->setSavedValue(equipKey, itemName);

    FLAlertLayer::create(
        "Purchased!",
        "Bought & equipped <cg>" + itemName + "</c> for <cy>" + std::to_string(cost) +
        " Gold</c>!\nRemaining Gold: <cy>" + std::to_string(gold) + "</c>",
        "Awesome!"
    )->show();
}

// Helper 6: Open the SEIZECRAFTS VS Gold Shop
void openVSShop() {
    int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
    std::string aura = Mod::get()->getSavedValue<std::string>("equipped-aura", "None");
    std::string finisher = Mod::get()->getSavedValue<std::string>("equipped-finisher", "Default");

    geode::createQuickPopup(
        "SEIZECRAFTS VS Shop",
        "Your Gold: <cy>" + std::to_string(gold) + "</c>\n"
        "Equipped Aura: <cg>" + aura + "</c> | Finisher: <cg>" + finisher + "</c>\n\n"
        "Choose a category to buy/equip:",
        "Auras (40G)",
        "Finishers (60G)",
        [](auto, bool btn2) {
            if (!btn2) {
                geode::createQuickPopup(
                    "VS Aura Shop",
                    "Pick an Aura to buy or equip (40 Gold each):",
                    "Cyan Neon",
                    "Golden Crown",
                    [](auto, bool aura2) {
                        if (!aura2) {
                            buyOrEquipItem("own-aura-cyan", "equipped-aura", "Cyan Neon", 40);
                        } else {
                            buyOrEquipItem("own-aura-gold", "equipped-aura", "Golden Crown", 40);
                        }
                    }
                );
            } else {
                geode::createQuickPopup(
                    "VS Finisher Shop",
                    "Pick a KO Finisher to buy or equip (60 Gold each):",
                    "Lightning",
                    "Explosion",
                    [](auto, bool fin2) {
                        if (!fin2) {
                            buyOrEquipItem("own-fin-lightning", "equipped-finisher", "Lightning", 60);
                        } else {
                            buyOrEquipItem("own-fin-explosion", "equipped-finisher", "Explosion", 60);
                        }
                    }
                );
            }
        }
    );
}

$execute {
    listenForSettingChanges<bool>("auto-safe", [](bool value) {
        if (!value) showSafeModeWarningOnce();
    });

    listenForSettingChanges<bool>("safe-mode", [](bool value) {
        if (!value) showSafeModeWarningOnce();
    });
}

// 1. Speedhack Hook (uses your float "speedhack" setting directly)
class $modify(MyCCScheduler, CCScheduler) {
    void update(float dt) {
        float speed = static_cast<float>(Mod::get()->getSettingValue<double>("speedhack"));
        if (speed != 1.0f && speed > 0.0f) {
            dt *= speed;
        }
        CCScheduler::update(dt);
    }
};

// 2. Solid Wave Trail Hook ("solid-trail")
class $modify(MyPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (Mod::get()->getSettingValue<bool>("solid-trail") && this->m_waveTrail) {
            this->m_waveTrail->m_isSolid = true;
            this->m_waveTrail->setOpacity(255);
        }
    }
};

// 3. Floating Menu Button Hook ("show-floating-button" & "menu-scale")
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        if (Mod::get()->getSettingValue<bool>("show-floating-button")) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            float scale = static_cast<float>(Mod::get()->getSettingValue<double>("menu-scale"));

            auto spr = CircleButtonSprite::createWithSpriteFrameName(
                "GJ_optionsBtn_001.png",
                1.0f,
                CircleBaseColor::Green,
                CircleBaseSize::Small
            );
            spr->setScale(scale);

            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(MyMenuLayer::onFloatingMenuBtn)
            );
            btn->setID("seizecrafts-floating-btn");

            auto menu = CCMenu::create();
            menu->setPosition({30.f, winSize.height / 2.f});
            menu->addChild(btn);
            menu->setZOrder(999);
            this->addChild(menu);
        }

        return true;
    }

    void onFloatingMenuBtn(CCObject* sender) {
        geode::openSettingsPopup(Mod::get());
    }
};

// 4. PlayLayer Hook (Safe Mode + Auto Safe + SEIZECRAFTS VS + Active Aura)
class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        if (g_vsModeEnabled && Mod::get()->getSettingValue<bool>("early-vs-mode")) {
            int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
            int levelRank = getLevelRank(level);

            if (levelRank != myRank) {
                FLAlertLayer::create(
                    "Rank Locked!",
                    "Your current VS Rank is <cy>" + getRankName(myRank) +
                    "</c>. You can only battle in <cg>" + getRankName(myRank) + "</c> levels!",
                    "OK"
                )->show();
            } else {
                this->m_levelSettings->m_twoPlayerMode = true;
                this->toggleDualMode(nullptr, true, this->m_player1, true);
            }
        }

        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (g_vsModeEnabled && this->m_player1) {
            std::string aura = Mod::get()->getSavedValue<std::string>("equipped-aura", "None");
            if (aura == "Cyan Neon") {
                this->m_player1->setColor({0, 255, 255});
                this->m_player1->setSecondColor({120, 255, 255});
            } else if (aura == "Golden Crown") {
                this->m_player1->setColor({255, 215, 0});
                this->m_player1->setSecondColor({255, 245, 150});
            }
        }
    }

    void levelComplete() {
        bool safe = Mod::get()->getSettingValue<bool>("safe-mode");
        float speed = static_cast<float>(Mod::get()->getSettingValue<double>("speedhack"));
        bool autoSafe = Mod::get()->getSettingValue<bool>("auto-safe") && (speed != 1.0f);

        if (safe || autoSafe || g_vsModeEnabled) {
            this->m_isTestMode = true;
        }
        PlayLayer::levelComplete();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
