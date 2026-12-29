#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace ModState {
    inline bool getBool(std::string_view key, bool fallback = false) {
        return Mod::get()->getSavedValue<bool>(key, fallback);
    }

    inline void setBool(std::string_view key, bool value) {
        Mod::get()->setSavedValue<bool>(key, value);
    }

    inline float getSpeedMultiplier() {
        float val = Mod::get()->getSavedValue<float>("speedhack-value", 1.0f);
        if (val < 0.1f || val > 5.0f) return 1.0f;
        return val;
    }

    inline void setSpeedMultiplier(float value) {
        Mod::get()->setSavedValue<float>("speedhack-value", value);
    }

    inline bool noclip() { return getBool("noclip"); }
    inline bool safeMode() { return getBool("safe-mode"); }
    inline bool speedhack() { return getBool("speedhack"); }
    inline bool speedhackAudio() { return getBool("speedhack-audio", true); }
    inline bool unlockIcons() { return getBool("unlock-icons"); }
    inline bool unlockColors() { return getBool("unlock-colors"); }

    inline bool shouldShowButton(std::string_view settingKey) {
        return Mod::get()->getSettingValue<bool>(settingKey);
    }
}
