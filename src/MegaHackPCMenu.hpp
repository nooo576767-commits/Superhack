#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

void refreshCornerButtons();

class MegaHackPCMenu : public Popup {
protected:
    CCNode* m_overlayRoot = nullptr;
    std::vector<std::string> m_toggleKeys;

    bool init() override;
    void rebuildUI();
    void addHairlineBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B color, GLubyte alpha);
    CCNode* createCard(float x, float y, float w, float h, char const* title);
    void addToggleRow(CCNode* card, CCMenu* menu, float cardW, float y, char const* label, std::string const& key, bool isCheat = false, bool defaultVal = false);
    void addMiniButton(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb, int tag = 0);

    void onToggleKey(CCObject* sender);
    void onSwitchToTabUI(CCObject* sender);
    void onCloseCustom(CCObject* sender);
    void onOpenNoclipSettings(CCObject* sender);
    void onOpenHitboxSettings(CCObject* sender);
    void onReplayAction(CCObject* sender);
    void onStepSpeed(CCObject* sender);
    void onResetAll(CCObject* sender);

public:
    static MegaHackPCMenu* create();
};
