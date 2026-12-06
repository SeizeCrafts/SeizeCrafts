#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameObject.hpp>

using namespace geode::prelude;

// 1. Noclip Hook
class $modify(MyPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip")) {
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }
};

// 2. No Glow Hook
class $modify(MyGameObject, GameObject) {
    void setGlowColor(ccColor3B const& color) {
        if (Mod::get()->getSettingValue<bool>("no-glow")) {
            return;
        }
        GameObject::setGlowColor(color);
    }
};
