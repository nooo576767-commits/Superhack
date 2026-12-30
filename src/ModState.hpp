
#pragma once

#include <Geode/Geode.hpp>
#include <array>
#include <algorithm>
#include <string_view>

using namespace geode::prelude;

namespace ModState {

    enum class Corner {
        TopRight = 0,
        TopLeft = 1,
        BottomRight = 2,
        BottomLeft = 3
    };

    struct Accent {
        char const* name;
        ccColor3B color;
    };

    inline const std::array<Accent, 6> ACCENTS = {{
        {"Lime",   {100, 255, 0}},
        {"Cyan",   {0, 220, 255}},
        {"Purple", {175, 90, 255}},
        {"Red",    {255, 65, 75}},
        {"Orange", {255, 155, 45}},
        {"White",  {235, 240, 255}}
    }};

    inline bool getBool(std::string_view key, bool fallback = false) {
        return Mod::get()->getSavedValue<bool>(key, fallback);
    }

    inline void setBool(std::string_view key, bool value) {
        Mod::get()->setSavedValue<bool>(key, value);
    }

    // Speedhack

    inline float getSpeedMultiplier() {
        float val = Mod::get()->getSavedValue<float>(
            "speedhack-value", 1.0f
        );

        if (val < 0.1f || val > 5.0f)
            return 1.0f;

        return val;
    }

    inline void setSpeedMultiplier(float value) {
        value = std::clamp(value, 0.1f, 5.0f);
        Mod::get()->setSavedValue<float>("speedhack-value", value);
    }

    // Player settings

    inline bool noclip() {
        return getBool("noclip");
    }

    inline bool safeMode() {
        return getBool("safe-mode");
    }

    inline bool speedhack() {
        return getBool("speedhack");
    }

    inline bool speedhackAudio() {
        return getBool("speedhack-audio", true);
    }

    inline bool unlockIcons() {
        return getBool("unlock-icons");
    }

    inline bool unlockColors() {
        return getBool("unlock-colors");
    }

    // Physics HUD settings

    inline bool physicsDisplay() {
        return getBool("physics-display");
    }

    inline bool dualInspector() {
        return getBool("dual-inspector", true);
    }

    // Noclip options

    inline bool noclipAccuracy() {
        return getBool("noclip-accuracy", true);
    }

    inline bool noclipDeaths() {
        return getBool("noclip-deaths", true);
    }

    inline bool noclipDeathTint() {
        return getBool("noclip-death-tint", true);
    }

    // Hitbox settings

    inline bool showHitboxes() {
        return getBool("show-hitboxes");
    }

    inline bool hitboxFill() {
        return getBool("hitbox-fill", true);
    }

    inline bool hitboxOnDeath() {
        return getBool("hitbox-on-death");
    }

    inline bool hitboxTrail() {
        return getBool("hitbox-trail");
    }

    // Cheat indicator

    inline bool cheatIndicator() {
        return getBool("cheat-indicator", true);
    }

    inline int getHitboxColorIndex(
        std::string_view key,
        int fallback
    ) {
        int idx = Mod::get()->getSavedValue<int>(key, fallback);

        if (idx < 0 || idx >= static_cast<int>(ACCENTS.size()))
            return 0;

        return idx;
    }

    inline void setHitboxColorIndex(
        std::string_view key,
        int idx
    ) {
        idx = std::clamp(
            idx,
            0,
            static_cast<int>(ACCENTS.size()) - 1
        );

        Mod::get()->setSavedValue<int>(key, idx);
    }

    inline ccColor3B getHitboxHazardColor() {
        return ACCENTS[
            getHitboxColorIndex("hb-hazard-color", 3)
        ].color;
    }

    inline ccColor3B getHitboxSolidColor() {
        return ACCENTS[
            getHitboxColorIndex("hb-solid-color", 1)
        ].color;
    }

    inline ccColor3B getHitboxPlayerColor() {
        return ACCENTS[
            getHitboxColorIndex("hb-player-color", 0)
        ].color;
    }

    inline bool shouldShowButton(std::string_view settingKey) {
        return Mod::get()->getSettingValue<bool>(settingKey);
    }

    // Accent color

    inline int getAccentIndex() {
        int index = Mod::get()->getSavedValue<int>(
            "accent-index", 0
        );

        if (index < 0 || index >= static_cast<int>(ACCENTS.size()))
            return 0;

        return index;
    }

    inline void setAccentIndex(int index) {
        index = std::clamp(
            index, 0, static_cast<int>(ACCENTS.size()) - 1
        );

        Mod::get()->setSavedValue<int>("accent-index", index);
    }

    inline ccColor3B getAccentColor() {
        return ACCENTS[getAccentIndex()].color;
    }

    // Panel opacity

    inline int getOpacityPercent() {
        int value = Mod::get()->getSavedValue<int>(
            "panel-opacity", 82
        );

        return std::clamp(value, 20, 100);
    }

    inline void setOpacityPercent(int value) {
        value = std::clamp(value, 20, 100);
        Mod::get()->setSavedValue<int>("panel-opacity", value);
    }

    inline GLubyte getPanelAlpha() {
        return static_cast<GLubyte>(
            getOpacityPercent() * 255 / 100
        );
    }

    // Corner button scale

    inline float getButtonScale() {
        float value = Mod::get()->getSavedValue<float>(
            "button-scale", 1.0f
        );

        return std::clamp(value, 0.5f, 2.0f);
    }

    inline void setButtonScale(float value) {
        value = std::clamp(value, 0.5f, 2.0f);
        Mod::get()->setSavedValue<float>("button-scale", value);
    }

    // Corner position

    inline Corner getButtonCorner() {
        int value = Mod::get()->getSavedValue<int>(
            "button-corner", 0
        );

        if (value < 0 || value > 3)
            value = 0;

        return static_cast<Corner>(value);
    }

    inline void setButtonCorner(Corner corner) {
        int value = static_cast<int>(corner);
        value = std::clamp(value, 0, 3);

        Mod::get()->setSavedValue<int>("button-corner", value);
    }

    inline CCPoint getCornerPosition(
        Corner corner,
        float halfSize,
        float margin
    ) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        float left = halfSize + margin;
        float right = winSize.width - halfSize - margin;
        float bottom = halfSize + margin;
        float top = winSize.height - halfSize - margin;

        switch (corner) {
            case Corner::TopRight:
                return {right, top};

            case Corner::TopLeft:
                return {left, top};

            case Corner::BottomRight:
                return {right, bottom};

            case Corner::BottomLeft:
                return {left, bottom};
        }

        return {right, top};
    }

    // Reset UI settings

    inline void resetUIToDefaults() {
        setAccentIndex(0);
        setOpacityPercent(82);
        setButtonScale(1.0f);
        setButtonCorner(Corner::TopRight);

        Mod::get()->setSettingValue<bool>(
            "show-in-main-menu", true
        );

        Mod::get()->setSettingValue<bool>(
            "show-in-pause-menu", true
        );

        Mod::get()->setSettingValue<bool>(
            "show-in-editor-pause", true
        );

        Mod::get()->setSettingValue<bool>(
            "show-in-level-info", true
        );
    }

}
