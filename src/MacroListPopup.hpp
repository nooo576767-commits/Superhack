#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

class MacroListPopup : public Popup {
protected:
    CCNode* m_contentNode = nullptr;
    TextInput* m_nameInput = nullptr;
    std::vector<std::string> m_pageNames;
    int m_page = 0;
    std::string m_feedback;

    bool init() override;
    void addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha);
    void addFlatBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, ccColor3B col, SEL_MenuHandler cb, int tag = 0);
    void refreshList();

    void onCloseCustom(CCObject*);
    void onSaveNamed(CCObject*);
    void onLoadRow(CCObject* sender);
    void onRenameRow(CCObject* sender);
    void onDeleteRow(CCObject* sender);
    void onPageDelta(CCObject* sender);

public:
    static MacroListPopup* create();
};
