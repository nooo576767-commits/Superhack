#include "HitboxSettingsPopup.hpp"
#include "ModState.hpp"

#include <algorithm>
#include <fmt/format.h>

HitboxSettingsPopup* HitboxSettingsPopup::create() {
    auto ret = new HitboxSettingsPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HitboxSettingsPopup::init() {
    if (!Popup::init(388.f, 258.f)) return false;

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

    auto title = CCLabelBMFont::create("HITBOX SETTINGS", "bigFont.fnt");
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
    auto xBtn = CCMenuItemSpriteExtra::create(xBox, this, menu_selector(HitboxSettingsPopup::onCloseCustom));
    xBtn->setPosition({m_size.width - 14.f, m_size.height - 14.f});
    closeMenu->addChild(xBtn);

    m_contentNode = CCNode::create();
    m_contentNode->setContentSize(m_size);
    m_mainLayer->addChild(m_contentNode, 4);

    this->rebuild();
    return true;
}

void HitboxSettingsPopup::addBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B col, GLubyte alpha) {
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

void HitboxSettingsPopup::addToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb) {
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
    text->setScale(0.28f);
    text->setAnchorPoint({0.f, 0.5f});
    text->setColor(value ? ccColor3B{240, 242, 245} : ccColor3B{185, 190, 198});
    text->setPosition({x + 14.f, y});
    m_contentNode->addChild(text);
}

void HitboxSettingsPopup::addTargetBtn(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, int tag) {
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

    auto btn = CCMenuItemSpriteExtra::create(bg, this, menu_selector(HitboxSettingsPopup::onSelectTarget));
    btn->setTag(tag);
    btn->setPosition({x, y});
    menu->addChild(btn);
}

char const* HitboxSettingsPopup::getCurrentTargetKey() const {
    switch (m_target) {
        case Target::Hazard: return "hb-hazard";
        case Target::Solid:  return "hb-solid";
        case Target::Player: return "hb-player";
    }
    return "hb-hazard";
}

ccColor3B HitboxSettingsPopup::getCurrentTargetColor() const {
    switch (m_target) {
        case Target::Hazard: return ModState::getHitboxHazardColor();
        case Target::Solid:  return ModState::getHitboxSolidColor();
        case Target::Player: return ModState::getHitboxPlayerColor();
    }
    return ModState::getHitboxHazardColor();
}

void HitboxSettingsPopup::updateColorReadout(ccColor3B col) {
    if (m_previewSwatch) {
        m_previewSwatch->setColor(col);
    }
    if (m_hexLabel) {
        m_hexLabel->setString(fmt::format("#{:02X}{:02X}{:02X}", col.r, col.g, col.b).c_str());
    }
}

void HitboxSettingsPopup::rebuild() {
    m_contentNode->removeAllChildren();
    m_picker = nullptr;
    m_previewSwatch = nullptr;
    m_hexLabel = nullptr;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    // Left column: hitbox toggles + target selector + live swatch
    this->addToggle(menu, 26.f, 200.f, "Fill Hitboxes", ModState::hitboxFill(),    menu_selector(HitboxSettingsPopup::onToggleFill));
    this->addToggle(menu, 26.f, 174.f, "On Death Only", ModState::hitboxOnDeath(), menu_selector(HitboxSettingsPopup::onToggleOnDeath));
    this->addToggle(menu, 26.f, 148.f, "Hitbox Trail",  ModState::hitboxTrail(),   menu_selector(HitboxSettingsPopup::onToggleTrail));

    auto targetLbl = CCLabelBMFont::create("COLOR TARGET", "bigFont.fnt");
    targetLbl->setScale(0.24f);
    targetLbl->setAnchorPoint({0.f, 0.5f});
    targetLbl->setColor({180, 185, 194});
    targetLbl->setPosition({18.f, 118.f});
    m_contentNode->addChild(targetLbl);

    this->addTargetBtn(menu, 80.f,  94.f, 122.f, 22.f, "HAZARD", m_target == Target::Hazard, 0);
    this->addTargetBtn(menu, 80.f,  68.f, 122.f, 22.f, "SOLID",  m_target == Target::Solid,  1);
    this->addTargetBtn(menu, 80.f,  42.f, 122.f, 22.f, "PLAYER", m_target == Target::Player, 2);

    ccColor3B cur = this->getCurrentTargetColor();
    m_previewSwatch = CCLayerColor::create({cur.r, cur.g, cur.b, 255}, 42.f, 18.f);
    m_previewSwatch->setPosition({19.f, 10.f});
    this->addBorder(m_previewSwatch, 0.f, 0.f, 42.f, 18.f, {255, 255, 255}, 210);
    m_contentNode->addChild(m_previewSwatch);

    m_hexLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_hexLabel->setScale(0.76f);
    m_hexLabel->setAnchorPoint({0.f, 0.5f});
    m_hexLabel->setColor({235, 238, 242});
    m_hexLabel->setPosition({68.f, 19.f});
    m_contentNode->addChild(m_hexLabel);

    this->updateColorReadout(cur);

    // Right column: Geometry Dash's native CCControlColourPicker wheel/square
    m_picker = cocos2d::extension::CCControlColourPicker::colourPicker();
    if (m_picker) {
        m_picker->setScale(0.84f);
        m_picker->setPosition({272.f, 114.f});
        m_picker->setColorValue(cur);
        m_picker->setDelegate(this);
        m_contentNode->addChild(m_picker, 5);
    }
}

void HitboxSettingsPopup::colorValueChanged(ccColor3B color) {
    ModState::setHitboxColor(this->getCurrentTargetKey(), color);
    this->updateColorReadout(color);
}

void HitboxSettingsPopup::onCloseCustom(CCObject*) { this->onClose(nullptr); }
void HitboxSettingsPopup::onToggleFill(CCObject*)  { ModState::setBool("hitbox-fill", !ModState::hitboxFill()); this->rebuild(); }
void HitboxSettingsPopup::onToggleOnDeath(CCObject*) { ModState::setBool("hitbox-on-death", !ModState::hitboxOnDeath()); this->rebuild(); }
void HitboxSettingsPopup::onToggleTrail(CCObject*) { ModState::setBool("hitbox-trail", !ModState::hitboxTrail()); this->rebuild(); }

void HitboxSettingsPopup::onSelectTarget(CCObject* sender) {
    m_target = static_cast<Target>(sender->getTag());
    this->rebuild();
}
