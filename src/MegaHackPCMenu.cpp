#include "MegaHackPCMenu.hpp"
#include "ModMenuPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"
#include "MacroListPopup.hpp"
#include "ReplayEditorPopup.hpp"
#include "NoclipSettingsPopup.hpp"
#include "HitboxSettingsPopup.hpp"

#include <algorithm>
#include <fmt/format.h>

MegaHackPCMenu* MegaHackPCMenu::create() {
    auto ret = new MegaHackPCMenu();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MegaHackPCMenu::init() {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    if (!Popup::init(winSize.width, winSize.height)) return false;

    if (m_bgSprite) m_bgSprite->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);
    this->setOpacity(145);

    m_overlayRoot = CCNode::create();
    m_overlayRoot->setContentSize(winSize);
    m_mainLayer->addChild(m_overlayRoot, 10);

    this->rebuildUI();
    return true;
}

void MegaHackPCMenu::addHairlineBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B color, GLubyte alpha) {
    constexpr float t = 1.f;
    auto top = CCLayerColor::create({color.r, color.g, color.b, alpha}, w, t);
    top->setPosition({x, y + h - t}); parent->addChild(top);
    auto bot = CCLayerColor::create({color.r, color.g, color.b, alpha}, w, t);
    bot->setPosition({x, y}); parent->addChild(bot);
    auto left = CCLayerColor::create({color.r, color.g, color.b, alpha}, t, h);
    left->setPosition({x, y}); parent->addChild(left);
    auto right = CCLayerColor::create({color.r, color.g, color.b, alpha}, t, h);
    right->setPosition({x + w - t, y}); parent->addChild(right);
}

CCNode* MegaHackPCMenu::createCard(float x, float y, float w, float h, char const* title) {
    auto accent = ModState::getAccentColor();
    GLubyte alpha = std::max<GLubyte>(165, ModState::getPanelAlpha());

    auto card = CCNode::create();
    card->setContentSize({w, h});
    card->setPosition({x, y});
    m_overlayRoot->addChild(card);

    auto bg = CCLayerColor::create({20, 22, 26, alpha}, w, h);
    bg->setPosition({0.f, 0.f});
    card->addChild(bg, 0);

    constexpr float headerH = 18.f;
    auto header = CCLayerColor::create({accent.r, accent.g, accent.b, 230}, w, headerH);
    header->setPosition({0.f, h - headerH});
    card->addChild(header, 1);

    auto titleLbl = CCLabelBMFont::create(title, "bigFont.fnt");
    titleLbl->setScale(std::min(0.24f, (w - 8.f) / 400.f));
    titleLbl->setColor({15, 17, 20});
    titleLbl->setPosition({w / 2.f, h - headerH / 2.f});
    card->addChild(titleLbl, 2);

    this->addHairlineBorder(card, 0.f, 0.f, w, h, accent, 170);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setTag(999);
    card->addChild(menu, 3);
    return card;
}

void MegaHackPCMenu::addToggleRow(CCNode* card, CCMenu* menu, float cardW, float y, char const* label, std::string const& key, bool isCheat, bool defaultVal) {
    bool on = ModState::getBool(key, defaultVal);
    auto accent = ModState::getAccentColor();

    auto rowBg = CCLayerColor::create(
        on ? ccColor4B{accent.r, accent.g, accent.b, 48} : ccColor4B{0, 0, 0, 0},
        cardW - 2.f, 12.f
    );
    rowBg->ignoreAnchorPointForPosition(false);
    rowBg->setAnchorPoint({0.5f, 0.5f});

    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    float maxLabelScale = std::clamp(cardW / 540.f, 0.16f, 0.21f);
    lbl->setScale(maxLabelScale);
    lbl->setAnchorPoint({0.f, 0.5f});
    if (on) {
        lbl->setColor(accent);
    } else if (isCheat) {
        lbl->setColor({210, 215, 224});
    } else {
        lbl->setColor({170, 176, 185});
    }
    lbl->setPosition({5.f, 6.f});
    rowBg->addChild(lbl);

    // Small status dot on the right side
    auto dot = CCLayerColor::create(
        on ? ccColor4B{accent.r, accent.g, accent.b, 255} : ccColor4B{65, 70, 78, 160},
        4.f, 4.f
    );
    dot->setPosition({cardW - 10.f, 4.f});
    rowBg->addChild(dot);

    int tag = static_cast<int>(m_toggleKeys.size());
    m_toggleKeys.push_back(key);

    auto btn = CCMenuItemSpriteExtra::create(rowBg, this, menu_selector(MegaHackPCMenu::onToggleKey));
    btn->setTag(tag);
    btn->setPosition({cardW / 2.f, y});
    menu->addChild(btn);
}

void MegaHackPCMenu::addMiniButton(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb, int tag) {
    auto accent = ModState::getAccentColor();
    auto bg = CCLayerColor::create(
        active ? ccColor4B{accent.r, accent.g, accent.b, 110} : ccColor4B{44, 48, 56, 210},
        w, h
    );
    bg->ignoreAnchorPointForPosition(false);
    bg->setAnchorPoint({0.5f, 0.5f});
    this->addHairlineBorder(bg, 0.f, 0.f, w, h, active ? accent : ccColor3B{120, 126, 134}, 200);

    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(std::min(0.20f, (w - 4.f) / 360.f));
    lbl->setColor(active ? ccColor3B{250, 252, 255} : ccColor3B{210, 215, 222});
    lbl->setPosition({w / 2.f, h / 2.f});
    bg->addChild(lbl);

    auto btn = CCMenuItemSpriteExtra::create(bg, this, cb);
    btn->setTag(tag);
    btn->setPosition({x, y});
    menu->addChild(btn);
}

void MegaHackPCMenu::rebuildUI() {
    m_overlayRoot->removeAllChildren();
    m_toggleKeys.clear();

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto accent = ModState::getAccentColor();

    // Top bar
    constexpr float topBarH = 24.f;
    auto topBar = CCLayerColor::create({16, 18, 22, 235}, winSize.width, topBarH);
    topBar->setPosition({0.f, winSize.height - topBarH});
    m_overlayRoot->addChild(topBar);
    auto topLine = CCLayerColor::create({accent.r, accent.g, accent.b, 180}, winSize.width, 1.f);
    topLine->setPosition({0.f, winSize.height - topBarH});
    m_overlayRoot->addChild(topLine);

    auto brand = CCLabelBMFont::create(
        fmt::format("SUPERHACK v1.6.2  •  {}  •  Key: {}", ModState::getUIModeName(ModState::getUIMode()), ModState::getMenuKeybind()).c_str(),
        "bigFont.fnt"
    );
    brand->setScale(std::min(0.25f, winSize.width / 2200.f));
    brand->setAnchorPoint({0.f, 0.5f});
    brand->setColor({235, 238, 244});
    brand->setPosition({10.f, winSize.height - topBarH / 2.f});
    m_overlayRoot->addChild(brand);

    auto topMenu = CCMenu::create();
    topMenu->setPosition({0.f, 0.f});
    m_overlayRoot->addChild(topMenu, 5);

    this->addMiniButton(topMenu, winSize.width - 134.f, winSize.height - topBarH / 2.f, 54.f, 16.f, "TAB UI", false, menu_selector(MegaHackPCMenu::onSwitchToTabUI));
    this->addMiniButton(topMenu, winSize.width - 74.f,  winSize.height - topBarH / 2.f, 52.f, 16.f, "RESET",  false, menu_selector(MegaHackPCMenu::onResetAll));
    this->addMiniButton(topMenu, winSize.width - 24.f,  winSize.height - topBarH / 2.f, 34.f, 16.f, "X",      false, menu_selector(MegaHackPCMenu::onCloseCustom));

    // 5 floating MegaHack-style columns scaled to fit both PC and mobile screens
    constexpr float marginX = 6.f;
    constexpr float gapX = 5.f;
    constexpr int cols = 5;
    float cardW = (winSize.width - marginX * 2.f - gapX * (cols - 1)) / static_cast<float>(cols);
    float cardH = winSize.height - topBarH - 12.f;
    float cardY = 6.f;
    float topRow = cardH - 26.f;
    float usableH = std::max(120.f, cardH - 64.f);
    float step = std::min(13.f, usableH / 17.5f);

    // 1. PLAYER
    auto cPlayer = this->createCard(marginX + 0 * (cardW + gapX), cardY, cardW, cardH, "PLAYER");
    auto mPlayer = static_cast<CCMenu*>(cPlayer->getChildByTag(999));
    float y = topRow;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Noclip",           "noclip", true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Safe Mode",        "safe-mode"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Auto Safe Mode",   "auto-safe-mode", false, true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Speedhack",        "speedhack", true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Audio Sync",       "speedhack-audio", false, true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "2.1 Physics",      "physics-21", true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Instant Restart",  "instant-restart"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Confirm Restart",  "confirm-restart"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Confirm Practice", "confirm-practice"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Auto Practice",    "auto-practice"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Cond. Auto-Retry", "cond-auto-retry"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "No New Best",      "no-new-best-popup"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Hide Pause Btn",   "hide-pause-button"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Auto LDM",         "auto-ldm"); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Force Ghost",      "force-ghost", true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "Force Trail",      "force-trail", true); y -= step;
    this->addToggleRow(cPlayer, mPlayer, cardW, y, "No Spider Dash",   "no-spider-dash"); y -= step;
    this->addMiniButton(mPlayer, cardW * 0.25f, 14.f, cardW * 0.44f, 16.f, "-.10x", false, menu_selector(MegaHackPCMenu::onStepSpeed), -10);
    this->addMiniButton(mPlayer, cardW * 0.75f, 14.f, cardW * 0.44f, 16.f, "+.10x", false, menu_selector(MegaHackPCMenu::onStepSpeed),  10);
    auto spLbl = CCLabelBMFont::create(fmt::format("{:.2f}x", ModState::getSpeedMultiplier()).c_str(), "bigFont.fnt");
    spLbl->setScale(0.21f); spLbl->setColor(accent); spLbl->setPosition({cardW / 2.f, 29.f});
    cPlayer->addChild(spLbl, 4);

    // 2. VISUAL
    auto cVis = this->createCard(marginX + 1 * (cardW + gapX), cardY, cardW, cardH, "VISUAL");
    auto mVis = static_cast<CCMenu*>(cVis->getChildByTag(999));
    y = topRow;
    this->addToggleRow(cVis, mVis, cardW, y, "Show Hitboxes",    "show-hitboxes"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Input Indicator",  "input-indicator"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Wave Pulse",    "no-wave-pulse"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Wave Trail",    "no-wave-trail"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Solid Wave Trail", "solid-wave-trail"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Circles",       "no-circles"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Orb Pulse",     "no-orb-pulse"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Respawn Blink", "no-respawn-blink"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "RGB Icons",        "rgb-icons"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Icon Effects",     "icon-effects"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Transparent BG",   "transparent-bg"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Transparent Lists","transparent-lists"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Glow",          "no-glow"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Longer Trail",     "longer-trail"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "Custom Death FX",  "custom-death-effect"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Lightning",     "no-lightning"); y -= step;
    this->addToggleRow(cVis, mVis, cardW, y, "No Transition",    "no-transition"); y -= step;
    this->addMiniButton(mVis, cardW / 2.f, 14.f, cardW - 12.f, 16.f, "HITBOX SETTINGS", false, menu_selector(MegaHackPCMenu::onOpenHitboxSettings));

    // 3. EDITOR
    auto cEd = this->createCard(marginX + 2 * (cardW + gapX), cardY, cardW, cardH, "EDITOR");
    auto mEd = static_cast<CCMenu*>(cEd->getChildByTag(999));
    y = topRow;
    this->addToggleRow(cEd, mEd, cardW, y, "Verify Hack",        "verify-hack"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Copy Hack",          "copy-hack"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Slider Limit",       "slider-limit-bypass"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Custom Obj Limit",   "custom-object-limit"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Free Scroll",        "free-scroll"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Show Triggers",      "show-triggers", true); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Force Obj Vis",      "force-object-vis", true); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Hide Editor Btns",   "hide-editor-buttons"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Editor Wave Trail",  "editor-wave-trail"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Show Object IDs",    "show-object-ids"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Hide Editor Grid",   "hide-editor-grid"); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "Coins in Practice",  "coins-in-practice", true); y -= step;
    this->addToggleRow(cEd, mEd, cardW, y, "No Reverse Portal",  "no-reverse-portal", true); y -= step;
    this->addMiniButton(mEd, cardW / 2.f, 14.f, cardW - 12.f, 16.f, "NOCLIP SETTINGS", false, menu_selector(MegaHackPCMenu::onOpenNoclipSettings));

    // 4. LABELS
    auto cLbl = this->createCard(marginX + 3 * (cardW + gapX), cardY, cardW, cardH, "LABELS");
    auto mLbl = static_cast<CCMenu*>(cLbl->getChildByTag(999));
    y = topRow;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Attempt",          "label-attempt"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Best Run",         "label-best-run"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Noclip Acc",       "label-noclip-acc"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Noclip Deaths",    "label-noclip-deaths"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "FPS Counter",      "label-fps"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "CPS Counter",      "label-cps"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "TPS Counter",      "label-tps"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "% Accuracy",       "label-pct-acc"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Best %",           "label-best-pct"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Session Timer",    "label-session-timer"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Game Time",        "label-game-time"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Total Deaths",     "label-total-deaths"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Level ID",         "label-level-id"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Object Count",     "label-obj-count"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Current Mode",     "label-game-mode"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Current Speed",    "label-speed"); y -= step;
    this->addToggleRow(cLbl, mLbl, cardW, y, "Run History",      "label-run-history");

    // 5. ICONS & REPLAY
    auto cIR = this->createCard(marginX + 4 * (cardW + gapX), cardY, cardW, cardH, "ICONS / BOT");
    auto mIR = static_cast<CCMenu*>(cIR->getChildByTag(999));
    y = topRow;
    this->addToggleRow(cIR, mIR, cardW, y, "Unlock Icons",     "unlock-icons"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Unlock Colors",    "unlock-colors"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Physics Display",  "physics-display"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Cheat Indicator",  "cheat-indicator", false, true); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "No Particles",     "no-particles"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "No Camera Shake",  "no-shake"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "No Death Effect",  "no-death-effect"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "No Shaders",       "no-shaders"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Separate Dual",    "separate-dual-icons"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Custom Trail Col", "custom-trail-colors"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Soggy",            "soggy-icon"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Clickbot",         "clickbot"); y -= step;
    this->addToggleRow(cIR, mIR, cardW, y, "Click Release",    "clickbot-release", false, true); y -= step;

    auto mode = ReplayBot::getMode();
    auto rLbl = CCLabelBMFont::create(ReplayBot::getStatusText().c_str(), "chatFont.fnt");
    rLbl->setScale(0.46f); rLbl->setColor(accent); rLbl->setPosition({cardW / 2.f, 76.f});
    cIR->addChild(rLbl, 4);

    float bw = (cardW - 14.f) / 3.f;
    this->addMiniButton(mIR, 5.f + bw * 0.5f, 56.f, bw, 16.f, "OFF",  mode == ReplayBot::Mode::Off,    menu_selector(MegaHackPCMenu::onReplayAction), 0);
    this->addMiniButton(mIR, 7.f + bw * 1.5f, 56.f, bw, 16.f, "REC",  mode == ReplayBot::Mode::Record, menu_selector(MegaHackPCMenu::onReplayAction), 1);
    this->addMiniButton(mIR, 9.f + bw * 2.5f, 56.f, bw, 16.f, "PLAY", mode == ReplayBot::Mode::Play,   menu_selector(MegaHackPCMenu::onReplayAction), 2);

    this->addMiniButton(mIR, 5.f + bw * 0.5f, 35.f, bw, 16.f, "SAVE",  false, menu_selector(MegaHackPCMenu::onReplayAction), 3);
    this->addMiniButton(mIR, 7.f + bw * 1.5f, 35.f, bw, 16.f, "LOAD",  false, menu_selector(MegaHackPCMenu::onReplayAction), 4);
    this->addMiniButton(mIR, 9.f + bw * 2.5f, 35.f, bw, 16.f, "CLEAR", false, menu_selector(MegaHackPCMenu::onReplayAction), 5);

    this->addMiniButton(mIR, cardW * 0.27f, 14.f, cardW * 0.44f, 16.f, "MACROS", false, menu_selector(MegaHackPCMenu::onReplayAction), 6);
    this->addMiniButton(mIR, cardW * 0.73f, 14.f, cardW * 0.44f, 16.f, "EDITOR", false, menu_selector(MegaHackPCMenu::onReplayAction), 7);
}

void MegaHackPCMenu::onToggleKey(CCObject* sender) {
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(m_toggleKeys.size())) {
        auto const& key = m_toggleKeys[tag];
        bool def = (key == "auto-safe-mode" || key == "speedhack-audio" || key == "cheat-indicator" || key == "clickbot-release");
        ModState::setBool(key, !ModState::getBool(key, def));
        this->rebuildUI();
    }
}

void MegaHackPCMenu::onSwitchToTabUI(CCObject*) {
    this->onClose(nullptr);
    if (auto p = ModMenuPopup::create()) {
        p->setID("superhack-tab-menu");
        p->show();
    }
}

void MegaHackPCMenu::onCloseCustom(CCObject*) {
    this->onClose(nullptr);
}

void MegaHackPCMenu::onOpenNoclipSettings(CCObject*) {
    if (auto p = NoclipSettingsPopup::create()) p->show();
}

void MegaHackPCMenu::onOpenHitboxSettings(CCObject*) {
    if (auto p = HitboxSettingsPopup::create()) p->show();
}

void MegaHackPCMenu::onStepSpeed(CCObject* sender) {
    ModState::setSpeedMultiplier(ModState::getSpeedMultiplier() + static_cast<float>(sender->getTag()) / 100.f);
    this->rebuildUI();
}

void MegaHackPCMenu::onResetAll(CCObject*) {
    ModState::resetUIToDefaults();
    this->rebuildUI();
    refreshCornerButtons();
}

void MegaHackPCMenu::onReplayAction(CCObject* sender) {
    switch (sender->getTag()) {
        case 0: ReplayBot::setMode(ReplayBot::Mode::Off); break;
        case 1: ReplayBot::setMode(ReplayBot::Mode::Record); break;
        case 2: ReplayBot::setMode(ReplayBot::Mode::Play); break;
        case 3: ReplayBot::saveCurrentLevel(); break;
        case 4: ReplayBot::loadCurrentLevel(); break;
        case 5: ReplayBot::clear(); break;
        case 6: if (auto p = MacroListPopup::create()) p->show(); break;
        case 7: if (auto p = ReplayEditorPopup::create()) p->show(); break;
        default: break;
    }
    this->rebuildUI();
}
