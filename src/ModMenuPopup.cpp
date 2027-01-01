#include "ModMenuPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"
#include "MacroListPopup.hpp"
#include "ReplayEditorPopup.hpp"
#include "NoclipSettingsPopup.hpp"
#include "HitboxSettingsPopup.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fmt/format.h>

ModMenuPopup* ModMenuPopup::create() {
    auto ret = new ModMenuPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ModMenuPopup::init() {
    if (!Popup::init(460.f, 278.f)) return false;

    if (m_bgSprite) m_bgSprite->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);
    this->setOpacity(110);

    m_borderNode = CCNode::create();
    m_mainLayer->addChild(m_borderNode, 5);

    m_tabBarNode = CCNode::create();
    m_mainLayer->addChild(m_tabBarNode, 6);

    m_contentNode = CCNode::create();
    m_contentNode->setContentSize(m_size);
    m_mainLayer->addChild(m_contentNode, 6);

    this->rebuildFrame();
    this->rebuildTabs();
    this->buildTabContent();
    return true;
}

void ModMenuPopup::addHairlineBorder(CCNode* parent, float x, float y, float w, float h, ccColor3B color, GLubyte alpha) {
    constexpr float t = 1.f;
    auto top = CCLayerColor::create({color.r, color.g, color.b, alpha}, w, t);
    top->setPosition({x, y + h - t});
    parent->addChild(top);

    auto bot = CCLayerColor::create({color.r, color.g, color.b, alpha}, w, t);
    bot->setPosition({x, y});
    parent->addChild(bot);

    auto left = CCLayerColor::create({color.r, color.g, color.b, alpha}, t, h);
    left->setPosition({x, y});
    parent->addChild(left);

    auto right = CCLayerColor::create({color.r, color.g, color.b, alpha}, t, h);
    right->setPosition({x + w - t, y});
    parent->addChild(right);
}

void ModMenuPopup::rebuildFrame() {
    if (m_bgPanel) { m_bgPanel->removeFromParent(); m_bgPanel = nullptr; }
    if (m_headerBar) { m_headerBar->removeFromParent(); m_headerBar = nullptr; }
    m_borderNode->removeAllChildren();

    auto accent = ModState::getAccentColor();
    auto alpha = ModState::getPanelAlpha();
    GLubyte headerAlpha = static_cast<GLubyte>(std::min(255, static_cast<int>(alpha) + 25));

    m_bgPanel = CCLayerColor::create({34, 36, 40, alpha}, m_size.width, m_size.height);
    m_bgPanel->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_bgPanel, 0);

    constexpr float headerH = 28.f;
    m_headerBar = CCLayerColor::create({22, 24, 27, headerAlpha}, m_size.width, headerH);
    m_headerBar->setPosition({0.f, m_size.height - headerH});
    m_mainLayer->addChild(m_headerBar, 1);

    this->addHairlineBorder(m_borderNode, 0.f, 0.f, m_size.width, m_size.height, accent, 145);

    auto headerLine = CCLayerColor::create({accent.r, accent.g, accent.b, 95}, m_size.width, 1.f);
    headerLine->setPosition({0.f, m_size.height - headerH});
    m_borderNode->addChild(headerLine);

    auto title = CCLabelBMFont::create("SUPERHACK", "bigFont.fnt");
    title->setScale(0.46f);
    title->setAnchorPoint({0.f, 0.5f});
    title->setColor({235, 238, 242});
    title->setPosition({12.f, m_size.height - headerH / 2.f});
    m_borderNode->addChild(title);

    auto ver = CCLabelBMFont::create("v1.4", "chatFont.fnt");
    ver->setScale(0.62f);
    ver->setAnchorPoint({0.f, 0.5f});
    ver->setColor(accent);
    ver->setPosition({102.f, m_size.height - headerH / 2.f - 0.5f});
    m_borderNode->addChild(ver);

    auto closeMenu = CCMenu::create();
    closeMenu->setPosition({0.f, 0.f});
    m_borderNode->addChild(closeMenu);

    auto closeBox = CCLayerColor::create({60, 62, 68, 130}, 28.f, headerH);
    closeBox->ignoreAnchorPointForPosition(false);
    closeBox->setAnchorPoint({0.5f, 0.5f});

    auto xLabel = CCLabelBMFont::create("X", "bigFont.fnt");
    xLabel->setScale(0.4f);
    xLabel->setColor({230, 230, 230});
    xLabel->setPosition({14.f, headerH / 2.f});
    closeBox->addChild(xLabel);

    auto closeBtn = CCMenuItemSpriteExtra::create(closeBox, this, menu_selector(ModMenuPopup::onCloseCustom));
    closeBtn->setPosition({m_size.width - 14.f, m_size.height - headerH / 2.f});
    closeMenu->addChild(closeBtn);
}

void ModMenuPopup::rebuildTabs() {
    m_tabBarNode->removeAllChildren();

    auto accent = ModState::getAccentColor();
    float barY = m_size.height - 56.f;
    constexpr float barH = 26.f;

    auto tabBg = CCLayerColor::create(
        {26, 28, 31, static_cast<GLubyte>(std::min(255, static_cast<int>(ModState::getPanelAlpha()) + 10))},
        m_size.width - 2.f,
        barH
    );
    tabBg->setPosition({1.f, barY});
    m_tabBarNode->addChild(tabBg);

    auto line = CCLayerColor::create({120, 125, 132, 70}, m_size.width, 1.f);
    line->setPosition({0.f, barY});
    m_tabBarNode->addChild(line);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_tabBarNode->addChild(menu);

    constexpr std::array<char const*, 7> names = {"PLAYER", "REPLAY", "EDITOR", "VISUAL", "LABELS", "ICONS", "SETTINGS"};
    float tabW = m_size.width / static_cast<float>(names.size());

    for (size_t i = 0; i < names.size(); ++i) {
        bool active = static_cast<int>(m_currentTab) == static_cast<int>(i);
        auto holder = CCLayerColor::create(
            active ? ccColor4B{56, 60, 66, 170} : ccColor4B{0, 0, 0, 0},
            tabW - 1.f,
            barH - 1.f
        );
        holder->ignoreAnchorPointForPosition(false);
        holder->setAnchorPoint({0.5f, 0.5f});

        auto lbl = CCLabelBMFont::create(names[i], "bigFont.fnt");
        lbl->setScale(0.25f);
        lbl->setColor(active ? ccColor3B{245, 245, 248} : ccColor3B{165, 170, 178});
        lbl->setPosition({(tabW - 1.f) / 2.f, barH / 2.f});
        holder->addChild(lbl);

        if (active) {
            auto underline = CCLayerColor::create({accent.r, accent.g, accent.b, 255}, tabW - 1.f, 2.f);
            underline->setPosition({0.f, 0.f});
            holder->addChild(underline);
        }

        auto btn = CCMenuItemSpriteExtra::create(holder, this, menu_selector(ModMenuPopup::onTabSelect));
        btn->setTag(static_cast<int>(i));
        btn->setPosition({tabW * (static_cast<float>(i) + 0.5f), barY + barH / 2.f});
        menu->addChild(btn);
    }
}

void ModMenuPopup::addSharpToggle(CCMenu* menu, float x, float y, char const* label, bool value, SEL_MenuHandler cb, bool isCheat, int tag) {
    auto accent = ModState::getAccentColor();
    constexpr float boxSize = 15.f;

    auto box = CCLayerColor::create({20, 22, 25, 210}, boxSize, boxSize);
    box->ignoreAnchorPointForPosition(false);
    box->setAnchorPoint({0.5f, 0.5f});

    this->addHairlineBorder(box, 0.f, 0.f, boxSize, boxSize, value ? accent : ccColor3B{120, 125, 132}, value ? 235 : 140);

    if (value) {
        auto fill = CCLayerColor::create({accent.r, accent.g, accent.b, 235}, boxSize - 6.f, boxSize - 6.f);
        fill->setPosition({3.f, 3.f});
        box->addChild(fill);
    }

    auto item = CCMenuItemSpriteExtra::create(box, this, cb);
    item->setTag(tag);
    item->setPosition({x, y});
    menu->addChild(item);

    auto text = CCLabelBMFont::create(label, "bigFont.fnt");
    text->setScale(0.32f);
    text->setAnchorPoint({0.f, 0.5f});
    if (isCheat) {
        text->setColor(accent);
    } else {
        text->setColor(value ? ccColor3B{240, 242, 245} : ccColor3B{185, 190, 198});
    }
    text->setPosition({x + 14.f, y});
    m_contentNode->addChild(text);
}

void ModMenuPopup::addSharpButton(CCMenu* menu, float x, float y, float w, float h, char const* label, bool active, SEL_MenuHandler cb, int tag, bool isCheat) {
    auto accent = ModState::getAccentColor();

    auto bg = CCLayerColor::create(
        active ? ccColor4B{accent.r, accent.g, accent.b, 95} : ccColor4B{52, 55, 62, 165},
        w,
        h
    );
    bg->ignoreAnchorPointForPosition(false);
    bg->setAnchorPoint({0.5f, 0.5f});

    this->addHairlineBorder(bg, 0.f, 0.f, w, h, active ? accent : ccColor3B{130, 135, 142}, active ? 240 : 120);

    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.28f);
    if (isCheat) {
        lbl->setColor(accent);
    } else {
        lbl->setColor(active ? ccColor3B{250, 252, 255} : ccColor3B{205, 210, 218});
    }
    lbl->setPosition({w / 2.f, h / 2.f});
    bg->addChild(lbl);

    auto btn = CCMenuItemSpriteExtra::create(bg, this, cb);
    btn->setTag(tag);
    btn->setPosition({x, y});
    menu->addChild(btn);
}

void ModMenuPopup::switchTab(Tab tab) {
    m_currentTab = tab;
    this->rebuildTabs();
    this->buildTabContent();
}

void ModMenuPopup::buildTabContent() {
    m_contentNode->removeAllChildren();
    m_speedLabel = nullptr;
    m_speedInput = nullptr;
    m_replayStatusLabel = nullptr;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    constexpr float leftX = 34.f;
    constexpr float rightX = 244.f;
    constexpr float row1 = 192.f;

    if (m_currentTab == Tab::Player) {
        bool safeEff = ModState::isSafeModeEffective();
        this->addSharpToggle(menu, leftX,  194.f, "Noclip", ModState::noclip(), menu_selector(ModMenuPopup::onToggleNoclip), true);
        // '+' button right next to Noclip text for Noclip Settings popup
        this->addSharpButton(menu, 128.f,  194.f, 20.f, 18.f, "+", false, menu_selector(ModMenuPopup::onOpenNoclipSettings));

        this->addSharpToggle(menu, rightX, 194.f, safeEff ? "Safe Mode (ON)" : "Safe Mode", safeEff, menu_selector(ModMenuPopup::onToggleSafeMode));
        this->addSharpToggle(menu, leftX,  164.f, "Speedhack",       ModState::speedhack(),      menu_selector(ModMenuPopup::onToggleSpeedhack), true);
        this->addSharpToggle(menu, rightX, 164.f, "Auto Safe Mode",  ModState::autoSafeMode(),   menu_selector(ModMenuPopup::onToggleAutoSafeMode));
        this->addSharpToggle(menu, leftX,  134.f, "Audio Sync",      ModState::speedhackAudio(), menu_selector(ModMenuPopup::onToggleSpeedhackAudio));
        this->addSharpToggle(menu, rightX, 134.f, "2.1 Physics",     ModState::physics21(),      menu_selector(ModMenuPopup::onTogglePhysics21), true);

        auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
        div->setPosition({20.f, 108.f});
        m_contentNode->addChild(div);

        m_speedLabel = CCLabelBMFont::create(
            fmt::format("SPEED: {:.2f}x", ModState::getSpeedMultiplier()).c_str(),
            "bigFont.fnt"
        );
        m_speedLabel->setScale(0.30f);
        m_speedLabel->setAnchorPoint({0.f, 0.5f});
        m_speedLabel->setColor(ModState::getAccentColor());
        m_speedLabel->setPosition({24.f, 78.f});
        m_contentNode->addChild(m_speedLabel);

        this->addSharpButton(menu, 166.f, 78.f, 38.f, 22.f, "-.05", false, menu_selector(ModMenuPopup::onStepSpeed), -5);
        this->addSharpButton(menu, 210.f, 78.f, 38.f, 22.f, "+.05", false, menu_selector(ModMenuPopup::onStepSpeed),  5);

        m_speedInput = TextInput::create(98.f, "0.01 - 10");
        m_speedInput->setScale(0.78f);
        m_speedInput->setPosition({302.f, 78.f});
        m_speedInput->setString(fmt::format("{:.2f}", ModState::getSpeedMultiplier()));
        m_contentNode->addChild(m_speedInput, 6);

        this->addSharpButton(menu, 396.f, 78.f, 64.f, 22.f, "APPLY", true, menu_selector(ModMenuPopup::onApplyTypedSpeed));

        constexpr std::array<float, 5> presets = {0.25f, 0.5f, 0.75f, 1.5f, 2.0f};
        float startX = m_size.width / 2.f - 152.f;
        float curSpeed = ModState::getSpeedMultiplier();

        for (size_t i = 0; i < presets.size(); ++i) {
            float speed = presets[i];
            auto label = fmt::format("{:.2f}x", speed);
            if (label.ends_with("0x") && !label.ends_with(".00x")) {
                label.pop_back();
                label.pop_back();
                label.push_back('x');
            }
            bool isSel = std::abs(curSpeed - speed) < 0.005f;
            this->addSharpButton(
                menu,
                startX + static_cast<float>(i) * 76.f,
                34.f,
                66.f,
                24.f,
                label.c_str(),
                isSel,
                menu_selector(ModMenuPopup::onSetSpeedPreset),
                static_cast<int>(speed * 100.f)
            );
        }
    }
    else if (m_currentTab == Tab::Replay) {
        auto mode = ReplayBot::getMode();
        this->addSharpButton(menu, 88.f,  row1, 118.f, 28.f, "OFF",    mode == ReplayBot::Mode::Off,    menu_selector(ModMenuPopup::onSetReplayMode), 0);
        this->addSharpButton(menu, 230.f, row1, 118.f, 28.f, "RECORD", mode == ReplayBot::Mode::Record, menu_selector(ModMenuPopup::onSetReplayMode), 1);
        this->addSharpButton(menu, 372.f, row1, 118.f, 28.f, "PLAY",   mode == ReplayBot::Mode::Play,   menu_selector(ModMenuPopup::onSetReplayMode), 2, true);

        this->addSharpToggle(menu, leftX, row1 - 46.f, "Practice Checkpoint Sync", ReplayBot::isCheckpointSyncEnabled(), menu_selector(ModMenuPopup::onToggleCheckpointSync));

        m_replayStatusLabel = CCLabelBMFont::create(ReplayBot::getStatusText().c_str(), "chatFont.fnt");
        m_replayStatusLabel->setScale(0.82f);
        m_replayStatusLabel->setColor(ModState::getAccentColor());
        m_replayStatusLabel->setPosition({m_size.width / 2.f, row1 - 82.f});
        m_contentNode->addChild(m_replayStatusLabel);

        this->addSharpButton(menu, 62.f,  row1 - 122.f, 74.f, 26.f, "SAVE",   false, menu_selector(ModMenuPopup::onReplaySave));
        this->addSharpButton(menu, 146.f, row1 - 122.f, 74.f, 26.f, "LOAD",   false, menu_selector(ModMenuPopup::onReplayLoad));
        this->addSharpButton(menu, 230.f, row1 - 122.f, 74.f, 26.f, "MACROS", true,  menu_selector(ModMenuPopup::onOpenMacroManager));
        this->addSharpButton(menu, 314.f, row1 - 122.f, 74.f, 26.f, "EDIT",   true,  menu_selector(ModMenuPopup::onOpenReplayEditor));
        this->addSharpButton(menu, 398.f, row1 - 122.f, 74.f, 26.f, "CLEAR",  false, menu_selector(ModMenuPopup::onReplayClear));

        auto note = CCLabelBMFont::create("Auto Safe Mode protects stats while playing replays.", "chatFont.fnt");
        note->setScale(0.66f);
        note->setColor({170, 175, 182});
        note->setPosition({m_size.width / 2.f, 24.f});
        m_contentNode->addChild(note);
    }
    else if (m_currentTab == Tab::Editor) {
        this->addSharpToggle(menu, leftX,  188.f, "Verify Hack", ModState::verifyHack(), menu_selector(ModMenuPopup::onToggleVerifyHack));
        this->addSharpToggle(menu, rightX, 188.f, "Copy Hack",   ModState::copyHack(),   menu_selector(ModMenuPopup::onToggleCopyHack));

        auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
        div->setPosition({20.f, 160.f});
        m_contentNode->addChild(div);

        auto desc1 = CCLabelBMFont::create("Verify Hack: Share your levels without verifying them first.", "chatFont.fnt");
        desc1->setScale(0.72f);
        desc1->setAnchorPoint({0.f, 0.5f});
        desc1->setColor({205, 210, 218});
        desc1->setPosition({24.f, 134.f});
        m_contentNode->addChild(desc1);

        auto desc2 = CCLabelBMFont::create("Copy Hack: Copy any online level without needing a password.", "chatFont.fnt");
        desc2->setScale(0.72f);
        desc2->setAnchorPoint({0.f, 0.5f});
        desc2->setColor({205, 210, 218});
        desc2->setPosition({24.f, 108.f});
        m_contentNode->addChild(desc2);

        auto desc3 = CCLabelBMFont::create("Superhack button is available in Editor Level List & Edit Level.", "chatFont.fnt");
        desc3->setScale(0.68f);
        desc3->setAnchorPoint({0.f, 0.5f});
        desc3->setColor(ModState::getAccentColor());
        desc3->setPosition({24.f, 76.f});
        m_contentNode->addChild(desc3);
    }
    else if (m_currentTab == Tab::Visual) {
        this->addSharpToggle(menu, leftX,  192.f, "Show Hitboxes", ModState::showHitboxes(), menu_selector(ModMenuPopup::onToggleHitboxes));
        // '+' button right next to Show Hitboxes text for Hitbox Settings + GD Color Picker popup
        this->addSharpButton(menu, 186.f,  192.f, 20.f, 18.f, "+", false, menu_selector(ModMenuPopup::onOpenHitboxSettings));

        this->addSharpToggle(menu, rightX, 192.f, "Input Indicator",  ModState::inputIndicator(), menu_selector(ModMenuPopup::onToggleInputIndicator));
        this->addSharpToggle(menu, leftX,  160.f, "No Wave Pulse",    ModState::noWavePulse(),    menu_selector(ModMenuPopup::onToggleNoWavePulse));
        this->addSharpToggle(menu, rightX, 160.f, "No Circles",       ModState::noCircles(),      menu_selector(ModMenuPopup::onToggleNoCircles));
        this->addSharpToggle(menu, leftX,  128.f, "No Respawn Blink", ModState::noRespawnBlink(), menu_selector(ModMenuPopup::onToggleNoRespawnBlink));

        auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
        div->setPosition({20.f, 102.f});
        m_contentNode->addChild(div);

        auto wtLbl = CCLabelBMFont::create(fmt::format("WAVE THICKNESS: {:.1f}x", ModState::getWaveThickness()).c_str(), "bigFont.fnt");
        wtLbl->setScale(0.30f);
        wtLbl->setAnchorPoint({0.f, 0.5f});
        wtLbl->setColor(ModState::getAccentColor());
        wtLbl->setPosition({24.f, 74.f});
        m_contentNode->addChild(wtLbl);

        this->addSharpButton(menu, 240.f, 74.f, 36.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeWaveThickness), -1);
        this->addSharpButton(menu, 284.f, 74.f, 36.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeWaveThickness),  1);

        auto hint = CCLabelBMFont::create("Tap '+' next to Show Hitboxes for Fill, On Death, Trail & Color Picker.", "chatFont.fnt");
        hint->setScale(0.66f);
        hint->setColor({170, 175, 182});
        hint->setPosition({m_size.width / 2.f, 24.f});
        m_contentNode->addChild(hint);
    }
    else if (m_currentTab == Tab::Labels) {
        this->addSharpToggle(menu, leftX,  188.f, "Attempt",         ModState::labelAttempt(),      menu_selector(ModMenuPopup::onToggleLabelAttempt));
        this->addSharpToggle(menu, rightX, 188.f, "Best Run",        ModState::labelBestRun(),      menu_selector(ModMenuPopup::onToggleLabelBestRun));
        this->addSharpToggle(menu, leftX,  156.f, "Noclip Accuracy", ModState::labelNoclipAcc(),    menu_selector(ModMenuPopup::onToggleLabelNoclipAcc));
        this->addSharpToggle(menu, rightX, 156.f, "Noclip Deaths",   ModState::labelNoclipDeaths(), menu_selector(ModMenuPopup::onToggleLabelNoclipDeaths));

        auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
        div->setPosition({20.f, 126.f});
        m_contentNode->addChild(div);

        auto info = CCLabelBMFont::create("Enabled labels display in the top-left corner during gameplay.", "chatFont.fnt");
        info->setScale(0.72f);
        info->setColor({205, 210, 218});
        info->setPosition({m_size.width / 2.f, 94.f});
        m_contentNode->addChild(info);

        auto info2 = CCLabelBMFont::create("Best Run tracks your furthest run percentage in the current session.", "chatFont.fnt");
        info2->setScale(0.66f);
        info2->setColor({170, 175, 182});
        info2->setPosition({m_size.width / 2.f, 68.f});
        m_contentNode->addChild(info2);
    }
    else if (m_currentTab == Tab::Icons) {
        this->addSharpToggle(menu, leftX,  194.f, "Unlock Icons",    ModState::unlockIcons(),     menu_selector(ModMenuPopup::onToggleUnlockIcons));
        this->addSharpToggle(menu, rightX, 194.f, "Unlock Colors",   ModState::unlockColors(),    menu_selector(ModMenuPopup::onToggleUnlockColors));

        auto div1 = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
        div1->setPosition({20.f, 172.f});
        m_contentNode->addChild(div1);

        this->addSharpToggle(menu, leftX,  150.f, "Physics Display", ModState::physicsDisplay(),  menu_selector(ModMenuPopup::onTogglePhysicsDisplay));
        this->addSharpToggle(menu, rightX, 150.f, "Dual Inspector",  ModState::dualInspector(),   menu_selector(ModMenuPopup::onToggleDualInspector));
        this->addSharpToggle(menu, leftX,  122.f, "Cheat Indicator", ModState::cheatIndicator(),  menu_selector(ModMenuPopup::onToggleCheatIndicator));

        auto div2 = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
        div2->setPosition({20.f, 100.f});
        m_contentNode->addChild(div2);

        this->addSharpToggle(menu, leftX,  76.f, "No Particles",    ModState::noParticles(),     menu_selector(ModMenuPopup::onToggleNoParticles));
        this->addSharpToggle(menu, rightX, 76.f, "No Screen Shake", ModState::noShake(),         menu_selector(ModMenuPopup::onToggleNoShake));
        this->addSharpToggle(menu, leftX,  48.f, "No Death Effect", ModState::noDeathEffect(),   menu_selector(ModMenuPopup::onToggleNoDeathEffect));
        this->addSharpToggle(menu, rightX, 48.f, "Instant Restart", ModState::instantRestart(),  menu_selector(ModMenuPopup::onToggleInstantRestart));

        auto iconHint = CCLabelBMFont::create("Reopen the Icon Kit after toggling unlocks to refresh.", "chatFont.fnt");
        iconHint->setScale(0.62f);
        iconHint->setColor({170, 175, 182});
        iconHint->setPosition({m_size.width / 2.f, 18.f});
        m_contentNode->addChild(iconHint);
    }
    else {
        auto colorLbl = CCLabelBMFont::create("ACCENT", "bigFont.fnt");
        colorLbl->setScale(0.28f);
        colorLbl->setAnchorPoint({0.f, 0.5f});
        colorLbl->setColor({195, 200, 208});
        colorLbl->setPosition({22.f, 200.f});
        m_contentNode->addChild(colorLbl);

        int selAccent = ModState::getAccentIndex();
        for (size_t i = 0; i < ModState::ACCENTS.size(); ++i) {
            auto c = ModState::ACCENTS[i].color;
            auto sw = CCLayerColor::create({c.r, c.g, c.b, 245}, 22.f, 16.f);
            sw->ignoreAnchorPointForPosition(false);
            sw->setAnchorPoint({0.5f, 0.5f});
            this->addHairlineBorder(
                sw, 0.f, 0.f, 22.f, 16.f,
                static_cast<int>(i) == selAccent ? ccColor3B{255, 255, 255} : ccColor3B{30, 30, 35},
                static_cast<int>(i) == selAccent ? 255 : 180
            );
            auto btn = CCMenuItemSpriteExtra::create(sw, this, menu_selector(ModMenuPopup::onSelectAccent));
            btn->setTag(static_cast<int>(i));
            btn->setPosition({108.f + static_cast<float>(i) * 40.f, 200.f});
            menu->addChild(btn);
        }

        auto opLbl = CCLabelBMFont::create(fmt::format("OPACITY: {}%", ModState::getOpacityPercent()).c_str(), "bigFont.fnt");
        opLbl->setScale(0.28f);
        opLbl->setAnchorPoint({0.f, 0.5f});
        opLbl->setColor({210, 215, 222});
        opLbl->setPosition({22.f, 170.f});
        m_contentNode->addChild(opLbl);

        this->addSharpButton(menu, 152.f, 170.f, 26.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeOpacity), -10);
        this->addSharpButton(menu, 184.f, 170.f, 26.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeOpacity),  10);

        auto szLbl = CCLabelBMFont::create(fmt::format("BTN SIZE: {:.1f}x", ModState::getButtonScale()).c_str(), "bigFont.fnt");
        szLbl->setScale(0.28f);
        szLbl->setAnchorPoint({0.f, 0.5f});
        szLbl->setColor({210, 215, 222});
        szLbl->setPosition({234.f, 170.f});
        m_contentNode->addChild(szLbl);

        this->addSharpButton(menu, 368.f, 170.f, 26.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeBtnScale), -1);
        this->addSharpButton(menu, 400.f, 170.f, 26.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeBtnScale),  1);

        this->addSharpToggle(menu, leftX, 142.f, "Move Button Anywhere", ModState::freeMoveButton(), menu_selector(ModMenuPopup::onToggleFreeMove));

        auto curCorner = ModState::getButtonCorner();
        this->addSharpButton(menu, 280.f, 142.f, 38.f, 20.f, "TR", curCorner == ModState::Corner::TopRight,    menu_selector(ModMenuPopup::onSelectCorner), 0);
        this->addSharpButton(menu, 322.f, 142.f, 38.f, 20.f, "TL", curCorner == ModState::Corner::TopLeft,     menu_selector(ModMenuPopup::onSelectCorner), 1);
        this->addSharpButton(menu, 364.f, 142.f, 38.f, 20.f, "BR", curCorner == ModState::Corner::BottomRight, menu_selector(ModMenuPopup::onSelectCorner), 2);
        this->addSharpButton(menu, 406.f, 142.f, 38.f, 20.f, "BL", curCorner == ModState::Corner::BottomLeft,  menu_selector(ModMenuPopup::onSelectCorner), 3);

        constexpr std::array<char const*, 9> keys = {
            "show-in-main-menu",
            "show-in-pause-menu",
            "show-in-editor-pause",
            "show-in-level-info",
            "show-in-level-select",
            "show-in-garage",
            "show-in-level-browser",
            "show-in-creator",
            "show-in-edit-level"
        };

        this->addSharpToggle(menu, leftX,  114.f, "Main Menu",    ModState::shouldShowButton(keys[0]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 0);
        this->addSharpToggle(menu, rightX, 114.f, "Pause Menu",   ModState::shouldShowButton(keys[1]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 1);
        this->addSharpToggle(menu, leftX,   90.f, "Editor Pause", ModState::shouldShowButton(keys[2]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 2);
        this->addSharpToggle(menu, rightX,  90.f, "Level Info",   ModState::shouldShowButton(keys[3]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 3);
        this->addSharpToggle(menu, leftX,   66.f, "Level Select", ModState::shouldShowButton(keys[4]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 4);
        this->addSharpToggle(menu, rightX,  66.f, "Garage Icons", ModState::shouldShowButton(keys[5]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 5);
        this->addSharpToggle(menu, leftX,   42.f, "Lvl Browser",  ModState::shouldShowButton(keys[6]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 6);
        this->addSharpToggle(menu, rightX,  42.f, "Creator",      ModState::shouldShowButton(keys[7]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 7);
        this->addSharpToggle(menu, leftX,   18.f, "Edit Level",   ModState::shouldShowButton(keys[8]), menu_selector(ModMenuPopup::onToggleMenuVis), false, 8);

        this->addSharpButton(menu, 352.f, 18.f, 130.f, 20.f, "RESET DEFAULTS", false, menu_selector(ModMenuPopup::onResetDefaults));
    }
}

void ModMenuPopup::onTabSelect(CCObject* sender) {
    this->switchTab(static_cast<Tab>(sender->getTag()));
}

void ModMenuPopup::onCloseCustom(CCObject*) {
    this->onClose(nullptr);
}

// Player
void ModMenuPopup::onToggleNoclip(CCObject*)         { ModState::setBool("noclip", !ModState::noclip()); this->buildTabContent(); }
void ModMenuPopup::onToggleSafeMode(CCObject*)       { ModState::setBool("safe-mode", !ModState::safeMode()); this->buildTabContent(); }
void ModMenuPopup::onToggleAutoSafeMode(CCObject*)   { ModState::setBool("auto-safe-mode", !ModState::autoSafeMode()); this->buildTabContent(); }
void ModMenuPopup::onToggleSpeedhack(CCObject*)      { ModState::setBool("speedhack", !ModState::speedhack()); this->buildTabContent(); }
void ModMenuPopup::onToggleSpeedhackAudio(CCObject*) { ModState::setBool("speedhack-audio", !ModState::speedhackAudio()); this->buildTabContent(); }
void ModMenuPopup::onTogglePhysics21(CCObject*)      { ModState::setBool("physics-21", !ModState::physics21()); this->buildTabContent(); }

void ModMenuPopup::onOpenNoclipSettings(CCObject*) {
    if (auto popup = NoclipSettingsPopup::create()) {
        popup->show();
    }
}

void ModMenuPopup::onStepSpeed(CCObject* sender) {
    float delta = static_cast<float>(sender->getTag()) / 100.f;
    ModState::setSpeedMultiplier(ModState::getSpeedMultiplier() + delta);
    this->buildTabContent();
}

void ModMenuPopup::onApplyTypedSpeed(CCObject*) {
    if (!m_speedInput) return;
    std::string raw = m_speedInput->getString();
    float parsed = static_cast<float>(std::atof(raw.c_str()));
    if (parsed > 0.f) {
        ModState::setSpeedMultiplier(parsed);
    }
    this->buildTabContent();
}

void ModMenuPopup::onSetSpeedPreset(CCObject* sender) {
    float speed = static_cast<float>(sender->getTag()) / 100.f;
    ModState::setSpeedMultiplier(speed);
    this->buildTabContent();
}

// Replay
void ModMenuPopup::onSetReplayMode(CCObject* sender) { ReplayBot::setMode(static_cast<ReplayBot::Mode>(sender->getTag())); this->buildTabContent(); }
void ModMenuPopup::onToggleCheckpointSync(CCObject*) { ReplayBot::setCheckpointSync(!ReplayBot::isCheckpointSyncEnabled()); this->buildTabContent(); }
void ModMenuPopup::onReplaySave(CCObject*)           { ReplayBot::saveCurrentLevel(); this->buildTabContent(); }
void ModMenuPopup::onReplayLoad(CCObject*)           { ReplayBot::loadCurrentLevel(); this->buildTabContent(); }
void ModMenuPopup::onReplayClear(CCObject*)          { ReplayBot::clear(); this->buildTabContent(); }

void ModMenuPopup::onOpenMacroManager(CCObject*) {
    if (auto popup = MacroListPopup::create()) {
        popup->show();
    }
}

void ModMenuPopup::onOpenReplayEditor(CCObject*) {
    if (auto popup = ReplayEditorPopup::create()) {
        popup->show();
    }
}

// Editor
void ModMenuPopup::onToggleVerifyHack(CCObject*) { ModState::setBool("verify-hack", !ModState::verifyHack()); this->buildTabContent(); }
void ModMenuPopup::onToggleCopyHack(CCObject*)   { ModState::setBool("copy-hack", !ModState::copyHack()); this->buildTabContent(); }

// Visual
void ModMenuPopup::onToggleHitboxes(CCObject*)       { ModState::setBool("show-hitboxes", !ModState::showHitboxes()); this->buildTabContent(); }
void ModMenuPopup::onToggleInputIndicator(CCObject*) { ModState::setBool("input-indicator", !ModState::inputIndicator()); this->buildTabContent(); }
void ModMenuPopup::onToggleNoWavePulse(CCObject*)    { ModState::setBool("no-wave-pulse", !ModState::noWavePulse()); this->buildTabContent(); }
void ModMenuPopup::onToggleNoCircles(CCObject*)      { ModState::setBool("no-circles", !ModState::noCircles()); this->buildTabContent(); }
void ModMenuPopup::onToggleNoRespawnBlink(CCObject*) { ModState::setBool("no-respawn-blink", !ModState::noRespawnBlink()); this->buildTabContent(); }

void ModMenuPopup::onOpenHitboxSettings(CCObject*) {
    if (auto popup = HitboxSettingsPopup::create()) {
        popup->show();
    }
}

void ModMenuPopup::onChangeWaveThickness(CCObject* sender) {
    float delta = sender->getTag() > 0 ? 0.1f : -0.1f;
    ModState::setWaveThickness(ModState::getWaveThickness() + delta);
    this->buildTabContent();
}

// Labels
void ModMenuPopup::onToggleLabelAttempt(CCObject*)      { ModState::setBool("label-attempt", !ModState::labelAttempt()); this->buildTabContent(); }
void ModMenuPopup::onToggleLabelBestRun(CCObject*)      { ModState::setBool("label-best-run", !ModState::labelBestRun()); this->buildTabContent(); }
void ModMenuPopup::onToggleLabelNoclipAcc(CCObject*)    { ModState::setBool("label-noclip-acc", !ModState::labelNoclipAcc()); this->buildTabContent(); }
void ModMenuPopup::onToggleLabelNoclipDeaths(CCObject*) { ModState::setBool("label-noclip-deaths", !ModState::labelNoclipDeaths()); this->buildTabContent(); }

// Icons & QOL
void ModMenuPopup::onToggleUnlockIcons(CCObject*)    { ModState::setBool("unlock-icons", !ModState::unlockIcons()); this->buildTabContent(); }
void ModMenuPopup::onToggleUnlockColors(CCObject*)   { ModState::setBool("unlock-colors", !ModState::unlockColors()); this->buildTabContent(); }
void ModMenuPopup::onTogglePhysicsDisplay(CCObject*) { ModState::setBool("physics-display", !ModState::physicsDisplay()); this->buildTabContent(); }
void ModMenuPopup::onToggleDualInspector(CCObject*)  { ModState::setBool("dual-inspector", !ModState::dualInspector()); this->buildTabContent(); }
void ModMenuPopup::onToggleCheatIndicator(CCObject*) { ModState::setBool("cheat-indicator", !ModState::cheatIndicator()); this->buildTabContent(); }
void ModMenuPopup::onToggleNoParticles(CCObject*)    { ModState::setBool("no-particles", !ModState::noParticles()); this->buildTabContent(); }
void ModMenuPopup::onToggleNoShake(CCObject*)        { ModState::setBool("no-shake", !ModState::noShake()); this->buildTabContent(); }
void ModMenuPopup::onToggleNoDeathEffect(CCObject*)  { ModState::setBool("no-death-effect", !ModState::noDeathEffect()); this->buildTabContent(); }
void ModMenuPopup::onToggleInstantRestart(CCObject*) { ModState::setBool("instant-restart", !ModState::instantRestart()); this->buildTabContent(); }

// Settings
void ModMenuPopup::onSelectAccent(CCObject* sender) {
    ModState::setAccentIndex(sender->getTag());
    this->rebuildFrame();
    this->rebuildTabs();
    this->buildTabContent();
    refreshCornerButtons();
}

void ModMenuPopup::onChangeOpacity(CCObject* sender) {
    ModState::setOpacityPercent(ModState::getOpacityPercent() + sender->getTag());
    this->rebuildFrame();
    this->rebuildTabs();
    this->buildTabContent();
    refreshCornerButtons();
}

void ModMenuPopup::onChangeBtnScale(CCObject* sender) {
    float delta = sender->getTag() > 0 ? 0.1f : -0.1f;
    ModState::setButtonScale(ModState::getButtonScale() + delta);
    this->buildTabContent();
    refreshCornerButtons();
}

void ModMenuPopup::onToggleFreeMove(CCObject*) {
    ModState::setFreeMoveButton(!ModState::freeMoveButton());
    this->buildTabContent();
    refreshCornerButtons();
}

void ModMenuPopup::onSelectCorner(CCObject* sender) {
    ModState::setButtonCorner(static_cast<ModState::Corner>(sender->getTag()));
    if (!ModState::freeMoveButton()) {
        this->buildTabContent();
        refreshCornerButtons();
        return;
    }
    auto pos = ModState::getCornerPosition(ModState::getButtonCorner(), 14.f * ModState::getButtonScale(), 10.f);
    ModState::setCustomButtonPos(pos);
    this->buildTabContent();
    refreshCornerButtons();
}

void ModMenuPopup::onToggleMenuVis(CCObject* sender) {
    constexpr std::array<char const*, 9> keys = {
        "show-in-main-menu",
        "show-in-pause-menu",
        "show-in-editor-pause",
        "show-in-level-info",
        "show-in-level-select",
        "show-in-garage",
        "show-in-level-browser",
        "show-in-creator",
        "show-in-edit-level"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        bool cur = Mod::get()->getSettingValue<bool>(keys[tag]);
        Mod::get()->setSettingValue<bool>(keys[tag], !cur);
    }
    this->buildTabContent();
    refreshCornerButtons();
}

void ModMenuPopup::onResetDefaults(CCObject*) {
    ModState::resetUIToDefaults();
    this->rebuildFrame();
    this->rebuildTabs();
    this->buildTabContent();
    refreshCornerButtons();
}
