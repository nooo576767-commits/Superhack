#include "ReplayEditorPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"

#include <algorithm>
#include <cstdlib>
#include <fmt/format.h>

namespace {
    constexpr int ROWS_PER_PAGE = 5;
}

ReplayEditorPopup* ReplayEditorPopup::create() {
    auto ret = new ReplayEditorPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ReplayEditorPopup::init() {
    if (!Popup::init(424.f, 268.f)) return false;

    if (m_bgSprite) m_bgSprite->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);
    this->setOpacity(120);

    auto accent = ModState::getAccentColor();
    auto alpha = ModState::getPanelAlpha();

    auto bg = CCLayerColor::create({30, 32, 36, alpha}, m_size.width, m_size.height);
    bg->setPosition({0.f, 0.f});
    m_mainLayer->addChild(bg, 0);

    auto header = CCLayerColor::create(
        {20, 22, 25, static_cast<GLubyte>(std::min(255, static_cast<int>(alpha) + 25))},
        m_size.width,
        28.f
    );
    header->setPosition({0.f, m_size.height - 28.f});
    m_mainLayer->addChild(header, 1);

    this->addBorder(m_mainLayer, 0.f, 0.f, m_size.width, m_size.height, accent, 160);

    auto hLine = CCLayerColor::create({accent.r, accent.g, accent.b, 95}, m_size.width, 1.f);
    hLine->setPosition({0.f, m_size.height - 28.f});
    m_mainLayer->addChild(hLine, 2);

    auto title = CCLabelBMFont::create("REPLAY INPUT EDITOR", "bigFont.fnt");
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
    auto xBtn = CCMenuItemSpriteExtra::create(xBox, this, menu_selector(ReplayEditorPopup::onCloseCustom));
    xBtn->setPosition({m_size.width - 14.f, m_size.height - 14.f});
    closeMenu->addChild(xBtn);

    m_tickInput = TextInput::create(108.f, "tick...");
    m_tickInput->setPosition({68.f, m_size.height - 50.f});
    m_tickInput->setScale(0.85f);
    m_tickInput->setString("0");
    m_mainLayer->addChild(m_tickInput, 4);

    m_contentNode = CCNode::create();
    m_contentNode->setContentSize(m_size);
    m_mainLayer->addChild(m_contentNode, 4);

    this->refreshList();
    return true;
}

void ReplayEditorPopup::addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha) {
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

void ReplayEditorPopup::addFlatBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, ccColor3B col, SEL_MenuHandler cb, int tag) {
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

void ReplayEditorPopup::refreshList() {
    m_contentNode->removeAllChildren();

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    auto accent = ModState::getAccentColor();
    float barY = m_size.height - 50.f;

    this->addFlatBtn(menu, 166.f, barY, 64.f, 22.f, m_newDown ? "HOLD" : "REL", m_newDown ? accent : ccColor3B{235, 95, 95}, menu_selector(ReplayEditorPopup::onToggleNewDown));
    this->addFlatBtn(menu, 228.f, barY, 46.f, 22.f, m_newPlayer1 ? "P1" : "P2", {150, 190, 255}, menu_selector(ReplayEditorPopup::onToggleNewPlayer));
    this->addFlatBtn(menu, 294.f, barY, 72.f, 22.f, "+ ADD", accent, menu_selector(ReplayEditorPopup::onAddAction));
    this->addFlatBtn(menu, 374.f, barY, 68.f, 22.f, "SORT", {180, 185, 195}, menu_selector(ReplayEditorPopup::onSortActions));

    auto div = CCLayerColor::create({120, 125, 132, 70}, m_size.width - 28.f, 1.f);
    div->setPosition({14.f, m_size.height - 68.f});
    m_contentNode->addChild(div);

    auto const& actions = ReplayBot::g_actions;
    int totalPages = std::max(1, (static_cast<int>(actions.size()) + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
    if (m_page >= totalPages) m_page = totalPages - 1;
    if (m_page < 0) m_page = 0;

    if (actions.empty()) {
        auto empty = CCLabelBMFont::create("No actions in current replay. Record or add one above.", "chatFont.fnt");
        empty->setScale(0.78f);
        empty->setColor({175, 180, 188});
        empty->setPosition({m_size.width / 2.f, 122.f});
        m_contentNode->addChild(empty);
    } else {
        int start = m_page * ROWS_PER_PAGE;
        int end = std::min(static_cast<int>(actions.size()), start + ROWS_PER_PAGE);

        for (int i = start; i < end; ++i) {
            int row = i - start;
            float y = 178.f - static_cast<float>(row) * 30.f;
            auto const& act = actions[i];

            auto rowBg = CCLayerColor::create({42, 45, 52, 145}, m_size.width - 28.f, 25.f);
            rowBg->setPosition({14.f, y - 12.5f});
            m_contentNode->addChild(rowBg);

            auto infoLbl = CCLabelBMFont::create(
                fmt::format("#{}  T:{}", i + 1, act.tick).c_str(),
                "chatFont.fnt"
            );
            infoLbl->setScale(0.74f);
            infoLbl->setAnchorPoint({0.f, 0.5f});
            infoLbl->setColor({235, 238, 244});
            infoLbl->setPosition({22.f, y});
            m_contentNode->addChild(infoLbl);

            this->addFlatBtn(menu, 166.f, y, 32.f, 19.f, "-1", {170, 175, 185}, menu_selector(ReplayEditorPopup::onRowTickMinus), i);
            this->addFlatBtn(menu, 202.f, y, 32.f, 19.f, "+1", {170, 175, 185}, menu_selector(ReplayEditorPopup::onRowTickPlus), i);
            this->addFlatBtn(menu, 258.f, y, 56.f, 19.f, act.down ? "HOLD" : "REL", act.down ? accent : ccColor3B{235, 95, 95}, menu_selector(ReplayEditorPopup::onRowToggleDown), i);
            this->addFlatBtn(menu, 314.f, y, 40.f, 19.f, act.player1 ? "P1" : "P2", {150, 190, 255}, menu_selector(ReplayEditorPopup::onRowTogglePlayer), i);
            this->addFlatBtn(menu, 370.f, y, 48.f, 19.f, "DEL", {235, 85, 85}, menu_selector(ReplayEditorPopup::onRowDelete), i);
        }
    }

    std::string status = m_feedback.empty()
        ? fmt::format("Page {}/{} • {} inputs", m_page + 1, totalPages, actions.size())
        : m_feedback;
    auto stLbl = CCLabelBMFont::create(status.c_str(), "chatFont.fnt");
    stLbl->setScale(0.72f);
    stLbl->setColor(accent);
    stLbl->setPosition({m_size.width / 2.f, 20.f});
    m_contentNode->addChild(stLbl);

    if (totalPages > 1) {
        this->addFlatBtn(menu, 48.f, 20.f, 56.f, 19.f, "< PREV", accent, menu_selector(ReplayEditorPopup::onPageDelta), -1);
        this->addFlatBtn(menu, m_size.width - 48.f, 20.f, 56.f, 19.f, "NEXT >", accent, menu_selector(ReplayEditorPopup::onPageDelta), 1);
    }
}

void ReplayEditorPopup::onCloseCustom(CCObject*) {
    this->onClose(nullptr);
}

void ReplayEditorPopup::onToggleNewDown(CCObject*) {
    m_newDown = !m_newDown;
    this->refreshList();
}

void ReplayEditorPopup::onToggleNewPlayer(CCObject*) {
    m_newPlayer1 = !m_newPlayer1;
    this->refreshList();
}

void ReplayEditorPopup::onAddAction(CCObject*) {
    std::string raw = m_tickInput ? m_tickInput->getString() : "0";
    uint64_t tick = static_cast<uint64_t>(std::max<long long>(0, std::atoll(raw.c_str())));
    ReplayBot::g_actions.push_back({tick, m_newDown, 1, m_newPlayer1});
    std::sort(ReplayBot::g_actions.begin(), ReplayBot::g_actions.end(), [](auto const& a, auto const& b) {
        return a.tick < b.tick;
    });
    ReplayBot::g_lastStatus = fmt::format("Edited ({} actions)", ReplayBot::g_actions.size());
    m_feedback = fmt::format("Added {} at T:{}", m_newDown ? "HOLD" : "REL", tick);
    this->refreshList();
}

void ReplayEditorPopup::onSortActions(CCObject*) {
    std::sort(ReplayBot::g_actions.begin(), ReplayBot::g_actions.end(), [](auto const& a, auto const& b) {
        return a.tick < b.tick;
    });
    m_feedback = "Sorted inputs by tick";
    this->refreshList();
}

void ReplayEditorPopup::onRowToggleDown(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(ReplayBot::g_actions.size())) {
        ReplayBot::g_actions[idx].down = !ReplayBot::g_actions[idx].down;
        m_feedback = fmt::format("Toggled #{}", idx + 1);
        this->refreshList();
    }
}

void ReplayEditorPopup::onRowTogglePlayer(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(ReplayBot::g_actions.size())) {
        ReplayBot::g_actions[idx].player1 = !ReplayBot::g_actions[idx].player1;
        m_feedback = fmt::format("Swapped player on #{}", idx + 1);
        this->refreshList();
    }
}

void ReplayEditorPopup::onRowTickMinus(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(ReplayBot::g_actions.size())) {
        if (ReplayBot::g_actions[idx].tick > 0) {
            ReplayBot::g_actions[idx].tick -= 1;
        }
        m_feedback.clear();
        this->refreshList();
    }
}

void ReplayEditorPopup::onRowTickPlus(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(ReplayBot::g_actions.size())) {
        ReplayBot::g_actions[idx].tick += 1;
        m_feedback.clear();
        this->refreshList();
    }
}

void ReplayEditorPopup::onRowDelete(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(ReplayBot::g_actions.size())) {
        ReplayBot::g_actions.erase(ReplayBot::g_actions.begin() + idx);
        ReplayBot::g_lastStatus = fmt::format("Edited ({} actions)", ReplayBot::g_actions.size());
        m_feedback = fmt::format("Deleted #{}", idx + 1);
        this->refreshList();
    }
}

void ReplayEditorPopup::onPageDelta(CCObject* sender) {
    m_page += sender->getTag();
    m_feedback.clear();
    this->refreshList();
}
