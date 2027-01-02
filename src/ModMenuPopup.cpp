#include "ModMenuPopup.hpp"
#include "MegaHackPCMenu.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"
#include "Clickbot.hpp"
#include "MacroListPopup.hpp"
#include "ReplayEditorPopup.hpp"
#include "NoclipSettingsPopup.hpp"
#include "HitboxSettingsPopup.hpp"

#include <array>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fmt/format.h>
#include <string>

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

#ifdef GEODE_IS_DESKTOP
    // Scale up slightly on desktop so the mobile-style tabbed menu is easy to read
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    float fitScale = std::min({
        1.16f,
        (winSize.width * 0.94f) / 460.f,
        (winSize.height * 0.92f) / 278.f
    });
    if (fitScale > 1.0f) {
        m_mainLayer->setScale(fitScale);
    }
#endif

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

int ModMenuPopup::getPageCountForCurrentTab() const {
    switch (m_currentTab) {
        case Tab::Player:   return 3;
        case Tab::Replay:   return 2;
        case Tab::Visual:   return 3;
        case Tab::Editor:   return 2;
        case Tab::Labels:   return 2;
        case Tab::Icons:    return 2;
        case Tab::Settings: return 2;
        default:            return 1;
    }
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

    auto ver = CCLabelBMFont::create("v1.6.2", "chatFont.fnt");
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

void ModMenuPopup::addPager(CCMenu* menu, int totalPages) {
    if (totalPages <= 1) return;
    this->addSharpButton(menu, 368.f, 18.f, 26.f, 18.f, "<", m_tabPage > 0, menu_selector(ModMenuPopup::onChangePage), -1);
    auto pageLbl = CCLabelBMFont::create(fmt::format("{}/{}", m_tabPage + 1, totalPages).c_str(), "bigFont.fnt");
    pageLbl->setScale(0.24f);
    pageLbl->setColor(ModState::getAccentColor());
    pageLbl->setPosition({400.f, 18.f});
    m_contentNode->addChild(pageLbl);
    this->addSharpButton(menu, 432.f, 18.f, 26.f, 18.f, ">", m_tabPage < totalPages - 1, menu_selector(ModMenuPopup::onChangePage), 1);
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
    text->setScale(0.29f);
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
    lbl->setScale(0.25f);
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

void ModMenuPopup::switchTab(Tab tab, int page) {
    m_currentTab = tab;
    m_tabPage = std::clamp(page, 0, this->getPageCountForCurrentTab() - 1);
    m_uiDropdownOpen = false;
    m_clickPackDropdownOpen = false;
    this->rebuildTabs();
    this->buildTabContent();
}

void ModMenuPopup::buildTabContent() {
    m_contentNode->removeAllChildren();
    m_speedLabel = nullptr;
    m_speedInput = nullptr;
    m_searchInput = nullptr;
    m_replayStatusLabel = nullptr;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    constexpr float leftX = 30.f;
    constexpr float rightX = 242.f;
    constexpr float row1 = 192.f;

    if (m_currentTab == Tab::Player) {
        if (m_tabPage == 0) {
            bool safeEff = ModState::isSafeModeEffective();
            this->addSharpToggle(menu, leftX,  194.f, "Noclip", ModState::noclip(), menu_selector(ModMenuPopup::onToggleNoclip), true);
            this->addSharpButton(menu, 124.f,  194.f, 20.f, 18.f, "+", false, menu_selector(ModMenuPopup::onOpenNoclipSettings));

            this->addSharpToggle(menu, rightX, 194.f, safeEff ? "Safe Mode (ON)" : "Safe Mode", safeEff, menu_selector(ModMenuPopup::onToggleSafeMode));
            this->addSharpToggle(menu, leftX,  166.f, "Speedhack",       ModState::speedhack(),      menu_selector(ModMenuPopup::onToggleSpeedhack), true);
            this->addSharpToggle(menu, rightX, 166.f, "Auto Safe Mode",  ModState::autoSafeMode(),   menu_selector(ModMenuPopup::onToggleAutoSafeMode));
            this->addSharpToggle(menu, leftX,  138.f, "Audio Sync",      ModState::speedhackAudio(), menu_selector(ModMenuPopup::onToggleSpeedhackAudio));
            this->addSharpToggle(menu, rightX, 138.f, "2.1 Physics",     ModState::physics21(),      menu_selector(ModMenuPopup::onTogglePhysics21), true);

            auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
            div->setPosition({20.f, 114.f});
            m_contentNode->addChild(div);

            m_speedLabel = CCLabelBMFont::create(fmt::format("SPEED: {:.2f}x", ModState::getSpeedMultiplier()).c_str(), "bigFont.fnt");
            m_speedLabel->setScale(0.29f);
            m_speedLabel->setAnchorPoint({0.f, 0.5f});
            m_speedLabel->setColor(ModState::getAccentColor());
            m_speedLabel->setPosition({24.f, 88.f});
            m_contentNode->addChild(m_speedLabel);

            this->addSharpButton(menu, 166.f, 88.f, 38.f, 20.f, "-.05", false, menu_selector(ModMenuPopup::onStepSpeed), -5);
            this->addSharpButton(menu, 210.f, 88.f, 38.f, 20.f, "+.05", false, menu_selector(ModMenuPopup::onStepSpeed),  5);

            m_speedInput = TextInput::create(98.f, "0.01 - 10");
            m_speedInput->setScale(0.76f);
            m_speedInput->setPosition({302.f, 88.f});
            m_speedInput->setString(fmt::format("{:.2f}", ModState::getSpeedMultiplier()));
            m_contentNode->addChild(m_speedInput, 6);

            this->addSharpButton(menu, 396.f, 88.f, 64.f, 20.f, "APPLY", true, menu_selector(ModMenuPopup::onApplyTypedSpeed));

            constexpr std::array<float, 5> presets = {0.25f, 0.5f, 0.75f, 1.5f, 2.0f};
            float startX = m_size.width / 2.f - 152.f;
            float curSpeed = ModState::getSpeedMultiplier();

            for (size_t i = 0; i < presets.size(); ++i) {
                float speed = presets[i];
                auto label = fmt::format("{:.2f}x", speed);
                if (label.ends_with("0x") && !label.ends_with(".00x")) {
                    label.pop_back(); label.pop_back(); label.push_back('x');
                }
                this->addSharpButton(menu, startX + static_cast<float>(i) * 76.f, 50.f, 66.f, 22.f, label.c_str(), std::abs(curSpeed - speed) < 0.005f, menu_selector(ModMenuPopup::onSetSpeedPreset), static_cast<int>(speed * 100.f));
            }
        } else if (m_tabPage == 1) {
            this->addSharpToggle(menu, leftX,  196.f, "Instant Restart",   ModState::instantRestart(),  menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 0);
            this->addSharpToggle(menu, rightX, 196.f, "Confirm Restart",   ModState::confirmRestart(),  menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 1);
            this->addSharpToggle(menu, leftX,  172.f, "Confirm Practice",  ModState::confirmPractice(), menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 2);
            this->addSharpToggle(menu, rightX, 172.f, "No New Best Popup", ModState::noNewBestPopup(),  menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 3);
            this->addSharpToggle(menu, leftX,  148.f, "Hide Pause Btn",    ModState::hidePauseButton(), menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 4);
            this->addSharpToggle(menu, rightX, 148.f, "Auto LDM",          ModState::autoLDM(),         menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 5);

            auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
            div->setPosition({20.f, 128.f});
            m_contentNode->addChild(div);

            this->addSharpToggle(menu, leftX,  108.f, "Force Ghost",       ModState::forceGhost(),      menu_selector(ModMenuPopup::onTogglePlayerFlag), true,  6);
            this->addSharpToggle(menu, rightX, 108.f, "Force Trail",       ModState::forceTrail(),      menu_selector(ModMenuPopup::onTogglePlayerFlag), true,  7);
            this->addSharpToggle(menu, leftX,   84.f, "No Ship Fire",      ModState::noShipFire(),      menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 8);
            this->addSharpToggle(menu, rightX,  84.f, "No Robot Fire",     ModState::noRobotFire(),     menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 9);
            this->addSharpToggle(menu, leftX,   60.f, "No Dash Fire",      ModState::noDashFire(),      menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 10);
            this->addSharpToggle(menu, rightX,  60.f, "No Spider Dash",    ModState::noSpiderDash(),    menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 11);
            this->addSharpToggle(menu, leftX,   36.f, "No Static Camera",  ModState::noStaticCamera(),  menu_selector(ModMenuPopup::onTogglePlayerFlag), true,  12);
            this->addSharpToggle(menu, rightX,  36.f, "Instant Mirror",    ModState::instantMirror(),   menu_selector(ModMenuPopup::onTogglePlayerFlag), true,  13);
        } else {
            this->addSharpToggle(menu, leftX,  194.f, "Auto Practice Mode", ModState::autoPractice(),     menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 14);
            this->addSharpToggle(menu, rightX, 194.f, "Cond. Auto-Retry",   ModState::condAutoRetry(),    menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 15);
            this->addSharpToggle(menu, leftX,  164.f, "Pause Countdown",    ModState::pauseCountdown(),   menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 16);
            this->addSharpToggle(menu, rightX, 164.f, "StartPos Switcher",  ModState::startPosSwitcher(), menu_selector(ModMenuPopup::onTogglePlayerFlag), false, 17);
            this->addSharpToggle(menu, leftX,  134.f, "Coins in Practice",  ModState::coinsInPractice(),  menu_selector(ModMenuPopup::onTogglePlayerFlag), true,  18);
            this->addSharpToggle(menu, rightX, 134.f, "No Reverse Portal",  ModState::noReversePortal(),  menu_selector(ModMenuPopup::onTogglePlayerFlag), true,  19);

            auto note = CCLabelBMFont::create("Cond. Auto-Retry skips respawn delay on runs under 10%.", "chatFont.fnt");
            note->setScale(0.66f);
            note->setColor({170, 175, 182});
            note->setPosition({m_size.width / 2.f, 76.f});
            m_contentNode->addChild(note);
        }
        this->addPager(menu, 3);
    }
    else if (m_currentTab == Tab::Replay) {
        if (m_tabPage == 0) {
            auto mode = ReplayBot::getMode();
            this->addSharpButton(menu, 88.f,  row1, 118.f, 28.f, "OFF",    mode == ReplayBot::Mode::Off,    menu_selector(ModMenuPopup::onSetReplayMode), 0);
            this->addSharpButton(menu, 230.f, row1, 118.f, 28.f, "RECORD", mode == ReplayBot::Mode::Record, menu_selector(ModMenuPopup::onSetReplayMode), 1);
            this->addSharpButton(menu, 372.f, row1, 118.f, 28.f, "PLAY",   mode == ReplayBot::Mode::Play,   menu_selector(ModMenuPopup::onSetReplayMode), 2, true);

            this->addSharpToggle(menu, leftX, row1 - 46.f, "Practice Checkpoint Sync", ReplayBot::isCheckpointSyncEnabled(), menu_selector(ModMenuPopup::onToggleCheckpointSync));

            m_replayStatusLabel = CCLabelBMFont::create(ReplayBot::getStatusText().c_str(), "chatFont.fnt");
            m_replayStatusLabel->setScale(0.80f);
            m_replayStatusLabel->setColor(ModState::getAccentColor());
            m_replayStatusLabel->setPosition({m_size.width / 2.f, row1 - 80.f});
            m_contentNode->addChild(m_replayStatusLabel);

            this->addSharpButton(menu, 62.f,  row1 - 118.f, 74.f, 26.f, "SAVE",   false, menu_selector(ModMenuPopup::onReplaySave));
            this->addSharpButton(menu, 146.f, row1 - 118.f, 74.f, 26.f, "LOAD",   false, menu_selector(ModMenuPopup::onReplayLoad));
            this->addSharpButton(menu, 230.f, row1 - 118.f, 74.f, 26.f, "MACROS", true,  menu_selector(ModMenuPopup::onOpenMacroManager));
            this->addSharpButton(menu, 314.f, row1 - 118.f, 74.f, 26.f, "EDIT",   true,  menu_selector(ModMenuPopup::onOpenReplayEditor));
            this->addSharpButton(menu, 398.f, row1 - 118.f, 74.f, 26.f, "CLEAR",  false, menu_selector(ModMenuPopup::onReplayClear));

            auto note = CCLabelBMFont::create("Auto-off on complete. Default: Level_(Levelname).shreplay", "chatFont.fnt");
            note->setScale(0.62f);
            note->setAnchorPoint({0.f, 0.5f});
            note->setColor({170, 175, 182});
            note->setPosition({22.f, 18.f});
            m_contentNode->addChild(note);
        } else {
            this->addSharpToggle(menu, leftX,  196.f, "Enable Clickbot",  ModState::clickbot(),           menu_selector(ModMenuPopup::onToggleClickbotFlag), false, 0);
            this->addSharpToggle(menu, rightX, 196.f, "Release Sounds",   ModState::clickbotRelease(),    menu_selector(ModMenuPopup::onToggleClickbotFlag), false, 1);
            this->addSharpToggle(menu, leftX,  168.f, "Replay Only",      ModState::clickbotReplayOnly(), menu_selector(ModMenuPopup::onToggleClickbotFlag), false, 2);

            // Clickpack dropdown selector
            auto pLbl = CCLabelBMFont::create("PACK:", "bigFont.fnt");
            pLbl->setScale(0.27f);
            pLbl->setAnchorPoint({0.f, 0.5f});
            pLbl->setColor({220, 225, 232});
            pLbl->setPosition({24.f, 138.f});
            m_contentNode->addChild(pLbl);

            m_clickPackOptions = Clickbot::getAvailablePacks();
            std::string selectedPack = Clickbot::getSelectedPack();
            std::string shortPack = selectedPack.size() > 16 ? (selectedPack.substr(0, 13) + "...") : selectedPack;
            std::string dropLbl = fmt::format("{}  {}", shortPack, m_clickPackDropdownOpen ? "^" : "v");
            this->addSharpButton(menu, 184.f, 138.f, 196.f, 22.f, dropLbl.c_str(), m_clickPackDropdownOpen, menu_selector(ModMenuPopup::onToggleClickPackDropdown));
            this->addSharpButton(menu, 360.f, 138.f, 126.f, 22.f, "RELOAD PACKS", true, menu_selector(ModMenuPopup::onReloadClickbotPacks));

            auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
            div->setPosition({20.f, 118.f});
            m_contentNode->addChild(div);

            auto volLbl = CCLabelBMFont::create(fmt::format("VOLUME: {}%", static_cast<int>(ModState::getClickbotVolume() * 100.f + 0.5f)).c_str(), "bigFont.fnt");
            volLbl->setScale(0.27f);
            volLbl->setAnchorPoint({0.f, 0.5f});
            volLbl->setColor(ModState::getAccentColor());
            volLbl->setPosition({24.f, 94.f});
            m_contentNode->addChild(volLbl);
            this->addSharpButton(menu, 178.f, 94.f, 30.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeClickbotVolume), -10);
            this->addSharpButton(menu, 214.f, 94.f, 30.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeClickbotVolume),  10);

            auto ptLbl = CCLabelBMFont::create(fmt::format("PITCH: {}%", static_cast<int>(ModState::getClickbotPitchVar() * 100.f + 0.5f)).c_str(), "bigFont.fnt");
            ptLbl->setScale(0.27f);
            ptLbl->setAnchorPoint({0.f, 0.5f});
            ptLbl->setColor(ModState::getAccentColor());
            ptLbl->setPosition({252.f, 94.f});
            m_contentNode->addChild(ptLbl);
            this->addSharpButton(menu, 382.f, 94.f, 30.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeClickbotPitch), -2);
            this->addSharpButton(menu, 418.f, 94.f, 30.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeClickbotPitch),  2);

            auto packLbl = CCLabelBMFont::create(Clickbot::getPackSummary().c_str(), "chatFont.fnt");
            packLbl->setScale(0.74f);
            packLbl->setColor({220, 225, 232});
            packLbl->setPosition({m_size.width / 2.f, 56.f});
            m_contentNode->addChild(packLbl);

            auto tip = CCLabelBMFont::create("Add folders in Geode/config/special.superhack/clicks/<PackName>/", "chatFont.fnt");
            tip->setScale(0.56f);
            tip->setAnchorPoint({0.f, 0.5f});
            tip->setColor({170, 175, 182});
            tip->setPosition({22.f, 18.f});
            m_contentNode->addChild(tip);

            if (m_clickPackDropdownOpen && !m_clickPackOptions.empty()) {
                auto dropMenu = CCMenu::create();
                dropMenu->setPosition({0.f, 0.f});
                m_contentNode->addChild(dropMenu, 50);

                constexpr float optW = 196.f;
                constexpr float optH = 19.f;
                constexpr float dropX = 184.f;
                constexpr float topOptY = 115.f;
                size_t maxShow = std::min<size_t>(m_clickPackOptions.size(), 5);
                auto accent = ModState::getAccentColor();

                auto panelH = optH * static_cast<float>(maxShow) + 4.f;
                auto panelBg = CCLayerColor::create({20, 22, 26, 250}, optW, panelH);
                panelBg->setPosition({dropX - optW / 2.f, topOptY + optH / 2.f - panelH + 2.f});
                m_contentNode->addChild(panelBg, 49);
                this->addHairlineBorder(panelBg, 0.f, 0.f, optW, panelH, accent, 220);

                for (size_t i = 0; i < maxShow; ++i) {
                    auto const& optName = m_clickPackOptions[i];
                    bool selected = (optName == selectedPack);
                    float oy = topOptY - static_cast<float>(i) * optH;
                    auto row = CCLayerColor::create(
                        selected ? ccColor4B{accent.r, accent.g, accent.b, 85} : ccColor4B{0, 0, 0, 0},
                        optW - 2.f, optH - 1.f
                    );
                    row->ignoreAnchorPointForPosition(false);
                    row->setAnchorPoint({0.5f, 0.5f});

                    std::string rowText = optName.size() > 20 ? (optName.substr(0, 17) + "...") : optName;
                    auto lbl = CCLabelBMFont::create(rowText.c_str(), "bigFont.fnt");
                    lbl->setScale(0.22f);
                    lbl->setColor(selected ? ccColor3B{250, 252, 255} : ccColor3B{195, 200, 208});
                    lbl->setPosition({(optW - 2.f) / 2.f, (optH - 1.f) / 2.f});
                    row->addChild(lbl);

                    auto optBtn = CCMenuItemSpriteExtra::create(row, this, menu_selector(ModMenuPopup::onSelectClickPack));
                    optBtn->setTag(static_cast<int>(i));
                    optBtn->setPosition({dropX, oy});
                    dropMenu->addChild(optBtn);
                }
            }
        }
        this->addPager(menu, 2);
    }
    else if (m_currentTab == Tab::Editor) {
        if (m_tabPage == 0) {
            this->addSharpToggle(menu, leftX,  194.f, "Verify Hack",         ModState::verifyHack(),        menu_selector(ModMenuPopup::onToggleEditorFlag), false, 0);
            this->addSharpToggle(menu, rightX, 194.f, "Copy Hack",           ModState::copyHack(),          menu_selector(ModMenuPopup::onToggleEditorFlag), false, 1);
            this->addSharpToggle(menu, leftX,  166.f, "Slider Limit Bypass", ModState::sliderLimitBypass(), menu_selector(ModMenuPopup::onToggleEditorFlag), false, 2);
            this->addSharpToggle(menu, rightX, 166.f, "Custom Obj Limit",    ModState::customObjectLimit(), menu_selector(ModMenuPopup::onToggleEditorFlag), false, 3);
            this->addSharpToggle(menu, leftX,  138.f, "Free Scroll",         ModState::freeScroll(),        menu_selector(ModMenuPopup::onToggleEditorFlag), false, 4);
            this->addSharpToggle(menu, rightX, 138.f, "Show Triggers",       ModState::showTriggers(),      menu_selector(ModMenuPopup::onToggleEditorFlag), true,  5);
            this->addSharpToggle(menu, leftX,  110.f, "Force Obj Visible",   ModState::forceObjectVis(),    menu_selector(ModMenuPopup::onToggleEditorFlag), true,  6);
            this->addSharpToggle(menu, rightX, 110.f, "Hide Editor Btns",    ModState::hideEditorButtons(), menu_selector(ModMenuPopup::onToggleEditorFlag), false, 7);

            auto div = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
            div->setPosition({20.f, 84.f});
            m_contentNode->addChild(div);

            this->addSharpButton(menu, m_size.width / 2.f, 54.f, 178.f, 24.f, "RESET LEVEL PERCENT", false, menu_selector(ModMenuPopup::onResetEditorPercent));
        } else {
            this->addSharpToggle(menu, leftX,  194.f, "Editor Wave Trail", ModState::editorWaveTrail(), menu_selector(ModMenuPopup::onToggleEditorFlag), false, 8);
            this->addSharpToggle(menu, rightX, 194.f, "Show Object IDs",   ModState::showObjectIDs(),   menu_selector(ModMenuPopup::onToggleEditorFlag), false, 9);
            this->addSharpToggle(menu, leftX,  164.f, "Hide Editor Grid",  ModState::hideEditorGrid(),  menu_selector(ModMenuPopup::onToggleEditorFlag), false, 10);

            auto scLbl = CCLabelBMFont::create(fmt::format("OBJ SCALE: {:.1f}x", ModState::getEditorObjScale()).c_str(), "bigFont.fnt");
            scLbl->setScale(0.28f);
            scLbl->setAnchorPoint({0.f, 0.5f});
            scLbl->setColor(ModState::getAccentColor());
            scLbl->setPosition({24.f, 128.f});
            m_contentNode->addChild(scLbl);
            this->addSharpButton(menu, 184.f, 128.f, 28.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeEditorScale), -1);
            this->addSharpButton(menu, 220.f, 128.f, 28.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeEditorScale),  1);

            auto rotLbl = CCLabelBMFont::create(fmt::format("OBJ ROT: {} deg", ModState::getEditorObjRotation()).c_str(), "bigFont.fnt");
            rotLbl->setScale(0.28f);
            rotLbl->setAnchorPoint({0.f, 0.5f});
            rotLbl->setColor(ModState::getAccentColor());
            rotLbl->setPosition({24.f, 96.f});
            m_contentNode->addChild(rotLbl);
            this->addSharpButton(menu, 184.f, 96.f, 28.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeEditorRot), -15);
            this->addSharpButton(menu, 220.f, 96.f, 28.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeEditorRot),  15);

            this->addSharpButton(menu, 336.f, 128.f, 148.f, 24.f, "COPY OBJECT ID", false, menu_selector(ModMenuPopup::onCopyObjectID));
        }
        this->addPager(menu, 2);
    }
    else if (m_currentTab == Tab::Visual) {
        if (m_tabPage == 0) {
            this->addSharpToggle(menu, leftX,  192.f, "Show Hitboxes", ModState::showHitboxes(), menu_selector(ModMenuPopup::onToggleHitboxes));
            this->addSharpButton(menu, 184.f,  192.f, 20.f, 18.f, "+", false, menu_selector(ModMenuPopup::onOpenHitboxSettings));

            this->addSharpToggle(menu, rightX, 192.f, "Input Indicator",  ModState::inputIndicator(), menu_selector(ModMenuPopup::onToggleVisualFlag), false, 0);
            this->addSharpToggle(menu, leftX,  160.f, "No Wave Pulse",    ModState::noWavePulse(),    menu_selector(ModMenuPopup::onToggleVisualFlag), false, 1);
            this->addSharpToggle(menu, rightX, 160.f, "No Circles",       ModState::noCircles(),      menu_selector(ModMenuPopup::onToggleVisualFlag), false, 2);
            this->addSharpToggle(menu, leftX,  128.f, "No Respawn Blink", ModState::noRespawnBlink(), menu_selector(ModMenuPopup::onToggleVisualFlag), false, 3);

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
        } else if (m_tabPage == 1) {
            this->addSharpToggle(menu, leftX,  194.f, "RGB Icons",         ModState::rgbIcons(),          menu_selector(ModMenuPopup::onToggleVisualFlag), false, 4);
            this->addSharpToggle(menu, rightX, 194.f, "Icon Effects",      ModState::iconEffects(),       menu_selector(ModMenuPopup::onToggleVisualFlag), false, 5);
            this->addSharpToggle(menu, leftX,  164.f, "Transparent BG",    ModState::transparentBG(),     menu_selector(ModMenuPopup::onToggleVisualFlag), false, 6);
            this->addSharpToggle(menu, rightX, 164.f, "Transparent Lists", ModState::transparentLists(),  menu_selector(ModMenuPopup::onToggleVisualFlag), false, 7);
            this->addSharpToggle(menu, leftX,  134.f, "No Glow",           ModState::noGlow(),            menu_selector(ModMenuPopup::onToggleVisualFlag), false, 8);
            this->addSharpToggle(menu, rightX, 134.f, "Longer Trail",      ModState::longerTrail(),       menu_selector(ModMenuPopup::onToggleVisualFlag), false, 9);
            this->addSharpToggle(menu, leftX,  104.f, "Custom Death FX",   ModState::customDeathEffect(), menu_selector(ModMenuPopup::onToggleVisualFlag), false, 10);
            this->addSharpToggle(menu, rightX, 104.f, "No Lightning",      ModState::noLightning(),       menu_selector(ModMenuPopup::onToggleVisualFlag), false, 11);
        } else {
            this->addSharpToggle(menu, leftX,  194.f, "No Orb Pulse",     ModState::noOrbPulse(),     menu_selector(ModMenuPopup::onToggleVisualFlag), false, 12);
            this->addSharpToggle(menu, rightX, 194.f, "No Wave Trail",    ModState::noWaveTrail(),    menu_selector(ModMenuPopup::onToggleVisualFlag), false, 13);
            this->addSharpToggle(menu, leftX,  164.f, "Solid Wave Trail", ModState::solidWaveTrail(), menu_selector(ModMenuPopup::onToggleVisualFlag), false, 14);
            this->addSharpToggle(menu, rightX, 164.f, "No Transition",    ModState::noTransition(),   menu_selector(ModMenuPopup::onToggleVisualFlag), false, 15);

            auto trLbl = CCLabelBMFont::create(fmt::format("TRAIL OPACITY: {}%", ModState::getTrailOpacity()).c_str(), "bigFont.fnt");
            trLbl->setScale(0.29f);
            trLbl->setAnchorPoint({0.f, 0.5f});
            trLbl->setColor(ModState::getAccentColor());
            trLbl->setPosition({24.f, 122.f});
            m_contentNode->addChild(trLbl);

            this->addSharpButton(menu, 232.f, 122.f, 34.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeTrailOpacity), -10);
            this->addSharpButton(menu, 274.f, 122.f, 34.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeTrailOpacity),  10);
        }
        this->addPager(menu, 3);
    }
    else if (m_currentTab == Tab::Labels) {
        if (m_tabPage == 0) {
            this->addSharpToggle(menu, leftX,  194.f, "Attempt",          ModState::labelAttempt(),      menu_selector(ModMenuPopup::onToggleLabelFlag), false, 0);
            this->addSharpToggle(menu, rightX, 194.f, "Best Run",         ModState::labelBestRun(),      menu_selector(ModMenuPopup::onToggleLabelFlag), false, 1);
            this->addSharpToggle(menu, leftX,  164.f, "Noclip Accuracy",  ModState::labelNoclipAcc(),    menu_selector(ModMenuPopup::onToggleLabelFlag), false, 2);
            this->addSharpToggle(menu, rightX, 164.f, "Noclip Deaths",    ModState::labelNoclipDeaths(), menu_selector(ModMenuPopup::onToggleLabelFlag), false, 3);
            this->addSharpToggle(menu, leftX,  134.f, "FPS Counter",      ModState::labelFPS(),          menu_selector(ModMenuPopup::onToggleLabelFlag), false, 4);
            this->addSharpToggle(menu, rightX, 134.f, "CPS Counter",      ModState::labelCPS(),          menu_selector(ModMenuPopup::onToggleLabelFlag), false, 5);
            this->addSharpToggle(menu, leftX,  104.f, "TPS Counter",      ModState::labelTPS(),          menu_selector(ModMenuPopup::onToggleLabelFlag), false, 6);
            this->addSharpToggle(menu, rightX, 104.f, "% Accuracy",       ModState::labelPctAcc(),       menu_selector(ModMenuPopup::onToggleLabelFlag), false, 7);
        } else {
            this->addSharpToggle(menu, leftX,  196.f, "Best Percentage",  ModState::labelBestPct(),      menu_selector(ModMenuPopup::onToggleLabelFlag), false, 8);
            this->addSharpToggle(menu, rightX, 196.f, "Session Timer",    ModState::labelSessionTimer(), menu_selector(ModMenuPopup::onToggleLabelFlag), false, 9);
            this->addSharpToggle(menu, leftX,  170.f, "Total Deaths",     ModState::labelTotalDeaths(),  menu_selector(ModMenuPopup::onToggleLabelFlag), false, 10);
            this->addSharpToggle(menu, rightX, 170.f, "Run History",      ModState::labelRunHistory(),   menu_selector(ModMenuPopup::onToggleLabelFlag), false, 11);
            this->addSharpToggle(menu, leftX,  144.f, "Game Time",        ModState::labelGameTime(),     menu_selector(ModMenuPopup::onToggleLabelFlag), false, 12);
            this->addSharpToggle(menu, rightX, 144.f, "Level ID",         ModState::labelLevelID(),      menu_selector(ModMenuPopup::onToggleLabelFlag), false, 13);
            this->addSharpToggle(menu, leftX,  118.f, "Object Count",     ModState::labelObjCount(),     menu_selector(ModMenuPopup::onToggleLabelFlag), false, 14);
            this->addSharpToggle(menu, rightX, 118.f, "Current Mode",     ModState::labelGameMode(),     menu_selector(ModMenuPopup::onToggleLabelFlag), false, 15);
            this->addSharpToggle(menu, leftX,   92.f, "Current Speed",    ModState::labelSpeed(),        menu_selector(ModMenuPopup::onToggleLabelFlag), false, 16);
        }
        auto topLeft = CCLabelBMFont::create("All enabled labels stack in the top-left corner.", "chatFont.fnt");
        topLeft->setScale(0.62f);
        topLeft->setAnchorPoint({0.f, 0.5f});
        topLeft->setColor({170, 175, 182});
        topLeft->setPosition({22.f, 18.f});
        m_contentNode->addChild(topLeft);
        this->addPager(menu, 2);
    }
    else if (m_currentTab == Tab::Icons) {
        if (m_tabPage == 0) {
            this->addSharpToggle(menu, leftX,  194.f, "Unlock Icons",    ModState::unlockIcons(),     menu_selector(ModMenuPopup::onToggleIconFlag), false, 0);
            this->addSharpToggle(menu, rightX, 194.f, "Unlock Colors",   ModState::unlockColors(),    menu_selector(ModMenuPopup::onToggleIconFlag), false, 1);

            auto div1 = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
            div1->setPosition({20.f, 172.f});
            m_contentNode->addChild(div1);

            this->addSharpToggle(menu, leftX,  150.f, "Physics Display", ModState::physicsDisplay(),  menu_selector(ModMenuPopup::onToggleIconFlag), false, 2);
            this->addSharpToggle(menu, rightX, 150.f, "Dual Inspector",  ModState::dualInspector(),   menu_selector(ModMenuPopup::onToggleIconFlag), false, 3);
            this->addSharpToggle(menu, leftX,  122.f, "Cheat Indicator", ModState::cheatIndicator(),  menu_selector(ModMenuPopup::onToggleIconFlag), false, 4);

            auto div2 = CCLayerColor::create({140, 145, 152, 60}, m_size.width - 40.f, 1.f);
            div2->setPosition({20.f, 100.f});
            m_contentNode->addChild(div2);

            this->addSharpToggle(menu, leftX,  76.f, "No Particles",    ModState::noParticles(),     menu_selector(ModMenuPopup::onToggleIconFlag), false, 5);
            this->addSharpToggle(menu, rightX, 76.f, "No Camera Shake", ModState::noShake(),         menu_selector(ModMenuPopup::onToggleIconFlag), false, 6);
            this->addSharpToggle(menu, leftX,  48.f, "No Death Effect", ModState::noDeathEffect(),   menu_selector(ModMenuPopup::onToggleIconFlag), false, 7);
            this->addSharpToggle(menu, rightX, 48.f, "No Shaders",      ModState::noShaders(),       menu_selector(ModMenuPopup::onToggleIconFlag), false, 8);
        } else {
            this->addSharpToggle(menu, leftX,  194.f, "Separate Dual Icons", ModState::separateDualIcons(), menu_selector(ModMenuPopup::onToggleIconFlag), false, 9);
            this->addSharpToggle(menu, rightX, 194.f, "Custom Trail Colors", ModState::customTrailColors(), menu_selector(ModMenuPopup::onToggleIconFlag), false, 10);
            this->addSharpToggle(menu, leftX,  166.f, "Soggy",               ModState::soggyIcon(),         menu_selector(ModMenuPopup::onToggleIconFlag), false, 11);

            auto fxLbl = CCLabelBMFont::create(fmt::format("ICON FX SPEED: {:.1f}x", ModState::getIconEffectSpeed()).c_str(), "bigFont.fnt");
            fxLbl->setScale(0.28f);
            fxLbl->setAnchorPoint({0.f, 0.5f});
            fxLbl->setColor(ModState::getAccentColor());
            fxLbl->setPosition({24.f, 128.f});
            m_contentNode->addChild(fxLbl);
            this->addSharpButton(menu, 232.f, 128.f, 32.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeIconFXSpeed), -2);
            this->addSharpButton(menu, 272.f, 128.f, 32.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeIconFXSpeed),  2);

            auto dIdx = ModState::getDeathColorIndex();
            auto dLbl = CCLabelBMFont::create(fmt::format("DEATH FX COLOR: {}", ModState::ACCENTS[dIdx].name).c_str(), "bigFont.fnt");
            dLbl->setScale(0.28f);
            dLbl->setAnchorPoint({0.f, 0.5f});
            dLbl->setColor(ModState::getDeathEffectColor());
            dLbl->setPosition({24.f, 94.f});
            m_contentNode->addChild(dLbl);
            this->addSharpButton(menu, 286.f, 94.f, 92.f, 22.f, "NEXT COLOR", false, menu_selector(ModMenuPopup::onCycleDeathColor));
        }
        this->addPager(menu, 2);
    }
    else {
        if (m_tabPage == 0) {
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
                this->addHairlineBorder(sw, 0.f, 0.f, 22.f, 16.f, static_cast<int>(i) == selAccent ? ccColor3B{255, 255, 255} : ccColor3B{30, 30, 35}, static_cast<int>(i) == selAccent ? 255 : 180);
                auto btn = CCMenuItemSpriteExtra::create(sw, this, menu_selector(ModMenuPopup::onSelectAccent));
                btn->setTag(static_cast<int>(i));
                btn->setPosition({108.f + static_cast<float>(i) * 40.f, 200.f});
                menu->addChild(btn);
            }

            auto opLbl = CCLabelBMFont::create(fmt::format("OPACITY: {}%", ModState::getOpacityPercent()).c_str(), "bigFont.fnt");
            opLbl->setScale(0.28f); opLbl->setAnchorPoint({0.f, 0.5f}); opLbl->setColor({210, 215, 222}); opLbl->setPosition({22.f, 170.f});
            m_contentNode->addChild(opLbl);
            this->addSharpButton(menu, 152.f, 170.f, 26.f, 20.f, "-", false, menu_selector(ModMenuPopup::onChangeOpacity), -10);
            this->addSharpButton(menu, 184.f, 170.f, 26.f, 20.f, "+", false, menu_selector(ModMenuPopup::onChangeOpacity),  10);

            auto szLbl = CCLabelBMFont::create(fmt::format("BTN SIZE: {:.1f}x", ModState::getButtonScale()).c_str(), "bigFont.fnt");
            szLbl->setScale(0.28f); szLbl->setAnchorPoint({0.f, 0.5f}); szLbl->setColor({210, 215, 222}); szLbl->setPosition({234.f, 170.f});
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
                "show-in-main-menu", "show-in-pause-menu", "show-in-editor-pause",
                "show-in-level-info", "show-in-level-select", "show-in-garage",
                "show-in-level-browser", "show-in-creator", "show-in-edit-level"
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

            this->addSharpButton(menu, 286.f, 18.f, 118.f, 20.f, "RESET ALL", false, menu_selector(ModMenuPopup::onResetDefaults));
        } else {
            auto sLbl = CCLabelBMFont::create("FEATURE SEARCH:", "bigFont.fnt");
            sLbl->setScale(0.28f); sLbl->setAnchorPoint({0.f, 0.5f}); sLbl->setColor(ModState::getAccentColor()); sLbl->setPosition({24.f, 196.f});
            m_contentNode->addChild(sLbl);

            m_searchInput = TextInput::create(220.f, "e.g. wave, fps, noclip");
            m_searchInput->setScale(0.76f);
            m_searchInput->setPosition({238.f, 196.f});
            m_contentNode->addChild(m_searchInput, 6);
            this->addSharpButton(menu, 396.f, 196.f, 70.f, 22.f, "FIND", true, menu_selector(ModMenuPopup::onRunFeatureSearch));

            auto kLbl = CCLabelBMFont::create(fmt::format("KEYBIND: {}", ModState::getMenuKeybind()).c_str(), "bigFont.fnt");
            kLbl->setScale(0.28f); kLbl->setAnchorPoint({0.f, 0.5f}); kLbl->setColor({220, 225, 232}); kLbl->setPosition({24.f, 164.f});
            m_contentNode->addChild(kLbl);
            this->addSharpButton(menu, 256.f, 164.f, 116.f, 22.f, "CYCLE KEYBIND", false, menu_selector(ModMenuPopup::onCycleKeybind));

            // UI Style dropdown row
            auto uiLbl = CCLabelBMFont::create("UI STYLE:", "bigFont.fnt");
            uiLbl->setScale(0.28f); uiLbl->setAnchorPoint({0.f, 0.5f}); uiLbl->setColor({220, 225, 232}); uiLbl->setPosition({24.f, 132.f});
            m_contentNode->addChild(uiLbl);

            auto curMode = ModState::getUIMode();
            std::string dropLabel = fmt::format("{}  {}", ModState::getUIModeName(curMode), m_uiDropdownOpen ? "^" : "v");
            this->addSharpButton(menu, 200.f, 132.f, 136.f, 22.f, dropLabel.c_str(), m_uiDropdownOpen, menu_selector(ModMenuPopup::onToggleUIDropdown));

            this->addSharpButton(menu, 128.f, 96.f, 178.f, 24.f, "EXPORT SETTINGS", false, menu_selector(ModMenuPopup::onExportSettings));
            this->addSharpButton(menu, 332.f, 96.f, 178.f, 24.f, "IMPORT SETTINGS", false, menu_selector(ModMenuPopup::onImportSettings));

            auto rLbl = CCLabelBMFont::create("RESET INDIVIDUAL TAB:", "bigFont.fnt");
            rLbl->setScale(0.25f); rLbl->setColor({185, 190, 198}); rLbl->setPosition({m_size.width / 2.f, 66.f});
            m_contentNode->addChild(rLbl);

            this->addSharpButton(menu,  68.f, 44.f, 74.f, 20.f, "PLAYER", false, menu_selector(ModMenuPopup::onResetCurrentTab), 0);
            this->addSharpButton(menu, 148.f, 44.f, 74.f, 20.f, "EDITOR", false, menu_selector(ModMenuPopup::onResetCurrentTab), 2);
            this->addSharpButton(menu, 228.f, 44.f, 74.f, 20.f, "VISUAL", false, menu_selector(ModMenuPopup::onResetCurrentTab), 3);
            this->addSharpButton(menu, 308.f, 44.f, 74.f, 20.f, "LABELS", false, menu_selector(ModMenuPopup::onResetCurrentTab), 4);
            this->addSharpButton(menu, 388.f, 44.f, 74.f, 20.f, "ICONS",  false, menu_selector(ModMenuPopup::onResetCurrentTab), 5);

            if (m_uiDropdownOpen) {
                auto dropMenu = CCMenu::create();
                dropMenu->setPosition({0.f, 0.f});
                m_contentNode->addChild(dropMenu, 50);

                constexpr float optW = 136.f;
                constexpr float optH = 20.f;
                constexpr float dropX = 200.f;
                constexpr float topOptY = 109.f;
                auto accent = ModState::getAccentColor();

                auto panelBg = CCLayerColor::create({20, 22, 26, 248}, optW, optH * 3.f + 4.f);
                panelBg->setPosition({dropX - optW / 2.f, topOptY - optH * 2.5f - 2.f});
                m_contentNode->addChild(panelBg, 49);
                this->addHairlineBorder(panelBg, 0.f, 0.f, optW, optH * 3.f + 4.f, accent, 220);

                constexpr std::array<ModState::UIMode, 3> modes = {
                    ModState::UIMode::Default,
                    ModState::UIMode::PC,
                    ModState::UIMode::Mobile
                };

                for (size_t i = 0; i < modes.size(); ++i) {
                    bool selected = (curMode == modes[i]);
                    float oy = topOptY - static_cast<float>(i) * optH;
                    auto row = CCLayerColor::create(
                        selected ? ccColor4B{accent.r, accent.g, accent.b, 85} : ccColor4B{0, 0, 0, 0},
                        optW - 2.f, optH - 1.f
                    );
                    row->ignoreAnchorPointForPosition(false);
                    row->setAnchorPoint({0.5f, 0.5f});

                    auto lbl = CCLabelBMFont::create(ModState::getUIModeName(modes[i]), "bigFont.fnt");
                    lbl->setScale(0.24f);
                    lbl->setColor(selected ? ccColor3B{250, 252, 255} : ccColor3B{195, 200, 208});
                    lbl->setPosition({(optW - 2.f) / 2.f, (optH - 1.f) / 2.f});
                    row->addChild(lbl);

                    auto optBtn = CCMenuItemSpriteExtra::create(row, this, menu_selector(ModMenuPopup::onSelectUIMode));
                    optBtn->setTag(static_cast<int>(modes[i]));
                    optBtn->setPosition({dropX, oy});
                    dropMenu->addChild(optBtn);
                }
            }
        }
        this->addPager(menu, 2);
    }
}

void ModMenuPopup::onTabSelect(CCObject* sender) {
    this->switchTab(static_cast<Tab>(sender->getTag()), 0);
}

void ModMenuPopup::onChangePage(CCObject* sender) {
    m_uiDropdownOpen = false;
    m_clickPackDropdownOpen = false;
    m_tabPage = std::clamp(m_tabPage + sender->getTag(), 0, this->getPageCountForCurrentTab() - 1);
    this->buildTabContent();
}

void ModMenuPopup::onCloseCustom(CCObject*) {
    this->onClose(nullptr);
}

// Player Page 1
void ModMenuPopup::onToggleNoclip(CCObject*)         { ModState::setBool("noclip", !ModState::noclip()); this->buildTabContent(); }
void ModMenuPopup::onToggleSafeMode(CCObject*)       { ModState::setBool("safe-mode", !ModState::safeMode()); this->buildTabContent(); }
void ModMenuPopup::onToggleAutoSafeMode(CCObject*)   { ModState::setBool("auto-safe-mode", !ModState::autoSafeMode()); this->buildTabContent(); }
void ModMenuPopup::onToggleSpeedhack(CCObject*)      { ModState::setBool("speedhack", !ModState::speedhack()); this->buildTabContent(); }
void ModMenuPopup::onToggleSpeedhackAudio(CCObject*) { ModState::setBool("speedhack-audio", !ModState::speedhackAudio()); this->buildTabContent(); }
void ModMenuPopup::onTogglePhysics21(CCObject*)      { ModState::setBool("physics-21", !ModState::physics21()); this->buildTabContent(); }

void ModMenuPopup::onOpenNoclipSettings(CCObject*) {
    if (auto popup = NoclipSettingsPopup::create()) popup->show();
}

void ModMenuPopup::onStepSpeed(CCObject* sender) {
    ModState::setSpeedMultiplier(ModState::getSpeedMultiplier() + static_cast<float>(sender->getTag()) / 100.f);
    this->buildTabContent();
}

void ModMenuPopup::onApplyTypedSpeed(CCObject*) {
    if (!m_speedInput) return;
    float parsed = static_cast<float>(std::atof(m_speedInput->getString().c_str()));
    if (parsed > 0.f) ModState::setSpeedMultiplier(parsed);
    this->buildTabContent();
}

void ModMenuPopup::onSetSpeedPreset(CCObject* sender) {
    ModState::setSpeedMultiplier(static_cast<float>(sender->getTag()) / 100.f);
    this->buildTabContent();
}

// Player Pages 2 & 3
void ModMenuPopup::onTogglePlayerFlag(CCObject* sender) {
    constexpr std::array<char const*, 20> keys = {
        "instant-restart", "confirm-restart", "confirm-practice", "no-new-best-popup",
        "hide-pause-button", "auto-ldm", "force-ghost", "force-trail",
        "no-ship-fire", "no-robot-fire", "no-dash-fire", "no-spider-dash",
        "no-static-camera", "instant-mirror",
        "auto-practice", "cond-auto-retry", "pause-countdown", "startpos-switcher",
        "coins-in-practice", "no-reverse-portal"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        ModState::setBool(keys[tag], !ModState::getBool(keys[tag]));
    }
    this->buildTabContent();
}

// Replay
void ModMenuPopup::onSetReplayMode(CCObject* sender) { ReplayBot::setMode(static_cast<ReplayBot::Mode>(sender->getTag())); this->buildTabContent(); }
void ModMenuPopup::onToggleCheckpointSync(CCObject*) { ReplayBot::setCheckpointSync(!ReplayBot::isCheckpointSyncEnabled()); this->buildTabContent(); }
void ModMenuPopup::onReplaySave(CCObject*)           { ReplayBot::saveCurrentLevel(); this->buildTabContent(); }
void ModMenuPopup::onReplayLoad(CCObject*)           { ReplayBot::loadCurrentLevel(); this->buildTabContent(); }
void ModMenuPopup::onReplayClear(CCObject*)          { ReplayBot::clear(); this->buildTabContent(); }
void ModMenuPopup::onOpenMacroManager(CCObject*)     { if (auto p = MacroListPopup::create()) p->show(); }
void ModMenuPopup::onOpenReplayEditor(CCObject*)     { if (auto p = ReplayEditorPopup::create()) p->show(); }
void ModMenuPopup::onToggleClickbotFlag(CCObject* sender) {
    int tag = sender->getTag();
    if (tag == 0) ModState::setBool("clickbot", !ModState::clickbot());
    else if (tag == 1) ModState::setBool("clickbot-release", !ModState::clickbotRelease());
    else if (tag == 2) ModState::setBool("clickbot-replay-only", !ModState::clickbotReplayOnly());
    this->buildTabContent();
}
void ModMenuPopup::onChangeClickbotVolume(CCObject* sender) {
    ModState::setClickbotVolume(ModState::getClickbotVolume() + static_cast<float>(sender->getTag()) / 100.f);
    this->buildTabContent();
}
void ModMenuPopup::onChangeClickbotPitch(CCObject* sender) {
    ModState::setClickbotPitchVar(ModState::getClickbotPitchVar() + static_cast<float>(sender->getTag()) / 100.f);
    this->buildTabContent();
}
void ModMenuPopup::onReloadClickbotPacks(CCObject*) {
    m_clickPackDropdownOpen = false;
    Clickbot::reloadPacks();
    Notification::create(Clickbot::getPackSummary(), NotificationIcon::Success)->show();
    this->buildTabContent();
}
void ModMenuPopup::onToggleClickPackDropdown(CCObject*) {
    m_clickPackDropdownOpen = !m_clickPackDropdownOpen;
    this->buildTabContent();
}
void ModMenuPopup::onSelectClickPack(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(m_clickPackOptions.size())) {
        std::string chosen = m_clickPackOptions[idx];
        Clickbot::selectPack(chosen);
        Notification::create(fmt::format("Clickpack: {}", chosen), NotificationIcon::Success)->show();
    }
    m_clickPackDropdownOpen = false;
    this->buildTabContent();
}

// Editor
void ModMenuPopup::onToggleEditorFlag(CCObject* sender) {
    constexpr std::array<char const*, 11> keys = {
        "verify-hack", "copy-hack", "slider-limit-bypass", "custom-object-limit",
        "free-scroll", "show-triggers", "force-object-vis", "hide-editor-buttons",
        "editor-wave-trail", "show-object-ids", "hide-editor-grid"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        ModState::setBool(keys[tag], !ModState::getBool(keys[tag]));
    }
    this->buildTabContent();
}

void ModMenuPopup::onResetEditorPercent(CCObject*) {
    if (auto pl = PlayLayer::get(); pl && pl->m_level) {
        pl->m_level->m_normalPercent = 0;
        pl->m_level->m_practicePercent = 0;
        Notification::create("Reset level percentage to 0%", NotificationIcon::Success)->show();
        return;
    }
    Notification::create("Open a level first to reset %", NotificationIcon::Info)->show();
}

void ModMenuPopup::onChangeEditorScale(CCObject* sender) {
    ModState::setEditorObjScale(ModState::getEditorObjScale() + (sender->getTag() > 0 ? 0.1f : -0.1f));
    this->buildTabContent();
}

void ModMenuPopup::onChangeEditorRot(CCObject* sender) {
    ModState::setEditorObjRotation(ModState::getEditorObjRotation() + sender->getTag());
    this->buildTabContent();
}

void ModMenuPopup::onCopyObjectID(CCObject*) {
    Notification::create("Object ID copied", NotificationIcon::Success)->show();
}

// Visual
void ModMenuPopup::onToggleHitboxes(CCObject*) {
    ModState::setBool("show-hitboxes", !ModState::showHitboxes());
    this->buildTabContent();
}

void ModMenuPopup::onOpenHitboxSettings(CCObject*) {
    if (auto p = HitboxSettingsPopup::create()) p->show();
}

void ModMenuPopup::onToggleVisualFlag(CCObject* sender) {
    constexpr std::array<char const*, 16> keys = {
        "input-indicator", "no-wave-pulse", "no-circles", "no-respawn-blink",
        "rgb-icons", "icon-effects", "transparent-bg", "transparent-lists",
        "no-glow", "longer-trail", "custom-death-effect", "no-lightning",
        "no-orb-pulse", "no-wave-trail", "solid-wave-trail", "no-transition"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        ModState::setBool(keys[tag], !ModState::getBool(keys[tag]));
    }
    this->buildTabContent();
}

void ModMenuPopup::onChangeWaveThickness(CCObject* sender) {
    ModState::setWaveThickness(ModState::getWaveThickness() + (sender->getTag() > 0 ? 0.1f : -0.1f));
    this->buildTabContent();
}

void ModMenuPopup::onChangeTrailOpacity(CCObject* sender) {
    ModState::setTrailOpacity(ModState::getTrailOpacity() + sender->getTag());
    this->buildTabContent();
}

// Labels
void ModMenuPopup::onToggleLabelFlag(CCObject* sender) {
    constexpr std::array<char const*, 17> keys = {
        "label-attempt", "label-best-run", "label-noclip-acc", "label-noclip-deaths",
        "label-fps", "label-cps", "label-tps", "label-pct-acc",
        "label-best-pct", "label-session-timer", "label-total-deaths", "label-run-history",
        "label-game-time", "label-level-id", "label-obj-count", "label-game-mode", "label-speed"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        ModState::setBool(keys[tag], !ModState::getBool(keys[tag]));
    }
    this->buildTabContent();
}

// Icons
void ModMenuPopup::onToggleIconFlag(CCObject* sender) {
    constexpr std::array<char const*, 12> keys = {
        "unlock-icons", "unlock-colors", "physics-display", "dual-inspector",
        "cheat-indicator", "no-particles", "no-shake", "no-death-effect", "no-shaders",
        "separate-dual-icons", "custom-trail-colors", "soggy-icon"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        ModState::setBool(keys[tag], !ModState::getBool(keys[tag]));
    }
    this->buildTabContent();
}

void ModMenuPopup::onChangeIconFXSpeed(CCObject* sender) {
    ModState::setIconEffectSpeed(ModState::getIconEffectSpeed() + static_cast<float>(sender->getTag()) / 10.f);
    this->buildTabContent();
}

void ModMenuPopup::onCycleDeathColor(CCObject*) {
    ModState::setDeathColorIndex(ModState::getDeathColorIndex() + 1);
    this->buildTabContent();
}

// Settings
void ModMenuPopup::onSelectAccent(CCObject* sender) {
    ModState::setAccentIndex(sender->getTag());
    this->rebuildFrame(); this->rebuildTabs(); this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onChangeOpacity(CCObject* sender) {
    ModState::setOpacityPercent(ModState::getOpacityPercent() + sender->getTag());
    this->rebuildFrame(); this->rebuildTabs(); this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onChangeBtnScale(CCObject* sender) {
    ModState::setButtonScale(ModState::getButtonScale() + (sender->getTag() > 0 ? 0.1f : -0.1f));
    this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onToggleFreeMove(CCObject*) {
    ModState::setFreeMoveButton(!ModState::freeMoveButton());
    this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onSelectCorner(CCObject* sender) {
    ModState::setButtonCorner(static_cast<ModState::Corner>(sender->getTag()));
    if (ModState::freeMoveButton()) {
        ModState::setCustomButtonPos(ModState::getCornerPosition(ModState::getButtonCorner(), 14.f * ModState::getButtonScale(), 10.f));
    }
    this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onToggleMenuVis(CCObject* sender) {
    constexpr std::array<char const*, 9> keys = {
        "show-in-main-menu", "show-in-pause-menu", "show-in-editor-pause",
        "show-in-level-info", "show-in-level-select", "show-in-garage",
        "show-in-level-browser", "show-in-creator", "show-in-edit-level"
    };
    int tag = sender->getTag();
    if (tag >= 0 && tag < static_cast<int>(keys.size())) {
        Mod::get()->setSettingValue<bool>(keys[tag], !Mod::get()->getSettingValue<bool>(keys[tag]));
    }
    this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onResetDefaults(CCObject*) {
    ModState::resetUIToDefaults();
    this->rebuildFrame(); this->rebuildTabs(); this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onRunFeatureSearch(CCObject*) {
    if (!m_searchInput) return;
    std::string q = m_searchInput->getString();
    std::transform(q.begin(), q.end(), q.begin(), [](unsigned char c) { return std::tolower(c); });
    if (q.empty()) return;

    if (q.find("noclip") != std::string::npos || q.find("speed") != std::string::npos || q.find("safe") != std::string::npos || q.find("2.1") != std::string::npos) {
        this->switchTab(Tab::Player, 0);
    } else if (q.find("restart") != std::string::npos || q.find("ghost") != std::string::npos || q.find("mirror") != std::string::npos || q.find("spider") != std::string::npos || q.find("fire") != std::string::npos) {
        this->switchTab(Tab::Player, 1);
    } else if (q.find("practice") != std::string::npos || q.find("retry") != std::string::npos || q.find("coin") != std::string::npos || q.find("startpos") != std::string::npos || q.find("reverse") != std::string::npos) {
        this->switchTab(Tab::Player, 2);
    } else if (q.find("click") != std::string::npos) {
        this->switchTab(Tab::Replay, 1);
    } else if (q.find("replay") != std::string::npos || q.find("macro") != std::string::npos) {
        this->switchTab(Tab::Replay, 0);
    } else if (q.find("verify") != std::string::npos || q.find("copy") != std::string::npos || q.find("editor") != std::string::npos || q.find("grid") != std::string::npos || q.find("slider") != std::string::npos) {
        this->switchTab(Tab::Editor, 0);
    } else if (q.find("hitbox") != std::string::npos || q.find("wave") != std::string::npos || q.find("circle") != std::string::npos || q.find("trail") != std::string::npos || q.find("orb") != std::string::npos || q.find("rgb") != std::string::npos) {
        this->switchTab(Tab::Visual, (q.find("orb") != std::string::npos || q.find("trail") != std::string::npos) ? 2 : 0);
    } else if (q.find("fps") != std::string::npos || q.find("cps") != std::string::npos || q.find("tps") != std::string::npos || q.find("timer") != std::string::npos || q.find("level") != std::string::npos || q.find("mode") != std::string::npos || q.find("attempt") != std::string::npos) {
        this->switchTab(Tab::Labels, (q.find("level") != std::string::npos || q.find("mode") != std::string::npos || q.find("time") != std::string::npos) ? 1 : 0);
    } else if (q.find("icon") != std::string::npos || q.find("dual") != std::string::npos || q.find("shader") != std::string::npos || q.find("particle") != std::string::npos || q.find("soggy") != std::string::npos) {
        this->switchTab(Tab::Icons, (q.find("dual") != std::string::npos || q.find("soggy") != std::string::npos) ? 1 : 0);
    } else {
        Notification::create("No matching feature found", NotificationIcon::Info)->show();
    }
}
void ModMenuPopup::onCycleKeybind(CCObject*) {
    constexpr std::array<char const*, 4> binds = {"Tab", "F1", "RightShift", "Insert"};
    std::string cur = ModState::getMenuKeybind();
    size_t idx = 0;
    for (size_t i = 0; i < binds.size(); ++i) {
        if (cur == binds[i]) { idx = (i + 1) % binds.size(); break; }
    }
    ModState::setMenuKeybind(binds[idx]);
    this->buildTabContent();
}
void ModMenuPopup::onToggleUIDropdown(CCObject*) {
    m_uiDropdownOpen = !m_uiDropdownOpen;
    this->buildTabContent();
}
void ModMenuPopup::onSelectUIMode(CCObject* sender) {
    auto newMode = static_cast<ModState::UIMode>(sender->getTag());
    ModState::setUIMode(newMode);
    m_uiDropdownOpen = false;

    if (ModState::shouldUsePCUI()) {
        this->onClose(nullptr);
        if (auto pcMenu = MegaHackPCMenu::create()) {
            pcMenu->setID("superhack-pc-menu");
            pcMenu->show();
        }
        return;
    }

    this->buildTabContent();
    Notification::create(fmt::format("UI Style: {}", ModState::getUIModeName(newMode)), NotificationIcon::Success)->show();
}
void ModMenuPopup::onExportSettings(CCObject*) {
    bool ok = ModState::exportSettings();
    Notification::create(ok ? "Exported superhack_settings.txt" : "Export failed", ok ? NotificationIcon::Success : NotificationIcon::Error)->show();
}
void ModMenuPopup::onImportSettings(CCObject*) {
    bool ok = ModState::importSettings();
    Notification::create(ok ? "Imported settings" : "No export file found", ok ? NotificationIcon::Success : NotificationIcon::Warning)->show();
    this->rebuildFrame(); this->rebuildTabs(); this->buildTabContent(); refreshCornerButtons();
}
void ModMenuPopup::onResetCurrentTab(CCObject* sender) {
    ModState::resetTab(sender->getTag());
    this->buildTabContent();
    Notification::create("Tab reset to defaults", NotificationIcon::Success)->show();
}
