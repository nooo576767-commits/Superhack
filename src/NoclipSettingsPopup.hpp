#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

class NoclipSettingsPopup : public Popup {
protected:
    CCNode* m_contentNode = nullptr;
    TextInput* m_accLimitInput = nullptr;
    TextInput* m_deathLimitInput = nullptr;

    bool init() override;
    void addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha);
    void addToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb);
    void addFlatBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb);
    void rebuild();

    void onCloseCustom(CCObject*);
    void onToggleTint(CCObject*);
    void onToggleAcc(CCObject*);
    void onToggleDeaths(CCObject*);
    void onToggleAccLimit(CCObject*);
    void onApplyAccLimit(CCObject*);
    void onToggleDeathLimit(CCObject*);
    void onApplyDeathLimit(CCObject*);

public:
    static NoclipSettingsPopup* create();
};
