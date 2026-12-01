#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <vector>
#include <string>

using namespace geode::prelude;

struct ModFeature {
    std::string id;
    std::string name;
    std::string category; // "Player", "Visual", "Bypass", "Creator"
    bool isSlider = false;
    float minVal = 0.f;
    float maxVal = 10.f;
    float defaultVal = 1.f;
};

class ModMenu : public Popup {
protected:
    ScrollLayer* m_scrollLayer = nullptr;
    std::string m_currentCategory = "All";

    // Define your 100+ settings here (easily expandable)
    static std::vector<ModFeature> getFeatures() {
        std::vector<ModFeature> list = {
            // --- Player (1-30) ---
            {"noclip", "Noclip", "Player"},
            {"noclip-tint", "Noclip Tint on Death", "Player"},
            {"jump-hack", "Jump Hack (Infinite Jump)", "Player"},
            {"freeze-player", "Freeze Player", "Player"},
            {"auto-clicker", "Auto Clicker", "Player"},
            {"frame-stepper", "Frame Stepper", "Player"},
            {"instant-mirror", "Instant Mirror Portal", "Player"},
            {"no-mirror", "Disable Mirror Portal", "Player"},
            {"force-platformer", "Force Platformer Mode", "Player"},
            {"mini-mode", "Force Mini Mode", "Player"},
            {"dual-mode", "Force Dual Mode", "Player"},
            {"speedhack", "Speedhack Multiplier", "Player", true, 0.1f, 5.0f, 1.0f},
            {"gravity-scale", "Gravity Multiplier", "Player", true, 0.1f, 3.0f, 1.0f},
            // --- Visual (31-60) ---
            {"show-hitboxes", "Show Hitboxes", "Visual"},
            {"hitboxes-on-death", "Show Hitboxes on Death", "Visual"},
            {"no-trail", "Hide Player Trail", "Visual"},
            {"force-trail", "Force Player Trail Always", "Visual"},
            {"no-particles", "Disable Particles", "Visual"},
            {"no-glow", "Disable Object Glow", "Visual"},
            {"no-pulse", "Disable Audio Pulses", "Visual"},
            {"no-shake", "Disable Camera Shake", "Visual"},
            {"no-bg", "Hide Background", "Visual"},
            {"no-ground", "Hide Ground", "Visual"},
            {"solid-wave-trail", "Solid Wave Trail", "Visual"},
            {"wave-trail-size", "Wave Trail Size", "Visual", true, 0.1f, 5.0f, 1.0f},
            // --- Bypass (61-85) ---
            {"practice-music", "Practice Music Sync", "Bypass"},
            {"unlock-all-icons", "Unlock All Icons & Colors", "Bypass"},
            {"main-levels-bypass", "Unlock Main Levels", "Bypass"},
            {"vault-bypass", "Unlock All Vaults", "Bypass"},
            {"copy-hack", "Level Copy Hack", "Bypass"},
            {"no-password", "Bypass Level Passwords", "Bypass"},
            {"verify-hack", "Verify Hack", "Bypass"},
            {"custom-object-bypass", "Custom Object Limit Bypass", "Bypass"},
            {"text-length-bypass", "Chat/Comment Length Bypass", "Bypass"},
            {"character-filter-bypass", "Character Filter Bypass", "Bypass"},
            // --- Creator & Misc (86-105+) ---
            {"object-limit-bypass", "Editor Object Limit Bypass", "Creator"},
            {"zoom-bypass", "Editor Zoom Bypass", "Creator"},
            {"free-scroll", "Editor Free Scroll", "Creator"},
            {"hide-ui", "Hide Gameplay UI", "Creator"},
            {"auto-retry", "Instant Auto Retry", "Creator"},
            {"instant-complete", "Instant Complete Level", "Creator"},
            {"safe-mode", "Safe Mode (Block Progress)", "Creator"},
            {"confirm-exit", "Confirm Level Exit", "Creator"}
        };

        // Example loop to auto-generate remaining custom slots up to 105+
        for (int i = list.size() + 1; i <= 105; ++i) {
            list.push_back({
                "custom-hack-" + std::to_string(i),
                "Custom Feature #" + std::to_string(i),
                (i % 2 == 0) ? "Player" : "Visual"
            });
        }
        return list;
    }

    bool init() override {
        if (!Popup::init(380.f, 260.f)) return false;
        this->setTitle("areskai2026 Mod Menu (100+ Settings)");

        // Category Tabs at the top
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({190.f, 215.f});
        tabMenu->setContentSize({350.f, 24.f});
        tabMenu->setLayout(RowLayout::create()->setGap(6.f));
        m_mainLayer->addChild(tabMenu);

        for (const auto& cat : {"All", "Player", "Visual", "Bypass", "Creator"}) {
            auto spr = ButtonSprite::create(cat, 50, true, "bigFont.fnt", "GJ_button_04.png", 20.f, 0.45f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, cat](CCObject*) {
                m_currentCategory = cat;
                this->populateList();
            });
            tabMenu->addChild(btn);
        }
        tabMenu->updateLayout();

        // Background box for the scroll area
        auto listBg = CCLayerColor::create({0, 0, 0, 90}, 340.f, 180.f);
        listBg->setPosition({20.f, 18.f});
        m_mainLayer->addChild(listBg);

        // Scrollable container for 100+ items
        m_scrollLayer = ScrollLayer::create({340.f, 180.f});
        m_scrollLayer->setPosition({20.f, 18.f});
        m_mainLayer->addChild(m_scrollLayer);

        this->populateList();
        return true;
    }

    void populateList() {
        auto content = m_scrollLayer->m_contentLayer;
        content->removeAllChildren();

        auto features = getFeatures();
        std::vector<ModFeature> filtered;
        for (const auto& f : features) {
            if (m_currentCategory == "All" || f.category == m_currentCategory) {
                filtered.push_back(f);
            }
        }

        float rowHeight = 28.f;
        float totalHeight = std::max(180.f, filtered.size() * rowHeight + 10.f);
        content->setContentSize({340.f, totalHeight});

        float currentY = totalHeight - 18.f;

        for (const auto& feat : filtered) {
            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, currentY});
            content->addChild(rowMenu);

            if (!feat.isSlider) {
                // Boolean Checkbox Toggle
                bool saved = Mod::get()->getSavedValue<bool>(feat.id, false);
                auto toggler = CCMenuItemExt::createTogglerWithStandardSprites(0.65f, [id = feat.id](CCMenuItemToggler* sender) {
                    Mod::get()->setSavedValue<bool>(id, !sender->isToggled());
                });
                toggler->toggle(saved);
                toggler->setPosition({22.f, 0.f});
                rowMenu->addChild(toggler);
            } else {
                // Numeric Slider
                float savedVal = Mod::get()->getSavedValue<float>(feat.id, feat.defaultVal);
                float normalized = (savedVal - feat.minVal) / (feat.maxVal - feat.minVal);

                auto slider = Slider::create(nullptr, nullptr, 0.55f);
                slider->setValue(std::clamp(normalized, 0.f, 1.f));
                slider->setPosition({265.f, 0.f});
                content->addChild(slider);

                // Save button beside slider
                auto applySpr = ButtonSprite::create("Set", 30, true, "bigFont.fnt", "GJ_button_01.png", 16.f, 0.4f);
                auto applyBtn = CCMenuItemExt::createSpriteExtra(applySpr, [slider, feat](CCObject*) {
                    float val = feat.minVal + slider->getValue() * (feat.maxVal - feat.minVal);
                    Mod::get()->setSavedValue<float>(feat.id, val);
                    Notification::create(fmt::format("{}: {:.2f}", feat.name, val), NotificationIcon::Success, 1.f)->show();
                });
                applyBtn->setPosition({322.f, 0.f});
                rowMenu->addChild(applyBtn);
            }

            // Feature Name Label
            auto label = CCLabelBMFont::create(feat.name.c_str(), "bigFont.fnt");
            label->setScale(0.38f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({feat.isSlider ? 14.f : 42.f, currentY});
            content->addChild(label);

            currentY -= rowHeight;
        }

        m_scrollLayer->scrollToTop();
    }

public:
    static ModMenu* create() {
        auto ret = new ModMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
