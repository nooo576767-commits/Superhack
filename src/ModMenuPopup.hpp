#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

// Implemented in main.cpp to update active corner buttons immediately.
void refreshCornerButtons();

class ModMenuPopup : public Popup {
protected:
    enum class Tab {
        Player,
        Replay,
        Editor,
        Visual,
        Icons,
        Settings
    };

    Tab m_currentTab = Tab::Player;
    CCLayerColor* m_bgPanel = nullptr;
    CCLayerColor* m_headerBar = nullptr;
    CCNode* m_borderNode = nullptr;
    CCNode* m_tabBarNode = nullptr;
    CCNode* m_contentNode = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    TextInput* m_speedInput = nullptr;
    CCLabelBMFont* m_replayStatusLabel = nullptr;

    bool init() override;
    void rebuildFrame();
    void rebuildTabs();
    void buildTabContent();
    void switchTab(Tab tab);

    void addHairlineBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B color, GLubyte alpha);
    void addSharpToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb, bool isCheat = false, int tag = 0);
    void addSharpButton(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb, int tag = 0, bool isCheat = false);

    // Navigation & close
    void onTabSelect(CCObject* sender);
    void onCloseCustom(CCObject* sender);

    // Player tab
    void onToggleNoclip(CCObject* sender);
    void onToggleSafeMode(CCObject* sender);
    void onToggleAutoSafeMode(CCObject* sender);
    void onToggleSpeedhack(CCObject* sender);
    void onToggleSpeedhackAudio(CCObject* sender);
    void onToggleNoclipAcc(CCObject* sender);
    void onToggleNoclipDeaths(CCObject* sender);
    void onToggleNoclipTint(CCObject* sender);
    void onStepSpeed(CCObject* sender);
    void onApplyTypedSpeed(CCObject* sender);
    void onSetSpeedPreset(CCObject* sender);

    // Replay tab
    void onSetReplayMode(CCObject* sender);
    void onToggleCheckpointSync(CCObject* sender);
    void onReplaySave(CCObject* sender);
    void onReplayLoad(CCObject* sender);
    void onOpenMacroManager(CCObject* sender);
    void onOpenReplayEditor(CCObject* sender);
    void onReplayClear(CCObject* sender);

    // Editor tab
    void onToggleVerifyHack(CCObject* sender);
    void onToggleCopyHack(CCObject* sender);

    // Visual tab
    void onToggleHitboxes(CCObject* sender);
    void onToggleHitboxFill(CCObject* sender);
    void onToggleHitboxOnDeath(CCObject* sender);
    void onToggleHitboxTrail(CCObject* sender);
    void onToggleInputIndicator(CCObject* sender);
    void onToggleNoWavePulse(CCObject* sender);
    void onToggleNoCircles(CCObject* sender);
    void onToggleNoRespawnBlink(CCObject* sender);
    void onChangeWaveThickness(CCObject* sender);
    void onSelectHazardColor(CCObject* sender);
    void onSelectSolidColor(CCObject* sender);
    void onSelectPlayerColor(CCObject* sender);

    // Icons & QOL tab
    void onToggleUnlockIcons(CCObject* sender);
    void onToggleUnlockColors(CCObject* sender);
    void onTogglePhysicsDisplay(CCObject* sender);
    void onToggleDualInspector(CCObject* sender);
    void onToggleCheatIndicator(CCObject* sender);
    void onToggleNoParticles(CCObject* sender);
    void onToggleNoShake(CCObject* sender);
    void onToggleNoDeathEffect(CCObject* sender);
    void onToggleInstantRestart(CCObject* sender);

    // Settings tab
    void onSelectAccent(CCObject* sender);
    void onChangeOpacity(CCObject* sender);
    void onChangeBtnScale(CCObject* sender);
    void onToggleFreeMove(CCObject* sender);
    void onSelectCorner(CCObject* sender);
    void onToggleMenuVis(CCObject* sender);
    void onResetDefaults(CCObject* sender);

public:
    static ModMenuPopup* create();
};
