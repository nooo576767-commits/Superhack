#include "NoclipSettingsPopup.hpp"
#include "ModState.hpp"

#include <algorithm>
#include <cstdlib>
#include <fmt/format.h>

NoclipSettingsPopup* NoclipSettingsPopup::create() {
    auto ret = new NoclipSettingsPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool NoclipSettingsPopup::init() {
    if (!Popup::init(360.f, 224.f)) return false;

    if (m_bgSprite) m_bgSprite->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);
    this->setOpacity(125);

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

    this->addBorder(m_mainLayer, 0.f, 0.f, m_size.width, m_size.height, accent, 165);

    auto hLine = CCLayerColor::create({accent.r, accent.g, accent.b, 95}, m_size.width, 1.f);
    hLine->setPosition({0.f, m_size.height - 28.f});
    m_mainLayer->addChild(hLine, 2);

    auto title = CCLabelBMFont::create("NOCLIP SETTINGS", "bigFont.fnt");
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
    auto xBtn = CCMenuItemSpriteExtra::create(xBox, this, menu_selector(NoclipSettingsPopup::onCloseCustom));
    xBtn->setPosition({m_size.width - 14.f, m_size.height - 14.f});
    closeMenu->addChild(xBtn);

    m_contentNode = CCNode::create();
    m_contentNode->setContentSize(m_size);
    m_mainLayer->addChild(m_contentNode, 4);

    this->rebuild();
    return true;
}

void NoclipSettingsPopup::addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha) {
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

void NoclipSettingsPopup::addToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb) {
    auto accent = ModState::getAccentColor();
    constexpr float boxSize = 15.f;

    auto box = CCLayerColor::create({20, 22, 25, 210}, boxSize, boxSize);
    box->ignoreAnchorPointForPosition(false);
    box->setAnchorPoint({0.5f, 0.5f});
    this->addBorder(box, 0.f, 0.f, boxSize, boxSize, value ? accent : ccColor3B{120, 125, 132}, value ? 235 : 140);

    if (value) {
        auto fill = CCLayerColor::create({accent.r, accent.g, accent.b, 235}, boxSize - 6.f, boxSize - 6.f);
        fill->setPosition({3.f, 3.f});
        box->addChild(fill);
    }

    auto item = CCMenuItemSpriteExtra::create(box, this, cb);
    item->setPosition({x, y});
    menu->addChild(item);

    auto text = CCLabelBMFont::create(label, "bigFont.fnt");
    text->setScale(0.30f);
    text->setAnchorPoint({0.f, 0.5f});
    text->setColor(value ? ccColor3B{240, 242, 245} : ccColor3B{185, 190, 198});
    text->setPosition({x + 14.f, y});
    m_contentNode->addChild(text);
}

void NoclipSettingsPopup::addFlatBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb) {
    auto accent = ModState::getAccentColor();
    auto bg = CCLayerColor::create(
        active ? ccColor4B{accent.r, accent.g, accent.b, 95} : ccColor4B{52, 55, 62, 175},
        w,
        h
    );
    bg->ignoreAnchorPointForPosition(false);
    bg->setAnchorPoint({0.5f, 0.5f});
    this->addBorder(bg, 0.f, 0.f, w, h, active ? accent : ccColor3B{130, 135, 142}, active ? 240 : 120);

    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.26f);
    lbl->setColor({245, 247, 250});
    lbl->setPosition({w / 2.f, h / 2.f});
    bg->addChild(lbl);

    auto btn = CCMenuItemSpriteExtra::create(bg, this, cb);
    btn->setPosition({x, y});
    menu->addChild(btn);
}

void NoclipSettingsPopup::rebuild() {
    m_contentNode->removeAllChildren();
    m_accLimitInput = nullptr;
    m_deathLimitInput = nullptr;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    this->addToggle(menu, 28.f,  166.f, "Noclip Tint",     ModState::noclipDeathTint(), menu_selector(NoclipSettingsPopup::onToggleTint));
    this->addToggle(menu, 188.f, 166.f, "Noclip Accuracy", ModState::noclipAccuracy(),  menu_selector(NoclipSettingsPopup::onToggleAcc));
    this->addToggle(menu, 28.f,  138.f, "Noclip Deaths",   ModState::noclipDeaths(),    menu_selector(NoclipSettingsPopup::onToggleDeaths));

    auto div = CCLayerColor::create({140, 145, 152, 65}, m_size.width - 36.f, 1.f);
    div->setPosition({18.f, 114.f});
    m_contentNode->addChild(div);

    // Accuracy kill threshold
    this->addToggle(menu, 28.f, 88.f, "Kill < Acc %", ModState::noclipAccLimitEnabled(), menu_selector(NoclipSettingsPopup::onToggleAccLimit));
    m_accLimitInput = TextInput::create(78.f, "80.0");
    m_accLimitInput->setScale(0.76f);
    m_accLimitInput->setPosition({228.f, 88.f});
    m_accLimitInput->setString(fmt::format("{:.1f}", ModState::getNoclipAccLimit()));
    m_contentNode->addChild(m_accLimitInput, 5);
    this->addFlatBtn(menu, 310.f, 88.f, 58.f, 22.f, "APPLY", true, menu_selector(NoclipSettingsPopup::onApplyAccLimit));

    // Death count kill threshold
    this->addToggle(menu, 28.f, 52.f, "Kill >= Deaths", ModState::noclipDeathLimitEnabled(), menu_selector(NoclipSettingsPopup::onToggleDeathLimit));
    m_deathLimitInput = TextInput::create(78.f, "3");
    m_deathLimitInput->setScale(0.76f);
    m_deathLimitInput->setPosition({228.f, 52.f});
    m_deathLimitInput->setString(fmt::format("{}", ModState::getNoclipDeathLimit()));
    m_contentNode->addChild(m_deathLimitInput, 5);
    this->addFlatBtn(menu, 310.f, 52.f, 58.f, 22.f, "APPLY", true, menu_selector(NoclipSettingsPopup::onApplyDeathLimit));

    auto hint = CCLabelBMFont::create("When a limit is reached, noclip kills you.", "chatFont.fnt");
    hint->setScale(0.68f);
    hint->setColor({170, 175, 182});
    hint->setPosition({m_size.width / 2.f, 20.f});
    m_contentNode->addChild(hint);
}

void NoclipSettingsPopup::onCloseCustom(CCObject*)     { this->onClose(nullptr); }
void NoclipSettingsPopup::onToggleTint(CCObject*)      { ModState::setBool("noclip-death-tint", !ModState::noclipDeathTint()); this->rebuild(); }
void NoclipSettingsPopup::onToggleAcc(CCObject*)       { ModState::setBool("noclip-accuracy", !ModState::noclipAccuracy()); this->rebuild(); }
void NoclipSettingsPopup::onToggleDeaths(CCObject*)    { ModState::setBool("noclip-deaths", !ModState::noclipDeaths()); this->rebuild(); }
void NoclipSettingsPopup::onToggleAccLimit(CCObject*)  { ModState::setNoclipAccLimitEnabled(!ModState::noclipAccLimitEnabled()); this->rebuild(); }
void NoclipSettingsPopup::onToggleDeathLimit(CCObject*){ ModState::setNoclipDeathLimitEnabled(!ModState::noclipDeathLimitEnabled()); this->rebuild(); }

void NoclipSettingsPopup::onApplyAccLimit(CCObject*) {
    if (!m_accLimitInput) return;
    float v = static_cast<float>(std::atof(m_accLimitInput->getString().c_str()));
    if (v > 0.f) ModState::setNoclipAccLimit(v);
    this->rebuild();
}

void NoclipSettingsPopup::onApplyDeathLimit(CCObject*) {
    if (!m_deathLimitInput) return;
    int v = std::atoi(m_deathLimitInput->getString().c_str());
    if (v > 0) ModState::setNoclipDeathLimit(v);
    this->rebuild();
}
