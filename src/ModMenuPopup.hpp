#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class ModMenuPopup : public Popup {
protected:
    enum class Tab {
        Player,
        VisualsAndUI
    };

    Tab m_currentTab = Tab::Player;
    CCNode* m_contentNode = nullptr;
    CCMenuItemSpriteExtra* m_playerTabBtn = nullptr;
    CCMenuItemSpriteExtra* m_uiTabBtn = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() override;
    void switchTab(Tab tab);
    void rebuildTabContent();

    void onTabPlayer(CCObject* sender);
    void onTabUI(CCObject* sender);

    void onToggleNoclip(CCObject* sender);
    void onToggleSafeMode(CCObject* sender);
    void onToggleSpeedhack(CCObject* sender);
    void onToggleSpeedhackAudio(CCObject* sender);
    void onSetSpeedPreset(CCObject* sender);

    void onToggleUnlockIcons(CCObject* sender);
    void onToggleUnlockColors(CCObject* sender);

    void onToggleMainMenuBtn(CCObject* sender);
    void onTogglePauseMenuBtn(CCObject* sender);
    void onToggleEditorPauseBtn(CCObject* sender);
    void onToggleLevelInfoBtn(CCObject* sender);

    void addToggleRow(
        CCMenu* menu,
        float x,
        float y,
        char const* label,
        bool initialState,
        SEL_MenuHandler callback
    );

public:
    static ModMenuPopup* create();
};
