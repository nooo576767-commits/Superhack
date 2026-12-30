
#include "ModMenuPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"

#include <array>
#include <algorithm>
#include <cmath>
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
    if (!Popup::init(420.f, 268.f))
        return false;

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
    this->rebuildContent();

    return true;
}

void ModMenuPopup::addHairlineBorder(
    CCNode* parent,
    float x,
    float y,
    float w,
    float h,
    ccColor3B color,
    GLubyte alpha
) {
    constexpr float t = 1.f;

    auto top = CCLayerColor::create(
        {color.r, color.g, color.b, alpha}, w, t
    );
    top->setPosition({x, y + h - t});
    parent->addChild(top);

    auto bot = CCLayerColor::create(
        {color.r, color.g, color.b, alpha}, w, t
    );
    bot->setPosition({x, y});
    parent->addChild(bot);

    auto left = CCLayerColor::create(
        {color.r, color.g, color.b, alpha}, t, h
    );
    left->setPosition({x, y});
    parent->addChild(left);

    auto right = CCLayerColor::create(
        {color.r, color.g, color.b, alpha}, t, h
    );
    right->setPosition({x + w - t, y});
    parent->addChild(right);
}

void ModMenuPopup::rebuildFrame() {
    if (m_bgPanel) {
        m_bgPanel->removeFromParent();
        m_bgPanel = nullptr;
    }

    if (m_headerBar) {
        m_headerBar->removeFromParent();
        m_headerBar = nullptr;
    }

    m_borderNode->removeAllChildren();

    auto accent = ModState::getAccentColor();
    auto alpha = ModState::getPanelAlpha();

    GLubyte headerAlpha = static_cast<GLubyte>(
        std::min(255, static_cast<int>(alpha) + 25)
    );

    m_bgPanel = CCLayerColor::create(
        {34, 36, 40, alpha},
        m_size.width,
        m_size.height
    );

    m_bgPanel->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_bgPanel, 0);

    constexpr float headerH = 28.f;

    m_headerBar = CCLayerColor::create(
        {22, 24, 27, headerAlpha},
        m_size.width,
        headerH
    );

    m_headerBar->setPosition({
        0.f,
        m_size.height - headerH
    });

    m_mainLayer->addChild(m_headerBar, 1);

    this->addHairlineBorder(
        m_borderNode,
        0.f,
        0.f,
        m_size.width,
        m_size.height,
        accent,
        145
    );

    auto headerLine = CCLayerColor::create(
        {accent.r, accent.g, accent.b, 95},
        m_size.width,
        1.f
    );

    headerLine->setPosition({
        0.f,
        m_size.height - headerH
    });

    m_borderNode->addChild(headerLine);

    auto title = CCLabelBMFont::create(
        "SUPERHACK",
        "bigFont.fnt"
    );

    title->setScale(0.46f);
    title->setAnchorPoint({0.f, 0.5f});
    title->setColor({235, 238, 242});
    title->setPosition({
        12.f,
        m_size.height - headerH / 2.f
    });

    m_borderNode->addChild(title);

    auto ver = CCLabelBMFont::create(
        "v1.1",
        "chatFont.fnt"
    );

    ver->setScale(0.62f);
    ver->setAnchorPoint({0.f, 0.5f});
    ver->setColor(accent);
    ver->setPosition({
        102.f,
        m_size.height - headerH / 2.f - 0.5f
    });

    m_borderNode->addChild(ver);

    auto closeMenu = CCMenu::create();
    closeMenu->setPosition({0.f, 0.f});
    m_borderNode->addChild(closeMenu);

    auto closeBox = CCLayerColor::create(
        {60, 62, 68, 130},
        28.f,
        headerH
    );

    closeBox->ignoreAnchorPointForPosition(false);
    closeBox->setAnchorPoint({0.5f, 0.5f});

    auto xLabel = CCLabelBMFont::create(
        "X",
        "bigFont.fnt"
    );

    xLabel->setScale(0.4f);
    xLabel->setColor({230, 230, 230});
    xLabel->setPosition({14.f, headerH / 2.f});

    closeBox->addChild(xLabel);

    auto closeBtn = CCMenuItemSpriteExtra::create(
        closeBox,
        this,
        menu_selector(ModMenuPopup::onCloseCustom)
    );

    closeBtn->setPosition({
        m_size.width - 14.f,
        m_size.height - headerH / 2.f
    });

    closeMenu->addChild(closeBtn);
}

void ModMenuPopup::rebuildTabs() {
    m_tabBarNode->removeAllChildren();

    auto accent = ModState::getAccentColor();

    float barY = m_size.height - 56.f;
    constexpr float barH = 26.f;

    auto tabBg = CCLayerColor::create(
        {
            26,
            28,
            31,
            static_cast<GLubyte>(
                std::min(
                    255,
                    static_cast<int>(ModState::getPanelAlpha()) + 10
                )
            )
        },
        m_size.width - 2.f,
        barH
    );

    tabBg->setPosition({1.f, barY});
    m_tabBarNode->addChild(tabBg);

    auto line = CCLayerColor::create(
        {120, 125, 132, 70},
        m_size.width,
        1.f
    );

    line->setPosition({0.f, barY});
    m_tabBarNode->addChild(line);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_tabBarNode->addChild(menu);

    constexpr std::array<char const*, 5> names = {
        "PLAYER",
        "REPLAY",
        "VISUAL",
        "ICONS",
        "SETTINGS"
    };

    float tabW = m_size.width / static_cast<float>(names.size());

    for (size_t i = 0; i < names.size(); ++i) {
        bool active =
            static_cast<int>(m_currentTab) == static_cast<int>(i);

        auto holder = CCLayerColor::create(
            active
                ? ccColor4B{56, 60, 66, 170}
                : ccColor4B{0, 0, 0, 0},
            tabW - 1.f,
            barH - 1.f
        );

        holder->ignoreAnchorPointForPosition(false);
        holder->setAnchorPoint({0.5f, 0.5f});

        auto lbl = CCLabelBMFont::create(
            names[i],
            "bigFont.fnt"
        );

        lbl->setScale(0.36f);

        lbl->setColor(
            active
                ? ccColor3B{245, 245, 248}
                : ccColor3B{165, 170, 178}
        );

        lbl->setPosition({
            (tabW - 1.f) / 2.f,
            barH / 2.f
        });

        holder->addChild(lbl);

        if (active) {
            auto underline = CCLayerColor::create(
                {accent.r, accent.g, accent.b, 255},
                tabW - 1.f,
                2.f
            );

            underline->setPosition({0.f, 0.f});
            holder->addChild(underline);
        }

        auto btn = CCMenuItemSpriteExtra::create(
            holder,
            this,
            menu_selector(ModMenuPopup::onTabSelect)
        );

        btn->setTag(static_cast<int>(i));

        btn->setPosition({
            tabW * (static_cast<float>(i) + 0.5f),
            barY + barH / 2.f
        });

        menu->addChild(btn);
    }
}

void ModMenuPopup::addSharpToggle(
    CCMenu* menu,
    float x,
    float y,
    char const* label,
    bool value,
    SEL_MenuHandler cb
) {
    auto accent = ModState::getAccentColor();

    constexpr float boxSize = 16.f;

    auto box = CCLayerColor::create(
        {20, 22, 25, 210},
        boxSize,
        boxSize
    );

    box->ignoreAnchorPointForPosition(false);
    box->setAnchorPoint({0.5f, 0.5f});

    this->addHairlineBorder(
        box,
        0.f,
        0.f,
        boxSize,
        boxSize,
        value ? accent : ccColor3B{120, 125, 132},
        value ? 235 : 140
    );

    if (value) {
        auto fill = CCLayerColor::create(
            {accent.r, accent.g, accent.b, 235},
            boxSize - 6.f,
            boxSize - 6.f
        );

        fill->setPosition({3.f, 3.f});
        box->addChild(fill);
    }

    auto item = CCMenuItemSpriteExtra::create(
        box,
        this,
        cb
    );

    item->setPosition({x, y});
    menu->addChild(item);

    auto text = CCLabelBMFont::create(
        label,
        "bigFont.fnt"
    );

    text->setScale(0.36f);
    text->setAnchorPoint({0.f, 0.5f});

    text->setColor(
        value
            ? ccColor3B{240, 242, 245}
            : ccColor3B{185, 190, 198}
    );

    text->setPosition({x + 15.f, y});
    m_contentNode->addChild(text);
}

void ModMenuPopup::addSharpButton(
    CCMenu* menu,
    float x,
    float y,
    float w,
    float h,
    char const* label,
    bool active,
    SEL_MenuHandler cb,
    int tag
) {
    auto accent = ModState::getAccentColor();

    auto bg = CCLayerColor::create(
        active
            ? ccColor4B{accent.r, accent.g, accent.b, 95}
            : ccColor4B{52, 55, 62, 165},
        w,
        h
    );

    bg->ignoreAnchorPointForPosition(false);
    bg->setAnchorPoint({0.5f, 0.5f});

    this->addHairlineBorder(
        bg,
        0.f,
        0.f,
        w,
        h,
        active ? accent : ccColor3B{130, 135, 142},
        active ? 240 : 120
    );

    auto lbl = CCLabelBMFont::create(
        label,
        "bigFont.fnt"
    );

    lbl->setScale(0.32f);

    lbl->setColor(
        active
            ? ccColor3B{250, 252, 255}
            : ccColor3B{205, 210, 218}
    );

    lbl->setPosition({w / 2.f, h / 2.f});
    bg->addChild(lbl);

    auto btn = CCMenuItemSpriteExtra::create(
        bg,
        this,
        cb
    );

    btn->setTag(tag);
    btn->setPosition({x, y});
    menu->addChild(btn);
}

void ModMenuPopup::switchTab(Tab tab) {
    m_currentTab = tab;
    this->rebuildTabs();
    this->rebuildContent();
}

void ModMenuPopup::rebuildContent() {
    m_contentNode->removeAllChildren();

    m_speedLabel = nullptr;
    m_replayStatusLabel = nullptr;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    constexpr float leftX = 36.f;
    constexpr float rightX = 224.f;
    constexpr float row1 = 182.f;

    // PLAYER TAB

    if (m_currentTab == Tab::Player) {
        this->addSharpToggle(
            menu, leftX, 188.f,
            "Noclip",
            ModState::noclip(),
            menu_selector(ModMenuPopup::onToggleNoclip)
        );

        this->addSharpToggle(
            menu, rightX, 188.f,
            "Safe Mode",
            ModState::safeMode(),
            menu_selector(ModMenuPopup::onToggleSafeMode)
        );

        this->addSharpToggle(
            menu, leftX, 160.f,
            "Speedhack",
            ModState::speedhack(),
            menu_selector(ModMenuPopup::onToggleSpeedhack)
        );

        this->addSharpToggle(
            menu, rightX, 160.f,
            "Audio Sync",
            ModState::speedhackAudio(),
            menu_selector(ModMenuPopup::onToggleSpeedhackAudio)
        );

        this->addSharpToggle(
            menu, leftX, 132.f,
            "Noclip Acc",
            ModState::noclipAccuracy(),
            menu_selector(ModMenuPopup::onToggleNoclipAcc)
        );

        this->addSharpToggle(
            menu, rightX, 132.f,
            "Noclip Deaths",
            ModState::noclipDeaths(),
            menu_selector(ModMenuPopup::onToggleNoclipDeaths)
        );

        this->addSharpToggle(
            menu, leftX, 104.f,
            "Death Tint",
            ModState::noclipDeathTint(),
            menu_selector(ModMenuPopup::onToggleNoclipTint)
        );

        auto div = CCLayerColor::create(
            {140, 145, 152, 60},
            m_size.width - 40.f,
            1.f
        );

        div->setPosition({20.f, 84.f});
        m_contentNode->addChild(div);

        m_speedLabel = CCLabelBMFont::create(
            fmt::format(
                "SPEED: {:.2f}x",
                ModState::getSpeedMultiplier()
            ).c_str(),
            "bigFont.fnt"
        );

        m_speedLabel->setScale(0.34f);
        m_speedLabel->setColor(ModState::getAccentColor());
        m_speedLabel->setPosition({m_size.width / 2.f, 64.f});
        m_contentNode->addChild(m_speedLabel);

        // Fine speed adjustment buttons

        this->addSharpButton(
            menu,
            m_size.width / 2.f - 96.f,
            64.f,
            44.f,
            20.f,
            "-.05",
            false,
            menu_selector(ModMenuPopup::onStepSpeed),
            -5
        );

        this->addSharpButton(
            menu,
            m_size.width / 2.f + 96.f,
            64.f,
            44.f,
            20.f,
            "+.05",
            false,
            menu_selector(ModMenuPopup::onStepSpeed),
            5
        );

        constexpr std::array<float, 5> presets = {
            0.5f, 0.75f, 1.25f, 1.5f, 2.0f
        };

        float startX = m_size.width / 2.f - 140.f;
        float curSpeed = ModState::getSpeedMultiplier();

        for (size_t i = 0; i < presets.size(); ++i) {
            float speed = presets[i];
            auto label = fmt::format("{:.2f}x", speed);

            if (
                label.ends_with("0x") &&
                !label.ends_with(".00x")
            ) {
                label.pop_back();
                label.pop_back();
                label.push_back('x');
            }

            bool isSel = std::abs(curSpeed - speed) < 0.01f;

            this->addSharpButton(
                menu,
                startX + static_cast<float>(i) * 70.f,
                34.f,
                60.f,
                24.f,
                label.c_str(),
                isSel,
                menu_selector(ModMenuPopup::onSetSpeedPreset),
                static_cast<int>(speed * 100.f)
            );
        }
    }

    // REPLAY TAB

    else if (m_currentTab == Tab::Replay) {
        auto mode = ReplayBot::getMode();

        this->addSharpButton(
            menu, 80.f, row1, 108.f, 28.f,
            "OFF",
            mode == ReplayBot::Mode::Off,
            menu_selector(ModMenuPopup::onSetReplayMode),
            0
        );

        this->addSharpButton(
            menu, 210.f, row1, 108.f, 28.f,
            "RECORD",
            mode == ReplayBot::Mode::Record,
            menu_selector(ModMenuPopup::onSetReplayMode),
            1
        );

        this->addSharpButton(
            menu, 340.f, row1, 108.f, 28.f,
            "PLAY",
            mode == ReplayBot::Mode::Play,
            menu_selector(ModMenuPopup::onSetReplayMode),
            2
        );

        this->addSharpToggle(
            menu,
            leftX,
            row1 - 44.f,
            "Practice Checkpoint Sync",
            ReplayBot::isCheckpointSyncEnabled(),
            menu_selector(ModMenuPopup::onToggleCheckpointSync)
        );

        m_replayStatusLabel = CCLabelBMFont::create(
            ReplayBot::getStatusText().c_str(),
            "chatFont.fnt"
        );

        m_replayStatusLabel->setScale(0.82f);
        m_replayStatusLabel->setColor(ModState::getAccentColor());
        m_replayStatusLabel->setPosition({
            m_size.width / 2.f,
            row1 - 78.f
        });

        m_contentNode->addChild(m_replayStatusLabel);

        this->addSharpButton(
            menu, 90.f, row1 - 118.f,
            96.f, 26.f, "SAVE", false,
            menu_selector(ModMenuPopup::onReplaySave)
        );

        this->addSharpButton(
            menu, 210.f, row1 - 118.f,
            96.f, 26.f, "LOAD", false,
            menu_selector(ModMenuPopup::onReplayLoad)
        );

        this->addSharpButton(
            menu, 330.f, row1 - 118.f,
            96.f, 26.f, "CLEAR", false,
            menu_selector(ModMenuPopup::onReplayClear)
        );

        auto note = CCLabelBMFont::create(
            "Turn on Safe Mode while playing replays to protect stats.",
            "chatFont.fnt"
        );

        note->setScale(0.65f);
        note->setColor({170, 175, 182});
        note->setPosition({m_size.width / 2.f, 24.f});
        m_contentNode->addChild(note);
    }

    // VISUAL TAB

    else if (m_currentTab == Tab::Visual) {
        this->addSharpToggle(
            menu, leftX, 182.f,
            "Show Hitboxes",
            ModState::showHitboxes(),
            menu_selector(ModMenuPopup::onToggleHitboxes)
        );

        this->addSharpToggle(
            menu, rightX, 182.f,
            "Fill Hitboxes",
            ModState::hitboxFill(),
            menu_selector(ModMenuPopup::onToggleHitboxFill)
        );

        this->addSharpToggle(
            menu, leftX, 150.f,
            "On Death Only",
            ModState::hitboxOnDeath(),
            menu_selector(ModMenuPopup::onToggleHitboxOnDeath)
        );

        // New hitbox trail toggle

        this->addSharpToggle(
            menu,
            rightX,
            150.f,
            "Hitbox Trail",
            ModState::hitboxTrail(),
            menu_selector(ModMenuPopup::onToggleHitboxTrail)
        );

        auto addColorRow = [&](
            float y,
            char const* title,
            char const* key,
            int fallback,
            SEL_MenuHandler cb
        ) {
            auto lbl = CCLabelBMFont::create(
                title,
                "bigFont.fnt"
            );

            lbl->setScale(0.32f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setColor({205, 210, 218});
            lbl->setPosition({22.f, y});
            m_contentNode->addChild(lbl);

            int sel = ModState::getHitboxColorIndex(
                key,
                fallback
            );

            for (size_t i = 0; i < ModState::ACCENTS.size(); ++i) {
                auto c = ModState::ACCENTS[i].color;

                auto sw = CCLayerColor::create(
                    {c.r, c.g, c.b, 245},
                    26.f,
                    18.f
                );

                sw->ignoreAnchorPointForPosition(false);
                sw->setAnchorPoint({0.5f, 0.5f});

                this->addHairlineBorder(
                    sw,
                    0.f, 0.f,
                    26.f, 18.f,
                    static_cast<int>(i) == sel
                        ? ccColor3B{255, 255, 255}
                        : ccColor3B{30, 30, 35},
                    static_cast<int>(i) == sel ? 255 : 180
                );

                auto btn = CCMenuItemSpriteExtra::create(
                    sw,
                    this,
                    cb
                );

                btn->setTag(static_cast<int>(i));

                btn->setPosition({
                    120.f + static_cast<float>(i) * 44.f,
                    y
                });

                menu->addChild(btn);
            }
        };

        addColorRow(
            114.f,
            "HAZARD",
            "hb-hazard-color",
            3,
            menu_selector(ModMenuPopup::onSelectHazardColor)
        );

        addColorRow(
            82.f,
            "SOLID",
            "hb-solid-color",
            1,
            menu_selector(ModMenuPopup::onSelectSolidColor)
        );

        addColorRow(
            50.f,
            "PLAYER",
            "hb-player-color",
            0,
            menu_selector(ModMenuPopup::onSelectPlayerColor)
        );
    }

    // ICONS TAB

    else if (m_currentTab == Tab::Icons) {
        this->addSharpToggle(
            menu, leftX, row1,
            "Unlock Icons",
            ModState::unlockIcons(),
            menu_selector(ModMenuPopup::onToggleUnlockIcons)
        );

        this->addSharpToggle(
            menu, rightX, row1,
            "Unlock Colors",
            ModState::unlockColors(),
            menu_selector(ModMenuPopup::onToggleUnlockColors)
        );

        auto div = CCLayerColor::create(
            {140, 145, 152, 60},
            m_size.width - 40.f,
            1.f
        );

        div->setPosition({20.f, row1 - 30.f});
        m_contentNode->addChild(div);

        this->addSharpToggle(
            menu, leftX, row1 - 58.f,
            "Physics Display",
            ModState::physicsDisplay(),
            menu_selector(ModMenuPopup::onTogglePhysicsDisplay)
        );

        this->addSharpToggle(
            menu, rightX, row1 - 58.f,
            "Dual Inspector",
            ModState::dualInspector(),
            menu_selector(ModMenuPopup::onToggleDualInspector)
        );

        // New cheat indicator toggle

        this->addSharpToggle(
            menu,
            leftX,
            row1 - 88.f,
            "Cheat Indicator",
            ModState::cheatIndicator(),
            menu_selector(ModMenuPopup::onToggleCheatIndicator)
        );

        auto hint = CCLabelBMFont::create(
            "Dual Inspector shows P2 side-by-side in dual mode.",
            "chatFont.fnt"
        );

        hint->setScale(0.72f);
        hint->setColor({175, 180, 188});
        hint->setPosition({
            m_size.width / 2.f,
            row1 - 126.f
        });

        m_contentNode->addChild(hint);

        auto iconHint = CCLabelBMFont::create(
            "Reopen the Icon Kit after toggling unlocks to refresh.",
            "chatFont.fnt"
        );

        iconHint->setScale(0.65f);
        iconHint->setColor({175, 180, 188});
        iconHint->setPosition({m_size.width / 2.f, 24.f});

        m_contentNode->addChild(iconHint);
    }

    // SETTINGS TAB

    else if (m_currentTab == Tab::Settings) {
        auto colorLbl = CCLabelBMFont::create(
            "ACCENT",
            "bigFont.fnt"
        );

        colorLbl->setScale(0.32f);
        colorLbl->setAnchorPoint({0.f, 0.5f});
        colorLbl->setColor({195, 200, 208});
        colorLbl->setPosition({22.f, 186.f});

        m_contentNode->addChild(colorLbl);

        int selAccent = ModState::getAccentIndex();

        for (size_t i = 0; i < ModState::ACCENTS.size(); ++i) {
            auto c = ModState::ACCENTS[i].color;

            auto sw = CCLayerColor::create(
                {c.r, c.g, c.b, 245},
                24.f,
                18.f
            );

            sw->ignoreAnchorPointForPosition(false);
            sw->setAnchorPoint({0.5f, 0.5f});

            this->addHairlineBorder(
                sw,
                0.f, 0.f,
                24.f, 18.f,
                static_cast<int>(i) == selAccent
                    ? ccColor3B{255, 255, 255}
                    : ccColor3B{30, 30, 35},
                static_cast<int>(i) == selAccent ? 255 : 180
            );

            auto btn = CCMenuItemSpriteExtra::create(
                sw,
                this,
                menu_selector(ModMenuPopup::onSelectAccent)
            );

            btn->setTag(static_cast<int>(i));

            btn->setPosition({
                116.f + static_cast<float>(i) * 44.f,
                186.f
            });

            menu->addChild(btn);
        }

        auto opLbl = CCLabelBMFont::create(
            fmt::format(
                "OPACITY: {}%",
                ModState::getOpacityPercent()
            ).c_str(),
            "bigFont.fnt"
        );

        opLbl->setScale(0.31f);
        opLbl->setAnchorPoint({0.f, 0.5f});
        opLbl->setColor({210, 215, 222});
        opLbl->setPosition({22.f, 152.f});

        m_contentNode->addChild(opLbl);

        this->addSharpButton(
            menu, 148.f, 152.f, 28.f, 22.f,
            "-", false,
            menu_selector(ModMenuPopup::onChangeOpacity),
            -10
        );

        this->addSharpButton(
            menu, 182.f, 152.f, 28.f, 22.f,
            "+", false,
            menu_selector(ModMenuPopup::onChangeOpacity),
            10
        );

        auto szLbl = CCLabelBMFont::create(
            fmt::format(
                "BTN SIZE: {:.1f}x",
                ModState::getButtonScale()
            ).c_str(),
            "bigFont.fnt"
        );

        szLbl->setScale(0.31f);
        szLbl->setAnchorPoint({0.f, 0.5f});
        szLbl->setColor({210, 215, 222});
        szLbl->setPosition({216.f, 152.f});

        m_contentNode->addChild(szLbl);

        this->addSharpButton(
            menu, 344.f, 152.f, 28.f, 22.f,
            "-", false,
            menu_selector(ModMenuPopup::onChangeBtnScale),
            -1
        );

        this->addSharpButton(
            menu, 378.f, 152.f, 28.f, 22.f,
            "+", false,
            menu_selector(ModMenuPopup::onChangeBtnScale),
            1
        );

        auto curCorner = ModState::getButtonCorner();

        this->addSharpButton(
            menu, 66.f, 118.f, 84.f, 24.f,
            "TOP-R",
            curCorner == ModState::Corner::TopRight,
            menu_selector(ModMenuPopup::onSelectCorner),
            0
        );

        this->addSharpButton(
            menu, 162.f, 118.f, 84.f, 24.f,
            "TOP-L",
            curCorner == ModState::Corner::TopLeft,
            menu_selector(ModMenuPopup::onSelectCorner),
            1
        );

        this->addSharpButton(
            menu, 258.f, 118.f, 84.f, 24.f,
            "BOT-R",
            curCorner == ModState::Corner::BottomRight,
            menu_selector(ModMenuPopup::onSelectCorner),
            2
        );

        this->addSharpButton(
            menu, 354.f, 118.f, 84.f, 24.f,
            "BOT-L",
            curCorner == ModState::Corner::BottomLeft,
            menu_selector(ModMenuPopup::onSelectCorner),
            3
        );

        constexpr std::array<char const*, 4> keys = {
            "show-in-main-menu",
            "show-in-pause-menu",
            "show-in-editor-pause",
            "show-in-level-info"
        };

        this->addSharpToggle(
            menu, leftX, 80.f,
            "Main Menu",
            ModState::shouldShowButton(keys[0]),
            menu_selector(ModMenuPopup::onToggleMenuVis)
        );
        menu->getChildren()->lastObject()->setTag(0);

        this->addSharpToggle(
            menu, rightX, 80.f,
            "Pause Menu",
            ModState::shouldShowButton(keys[1]),
            menu_selector(ModMenuPopup::onToggleMenuVis)
        );
        menu->getChildren()->lastObject()->setTag(1);

        this->addSharpToggle(
            menu, leftX, 52.f,
            "Editor Pause",
            ModState::shouldShowButton(keys[2]),
            menu_selector(ModMenuPopup::onToggleMenuVis)
        );
        menu->getChildren()->lastObject()->setTag(2);

        this->addSharpToggle(
            menu, rightX, 52.f,
            "Level Info",
            ModState::shouldShowButton(keys[3]),
            menu_selector(ModMenuPopup::onToggleMenuVis)
        );
        menu->getChildren()->lastObject()->setTag(3);

        this->addSharpButton(
            menu,
            m_size.width / 2.f,
            22.f,
            130.f,
            22.f,
            "RESET DEFAULTS",
            false,
            menu_selector(ModMenuPopup::onResetDefaults)
        );
    }
}

// Navigation

void ModMenuPopup::onTabSelect(CCObject* sender) {
    this->switchTab(static_cast<Tab>(sender->getTag()));
}

void ModMenuPopup::onCloseCustom(CCObject*) {
    this->onClose(nullptr);
}

// Player handlers

void ModMenuPopup::onToggleNoclip(CCObject*) {
    ModState::setBool("noclip", !ModState::noclip());
    this->rebuildContent();
}

void ModMenuPopup::onToggleSafeMode(CCObject*) {
    ModState::setBool("safe-mode", !ModState::safeMode());
    this->rebuildContent();
}

void ModMenuPopup::onToggleSpeedhack(CCObject*) {
    ModState::setBool("speedhack", !ModState::speedhack());
    this->rebuildContent();
}

void ModMenuPopup::onToggleSpeedhackAudio(CCObject*) {
    ModState::setBool(
        "speedhack-audio",
        !ModState::speedhackAudio()
    );

    this->rebuildContent();
}

void ModMenuPopup::onSetSpeedPreset(CCObject* sender) {
    float speed = static_cast<float>(sender->getTag()) / 100.f;
    ModState::setSpeedMultiplier(speed);
    this->rebuildContent();
}

// Fine speed adjustment

void ModMenuPopup::onStepSpeed(CCObject* sender) {
    float delta = static_cast<float>(sender->getTag()) / 100.f;

    ModState::setSpeedMultiplier(
        ModState::getSpeedMultiplier() + delta
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleNoclipAcc(CCObject*) {
    ModState::setBool(
        "noclip-accuracy",
        !ModState::noclipAccuracy()
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleNoclipDeaths(CCObject*) {
    ModState::setBool(
        "noclip-deaths",
        !ModState::noclipDeaths()
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleNoclipTint(CCObject*) {
    ModState::setBool(
        "noclip-death-tint",
        !ModState::noclipDeathTint()
    );

    this->rebuildContent();
}

// Replay handlers

void ModMenuPopup::onSetReplayMode(CCObject* sender) {
    ReplayBot::setMode(
        static_cast<ReplayBot::Mode>(sender->getTag())
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleCheckpointSync(CCObject*) {
    ReplayBot::setCheckpointSync(
        !ReplayBot::isCheckpointSyncEnabled()
    );

    this->rebuildContent();
}

void ModMenuPopup::onReplaySave(CCObject*) {
    ReplayBot::saveCurrentLevel();
    this->rebuildContent();
}

void ModMenuPopup::onReplayLoad(CCObject*) {
    ReplayBot::loadCurrentLevel();
    this->rebuildContent();
}

void ModMenuPopup::onReplayClear(CCObject*) {
    ReplayBot::clear();
    this->rebuildContent();
}

// Visual handlers

void ModMenuPopup::onToggleHitboxes(CCObject*) {
    ModState::setBool(
        "show-hitboxes",
        !ModState::showHitboxes()
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleHitboxFill(CCObject*) {
    ModState::setBool(
        "hitbox-fill",
        !ModState::hitboxFill()
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleHitboxOnDeath(CCObject*) {
    ModState::setBool(
        "hitbox-on-death",
        !ModState::hitboxOnDeath()
    );

    this->rebuildContent();
}

// New hitbox trail handler

void ModMenuPopup::onToggleHitboxTrail(CCObject*) {
    ModState::setBool(
        "hitbox-trail",
        !ModState::hitboxTrail()
    );

    this->rebuildContent();
}

void ModMenuPopup::onSelectHazardColor(CCObject* sender) {
    ModState::setHitboxColorIndex(
        "hb-hazard-color",
        sender->getTag()
    );

    this->rebuildContent();
}

void ModMenuPopup::onSelectSolidColor(CCObject* sender) {
    ModState::setHitboxColorIndex(
        "hb-solid-color",
        sender->getTag()
    );

    this->rebuildContent();
}

void ModMenuPopup::onSelectPlayerColor(CCObject* sender) {
    ModState::setHitboxColorIndex(
        "hb-player-color",
        sender->getTag()
    );

    this->rebuildContent();
}

// Unlockable handlers

void ModMenuPopup::onToggleUnlockIcons(CCObject*) {
    ModState::setBool(
        "unlock-icons",
        !ModState::unlockIcons()
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleUnlockColors(CCObject*) {
    ModState::setBool(
        "unlock-colors",
        !ModState::unlockColors()
    );

    this->rebuildContent();
}

// Physics HUD handlers

void ModMenuPopup::onTogglePhysicsDisplay(CCObject*) {
    ModState::setBool(
        "physics-display",
        !ModState::physicsDisplay()
    );

    this->rebuildContent();
}

void ModMenuPopup::onToggleDualInspector(CCObject*) {
    ModState::setBool(
        "dual-inspector",
        !ModState::dualInspector()
    );

    this->rebuildContent();
}

// Cheat indicator handler

void ModMenuPopup::onToggleCheatIndicator(CCObject*) {
    ModState::setBool(
        "cheat-indicator",
        !ModState::cheatIndicator()
    );

    this->rebuildContent();
}

// Settings handlers

void ModMenuPopup::onSelectAccent(CCObject* sender) {
    ModState::setAccentIndex(sender->getTag());

    this->rebuildFrame();
    this->rebuildTabs();
    this->rebuildContent();

    refreshCornerButtons();
}

void ModMenuPopup::onChangeOpacity(CCObject* sender) {
    ModState::setOpacityPercent(
        ModState::getOpacityPercent() + sender->getTag()
    );

    this->rebuildFrame();
    this->rebuildTabs();
    this->rebuildContent();

    refreshCornerButtons();
}

void ModMenuPopup::onChangeBtnScale(CCObject* sender) {
    float delta = sender->getTag() > 0 ? 0.1f : -0.1f;

    ModState::setButtonScale(
        ModState::getButtonScale() + delta
    );

    this->rebuildContent();
    refreshCornerButtons();
}

void ModMenuPopup::onSelectCorner(CCObject* sender) {
    ModState::setButtonCorner(
        static_cast<ModState::Corner>(sender->getTag())
    );

    this->rebuildContent();
    refreshCornerButtons();
}

void ModMenuPopup::onToggleMenuVis(CCObject* sender) {
    constexpr std::array<char const*, 4> keys = {
        "show-in-main-menu",
        "show-in-pause-menu",
        "show-in-editor-pause",
        "show-in-level-info"
    };

    int tag = sender->getTag();

    if (tag >= 0 && tag < 4) {
        bool cur = Mod::get()->getSettingValue<bool>(keys[tag]);

        Mod::get()->setSettingValue<bool>(
            keys[tag],
            !cur
        );
    }

    this->rebuildContent();
    refreshCornerButtons();
}

void ModMenuPopup::onResetDefaults(CCObject*) {
    ModState::resetUIToDefaults();

    this->rebuildFrame();
    this->rebuildTabs();
    this->rebuildContent();

    refreshCornerButtons();
}
