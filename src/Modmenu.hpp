#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <vector>
#include <string>
#include <algorithm>

using namespace geode::prelude;

class ModMenu : public Popup {
protected:
    ScrollLayer* m_scrollLayer = nullptr;
    std::string m_activeHeader = "All";

    bool init() override {
        if (!Popup::init(390.f, 265.f)) return false;
        this->setTitle("areskai2026 Modpack (105 Settings)");

        // Quick-jump category filter bar
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({195.f, 218.f});
        tabMenu->setContentSize({365.f, 24.f});
        tabMenu->setLayout(RowLayout::create()->setGap(4.f));
        m_mainLayer->addChild(tabMenu);

        std::vector<std::pair<std::string, std::string>> tabs = {
            {"All", "All"},
            {"UI", "Menu & Interface"},
            {"Player", "Player & Gameplay"},
            {"Visual", "Visuals & Hitboxes"},
            {"HUD", "Info Labels & Overlays"},
            {"Bypass", "Unlocks & Bypasses"},
            {"Creator", "Editor & Creator Tools"},
            {"System", "Performance & Audio"}
        };

        for (const auto& [shortName, fullHeader] : tabs) {
            auto spr = ButtonSprite::create(shortName.c_str(), 40, true, "bigFont.fnt", "GJ_button_04.png", 18.f, 0.35f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, fullHeader](CCObject*) {
                m_activeHeader = fullHeader;
                this->populateList();
            });
            tabMenu->addChild(btn);
        }
        tabMenu->updateLayout();

        // Dark backdrop for scrollable list
        auto listBg = CCLayerColor::create({0, 0, 0, 95}, 355.f, 182.f);
        listBg->setPosition({17.5f, 16.f});
        m_mainLayer->addChild(listBg);

        m_scrollLayer = ScrollLayer::create({355.f, 182.f});
        m_scrollLayer->setPosition({17.5f, 16.f});
        m_mainLayer->addChild(m_scrollLayer);

        this->populateList();
        return true;
    }

    void populateList() {
        auto content = m_scrollLayer->m_contentLayer;
        content->removeAllChildren();

        auto mod = Mod::get();
        auto keys = mod->getSettingKeys();

        struct Entry {
            std::string key;
            std::shared_ptr<SettingV3> setting;
            bool isTitle;
        };

        std::vector<Entry> visibleEntries;
        std::string currentSection = "Menu & Interface";

        for (const auto& key : keys) {
            auto setting = mod->getSetting(key);
            if (!setting) continue;

            bool isTitle = (setting->getType() == "title");
            if (isTitle) {
                currentSection = setting->getDisplayName();
            }

            if (m_activeHeader == "All" || currentSection == m_activeHeader) {
                visibleEntries.push_back({key, setting, isTitle});
            }
        }

        float rowHeight = 28.f;
        float totalHeight = std::max(182.f, visibleEntries.size() * rowHeight + 12.f);
        content->setContentSize({355.f, totalHeight});

        float currentY = totalHeight - 18.f;

        for (const auto& entry : visibleEntries) {
            std::string displayName = entry.setting->getDisplayName();
            std::string type = entry.setting->getType();

            if (entry.isTitle) {
                auto headerLabel = CCLabelBMFont::create(displayName.c_str(), "goldFont.fnt");
                headerLabel->setScale(0.55f);
                headerLabel->setAnchorPoint({0.f, 0.5f});
                headerLabel->setPosition({12.f, currentY});
                content->addChild(headerLabel);
            } else {
                auto rowMenu = CCMenu::create();
                rowMenu->setPosition({0.f, currentY});
                content->addChild(rowMenu);

                if (type == "bool") {
                    bool val = mod->getSettingValue<bool>(entry.key);
                    auto toggler = CCMenuItemExt::createTogglerWithStandardSprites(0.65f, [mod, key = entry.key](CCMenuItemToggler* sender) {
                        mod->setSettingValue<bool>(key, !sender->isToggled());
                    });
                    toggler->toggle(val);
                    toggler->setPosition({22.f, 0.f});
                    rowMenu->addChild(toggler);

                    auto label = CCLabelBMFont::create(displayName.c_str(), "bigFont.fnt");
                    label->setScale(0.36f);
                    label->setAnchorPoint({0.f, 0.5f});
                    label->setPosition({42.f, currentY});
                    content->addChild(label);
                } else if (type == "float" || type == "int") {
                    auto label = CCLabelBMFont::create(displayName.c_str(), "bigFont.fnt");
                    label->setScale(0.34f);
                    label->setAnchorPoint({0.f, 0.5f});
                    label->setPosition({12.f, currentY});
                    content->addChild(label);

                    double minV = 0.0, maxV = 10.0, curV = 1.0;
                    if (type == "float") {
                        auto fSet = std::static_pointer_cast<FloatSettingV3>(entry.setting);
                        minV = fSet->getMin().value_or(0.0);
                        maxV = fSet->getMax().value_or(10.0);
                        curV = mod->getSettingValue<double>(entry.key);
                    } else {
                        auto iSet = std::static_pointer_cast<IntSettingV3>(entry.setting);
                        minV = static_cast<double>(iSet->getMin().value_or(0));
                        maxV = static_cast<double>(iSet->getMax().value_or(100));
                        curV = static_cast<double>(mod->getSettingValue<int64_t>(entry.key));
                    }

                    float norm = (maxV > minV) ? static_cast<float>((curV - minV) / (maxV - minV)) : 0.f;
                    auto slider = Slider::create(nullptr, nullptr, 0.5f);
                    slider->setValue(std::clamp(norm, 0.f, 1.f));
                    slider->setPosition({270.f, 0.f});
                    content->addChild(slider);

                    auto setSpr = ButtonSprite::create("Set", 28, true, "bigFont.fnt", "GJ_button_01.png", 16.f, 0.35f);
                    auto setBtn = CCMenuItemExt::createSpriteExtra(setSpr, [mod, slider, key = entry.key, type, minV, maxV, displayName](CCObject*) {
                        double raw = minV + slider->getValue() * (maxV - minV);
                        if (type == "float") {
                            mod->setSettingValue<double>(key, raw);
                            Notification::create(fmt::format("{}: {:.2f}", displayName, raw), NotificationIcon::Success, 1.f)->show();
                        } else {
                            int64_t intVal = static_cast<int64_t>(std::llround(raw));
                            mod->setSettingValue<int64_t>(key, intVal);
                            Notification::create(fmt::format("{}: {}", displayName, intVal), NotificationIcon::Success, 1.f)->show();
                        }
                    });
                    setBtn->setPosition({332.f, 0.f});
                    rowMenu->addChild(setBtn);
                }
            }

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
