#pragma once

#include <Geode/Geode.hpp>
#include <array>
#include <algorithm>
#include <cmath>
#include <fmt/format.h>
#include <string_view>

using namespace geode::prelude;

namespace ReplayBot {
    enum class Mode;
    Mode getMode();
}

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

    // Index 0 is Gray (default SH accent color)
    inline const std::array<Accent, 7> ACCENTS = {{
        {"Gray",   {155, 160, 170}},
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

    // Speedhack (0.01x to 10.0x)
    inline float getSpeedMultiplier() {
        float val = Mod::get()->getSavedValue<float>("speedhack-value", 1.0f);
        if (val < 0.01f || val > 10.0f) return 1.0f;
        return val;
    }

    inline void setSpeedMultiplier(float value) {
        value = std::clamp(value, 0.01f, 10.0f);
        Mod::get()->setSavedValue<float>("speedhack-value", value);
    }

    // Player & QoL settings
    inline bool noclip()          { return getBool("noclip"); }
    inline bool safeMode()        { return getBool("safe-mode"); }
    inline bool autoSafeMode()    { return getBool("auto-safe-mode", true); }
    inline bool speedhack()       { return getBool("speedhack"); }
    inline bool speedhackAudio()  { return getBool("speedhack-audio", true); }
    inline bool physics21()       { return getBool("physics-21"); }
    inline bool noclipAccuracy()  { return getBool("noclip-accuracy", true); }
    inline bool noclipDeaths()    { return getBool("noclip-deaths", true); }
    inline bool noclipDeathTint() { return getBool("noclip-death-tint", true); }

    inline bool instantRestart()  { return getBool("instant-restart"); }
    inline bool confirmRestart()  { return getBool("confirm-restart"); }
    inline bool confirmPractice() { return getBool("confirm-practice"); }
    inline bool noNewBestPopup()  { return getBool("no-new-best-popup"); }
    inline bool hidePauseButton() { return getBool("hide-pause-button"); }
    inline bool autoLDM()         { return getBool("auto-ldm"); }
    inline bool noShaders()       { return getBool("no-shaders"); }

    // Gameplay cheats
    inline bool forceGhost()      { return getBool("force-ghost"); }
    inline bool forceTrail()      { return getBool("force-trail"); }
    inline bool noShipFire()      { return getBool("no-ship-fire"); }
    inline bool noRobotFire()     { return getBool("no-robot-fire"); }
    inline bool noDashFire()      { return getBool("no-dash-fire"); }
    inline bool noSpiderDash()    { return getBool("no-spider-dash"); }
    inline bool noStaticCamera()  { return getBool("no-static-camera"); }
    inline bool instantMirror()   { return getBool("instant-mirror"); }

    // Noclip kill limits
    inline bool noclipAccLimitEnabled()   { return getBool("noclip-acc-limit-on", false); }
    inline void setNoclipAccLimitEnabled(bool v) { setBool("noclip-acc-limit-on", v); }

    inline float getNoclipAccLimit() {
        return std::clamp(Mod::get()->getSavedValue<float>("noclip-acc-limit", 80.0f), 1.0f, 100.0f);
    }
    inline void setNoclipAccLimit(float v) {
        Mod::get()->setSavedValue<float>("noclip-acc-limit", std::clamp(v, 1.0f, 100.0f));
    }

    inline bool noclipDeathLimitEnabled() { return getBool("noclip-death-limit-on", false); }
    inline void setNoclipDeathLimitEnabled(bool v) { setBool("noclip-death-limit-on", v); }

    inline int getNoclipDeathLimit() {
        return std::clamp(Mod::get()->getSavedValue<int>("noclip-death-limit", 3), 1, 999);
    }
    inline void setNoclipDeathLimit(int v) {
        Mod::get()->setSavedValue<int>("noclip-death-limit", std::clamp(v, 1, 999));
    }

    // Labels / Statistics tab toggles
    inline bool labelAttempt()      { return getBool("label-attempt", false); }
    inline bool labelBestRun()      { return getBool("label-best-run", false); }
    inline bool labelNoclipAcc()    { return getBool("label-noclip-acc", false); }
    inline bool labelNoclipDeaths() { return getBool("label-noclip-deaths", false); }
    inline bool labelFPS()          { return getBool("label-fps", false); }
    inline bool labelCPS()          { return getBool("label-cps", false); }
    inline bool labelTPS()          { return getBool("label-tps", false); }
    inline bool labelPctAcc()       { return getBool("label-pct-acc", false); }
    inline bool labelBestPct()      { return getBool("label-best-pct", false); }
    inline bool labelSessionTimer() { return getBool("label-session-timer", false); }
    inline bool labelTotalDeaths()  { return getBool("label-total-deaths", false); }
    inline bool labelRunHistory()   { return getBool("label-run-history", false); }

    // Editor hacks
    inline bool verifyHack()          { return getBool("verify-hack"); }
    inline bool copyHack()            { return getBool("copy-hack"); }
    inline bool sliderLimitBypass()   { return getBool("slider-limit-bypass"); }
    inline bool customObjectLimit()   { return getBool("custom-object-limit"); }
    inline bool freeScroll()          { return getBool("free-scroll"); }
    inline bool showTriggers()        { return getBool("show-triggers"); }
    inline bool forceObjectVis()      { return getBool("force-object-vis"); }
    inline bool hideEditorButtons()   { return getBool("hide-editor-buttons"); }

    // Visual & Hitboxes
    inline bool showHitboxes()      { return getBool("show-hitboxes"); }
    inline bool hitboxFill()        { return getBool("hitbox-fill", true); }
    inline bool hitboxOnDeath()     { return getBool("hitbox-on-death"); }
    inline bool hitboxTrail()       { return getBool("hitbox-trail"); }
    inline bool inputIndicator()    { return getBool("input-indicator"); }
    inline bool noParticles()       { return getBool("no-particles"); }
    inline bool noShake()           { return getBool("no-shake"); }
    inline bool noDeathEffect()     { return getBool("no-death-effect"); }
    inline bool noWavePulse()       { return getBool("no-wave-pulse"); }
    inline bool noCircles()         { return getBool("no-circles"); }
    inline bool noRespawnBlink()    { return getBool("no-respawn-blink"); }

    inline bool rgbIcons()          { return getBool("rgb-icons"); }
    inline bool iconEffects()       { return getBool("icon-effects"); }
    inline bool transparentBG()     { return getBool("transparent-bg"); }
    inline bool transparentLists()  { return getBool("transparent-lists"); }
    inline bool noGlow()            { return getBool("no-glow"); }
    inline bool longerTrail()       { return getBool("longer-trail"); }
    inline bool customDeathEffect() { return getBool("custom-death-effect"); }
    inline bool noLightning()       { return getBool("no-lightning"); }

    inline float getWaveThickness() {
        return std::clamp(Mod::get()->getSavedValue<float>("wave-thickness", 1.0f), 0.1f, 3.0f);
    }

    inline void setWaveThickness(float value) {
        Mod::get()->setSavedValue<float>("wave-thickness", std::clamp(value, 0.1f, 3.0f));
    }

    // Custom RGB Hitbox colors (used by GD-style Color Picker)
    inline ccColor3B getHitboxColor(std::string_view key, ccColor3B fallback) {
        int r = std::clamp(Mod::get()->getSavedValue<int>(fmt::format("{}-r", key), fallback.r), 0, 255);
        int g = std::clamp(Mod::get()->getSavedValue<int>(fmt::format("{}-g", key), fallback.g), 0, 255);
        int b = std::clamp(Mod::get()->getSavedValue<int>(fmt::format("{}-b", key), fallback.b), 0, 255);
        return {static_cast<GLubyte>(r), static_cast<GLubyte>(g), static_cast<GLubyte>(b)};
    }

    inline void setHitboxColor(std::string_view key, ccColor3B c) {
        Mod::get()->setSavedValue<int>(fmt::format("{}-r", key), c.r);
        Mod::get()->setSavedValue<int>(fmt::format("{}-g", key), c.g);
        Mod::get()->setSavedValue<int>(fmt::format("{}-b", key), c.b);
    }

    inline ccColor3B getHitboxHazardColor() { return getHitboxColor("hb-hazard", {255, 65, 75}); }
    inline ccColor3B getHitboxSolidColor()  { return getHitboxColor("hb-solid",  {0, 220, 255}); }
    inline ccColor3B getHitboxPlayerColor() { return getHitboxColor("hb-player", {100, 255, 0}); }

    // Icons & HUD
    inline bool unlockIcons()    { return getBool("unlock-icons"); }
    inline bool unlockColors()   { return getBool("unlock-colors"); }
    inline bool physicsDisplay() { return getBool("physics-display"); }
    inline bool dualInspector()  { return getBool("dual-inspector", true); }
    inline bool cheatIndicator() { return getBool("cheat-indicator", true); }

    // Cheat state helpers
    inline bool isAnyCheatActive() {
        bool speedCheat = speedhack() && std::abs(getSpeedMultiplier() - 1.0f) > 0.001f;
        bool replayCheat = static_cast<int>(ReplayBot::getMode()) == 2; // ReplayBot::Mode::Play
        return noclip() || speedCheat || replayCheat || physics21() || noStaticCamera() || instantMirror() || forceObjectVis();
    }

    inline bool isSafeModeEffective() {
        return safeMode() || (autoSafeMode() && isAnyCheatActive());
    }

    inline bool shouldShowButton(std::string_view settingKey) {
        return Mod::get()->getSettingValue<bool>(settingKey);
    }

    // Accent color (default 0 = Gray)
    inline int getAccentIndex() {
        int index = Mod::get()->getSavedValue<int>("accent-index", 0);
        if (index < 0 || index >= static_cast<int>(ACCENTS.size())) return 0;
        return index;
    }

    inline void setAccentIndex(int index) {
        index = std::clamp(index, 0, static_cast<int>(ACCENTS.size()) - 1);
        Mod::get()->setSavedValue<int>("accent-index", index);
    }

    inline ccColor3B getAccentColor() {
        return ACCENTS[getAccentIndex()].color;
    }

    // Panel opacity
    inline int getOpacityPercent() {
        return std::clamp(Mod::get()->getSavedValue<int>("panel-opacity", 82), 20, 100);
    }

    inline void setOpacityPercent(int value) {
        Mod::get()->setSavedValue<int>("panel-opacity", std::clamp(value, 20, 100));
    }

    inline GLubyte getPanelAlpha() {
        return static_cast<GLubyte>(getOpacityPercent() * 255 / 100);
    }

    // Corner button scale
    inline float getButtonScale() {
        return std::clamp(Mod::get()->getSavedValue<float>("button-scale", 1.0f), 0.5f, 2.0f);
    }

    inline void setButtonScale(float value) {
        Mod::get()->setSavedValue<float>("button-scale", std::clamp(value, 0.5f, 2.0f));
    }

    // Free-move button toggle & saved position
    inline bool freeMoveButton() {
        return getBool("free-move-button", false);
    }

    inline void setFreeMoveButton(bool enabled) {
        setBool("free-move-button", enabled);
    }

    // Corner position
    inline Corner getButtonCorner() {
        int value = Mod::get()->getSavedValue<int>("button-corner", 0);
        if (value < 0 || value > 3) value = 0;
        return static_cast<Corner>(value);
    }

    inline void setButtonCorner(Corner corner) {
        Mod::get()->setSavedValue<int>("button-corner", std::clamp(static_cast<int>(corner), 0, 3));
    }

    inline CCPoint getCornerPosition(Corner corner, float halfSize, float margin) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        float left = halfSize + margin;
        float right = winSize.width - halfSize - margin;
        float bottom = halfSize + margin;
        float top = winSize.height - halfSize - margin;

        switch (corner) {
            case Corner::TopRight:    return {right, top};
            case Corner::TopLeft:     return {left, top};
            case Corner::BottomRight: return {right, bottom};
            case Corner::BottomLeft:  return {left, bottom};
        }
        return {right, top};
    }

    inline CCPoint getCustomButtonPos(float halfSize, float margin) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto fallback = getCornerPosition(getButtonCorner(), halfSize, margin);
        float x = Mod::get()->getSavedValue<float>("button-pos-x", fallback.x);
        float y = Mod::get()->getSavedValue<float>("button-pos-y", fallback.y);
        x = std::clamp(x, halfSize, winSize.width - halfSize);
        y = std::clamp(y, halfSize, winSize.height - halfSize);
        return {x, y};
    }

    inline void setCustomButtonPos(CCPoint pos) {
        Mod::get()->setSavedValue<float>("button-pos-x", pos.x);
        Mod::get()->setSavedValue<float>("button-pos-y", pos.y);
    }

    inline void resetUIToDefaults() {
        setAccentIndex(0); // Gray
        setOpacityPercent(82);
        setButtonScale(1.0f);
        setButtonCorner(Corner::TopRight);
        setFreeMoveButton(false);
        auto def = getCornerPosition(Corner::TopRight, 14.f, 10.f);
        setCustomButtonPos(def);
        Mod::get()->setSettingValue<bool>("show-in-main-menu", true);
        Mod::get()->setSettingValue<bool>("show-in-pause-menu", true);
        Mod::get()->setSettingValue<bool>("show-in-editor-pause", true);
        Mod::get()->setSettingValue<bool>("show-in-level-info", true);
        Mod::get()->setSettingValue<bool>("show-in-level-select", true);
        Mod::get()->setSettingValue<bool>("show-in-garage", true);
        Mod::get()->setSettingValue<bool>("show-in-level-browser", true);
        Mod::get()->setSettingValue<bool>("show-in-creator", true);
        Mod::get()->setSettingValue<bool>("show-in-edit-level", true);
    }
}
