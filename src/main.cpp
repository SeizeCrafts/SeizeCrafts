#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>
#include <SCAPI/SCAPI.hpp>

using namespace geode::prelude;

bool g_vsModeEnabled = false;
int g_p1Deaths = 0;
int g_p2Deaths = 0;

void showSafeModeWarningOnce() {
    if (Mod::get()->getSavedValue<bool>("seen-safe-warning")) return;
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

std::string getRankSpriteName(int rank) {
    switch (rank) {
        case 1: return "difficulty_auto_btn_001.png";
        case 2: return "difficulty_01_btn_001.png";
        case 3: return "difficulty_02_btn_001.png";
        case 4: return "difficulty_03_btn_001.png";
        case 5: return "difficulty_04_btn_001.png";
        case 6: return "difficulty_05_btn_001.png";
        case 7: return "difficulty_07_btn2_001.png";
        case 8: return "difficulty_08_btn2_001.png";
        case 9: return "difficulty_06_btn_001.png";
        case 10: return "difficulty_09_btn2_001.png";
        case 11: return "difficulty_10_btn2_001.png";
        default: return "difficulty_auto_btn_001.png";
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

void triggerBrokeShopkeeperBot() {
    int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
    int lastMilestone = Mod::get()->getSavedValue<int>("shopkeeper-milestone", 0);

    int currentMilestone = (gold / 500) * 500;
    if (gold < 500 || currentMilestone <= lastMilestone) return;

    Mod::get()->setSavedValue("shopkeeper-milestone", currentMilestone);

    auto dialogs = CCArray::create();
    dialogs->addObject(DialogObject::create(
        "Broke Shopkeeper",
        "WOAH! How do you get so many?",
        17,
        1.0f,
        false,
        ccColor3B{255, 255, 255}
    ));
    dialogs->addObject(DialogObject::create(
        "Broke Shopkeeper",
        "Can you visit my shop? Im broke",
        17,
        1.0f,
        false,
        ccColor3B{255, 255, 255}
    ));

    if (auto dialogLayer = DialogLayer::createWithObjects(dialogs, 2)) {
        dialogLayer->addToMainScene();
        dialogLayer->animateInRandomSide();
    }
}
class SeizeVersusLayer : public CCLayer {
public:
    static SeizeVersusLayer* create() {
        auto ret = new SeizeVersusLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = CCSprite::create("GJ_gradientBG.png");
        bg->setScaleX(winSize.width / bg->getContentSize().width);
        bg->setScaleY(winSize.height / bg->getContentSize().height);
        bg->setAnchorPoint({0.f, 0.f});
        bg->setColor(ccColor3B{18, 26, 56});
        this->addChild(bg);

        auto title = CCLabelBMFont::create("SEIZECRAFTS VS LOBBY", "goldFont.fnt");
        title->setPosition({winSize.width / 2.f, winSize.height - 32.f});
        title->setScale(0.85f);
        this->addChild(title);

        int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
        int gold = Mod::get()->getSavedValue<int>("vs-gold", 0);
        bool isCrown = Mod::get()->getSavedValue<bool>("vs-crown", false);

        auto faceSpr = CCSprite::createWithSpriteFrameName(getRankSpriteName(myRank).c_str());
        if (!faceSpr) faceSpr = CCSprite::createWithSpriteFrameName("difficulty_01_btn_001.png");
        faceSpr->setPosition({winSize.width / 2.f, winSize.height / 2.f + 42.f});
        faceSpr->setScale(1.4f);
        this->addChild(faceSpr);

        if (isCrown) {
            if (auto crown = CCSprite::createWithSpriteFrameName("GJ_crown_001.png")) {
                crown->setPosition({winSize.width / 2.f, winSize.height / 2.f + 88.f});
                this->addChild(crown);
            }
        }

        std::string rankLine = "Rank: " + getRankName(myRank) + (isCrown ? " (CROWN)" : "");
        auto rankLabel = CCLabelBMFont::create(rankLine.c_str(), "bigFont.fnt");
        rankLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 10.f});
        rankLabel->setScale(0.55f);
        this->addChild(rankLabel);

        std::string goldLine = "Gold: " + std::to_string(gold) + " (+20 per win)";
        auto goldLabel = CCLabelBMFont::create(goldLine.c_str(), "goldFont.fnt");
        goldLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 36.f});
        goldLabel->setScale(0.6f);
        this->addChild(goldLabel);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(SeizeVersusLayer::onBack));
        backBtn->setPosition({28.f, winSize.height - 28.f});
        menu->addChild(backBtn);

        auto matchSpr = ButtonSprite::create("Make Match (Globed 2P)", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto matchBtn = CCMenuItemSpriteExtra::create(matchSpr, this, menu_selector(SeizeVersusLayer::onMakeMatch));
        matchBtn->setPosition({winSize.width / 2.f - 105.f, 55.f});
        menu->addChild(matchBtn);

        auto shopSpr = ButtonSprite::create("VS Gold Shop", "goldFont.fnt", "GJ_button_02.png", 0.8f);
        auto shopBtn = CCMenuItemSpriteExtra::create(shopSpr, this, menu_selector(SeizeVersusLayer::onOpenShop));
        shopBtn->setPosition({winSize.width / 2.f + 115.f, 55.f});
        menu->addChild(shopBtn);

        this->setKeypadEnabled(true);
        return true;
    }

    void onMakeMatch(CCObject*) {
        g_vsModeEnabled = true;
        g_p1Deaths = 0;
        g_p2Deaths = 0;

        int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
        FLAlertLayer::create(
            "Globed 2P Room Required",
            "VS Mode is now ACTIVE!\n"
            "1. Open Globed from the Main Menu and create/join a 2-Player Room.\n"
            "2. Enter any " + getRankName(myRank) + " level with at least 2 players.\n"
            "3. First player to 3 deaths loses!",
            "Let's Go!"
        )->show();
    }

    void onOpenShop(CCObject*) { openVSShop(); }

    void onBack(CCObject*) {
        CCDirector::sharedDirector()->popSceneWithTransition(0.3f, PopTransition::kPopTransitionFade);
    }

    void keyBackClicked() override { onBack(nullptr); }
};

$execute {
    listenForSettingChanges<bool>("auto-safe", [](bool value) {
        if (!value) showSafeModeWarningOnce();
    });
    listenForSettingChanges<bool>("safe-mode", [](bool value) {
        if (!value) showSafeModeWarningOnce();
    });
}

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
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500);
        this->setTouchEnabled(true);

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
        m_spr->setAnchorPoint({0.5f, 0.5f});
        m_spr->setScale(scale);
        m_spr->setPosition({
            std::clamp(savedX, 20.f, winSize.width - 20.f),
            std::clamp(savedY, 20.f, winSize.height - 20.f)
        });
        this->addChild(m_spr);

        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        if (!m_spr) return;
        m_spr->setVisible(Mod::get()->getSettingValue<bool>("show-floating-button"));
        m_spr->setScale(static_cast<float>(Mod::get()->getSettingValue<double>("menu-scale")));
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!m_spr || !m_spr->isVisible()) return false;
        CCPoint touchPos = this->convertTouchToNodeSpace(touch);
        float radius = (m_spr->getContentSize().width * m_spr->getScale()) * 0.5f;
        if (ccpDistance(touchPos, m_spr->getPosition()) <= radius) {
            m_touchStart = touchPos;
            m_btnStart = m_spr->getPosition();
            m_isDragging = false;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        CCPoint touchPos = this->convertTouchToNodeSpace(touch);
        if (ccpDistance(touchPos, m_touchStart) > 8.f) m_isDragging = true;
        if (m_isDragging) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            CCPoint nextPos = m_btnStart + (touchPos - m_touchStart);
            m_spr->setPosition({
                std::clamp(nextPos.x, 20.f, winSize.width - 20.f),
                std::clamp(nextPos.y, 20.f, winSize.height - 20.f)
            });
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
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
    OverlayManager::get()->addChild(SeizeFloatingOverlay::create());
}
class $modify(MyCCScheduler, CCScheduler) {
    void update(float dt) {
        float speed = static_cast<float>(Mod::get()->getSettingValue<double>("speedhack"));
        if (speed != 1.0f && speed > 0.0f) dt *= speed;
        CCScheduler::update(dt);
    }
};

class $modify(MyPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (Mod::get()->getSettingValue<bool>("solid-trail") && this->m_waveTrail) {
            this->m_waveTrail->m_isSolid = true;
            this->m_waveTrail->setOpacity(255);
        }
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        if (g_vsModeEnabled && Mod::get()->getSettingValue<bool>("early-vs-mode")) {
            int myRank = Mod::get()->getSavedValue<int>("vs-rank", 1);
            int levelRank = getLevelRank(level);

            if (!Loader::get()->isModLoaded("dankmeme.globed2")) {
                FLAlertLayer::create(
                    "Globed Required",
                    "Install and enable Globed to play SEIZECRAFTS VS!",
                    "OK"
                )->show();
            } else if (levelRank != myRank) {
                FLAlertLayer::create(
                    "Rank Locked!",
                    "Your VS Rank is " + getRankName(myRank) +
                    ". Pick a " + getRankName(myRank) + " level to battle!",
                    "OK"
                )->show();
            }
        }

        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (g_vsModeEnabled && this->m_player1) {
            std::string aura = Mod::get()->getSavedValue<std::string>("equipped-aura", "None");
            if (aura == "Cyan Neon") {
                this->m_player1->setColor(ccColor3B{0, 255, 255});
                this->m_player1->setSecondColor(ccColor3B{120, 255, 255});
            } else if (aura == "Golden Crown") {
                this->m_player1->setColor(ccColor3B{255, 215, 0});
                this->m_player1->setSecondColor(ccColor3B{255, 245, 150});
            }
        }
    }

    void levelComplete() {
        bool safe = Mod::get()->getSettingValue<bool>("safe-mode");
        float speed = static_cast<float>(Mod::get()->getSettingValue<double>("speedhack"));
        bool autoSafe = Mod::get()->getSettingValue<bool>("auto-safe") && (speed != 1.0f);

        if (safe || autoSafe || g_vsModeEnabled) this->m_isTestMode = true;
        PlayLayer::levelComplete();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != this->m_anticheatSpike && player == this->m_player1) {
            triggerBrokeShopkeeperBot();
        }

        if (g_vsModeEnabled && Mod::get()->getSettingValue<bool>("early-vs-mode") && object != this->m_anticheatSpike) {
            if (player == this->m_player1) g_p1Deaths++;
            else if (player == this->m_player2) g_p2Deaths++;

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
                    resultMsg = "Victory! +20 Gold (Total: " + std::to_string(gold) +
                                ")\nNew Rank: " + getRankName(myRank) + crownTag + getFinisherText();
                } else {
                    resultMsg = "Defeat! You hit 3 deaths." + getFinisherText();
                }

                FLAlertLayer::create("SEIZECRAFTS VS", resultMsg, "GG!")->show();
            }
        }

        PlayLayer::destroyPlayer(player, object);
    }
};

class $modify(MyGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int key) {
        if (type == UnlockType::GJItem) {
            if (key == 17 && Mod::get()->getSettingValue<bool>("practice-music")) return true;
            if (key == 16 && Mod::get()->getSettingValue<bool>("music-customizer")) return true;
        }
        return GameStatsManager::isItemUnlocked(type, key);
    }
};

class $modify(MyCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;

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

    void onSeizeVersus(CCObject*) {
        auto scene = CCScene::create();
        scene->addChild(SeizeVersusLayer::create());
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.3f, scene));
    }
};
