#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class HitboxSettingsPopup : public Popup, public cocos2d::extension::ColorPickerDelegate {
protected:
    enum class Target {
        Hazard = 0,
        Solid = 1,
        Player = 2
    };

    Target m_target = Target::Hazard;
    CCNode* m_contentNode = nullptr;
    cocos2d::extension::CCControlColourPicker* m_picker = nullptr;
    CCLayerColor* m_previewSwatch = nullptr;
    CCLabelBMFont* m_hexLabel = nullptr;

    bool init() override;
    void addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha);
    void addToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb);
    void addTargetBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, int tag);
    void rebuild();

    ccColor3B getCurrentTargetColor() const;
    char const* getCurrentTargetKey() const;
    void updateColorReadout(ccColor3B col);

    void onCloseCustom(CCObject*);
    void onToggleFill(CCObject*);
    void onToggleOnDeath(CCObject*);
    void onToggleTrail(CCObject*);
    void onSelectTarget(CCObject* sender);

public:
    static HitboxSettingsPopup* create();
    void colorValueChanged(ccColor3B color) override;
};
