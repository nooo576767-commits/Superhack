#include "MacroListPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"

#include <algorithm>
#include <fmt/format.h>

namespace {
    constexpr int ROWS_PER_PAGE = 5;
}

MacroListPopup* MacroListPopup::create() {
    auto ret = new MacroListPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MacroListPopup::init() {
    if (!Popup::init(424.f, 264.f)) return false;

    if (m_bgSprite) m_bgSprite->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);
    this->setOpacity(120);

    auto accent = ModState::getAccentColor();
    auto alpha = ModState::getPanelAlpha();

    auto bg = CCLayerColor::create({30, 32, 36, alpha}, m_size.width, m_size.height);
    bg->setPosition({0.f, 0.f});
    m_mainLayer->addChild(bg, 0);

    auto header = CCLayerColor::create({20, 22, 25, static_cast<GLubyte>(std::min(255, static_cast<int>(alpha) + 25))}, m_size.width, 28.f);
    header->setPosition({0.f, m_size.height - 28.f});
    m_mainLayer->addChild(header, 1);

    this->addBorder(m_mainLayer, 0.f, 0.f, m_size.width, m_size.height, accent, 160);

    auto hLine = CCLayerColor::create({accent.r, accent.g, accent.b, 95}, m_size.width, 1.f);
    hLine->setPosition({0.f, m_size.height - 28.f});
    m_mainLayer->addChild(hLine, 2);

    auto title = CCLabelBMFont::create("SAVED REPLAYS (.shreplay)", "bigFont.fnt");
    title->setScale(0.36f);
    title->setAnchorPoint({0.f, 0.5f});
    title->setColor({235, 238, 242});
    title->setPosition({12.f, m_size.height - 14.f});
    m_mainLayer->addChild(title, 3);

    auto closeMenu = CCMenu::create();
    closeMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(closeMenu, 4);

    auto xBox = CCLayerColor::create({60, 62, 68, 130}, 28.f, 28.f);
    xBox->ignoreAnchorPointForPosition(false);
    xBox->setAnchorPoint({0.5f, 0.5f});
    auto xLbl = CCLabelBMFont::create("X", "bigFont.fnt");
    xLbl->setScale(0.38f);
    xLbl->setPosition({14.f, 14.f});
    xBox->addChild(xLbl);
    auto xBtn = CCMenuItemSpriteExtra::create(xBox, this, menu_selector(MacroListPopup::onCloseCustom));
    xBtn->setPosition({m_size.width - 14.f, m_size.height - 14.f});
    closeMenu->addChild(xBtn);

    m_nameInput = TextInput::create(286.f, "Level_(Levelname)");
    m_nameInput->setPosition({154.f, m_size.height - 50.f});
    m_nameInput->setScale(0.84f);
    m_nameInput->setString(ReplayBot::getDefaultMacroName());
    m_mainLayer->addChild(m_nameInput, 4);

    auto saveMenu = CCMenu::create();
    saveMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(saveMenu, 4);
    this->addFlatBtn(saveMenu, 360.f, m_size.height - 50.f, 92.f, 24.f, "SAVE AS", accent, menu_selector(MacroListPopup::onSaveNamed));

    auto tip = CCLabelBMFont::create("Tip: Type a name above, then tap SAVE AS or REN on any replay.", "chatFont.fnt");
    tip->setScale(0.60f);
    tip->setColor({170, 175, 184});
    tip->setPosition({m_size.width / 2.f, m_size.height - 72.f});
    m_mainLayer->addChild(tip, 4);

    m_contentNode = CCNode::create();
    m_contentNode->setContentSize(m_size);
    m_mainLayer->addChild(m_contentNode, 4);

    this->refreshList();
    return true;
}

void MacroListPopup::addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha) {
    constexpr float t = 1.f;
    auto top = CCLayerColor::create({col.r, col.g, col.b, alpha}, w, t);
    top->setPosition({x, y + h - t});
    parent->addChild(top, 3);
    auto bot = CCLayerColor::create({col.r, col.g, col.b, alpha}, w, t);
    bot->setPosition({x, y});
    parent->addChild(bot, 3);
    auto left = CCLayerColor::create({col.r, col.g, col.b, alpha}, t, h);
    left->setPosition({x, y});
    parent->addChild(left, 3);
    auto right = CCLayerColor::create({col.r, col.g, col.b, alpha}, t, h);
    right->setPosition({x + w - t, y});
    parent->addChild(right, 3);
}

void MacroListPopup::addFlatBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, ccColor3B col, SEL_MenuHandler cb, int tag) {
    auto bg = CCLayerColor::create({50, 53, 60, 190}, w, h);
    bg->ignoreAnchorPointForPosition(false);
    bg->setAnchorPoint({0.5f, 0.5f});
    this->addBorder(bg, 0.f, 0.f, w, h, col, 200);

    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.26f);
    lbl->setColor({240, 242, 245});
    lbl->setPosition({w / 2.f, h / 2.f});
    bg->addChild(lbl);

    auto btn = CCMenuItemSpriteExtra::create(bg, this, cb);
    btn->setTag(tag);
    btn->setPosition({x, y});
    menu->addChild(btn);
}

void MacroListPopup::refreshList() {
    m_contentNode->removeAllChildren();
    m_pageNames.clear();

    auto macros = ReplayBot::listMacros();
    int totalPages = std::max(1, (static_cast<int>(macros.size()) + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
    if (m_page >= totalPages) m_page = totalPages - 1;
    if (m_page < 0) m_page = 0;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    auto accent = ModState::getAccentColor();

    if (macros.empty()) {
        auto empty = CCLabelBMFont::create("No saved .shreplay files yet.", "chatFont.fnt");
        empty->setScale(0.85f);
        empty->setColor({175, 180, 188});
        empty->setPosition({m_size.width / 2.f, 118.f});
        m_contentNode->addChild(empty);
    } else {
        int start = m_page * ROWS_PER_PAGE;
        int end = std::min(static_cast<int>(macros.size()), start + ROWS_PER_PAGE);

        for (int i = start; i < end; ++i) {
            int row = i - start;
            float y = 166.f - static_cast<float>(row) * 28.f;
            auto const& info = macros[i];
            m_pageNames.push_back(info.name);

            auto rowBg = CCLayerColor::create({42, 45, 52, 140}, m_size.width - 28.f, 24.f);
            rowBg->setPosition({14.f, y - 12.f});
            m_contentNode->addChild(rowBg);

            std::string displayName = info.name;
            if (displayName.size() > 22) {
                displayName = displayName.substr(0, 19) + "...";
            }
            auto nameLbl = CCLabelBMFont::create(
                fmt::format("{}.shreplay ({}a)", displayName, info.actionCount).c_str(),
                "chatFont.fnt"
            );
            nameLbl->setScale(0.64f);
            nameLbl->setAnchorPoint({0.f, 0.5f});
            nameLbl->setColor({230, 234, 240});
            nameLbl->setPosition({22.f, y});
            m_contentNode->addChild(nameLbl);

            this->addFlatBtn(menu, 286.f, y, 48.f, 19.f, "LOAD", accent, menu_selector(MacroListPopup::onLoadRow), row);
            this->addFlatBtn(menu, 336.f, y, 44.f, 19.f, "REN",  {120, 195, 255}, menu_selector(MacroListPopup::onRenameRow), row);
            this->addFlatBtn(menu, 384.f, y, 44.f, 19.f, "DEL",  {235, 85, 85}, menu_selector(MacroListPopup::onDeleteRow), row);
        }
    }

    std::string status = m_feedback.empty()
        ? fmt::format("Page {}/{} • {} saved", m_page + 1, totalPages, macros.size())
        : m_feedback;
    auto stLbl = CCLabelBMFont::create(status.c_str(), "chatFont.fnt");
    stLbl->setScale(0.70f);
    stLbl->setColor(accent);
    stLbl->setPosition({m_size.width / 2.f, 20.f});
    m_contentNode->addChild(stLbl);

    if (totalPages > 1) {
        this->addFlatBtn(menu, 48.f, 20.f, 56.f, 19.f, "< PREV", accent, menu_selector(MacroListPopup::onPageDelta), -1);
        this->addFlatBtn(menu, m_size.width - 48.f, 20.f, 56.f, 19.f, "NEXT >", accent, menu_selector(MacroListPopup::onPageDelta), 1);
    }
}

void MacroListPopup::onCloseCustom(CCObject*) {
    this->onClose(nullptr);
}

void MacroListPopup::onSaveNamed(CCObject*) {
    std::string name = m_nameInput ? m_nameInput->getString() : "";
    bool ok = ReplayBot::saveNamed(name);
    m_feedback = ok ? ReplayBot::getStatusText() : "Save failed";
    this->refreshList();
}

void MacroListPopup::onLoadRow(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(m_pageNames.size())) {
        ReplayBot::loadNamed(m_pageNames[idx]);
        m_feedback = ReplayBot::getStatusText();
        this->refreshList();
    }
}

void MacroListPopup::onRenameRow(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(m_pageNames.size())) {
        std::string newName = m_nameInput ? m_nameInput->getString() : "";
        ReplayBot::renameNamed(m_pageNames[idx], newName);
        m_feedback = ReplayBot::getStatusText();
        this->refreshList();
    }
}

void MacroListPopup::onDeleteRow(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(m_pageNames.size())) {
        ReplayBot::deleteNamed(m_pageNames[idx]);
        m_feedback = ReplayBot::getStatusText();
        this->refreshList();
    }
}

void MacroListPopup::onPageDelta(CCObject* sender) {
    m_page += sender->getTag();
    m_feedback.clear();
    this->refreshList();
}
