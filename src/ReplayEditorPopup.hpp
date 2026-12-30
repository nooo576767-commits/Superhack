#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>

using namespace geode::prelude;

class ReplayEditorPopup : public Popup {
protected:
    CCNode* m_contentNode = nullptr;
    TextInput* m_tickInput = nullptr;
    bool m_newDown = true;
    bool m_newPlayer1 = true;
    int m_page = 0;
    std::string m_feedback;

    bool init() override;
    void addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha);
    void addFlatBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, ccColor3B col, SEL_MenuHandler cb, int tag = 0);
    void refreshList();

    void onCloseCustom(CCObject*);
    void onToggleNewDown(CCObject*);
    void onToggleNewPlayer(CCObject*);
    void onAddAction(CCObject*);
    void onSortActions(CCObject*);
    void onRowToggleDown(CCObject* sender);
    void onRowTogglePlayer(CCObject* sender);
    void onRowTickMinus(CCObject* sender);
    void onRowTickPlus(CCObject* sender);
    void onRowDelete(CCObject* sender);
    void onPageDelta(CCObject* sender);

public:
    static ReplayEditorPopup* create();
};
