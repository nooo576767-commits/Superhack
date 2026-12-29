#include "ModMenuPopup.hpp"
#include "ModState.hpp"

#include <array>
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
    if (!Popup::init(380.f, 250.f)) {
        return false;
    }

    this->setTitle("Superhack");

    // Background panel inside the popup for the active tab
    auto panel = CCScale9Sprite::create("square02b_001.png");
    panel->setColor({0, 0, 0});
    panel->setOpacity(75);
    panel->setContentSize({344.f, 168.f});
    panel->setPosition({m_size.width / 2.f, m_size.height / 2.f - 20.f});
    m_mainLayer->addChild(panel);

    // Tab buttons row
    auto tabMenu = CCMenu::create();
    tabMenu->setPosition({m_size.width / 2.f, m_size.height - 56.f});
    m_mainLayer->addChild(tabMenu);

    auto makeTabSprite = [](char const* text, bool active) {
        auto spr = ButtonSprite::create(
            text,
            110,
            true,
            "bigFont.fnt",
            active ? "GJ_button_01.png" : "GJ_button_04.png",
            26.f,
            0.6f
        );
        return spr;
    };

    m_playerTabBtn = CCMenuItemSpriteExtra::create(
        makeTabSprite("Player", true),
        this,
        menu_selector(ModMenuPopup::onTabPlayer)
    );
    m_playerTabBtn->setPosition({-68.f, 0.f});
    tabMenu->addChild(m_playerTabBtn);

    m_uiTabBtn = CCMenuItemSpriteExtra::create(
        makeTabSprite("Icons & UI", false),
        this,
        menu_selector(ModMenuPopup::onTabUI)
    );
    m_uiTabBtn->setPosition({68.f, 0.f});
    tabMenu->addChild(m_uiTabBtn);

    m_contentNode = CCNode::create();
    m_contentNode->setContentSize(m_size);
    m_contentNode->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_contentNode);

    this->switchTab(Tab::Player);
    return true;
}

void ModMenuPopup::switchTab(Tab tab) {
    m_currentTab = tab;

    auto updateTabVisual = [](CCMenuItemSpriteExtra* btn, char const* text, bool active) {
        if (!btn) return;
        auto spr = ButtonSprite::create(
            text,
            110,
            true,
            "bigFont.fnt",
            active ? "GJ_button_01.png" : "GJ_button_04.png",
            26.f,
            0.6f
        );
        btn->setNormalImage(spr);
    };

    updateTabVisual(m_playerTabBtn, "Player", tab == Tab::Player);
    updateTabVisual(m_uiTabBtn, "Icons & UI", tab == Tab::VisualsAndUI);

    this->rebuildTabContent();
}

void ModMenuPopup::addToggleRow(
    CCMenu* menu,
    float x,
    float y,
    char const* label,
    bool initialState,
    SEL_MenuHandler callback
) {
    auto toggler = CCMenuItemToggler::createWithStandardSprites(
        this,
        callback,
        0.72f
    );
    toggler->toggle(initialState);
    toggler->setPosition({x, y});
    menu->addChild(toggler);

    auto text = CCLabelBMFont::create(label, "bigFont.fnt");
    text->setScale(0.42f);
    text->setAnchorPoint({0.f, 0.5f});
    text->setPosition({x + 20.f, y});
    m_contentNode->addChild(text);
}

void ModMenuPopup::rebuildTabContent() {
    m_contentNode->removeAllChildren();
    m_speedLabel = nullptr;

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_contentNode->addChild(menu);

    float leftX = 48.f;
    float rightX = 205.f;
    float topRowY = 160.f;

    if (m_currentTab == Tab::Player) {
        this->addToggleRow(menu, leftX, topRowY, "Noclip", ModState::noclip(), menu_selector(ModMenuPopup::onToggleNoclip));
        this->addToggleRow(menu, rightX, topRowY, "Safe Mode", ModState::safeMode(), menu_selector(ModMenuPopup::onToggleSafeMode));

        this->addToggleRow(menu, leftX, topRowY - 38.f, "Speedhack", ModState::speedhack(), menu_selector(ModMenuPopup::onToggleSpeedhack));
        this->addToggleRow(menu, rightX, topRowY - 38.f, "Audio Sync", ModState::speedhackAudio(), menu_selector(ModMenuPopup::onToggleSpeedhackAudio));

        m_speedLabel = CCLabelBMFont::create(
            fmt::format("Speed: {:.2f}x", ModState::getSpeedMultiplier()).c_str(),
            "goldFont.fnt"
        );
        m_speedLabel->setScale(0.55f);
        m_speedLabel->setPosition({m_size.width / 2.f, topRowY - 72.f});
        m_contentNode->addChild(m_speedLabel);

        constexpr std::array<float, 5> presets = {0.5f, 0.75f, 1.25f, 1.5f, 2.0f};
        float startX = m_size.width / 2.f - 120.f;
        for (size_t i = 0; i < presets.size(); ++i) {
            float speed = presets[i];
            auto label = fmt::format("{:.2f}x", speed);
            if (label.ends_with("0x") && !label.ends_with(".00x")) {
                label.pop_back();
                label.pop_back();
                label.push_back('x');
            }
            auto spr = ButtonSprite::create(label.c_str(), 44, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.45f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(ModMenuPopup::onSetSpeedPreset)
            );
            btn->setTag(static_cast<int>(speed * 100.f));
            btn->setPosition({startX + static_cast<float>(i) * 60.f, topRowY - 102.f});
            menu->addChild(btn);
        }
    } else {
        this->addToggleRow(menu, leftX, topRowY, "Unlock Icons", ModState::unlockIcons(), menu_selector(ModMenuPopup::onToggleUnlockIcons));
        this->addToggleRow(menu, rightX, topRowY, "Unlock Colors", ModState::unlockColors(), menu_selector(ModMenuPopup::onToggleUnlockColors));

        auto section = CCLabelBMFont::create("Corner Button Locations (reopen menu to apply)", "chatFont.fnt");
        section->setScale(0.68f);
        section->setColor({200, 200, 200});
        section->setPosition({m_size.width / 2.f, topRowY - 36.f});
        m_contentNode->addChild(section);

        this->addToggleRow(
            menu, leftX, topRowY - 68.f, "Main Menu",
            ModState::shouldShowButton("show-in-main-menu"),
            menu_selector(ModMenuPopup::onToggleMainMenuBtn)
        );
        this->addToggleRow(
            menu, rightX, topRowY - 68.f, "Pause Menu",
            ModState::shouldShowButton("show-in-pause-menu"),
            menu_selector(ModMenuPopup::onTogglePauseMenuBtn)
        );
        this->addToggleRow(
            menu, leftX, topRowY - 104.f, "Editor Pause",
            ModState::shouldShowButton("show-in-editor-pause"),
            menu_selector(ModMenuPopup::onToggleEditorPauseBtn)
        );
        this->addToggleRow(
            menu, rightX, topRowY - 104.f, "Level Info",
            ModState::shouldShowButton("show-in-level-info"),
            menu_selector(ModMenuPopup::onToggleLevelInfoBtn)
        );
    }
}

void ModMenuPopup::onTabPlayer(CCObject*) {
    if (m_currentTab != Tab::Player) this->switchTab(Tab::Player);
}

void ModMenuPopup::onTabUI(CCObject*) {
    if (m_currentTab != Tab::VisualsAndUI) this->switchTab(Tab::VisualsAndUI);
}

void ModMenuPopup::onToggleNoclip(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    ModState::setBool("noclip", !toggler->isToggled());
}

void ModMenuPopup::onToggleSafeMode(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    ModState::setBool("safe-mode", !toggler->isToggled());
}

void ModMenuPopup::onToggleSpeedhack(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    ModState::setBool("speedhack", !toggler->isToggled());
}

void ModMenuPopup::onToggleSpeedhackAudio(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    ModState::setBool("speedhack-audio", !toggler->isToggled());
}

void ModMenuPopup::onSetSpeedPreset(CCObject* sender) {
    float speed = static_cast<float>(sender->getTag()) / 100.f;
    ModState::setSpeedMultiplier(speed);
    if (m_speedLabel) {
        m_speedLabel->setString(fmt::format("Speed: {:.2f}x", speed).c_str());
    }
}

void ModMenuPopup::onToggleUnlockIcons(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    ModState::setBool("unlock-icons", !toggler->isToggled());
}

void ModMenuPopup::onToggleUnlockColors(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    ModState::setBool("unlock-colors", !toggler->isToggled());
}

void ModMenuPopup::onToggleMainMenuBtn(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    Mod::get()->setSettingValue<bool>("show-in-main-menu", !toggler->isToggled());
}

void ModMenuPopup::onTogglePauseMenuBtn(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    Mod::get()->setSettingValue<bool>("show-in-pause-menu", !toggler->isToggled());
}

void ModMenuPopup::onToggleEditorPauseBtn(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    Mod::get()->setSettingValue<bool>("show-in-editor-pause", !toggler->isToggled());
}

void ModMenuPopup::onToggleLevelInfoBtn(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    Mod::get()->setSettingValue<bool>("show-in-level-info", !toggler->isToggled());
}
