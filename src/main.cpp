#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

bool g_vsModeEnabled = false;
int g_p1Deaths = 0;
int g_p2Deaths = 0;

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

int getLevelRank(GJGameLevel* level) {
    if (level->m_autoLevel) return 1;
    if (level->m_demon) {
        switch (level->m_demonDifficulty) {
            case 3: return 7;
            case 4: return 8;
            case 5: return 10;
            case 6: return 11;
            default: return 9;
        }
    }
    int diff = static_cast<int>(level->getAverageDifficulty());
    if (diff >= 1 && diff <= 5) return diff + 1;
    return 1;
}

std::string getFinisherText() {
    std::string finisher = Mod::get()->getSavedValue<std::string>("equipped-finisher", "Default");
    if (finisher == "Lightning") return "\n[FINISHER: ZEUS LIGHTNING STRIKE!]";
    if (finisher == "Explosion") return "\n[FINISHER: SUPERNOVA OBLITERATION!]";
    if (finisher == "Shadow") return "\n[FINISHER: SHADOW REALM BANISHMENT!]";
    return "\n[FINISHER: CLASSIC KO!]";
}

void buyOrEquipItem(std::string saveKey, std::string equipKey, std::string itemName, int cost) {
    int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
    bool owned = Mod::get()->getSavedValue<bool>(saveKey, false);

    if (owned) {
        Mod::get()->setSavedValue(equipKey, itemName);
        FLAlertLayer::create("VS Shop", "Equipped " + itemName + "!", "Nice!")->show();
        return;
    }

    if (gold < cost) {
        FLAlertLayer::create(
            "Not Enough Gold",
            "You need " + std::to_string(cost) + " Gold for " + itemName +
            ".\nYou currently have " + std::to_string(gold) + " Gold.",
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
        "Bought & equipped " + itemName + " for " + std::to_string(cost) +
        " Gold!\nRemaining Gold: " + std::to_string(gold),
        "Awesome!"
    )->show();
}

void openVSShop() {
    int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
    std::string aura = Mod::get()->getSavedValue<std::string>("equipped-aura", "None");
    std::string finisher = Mod::get()->getSavedValue<std::string>("equipped-finisher", "Default");

    geode::createQuickPopup(
        "SEIZECRAFTS VS Shop",
        "Your Gold: " + std::to_string(gold) + "\n"
        "Equipped Aura: " + aura + " | Finisher: " + finisher + "\n\n"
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

// 1. Draggable Floating Button Overlay (Visible Everywhere)
class SeizeFloatingOverlay : public CCLayer {
protected:
    CCSprite* m_spr = nullptr;
    CCPoint m_touchStart = {0.f, 0.f};
    CCPoint m_btnStart = {0.f, 0.f};
    bool m_isDragging = false;

public:
    static SeizeFloatingOverlay* create() {
        auto ret = new SeizeFloatingOverlay();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        this->setID("seizecrafts-floating-overlay");
        this->setZOrder(10000);
        this->setTouchEnabled(true);
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        float savedX = static_cast<float>(Mod::get()->getSavedValue<double>("float-x", 35.0));
        float savedY = static_cast<float>(Mod::get()->getSavedValue<double>("float-y", winSize.height / 2.0));
        float scale = static_cast<float>(Mod::get()->getSettingValue<double>("menu-scale"));

        m_spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png",
            1.0f,
            CircleBaseColor::Green,
            CircleBaseSize::Small
        );
        m_spr->setScale(scale);
        m_spr->setPosition({savedX, savedY});
        this->addChild(m_spr);

        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        bool visible = Mod::get()->getSettingValue<bool>("show-floating-button");
        m_spr->setVisible(visible);
        float scale = static_cast<float>(Mod::get()->getSettingValue<double>("menu-scale"));
        m_spr->setScale(scale);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!m_spr || !m_spr->isVisible()) return false;

        CCPoint touchPos = touch->getLocation();
        CCRect box = m_spr->boundingBox();
        if (box.containsPoint(touchPos)) {
            m_touchStart = touchPos;
            m_btnStart = m_spr->getPosition();
            m_isDragging = false;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        CCPoint touchPos = touch->getLocation();
        if (ccpDistance(touchPos, m_touchStart) > 8.f) {
            m_isDragging = true;
        }
        if (m_isDragging) {
            m_spr->setPosition(m_btnStart + (touchPos - m_touchStart));
        }
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (m_isDragging) {
            CCPoint finalPos = m_spr->getPosition();
            Mod::get()->setSavedValue("float-x", static_cast<double>(finalPos.x));
            Mod::get()->setSavedValue("float-y", static_cast<double>(finalPos.y));
        } else {
            geode::openSettingsPopup(Mod::get());
        }
        m_isDragging = false;
    }
};

$on_mod(Loaded) {
    auto overlay = SeizeFloatingOverlay::create();
    OverlayManager::get()->keepAcrossScenes(overlay);
}

// 2. Speedhack Hook
class $modify(MyCCScheduler, CCScheduler) {
    void update(float dt) {
        float speed = static_cast<float>(Mod::get()->getSettingValue<double>("speedhack"));
        if (speed != 1.0f && speed > 0.0f) {
            dt *= speed;
        }
        CCScheduler::update(dt);
    }
};

// 3. Solid Wave Trail Hook
class $modify(MyPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (Mod::get()->getSettingValue<bool>("solid-trail") && this->m_waveTrail) {
            this->m_waveTrail->m_isSolid = true;
            this->m_waveTrail->setOpacity(255);
        }
    }
};

// 4. PlayLayer Hook (Safe Mode + SEIZECRAFTS VS + Active Aura)
class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        if (g_vsModeEnabled && Mod::get()->getSettingValue<bool>("early-vs-mode")) {
            int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
            int levelRank = getLevelRank(level);

            if (levelRank != myRank) {
                FLAlertLayer::create(
                    "Rank Locked!",
                    "Your current VS Rank is " + getRankName(myRank) +
                    ". You can only battle in " + getRankName(myRank) + " levels!",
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
        if (g_vsModeEnabled && Mod::get()->getSettingValue<bool>("early-vs-mode") && object != this->m_anticheatSpike) {
            if (player == this->m_player1) {
                g_p1Deaths++;
            } else if (player == this->m_player2) {
                g_p2Deaths++;
            }

            if (g_p1Deaths >= 3 || g_p2Deaths >= 3) {
                bool p1Won = (g_p2Deaths >= 3);
                g_p1Deaths = 0;
                g_p2Deaths = 0;

                int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
                int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);

                std::string resultMsg;
                if (p1Won) {
                    gold += 20;
                    Mod::get()->setSavedValue("vs-gold", gold);

                    if (myRank < 11) {
                        myRank++;
                        Mod::get()->setSavedValue("vs-rank", myRank);
                    }

                    bool isCrown = (myRank >= 7);
                    Mod::get()->setSavedValue("vs-crown", isCrown);

                    std::string crownTag = isCrown ? " [CROWN RANK!]" : "";
                    resultMsg = "Player 1 Wins! +20 Gold (Total: " + std::to_string(gold) +
                                ")\nNew Rank: " + getRankName(myRank) + crownTag + getFinisherText();
                } else {
                    resultMsg = "Player 2 Wins! Player 1 hit 3 deaths." + getFinisherText();
                }

                FLAlertLayer::create("SEIZECRAFTS VS", resultMsg, "GG!")->show();
            }
        }

        PlayLayer::destroyPlayer(player, object);
    }
};

// 5. Practice Music & Music Customizer Hook
class $modify(MyGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int key) {
        if (type == UnlockType::GJItem) {
            if (key == 17 && Mod::get()->getSettingValue<bool>("practice-music")) {
                return true;
            }
            if (key == 16 && Mod::get()->getSettingValue<bool>("music-customizer")) {
                return true;
            }
        }
        return GameStatsManager::isItemUnlocked(type, key);
    }
};

// 6. CreatorLayer Versus Button Hook
class $modify(MyCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) {
            return false;
        }

        if (Mod::get()->getSettingValue<bool>("early-vs-mode")) {
            if (auto menu = this->getChildByID("creator-buttons-menu")) {
                if (auto versusBtn = static_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("versus-button"))) {
                    if (auto sprite = typeinfo_cast<CCRGBAProtocol*>(versusBtn->getNormalImage())) {
                        sprite->setColor(ccColor3B{255, 255, 255});
                        sprite->setOpacity(255);
                    }
                    versusBtn->setTarget(this, menu_selector(MyCreatorLayer::onSeizeVersus));
                }
            }
        }

        return true;
    }

        void onSeizeVersus(CCObject* sender) {
        int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
        int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
        bool isCrown = Mod::get()->getSavedValue<bool>("vs-crown", false);

        std::string status = g_vsModeEnabled ? "ON" : "OFF";
        std::string crownText = isCrown ? " [CROWN RANK]" : "";

        geode::createQuickPopup(
            "SEIZECRAFTS VS",
            "VS Mode: " + status + "\n"
            "Rank: " + getRankName(myRank) + crownText + " | Gold: " + std::to_string(gold) + "\n"
            "Rule: Tap together (Left = P1, Right = P2). 3 Deaths = Defeat!",
            g_vsModeEnabled ? "Turn OFF" : "Turn ON",
            "Gold Shop",
            [](auto, bool openShopBtn) {
                if (!openShopBtn) {
                    g_vsModeEnabled = !g_vsModeEnabled;
                    g_p1Deaths = 0;
                    g_p2Deaths = 0;
                    FLAlertLayer::create(
                        "SEIZECRAFTS VS",
                        g_vsModeEnabled ? "VS Mode is now ENABLED!" : "VS Mode is now DISABLED.",
                        "OK"
                    )->show();
                } else {
                    openVSShop();
                }
            }
        );
    }
};
