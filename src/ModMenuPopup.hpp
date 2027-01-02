#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

void refreshCornerButtons();

class ModMenuPopup : public Popup {
protected:
    enum class Tab {
        Player,
        Replay,
        Editor,
        Visual,
        Labels,
        Icons,
        Settings
    };

    Tab m_currentTab = Tab::Player;
    int m_tabPage = 0;
    bool m_uiDropdownOpen = false;
    bool m_clickPackDropdownOpen = false;
    std::vector<std::string> m_clickPackOptions;

    CCLayerColor* m_bgPanel = nullptr;
    CCLayerColor* m_headerBar = nullptr;
    CCNode* m_borderNode = nullptr;
    CCNode* m_tabBarNode = nullptr;
    CCNode* m_contentNode = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    TextInput* m_speedInput = nullptr;
    TextInput* m_searchInput = nullptr;
    CCLabelBMFont* m_replayStatusLabel = nullptr;

    bool init() override;
    void rebuildFrame();
    void rebuildTabs();
    void buildTabContent();
    void switchTab(Tab tab, int page = 0);
    void addPager(CCMenu* menu, int totalPages);
    int getPageCountForCurrentTab() const;

    void addHairlineBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B color, GLubyte alpha);
    void addSharpToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb, bool isCheat = false, int tag = 0);
    void addSharpButton(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb, int tag = 0, bool isCheat = false);

    // Navigation & close
    void onTabSelect(CCObject* sender);
    void onChangePage(CCObject* sender);
    void onCloseCustom(CCObject* sender);

    // Player tab
    void onToggleNoclip(CCObject* sender);
    void onOpenNoclipSettings(CCObject* sender);
    void onToggleSafeMode(CCObject* sender);
    void onToggleAutoSafeMode(CCObject* sender);
    void onToggleSpeedhack(CCObject* sender);
    void onToggleSpeedhackAudio(CCObject* sender);
    void onTogglePhysics21(CCObject* sender);
    void onStepSpeed(CCObject* sender);
    void onApplyTypedSpeed(CCObject* sender);
    void onSetSpeedPreset(CCObject* sender);
    void onTogglePlayerFlag(CCObject* sender);

    // Replay tab (Page 1: ReplayBot, Page 2: Clickbot)
    void onSetReplayMode(CCObject* sender);
    void onToggleCheckpointSync(CCObject* sender);
    void onReplaySave(CCObject* sender);
    void onReplayLoad(CCObject* sender);
    void onOpenMacroManager(CCObject* sender);
    void onOpenReplayEditor(CCObject* sender);
    void onReplayClear(CCObject* sender);
    void onToggleClickbotFlag(CCObject* sender);
    void onChangeClickbotVolume(CCObject* sender);
    void onChangeClickbotPitch(CCObject* sender);
    void onReloadClickbotPacks(CCObject* sender);
    void onToggleClickPackDropdown(CCObject* sender);
    void onSelectClickPack(CCObject* sender);

    // Editor tab
    void onToggleEditorFlag(CCObject* sender);
    void onResetEditorPercent(CCObject* sender);
    void onChangeEditorScale(CCObject* sender);
    void onChangeEditorRot(CCObject* sender);
    void onCopyObjectID(CCObject* sender);

    // Visual tab
    void onToggleHitboxes(CCObject* sender);
    void onOpenHitboxSettings(CCObject* sender);
    void onToggleVisualFlag(CCObject* sender);
    void onChangeWaveThickness(CCObject* sender);
    void onChangeTrailOpacity(CCObject* sender);

    // Labels tab
    void onToggleLabelFlag(CCObject* sender);

    // Icons & QOL tab
    void onToggleIconFlag(CCObject* sender);
    void onChangeIconFXSpeed(CCObject* sender);
    void onCycleDeathColor(CCObject* sender);

    // Settings tab
    void onSelectAccent(CCObject* sender);
    void onChangeOpacity(CCObject* sender);
    void onChangeBtnScale(CCObject* sender);
    void onToggleFreeMove(CCObject* sender);
    void onSelectCorner(CCObject* sender);
    void onToggleMenuVis(CCObject* sender);
    void onResetDefaults(CCObject* sender);
    void onRunFeatureSearch(CCObject* sender);
    void onCycleKeybind(CCObject* sender);
    void onToggleUIDropdown(CCObject* sender);
    void onSelectUIMode(CCObject* sender);
    void onExportSettings(CCObject* sender);
    void onImportSettings(CCObject* sender);
    void onResetCurrentTab(CCObject* sender);

public:
    static ModMenuPopup* create();
};
