#pragma once

#include <Geode/Geode.hpp>
#include <array>
#include <algorithm>
#include <cmath>
#include <fmt/format.h>
#include <string>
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

    enum class UIMode {
        Default = 0,
        PC = 1,
        Mobile = 2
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

    // UI Style (Default / PC UI / Mobile UI)
    inline UIMode getUIMode() {
        int val = Mod::get()->getSavedValue<int>("ui-mode", 0);
        if (val < 0 || val > 2) val = 0;
        return static_cast<UIMode>(val);
    }

    inline void setUIMode(UIMode mode) {
        Mod::get()->setSavedValue<int>("ui-mode", std::clamp(static_cast<int>(mode), 0, 2));
    }

    inline char const* getUIModeName(UIMode mode) {
        switch (mode) {
            case UIMode::PC:     return "PC UI";
            case UIMode::Mobile: return "Mobile UI";
            default:             return "Default";
        }
    }

    inline bool shouldUsePCUI() {
        auto mode = getUIMode();
        if (mode == UIMode::PC) return true;
        if (mode == UIMode::Mobile) return false;
#ifdef GEODE_IS_DESKTOP
        return true;
#else
        return false;
#endif
    }

    // Speedhack (0.01x to 10.0x)
    inline float getSpeedMultiplier() {
        float val = Mod::get()->getSavedValue<float>("speedhack-value", 1.0f);
        if (val < 0.01f || val > 10.0f) return 1.0f;
        return val;
    }

    inline void setSpeedMultiplier(float value) {
        Mod::get()->setSavedValue<float>("speedhack-value", std::clamp(value, 0.01f, 10.0f));
    }

    // Clickbot settings
    inline bool clickbot()           { return getBool("clickbot", false); }
    inline bool clickbotRelease()    { return getBool("clickbot-release", true); }
    inline bool clickbotReplayOnly() { return getBool("clickbot-replay-only", false); }

    inline float getClickbotVolume() {
        return std::clamp(Mod::get()->getSavedValue<float>("clickbot-volume", 0.85f), 0.1f, 2.0f);
    }
    inline void setClickbotVolume(float v) {
        Mod::get()->setSavedValue<float>("clickbot-volume", std::clamp(v, 0.1f, 2.0f));
    }

    inline float getClickbotPitchVar() {
        return std::clamp(Mod::get()->getSavedValue<float>("clickbot-pitch-var", 0.06f), 0.0f, 0.25f);
    }
    inline void setClickbotPitchVar(float v) {
        Mod::get()->setSavedValue<float>("clickbot-pitch-var", std::clamp(v, 0.0f, 0.25f));
    }

    inline std::string getClickbotPack() {
        return Mod::get()->getSavedValue<std::string>("clickbot-pack", "Default");
    }
    inline void setClickbotPack(std::string const& pack) {
        Mod::get()->setSavedValue<std::string>("clickbot-pack", pack);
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

    // v1.6.0 Player additions
    inline bool autoPractice()       { return getBool("auto-practice"); }
    inline bool condAutoRetry()      { return getBool("cond-auto-retry"); }
    inline bool pauseCountdown()     { return getBool("pause-countdown"); }
    inline bool startPosSwitcher()   { return getBool("startpos-switcher"); }
    inline bool coinsInPractice()    { return getBool("coins-in-practice"); }
    inline bool noReversePortal()    { return getBool("no-reverse-portal"); }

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
    inline bool labelGameTime()     { return getBool("label-game-time", false); }
    inline bool labelLevelID()      { return getBool("label-level-id", false); }
    inline bool labelObjCount()     { return getBool("label-obj-count", false); }
    inline bool labelGameMode()     { return getBool("label-game-mode", false); }
    inline bool labelSpeed()        { return getBool("label-speed", false); }

    // Editor hacks
    inline bool verifyHack()          { return getBool("verify-hack"); }
    inline bool copyHack()            { return getBool("copy-hack"); }
    inline bool sliderLimitBypass()   { return getBool("slider-limit-bypass"); }
    inline bool customObjectLimit()   { return getBool("custom-object-limit"); }
    inline bool freeScroll()          { return getBool("free-scroll"); }
    inline bool showTriggers()        { return getBool("show-triggers"); }
    inline bool forceObjectVis()      { return getBool("force-object-vis"); }
    inline bool hideEditorButtons()   { return getBool("hide-editor-buttons"); }
    inline bool editorWaveTrail()     { return getBool("editor-wave-trail"); }
    inline bool showObjectIDs()       { return getBool("show-object-ids"); }
    inline bool hideEditorGrid()      { return getBool("hide-editor-grid"); }

    inline float getEditorObjScale() {
        return std::clamp(Mod::get()->getSavedValue<float>("editor-obj-scale", 1.0f), 0.1f, 5.0f);
    }
    inline void setEditorObjScale(float v) {
        Mod::get()->setSavedValue<float>("editor-obj-scale", std::clamp(v, 0.1f, 5.0f));
    }

    inline int getEditorObjRotation() {
        return std::clamp(Mod::get()->getSavedValue<int>("editor-obj-rot", 0), -360, 360);
    }
    inline void setEditorObjRotation(int v) {
        Mod::get()->setSavedValue<int>("editor-obj-rot", std::clamp(v, -360, 360));
    }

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

    // v1.6.0 Visual additions
    inline bool noOrbPulse()        { return getBool("no-orb-pulse"); }
    inline bool noWaveTrail()       { return getBool("no-wave-trail"); }
    inline bool solidWaveTrail()    { return getBool("solid-wave-trail"); }
    inline bool noTransition()      { return getBool("no-transition"); }

    inline int getTrailOpacity() {
        return std::clamp(Mod::get()->getSavedValue<int>("trail-opacity", 100), 0, 100);
    }
    inline void setTrailOpacity(int v) {
        Mod::get()->setSavedValue<int>("trail-opacity", std::clamp(v, 0, 100));
    }

    inline float getWaveThickness() {
        return std::clamp(Mod::get()->getSavedValue<float>("wave-thickness", 1.0f), 0.1f, 3.0f);
    }
    inline void setWaveThickness(float value) {
        Mod::get()->setSavedValue<float>("wave-thickness", std::clamp(value, 0.1f, 3.0f));
    }

    // Custom RGB Hitbox colors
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
    inline bool unlockIcons()         { return getBool("unlock-icons"); }
    inline bool unlockColors()        { return getBool("unlock-colors"); }
    inline bool physicsDisplay()      { return getBool("physics-display"); }
    inline bool dualInspector()       { return getBool("dual-inspector", true); }
    inline bool cheatIndicator()      { return getBool("cheat-indicator", true); }
    inline bool separateDualIcons()   { return getBool("separate-dual-icons"); }
    inline bool customTrailColors()   { return getBool("custom-trail-colors"); }
    inline bool soggyIcon()           { return getBool("soggy-icon"); }

    inline float getIconEffectSpeed() {
        return std::clamp(Mod::get()->getSavedValue<float>("icon-fx-speed", 1.0f), 0.2f, 5.0f);
    }
    inline void setIconEffectSpeed(float v) {
        Mod::get()->setSavedValue<float>("icon-fx-speed", std::clamp(v, 0.2f, 5.0f));
    }

    inline int getDeathColorIndex() {
        int idx = Mod::get()->getSavedValue<int>("death-color-index", 0);
        if (idx < 0 || idx >= static_cast<int>(ACCENTS.size())) return 0;
        return idx;
    }
    inline void setDeathColorIndex(int idx) {
        Mod::get()->setSavedValue<int>("death-color-index", (idx % static_cast<int>(ACCENTS.size()) + static_cast<int>(ACCENTS.size())) % static_cast<int>(ACCENTS.size()));
    }
    inline ccColor3B getDeathEffectColor() {
        return ACCENTS[getDeathColorIndex()].color;
    }

    // Keybinds
    inline std::string getMenuKeybind() {
        return Mod::get()->getSavedValue<std::string>("menu-keybind", "Tab");
    }
    inline void setMenuKeybind(std::string const& k) {
        Mod::get()->setSavedValue<std::string>("menu-keybind", k);
    }

    // Cheat state helpers
    inline bool isAnyCheatActive() {
        bool speedCheat = speedhack() && std::abs(getSpeedMultiplier() - 1.0f) > 0.001f;
        bool replayCheat = static_cast<int>(ReplayBot::getMode()) == 2;
        return noclip() || speedCheat || replayCheat || physics21() || noStaticCamera() || instantMirror() || forceObjectVis() || noReversePortal() || coinsInPractice();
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
        Mod::get()->setSavedValue<int>("accent-index", std::clamp(index, 0, static_cast<int>(ACCENTS.size()) - 1));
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

    inline bool freeMoveButton() { return getBool("free-move-button", false); }
    inline void setFreeMoveButton(bool enabled) { setBool("free-move-button", enabled); }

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
        float x = std::clamp(Mod::get()->getSavedValue<float>("button-pos-x", fallback.x), halfSize, winSize.width - halfSize);
        float y = std::clamp(Mod::get()->getSavedValue<float>("button-pos-y", fallback.y), halfSize, winSize.height - halfSize);
        return {x, y};
    }
    inline void setCustomButtonPos(CCPoint pos) {
        Mod::get()->setSavedValue<float>("button-pos-x", pos.x);
        Mod::get()->setSavedValue<float>("button-pos-y", pos.y);
    }

    inline void resetUIToDefaults() {
        setUIMode(UIMode::Default);
        setAccentIndex(0);
        setOpacityPercent(82);
        setButtonScale(1.0f);
        setButtonCorner(Corner::TopRight);
        setFreeMoveButton(false);
        setCustomButtonPos(getCornerPosition(Corner::TopRight, 14.f, 10.f));
        Mod::get()->setSettingValue<bool>("show-in-main-menu", true);
        Mod::get()->setSettingValue<bool>("show-in-pause-menu", true);
        Mod::get()->setSettingValue<bool>("show-in-end-level", true);
        Mod::get()->setSettingValue<bool>("show-in-editor-pause", true);
        Mod::get()->setSettingValue<bool>("show-in-level-info", true);
        Mod::get()->setSettingValue<bool>("show-in-level-select", true);
        Mod::get()->setSettingValue<bool>("show-in-garage", true);
        Mod::get()->setSettingValue<bool>("show-in-level-browser", true);
        Mod::get()->setSettingValue<bool>("show-in-creator", true);
        Mod::get()->setSettingValue<bool>("show-in-edit-level", true);
    }

    inline void resetTab(int tabIdx) {
        if (tabIdx == 0) { // Player
            setBool("noclip", false); setBool("safe-mode", false); setBool("auto-safe-mode", true);
            setBool("speedhack", false); setBool("speedhack-audio", true); setSpeedMultiplier(1.0f);
            setBool("physics-21", false); setBool("instant-restart", false); setBool("confirm-restart", false);
            setBool("confirm-practice", false); setBool("no-new-best-popup", false); setBool("hide-pause-button", false);
            setBool("auto-ldm", false); setBool("auto-practice", false); setBool("cond-auto-retry", false);
            setBool("pause-countdown", false); setBool("startpos-switcher", false); setBool("coins-in-practice", false);
            setBool("no-reverse-portal", false); setBool("force-ghost", false); setBool("force-trail", false);
            setBool("no-ship-fire", false); setBool("no-robot-fire", false); setBool("no-dash-fire", false);
            setBool("no-spider-dash", false); setBool("no-static-camera", false); setBool("instant-mirror", false);
        } else if (tabIdx == 1) { // Replay / Clickbot
            setBool("clickbot", false); setBool("clickbot-release", true); setBool("clickbot-replay-only", false);
            setClickbotVolume(0.85f); setClickbotPitchVar(0.06f); setClickbotPack("Default");
        } else if (tabIdx == 2) { // Editor
            setBool("verify-hack", false); setBool("copy-hack", false); setBool("slider-limit-bypass", false);
            setBool("custom-object-limit", false); setBool("free-scroll", false); setBool("show-triggers", false);
            setBool("force-object-vis", false); setBool("hide-editor-buttons", false); setBool("editor-wave-trail", false);
            setBool("show-object-ids", false); setBool("hide-editor-grid", false);
            setEditorObjScale(1.0f); setEditorObjRotation(0);
        } else if (tabIdx == 3) { // Visual
            setBool("show-hitboxes", false); setBool("input-indicator", false); setBool("no-wave-pulse", false);
            setBool("no-circles", false); setBool("no-respawn-blink", false); setWaveThickness(1.0f);
            setBool("rgb-icons", false); setBool("icon-effects", false); setBool("transparent-bg", false);
            setBool("transparent-lists", false); setBool("no-glow", false); setBool("longer-trail", false);
            setBool("custom-death-effect", false); setBool("no-lightning", false);
            setBool("no-orb-pulse", false); setBool("no-wave-trail", false); setBool("solid-wave-trail", false);
            setBool("no-transition", false); setTrailOpacity(100);
        } else if (tabIdx == 4) { // Labels
            setBool("label-attempt", false); setBool("label-best-run", false); setBool("label-noclip-acc", false);
            setBool("label-noclip-deaths", false); setBool("label-fps", false); setBool("label-cps", false);
            setBool("label-tps", false); setBool("label-pct-acc", false); setBool("label-best-pct", false);
            setBool("label-session-timer", false); setBool("label-total-deaths", false); setBool("label-run-history", false);
            setBool("label-game-time", false); setBool("label-level-id", false); setBool("label-obj-count", false);
            setBool("label-game-mode", false); setBool("label-speed", false);
        } else if (tabIdx == 5) { // Icons
            setBool("unlock-icons", false); setBool("unlock-colors", false); setBool("physics-display", false);
            setBool("dual-inspector", true); setBool("cheat-indicator", true); setBool("no-particles", false);
            setBool("no-shake", false); setBool("no-death-effect", false); setBool("no-shaders", false);
            setBool("separate-dual-icons", false); setBool("custom-trail-colors", false); setBool("soggy-icon", false);
            setIconEffectSpeed(1.0f); setDeathColorIndex(0);
        } else {
            resetUIToDefaults();
        }
    }

    inline bool exportSettings() {
        auto path = Mod::get()->getSaveDir() / "superhack_settings.txt";
        auto text = fmt::format(
            "uiMode={}\naccent={}\nopacity={}\nbtnScale={:.2f}\nfreeMove={}\ncorner={}\nspeed={:.2f}\nwaveThick={:.2f}\ntrailOp={}\nfxSpeed={:.2f}\ndeathCol={}\nclickbot={}\nclickRel={}\nclickReplay={}\nclickVol={:.2f}\nclickPitch={:.2f}\nclickPack={}\n",
            static_cast<int>(getUIMode()), getAccentIndex(), getOpacityPercent(), getButtonScale(),
            freeMoveButton() ? 1 : 0, static_cast<int>(getButtonCorner()), getSpeedMultiplier(),
            getWaveThickness(), getTrailOpacity(), getIconEffectSpeed(), getDeathColorIndex(),
            clickbot() ? 1 : 0, clickbotRelease() ? 1 : 0, clickbotReplayOnly() ? 1 : 0,
            getClickbotVolume(), getClickbotPitchVar(), getClickbotPack()
        );
        return static_cast<bool>(utils::file::writeString(path, text));
    }

    inline bool importSettings() {
        auto path = Mod::get()->getSaveDir() / "superhack_settings.txt";
        auto res = utils::file::readString(path);
        if (!res) return false;
        auto s = res.unwrap();
        auto readVal = [&](std::string const& key) -> std::string {
            auto pos = s.find(key + "=");
            if (pos == std::string::npos) return "";
            auto start = pos + key.size() + 1;
            auto end = s.find('\n', start);
            return s.substr(start, end == std::string::npos ? std::string::npos : end - start);
        };
        if (auto v = readVal("uiMode"); !v.empty()) setUIMode(static_cast<UIMode>(std::atoi(v.c_str())));
        if (auto v = readVal("accent"); !v.empty()) setAccentIndex(std::atoi(v.c_str()));
        if (auto v = readVal("opacity"); !v.empty()) setOpacityPercent(std::atoi(v.c_str()));
        if (auto v = readVal("btnScale"); !v.empty()) setButtonScale(static_cast<float>(std::atof(v.c_str())));
        if (auto v = readVal("freeMove"); !v.empty()) setFreeMoveButton(std::atoi(v.c_str()) != 0);
        if (auto v = readVal("corner"); !v.empty()) setButtonCorner(static_cast<Corner>(std::atoi(v.c_str())));
        if (auto v = readVal("speed"); !v.empty()) setSpeedMultiplier(static_cast<float>(std::atof(v.c_str())));
        if (auto v = readVal("waveThick"); !v.empty()) setWaveThickness(static_cast<float>(std::atof(v.c_str())));
        if (auto v = readVal("trailOp"); !v.empty()) setTrailOpacity(std::atoi(v.c_str()));
        if (auto v = readVal("fxSpeed"); !v.empty()) setIconEffectSpeed(static_cast<float>(std::atof(v.c_str())));
        if (auto v = readVal("deathCol"); !v.empty()) setDeathColorIndex(std::atoi(v.c_str()));
        if (auto v = readVal("clickbot"); !v.empty()) setBool("clickbot", std::atoi(v.c_str()) != 0);
        if (auto v = readVal("clickRel"); !v.empty()) setBool("clickbot-release", std::atoi(v.c_str()) != 0);
        if (auto v = readVal("clickReplay"); !v.empty()) setBool("clickbot-replay-only", std::atoi(v.c_str()) != 0);
        if (auto v = readVal("clickVol"); !v.empty()) setClickbotVolume(static_cast<float>(std::atof(v.c_str())));
        if (auto v = readVal("clickPitch"); !v.empty()) setClickbotPitchVar(static_cast<float>(std::atof(v.c_str())));
        if (auto v = readVal("clickPack"); !v.empty()) setClickbotPack(v);
        return true;
    }
}
