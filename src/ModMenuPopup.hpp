#pragma once

#include <Geode/Geode.hpp>
#include <array>

using namespace geode::prelude;

namespace ModState {
    enum class Corner : int {
        TopRight = 0,
        TopLeft = 1,
        BottomRight = 2,
        BottomLeft = 3
    };

    struct AccentPreset {
        char const* name;
        ccColor3B color;
    };

    constexpr std::array<AccentPreset, 7> ACCENTS = {{
        {"Gray",   {160, 165, 172}},
        {"White",  {235, 238, 242}},
        {"Cyan",   { 90, 200, 225}},
        {"Purple", {170, 125, 240}},
        {"Red",    {235,  95,  95}},
        {"Green",  {100, 210, 130}},
        {"Gold",   {235, 195,  95}},
    }};

    inline bool getBool(std::string_view key, bool fallback = false) {
        return Mod::get()->getSavedValue<bool>(key, fallback);
    }

    inline void setBool(std::string_view key, bool value) {
        Mod::get()->setSavedValue<bool>(key, value);
    }

    inline int getInt(std::string_view key, int fallback = 0) {
        return static_cast<int>(Mod::get()->getSavedValue<int64_t>(key, fallback));
    }

    inline void setInt(std::string_view key, int value) {
        Mod::get()->setSavedValue<int64_t>(key, value);
    }

    inline float getFloat(std::string_view key, float fallback) {
        return Mod::get()->getSavedValue<float>(key, fallback);
    }

    inline void setFloat(std::string_view key, float value) {
        Mod::get()->setSavedValue<float>(key, value);
    }

    // Player
    inline bool noclip() { return getBool("noclip"); }
    inline bool safeMode() { return getBool("safe-mode"); }
    inline bool speedhack() { return getBool("speedhack"); }
    inline bool speedhackAudio() { return getBool("speedhack-audio", true); }

    inline float getSpeedMultiplier() {
        float val = getFloat("speedhack-value", 1.0f);
        if (val < 0.1f || val > 5.0f) return 1.0f;
        return val;
    }

    inline void setSpeedMultiplier(float value) {
        setFloat("speedhack-value", value);
    }

    // Icons
    inline bool unlockIcons() { return getBool("unlock-icons"); }
    inline bool unlockColors() { return getBool("unlock-colors"); }

    // Theme & Corner Button Settings
    inline int getAccentIndex() {
        int idx = getInt("ui-accent", 0);
        if (idx < 0 || idx >= static_cast<int>(ACCENTS.size())) return 0;
        return idx;
    }

    inline void setAccentIndex(int idx) {
        if (idx < 0 || idx >= static_cast<int>(ACCENTS.size())) idx = 0;
        setInt("ui-accent", idx);
    }

    inline ccColor3B getAccentColor() {
        return ACCENTS[getAccentIndex()].color;
    }

    inline int getOpacityPercent() {
        int p = getInt("ui-opacity", 75);
        if (p < 30) p = 30;
        if (p > 95) p = 95;
        return p;
    }

    inline void setOpacityPercent(int p) {
        if (p < 30) p = 30;
        if (p > 95) p = 95;
        setInt("ui-opacity", p);
    }

    inline GLubyte getPanelAlpha() {
        return static_cast<GLubyte>((getOpacityPercent() * 255) / 100);
    }

    inline float getButtonScale() {
        float s = getFloat("ui-btn-scale", 1.0f);
        if (s < 0.7f) s = 0.7f;
        if (s > 1.4f) s = 1.4f;
        return s;
    }

    inline void setButtonScale(float s) {
        if (s < 0.7f) s = 0.7f;
        if (s > 1.4f) s = 1.4f;
        setFloat("ui-btn-scale", s);
    }

    inline Corner getButtonCorner() {
        int c = getInt("ui-btn-corner", static_cast<int>(Corner::TopRight));
        if (c < 0 || c > 3) c = 0;
        return static_cast<Corner>(c);
    }

    inline void setButtonCorner(Corner c) {
        setInt("ui-btn-corner", static_cast<int>(c));
    }

    inline char const* getCornerLabel(Corner c) {
        switch (c) {
            case Corner::TopRight:    return "Top-Right";
            case Corner::TopLeft:     return "Top-Left";
            case Corner::BottomRight: return "Bottom-Right";
            case Corner::BottomLeft:  return "Bottom-Left";
        }
        return "Top-Right";
    }

    inline CCPoint getCornerPosition(Corner c, float halfSize = 16.f, float pad = 10.f) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        float xRight = win.width - halfSize - pad;
        float xLeft  = halfSize + pad;
        float yTop   = win.height - halfSize - pad;
        float yBot   = halfSize + pad;

        switch (c) {
            case Corner::TopRight:    return {xRight, yTop};
            case Corner::TopLeft:     return {xLeft, yTop};
            case Corner::BottomRight: return {xRight, yBot};
            case Corner::BottomLeft:  return {xLeft, yBot};
        }
        return {xRight, yTop};
    }

    inline bool shouldShowButton(std::string_view settingKey) {
        return Mod::get()->getSettingValue<bool>(settingKey);
    }

    inline void resetUIToDefaults() {
        setAccentIndex(0);
        setOpacityPercent(75);
        setButtonScale(1.0f);
        setButtonCorner(Corner::TopRight);
        Mod::get()->setSettingValue<bool>("show-in-main-menu", true);
        Mod::get()->setSettingValue<bool>("show-in-pause-menu", true);
        Mod::get()->setSettingValue<bool>("show-in-editor-pause", true);
        Mod::get()->setSettingValue<bool>("show-in-level-info", true);
    }
}
