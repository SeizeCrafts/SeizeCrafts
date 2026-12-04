#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

class ModMenu : public Popup {
protected:
    ScrollLayer* m_scrollLayer = nullptr;
    std::string m_activeHeader = "All";

    bool init() override {
        if (!Popup::init(390.f, 265.f)) return false;
        this->setTitle("Geometry Dash + (v1.2.0)");

        auto winSize = m_mainLayer->getContentSize();

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({winSize.width / 2.f, winSize.height - 47.f});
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

        CCSize boxSize = {345.f, 182.f};
        CCPoint boxPos = {16.f, 16.f};

        auto listBg = CCLayerColor::create({0, 0, 0, 110}, boxSize.width, boxSize.height);
        listBg->setPosition(boxPos);
        m_mainLayer->addChild(listBg);

        m_scrollLayer = ScrollLayer::create(boxSize);
        m_scrollLayer->setPosition(boxPos);
        m_mainLayer->addChild(m_scrollLayer);

        auto scrollbar = Scrollbar::create(m_scrollLayer);
        scrollbar->setPosition({boxPos.x + boxSize.width + 8.f, boxPos.y + boxSize.height / 2.f});
        m_mainLayer->addChild(scrollbar);

        this->populateList();
        return true;
    }

    void populateList() {
        auto content = m_scrollLayer->m_contentLayer;
        content->removeAllChildren();

        auto mod = Mod::get();
        auto keys = mod->getSettingKeys();
        std::string currentSection = "Menu & Interface";

        for (const auto& key : keys) {
            auto setting = mod->getSetting(key);
            if (!setting) continue;

            bool isTitle = (std::dynamic_pointer_cast<TitleSettingV3>(setting) != nullptr);
            if (isTitle) {
                currentSection = setting->getDisplayName();
            }

            if (m_activeHeader != "All" && currentSection != m_activeHeader) {
                continue;
            }

            std::string displayName = setting->getDisplayName();
            auto row = CCNode::create();
            row->setContentSize({345.f, 26.f});

            if (isTitle) {
                auto headerLabel = CCLabelBMFont::create(displayName.c_str(), "goldFont.fnt");
                headerLabel->setScale(0.52f);
                headerLabel->setAnchorPoint({0.f, 0.5f});
                headerLabel->setPosition({10.f, 13.f});
                row->addChild(headerLabel);
            } else {
                auto rowMenu = CCMenu::create();
                rowMenu->ignoreAnchorPointForPosition(false);
                rowMenu->setAnchorPoint({0.f, 0.f});
                rowMenu->setPosition({0.f, 0.f});
                rowMenu->setContentSize({345.f, 26.f});
                row->addChild(rowMenu);

                if (std::dynamic_pointer_cast<BoolSettingV3>(setting)) {
                    bool val = mod->getSettingValue<bool>(key);
                    auto toggler = CCMenuItemExt::createTogglerWithStandardSprites(0.62f, [mod, key](CCMenuItemToggler* sender) {
                        mod->setSettingValue<bool>(key, !sender->isToggled());
                    });
                    toggler->toggle(val);
                    toggler->setPosition({20.f, 13.f});
                    rowMenu->addChild(toggler);

                    auto label = CCLabelBMFont::create(displayName.c_str(), "bigFont.fnt");
                    label->setScale(0.35f);
                    label->setAnchorPoint({0.f, 0.5f});
                    label->setPosition({40.f, 13.f});
                    row->addChild(label);
                } else {
                    auto fSet = std::dynamic_pointer_cast<FloatSettingV3>(setting);
                    auto iSet = std::dynamic_pointer_cast<IntSettingV3>(setting);

                    if (fSet || iSet) {
                        auto label = CCLabelBMFont::create(displayName.c_str(), "bigFont.fnt");
                        label->setScale(0.32f);
                        label->setAnchorPoint({0.f, 0.5f});
                        label->setPosition({10.f, 13.f});
                        row->addChild(label);

                        bool isFloat = (fSet != nullptr);
                        double minV = isFloat ? fSet->getMinValue().value_or(0.0) : static_cast<double>(iSet->getMinValue().value_or(0));
                        double maxV = isFloat ? fSet->getMaxValue().value_or(10.0) : static_cast<double>(iSet->getMaxValue().value_or(100));
                        double curV = isFloat ? mod->getSettingValue<double>(key) : static_cast<double>(mod->getSettingValue<int64_t>(key));

                        float norm = (maxV > minV) ? static_cast<float>((curV - minV) / (maxV - minV)) : 0.f;
                        auto slider = Slider::create(nullptr, nullptr, 0.45f);
                        slider->setValue(std::clamp(norm, 0.f, 1.f));
                        slider->setPosition({245.f, 13.f});
                        row->addChild(slider);

                        auto setSpr = ButtonSprite::create("Set", 26, true, "bigFont.fnt", "GJ_button_01.png", 16.f, 0.35f);
                        auto setBtn = CCMenuItemExt::createSpriteExtra(setSpr, [mod, slider, key, isFloat, minV, maxV, displayName](CCObject*) {
                            double raw = minV + slider->getValue() * (maxV - minV);
                            if (isFloat) {
                                mod->setSettingValue<double>(key, raw);
                                Notification::create(fmt::format("{}: {:.2f}", displayName, raw), NotificationIcon::Success, 1.f)->show();
                            } else {
                                int64_t intVal = static_cast<int64_t>(std::llround(raw));
                                mod->setSettingValue<int64_t>(key, intVal);
                                Notification::create(fmt::format("{}: {}", displayName, intVal), NotificationIcon::Success, 1.f)->show();
                            }
                        });
                        setBtn->setPosition({315.f, 13.f});
                        rowMenu->addChild(setBtn);
                    }
                }
            }

            content->addChild(row);
        }

        content->setLayout(
            ColumnLayout::create()
                ->setAxisReverse(true)
                ->setAxisAlignment(AxisAlignment::End)
                ->setAutoGrowAxis(182.f)
                ->setGap(2.f)
        );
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
