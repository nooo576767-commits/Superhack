
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CCScheduler.hpp>

#include "ModMenuPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"
#include "PhysicsHUD.hpp"

#include <fmt/format.h>
#include <array>
#include <algorithm>

using namespace geode::prelude;

namespace {

    class MenuLauncher : public CCObject {
    public:
        void onOpenMenu(CCObject*) {
            if (auto popup = ModMenuPopup::create()) {
                popup->show();
            }
        }
    };

    MenuLauncher g_launcher;

    float g_lastAudioPitch = 1.0f;

    void setAudioPitch(float pitch) {
        if (g_lastAudioPitch == pitch)
            return;

        auto audio = FMODAudioEngine::sharedEngine();

        if (!audio || !audio->m_system)
            return;

        FMOD::ChannelGroup* masterGroup = nullptr;

        if (
            audio->m_system->getMasterChannelGroup(&masterGroup)
                == FMOD_OK &&
            masterGroup
        ) {
            masterGroup->setPitch(pitch);
            g_lastAudioPitch = pitch;
        }
    }

    CCSprite* makeDummySprite() {
        return nullptr;
    }

    CCNode* createSharpButtonNode() {
        constexpr float boxSize = 28.f;

        auto accent = ModState::getAccentColor();
        auto alpha = ModState::getPanelAlpha();

        auto box = CCLayerColor::create(
            {28, 30, 34, alpha},
            boxSize,
            boxSize
        );

        box->ignoreAnchorPointForPosition(false);
        box->setAnchorPoint({0.5f, 0.5f});

        constexpr float t = 1.f;

        auto top = CCLayerColor::create(
            {accent.r, accent.g, accent.b, 200},
            boxSize,
            t
        );

        top->setPosition({0.f, boxSize - t});
        box->addChild(top);

        auto bot = CCLayerColor::create(
            {accent.r, accent.g, accent.b, 200},
            boxSize,
            t
        );

        bot->setPosition({0.f, 0.f});
        box->addChild(bot);

        auto left = CCLayerColor::create(
            {accent.r, accent.g, accent.b, 200},
            t,
            boxSize
        );

        left->setPosition({0.f, 0.f});
        box->addChild(left);

        auto right = CCLayerColor::create(
            {accent.r, accent.g, accent.b, 200},
            t,
            boxSize
        );

        right->setPosition({boxSize - t, 0.f});
        box->addChild(right);

        auto lbl = CCLabelBMFont::create(
            "SH",
            "bigFont.fnt"
        );

        lbl->setScale(0.36f);
        lbl->setColor({235, 238, 242});
        lbl->setPosition({
            boxSize / 2.f,
            boxSize / 2.f
        });

        box->addChild(lbl);

        box->setScale(ModState::getButtonScale());

        return box;
    }

    void addOrUpdateCornerButton(
        CCNode* layer,
        char const* idSuffix,
        char const* settingKey
    ) {
        if (!layer)
            return;

        auto fullMenuId = fmt::format(
            "{}/{}",
            Mod::get()->getID(),
            idSuffix
        );

        if (auto old = layer->getChildByID(fullMenuId)) {
            old->removeFromParent();
        }

        if (!ModState::shouldShowButton(settingKey))
            return;

        auto btnNode = createSharpButtonNode();

        auto btn = CCMenuItemSpriteExtra::create(
            btnNode,
            &g_launcher,
            menu_selector(MenuLauncher::onOpenMenu)
        );

        btn->setID(
            fmt::format(
                "{}/corner-btn",
                Mod::get()->getID()
            )
        );

        auto menu = CCMenu::create();
        menu->setID(fullMenuId);

        float halfSize = 14.f * ModState::getButtonScale();

        menu->setPosition(
            ModState::getCornerPosition(
                ModState::getButtonCorner(),
                halfSize,
                10.f
            )
        );

        menu->addChild(btn);

        layer->addChild(menu, 100);
    }

}

void refreshCornerButtons() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();

    if (!scene || !scene->getChildren())
        return;

    struct Entry {
        char const* idSuffix;
        char const* settingKey;
    };

    constexpr std::array<Entry, 4> entries = {{
        {"corner-menu-main", "show-in-main-menu"},
        {"corner-menu-pause", "show-in-pause-menu"},
        {"corner-menu-editor-pause", "show-in-editor-pause"},
        {"corner-menu-level-info", "show-in-level-info"}
    }};

    for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
        if (!child)
            continue;

        for (auto const& e : entries) {
            auto fullId = fmt::format(
                "{}/{}",
                Mod::get()->getID(),
                e.idSuffix
            );

            if (child->getChildByID(fullId)) {
                addOrUpdateCornerButton(
                    child,
                    e.idSuffix,
                    e.settingKey
                );
            }
        }
    }
}

// Main menu

class $modify(CMMMenuLayer, MenuLayer) {

    bool init() {
        if (!MenuLayer::init())
            return false;

        addOrUpdateCornerButton(
            this,
            "corner-menu-main",
            "show-in-main-menu"
        );

        return true;
    }

};

// Pause menu

class $modify(CMMPauseLayer, PauseLayer) {

    void customSetup() {
        PauseLayer::customSetup();

        addOrUpdateCornerButton(
            this,
            "corner-menu-pause",
            "show-in-pause-menu"
        );
    }

};

// Editor pause menu

class $modify(CMMEditorPauseLayer, EditorPauseLayer) {

    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor))
            return false;

        addOrUpdateCornerButton(
            this,
            "corner-menu-editor-pause",
            "show-in-editor-pause"
        );

        return true;
    }

};

// Level information menu

class $modify(CMMLevelInfoLayer, LevelInfoLayer) {

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        addOrUpdateCornerButton(
            this,
            "corner-menu-level-info",
            "show-in-level-info"
        );

        return true;
    }

};

// Gameplay

class $modify(CMMPlayLayer, PlayLayer) {

    bool init(
        GJGameLevel* level,
        bool useReplay,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects))
            return false;

        auto hud = PhysicsHUD::create();

        if (hud) {
            hud->setID(
                fmt::format(
                    "{}/physics-hud",
                    Mod::get()->getID()
                )
            );

            this->addChild(hud, 200);
        }

        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (
            ModState::noclip() &&
            obj != m_anticheatSpike
        ) {
            return;
        }

        PlayLayer::destroyPlayer(player, obj);
    }

    void resetLevel() {
        ReplayBot::onResetLevel(m_isPracticeMode);

        PlayLayer::resetLevel();
    }

    CheckpointObject* createCheckpoint() {
        auto cp = PlayLayer::createCheckpoint();

        ReplayBot::onCreateCheckpoint();

        return cp;
    }

    void loadFromCheckpoint(CheckpointObject* cp) {
        ReplayBot::onLoadCheckpoint();

        PlayLayer::loadFromCheckpoint(cp);
    }

};

// Replay input and tick processing

class $modify(CMMGJBaseGameLayer, GJBaseGameLayer) {

    void handleButton(
        bool down,
        int button,
        bool isPlayer1
    ) {
        ReplayBot::onHandleButton(
            down,
            button,
            isPlayer1
        );

        GJBaseGameLayer::handleButton(
            down,
            button,
            isPlayer1
        );
    }

    void processCommands(
        float dt,
        bool isHalfTick,
        bool isLastTick
    ) {
        if (!isHalfTick) {
            ReplayBot::onProcessTick(this);
        }

        GJBaseGameLayer::processCommands(
            dt,
            isHalfTick,
            isLastTick
        );
    }

};

// Safe mode

class $modify(CMMGJGameLevel, GJGameLevel) {

    void savePercentage(
        int percent,
        bool isPracticeMode,
        int clicks,
        int attempts,
        bool isChkValid
    ) {
        if (ModState::safeMode())
            return;

        GJGameLevel::savePercentage(
            percent,
            isPracticeMode,
            clicks,
            attempts,
            isChkValid
        );
    }

};

// Unlock icons and colors

class $modify(CMMGameManager, GameManager) {

    bool isIconUnlocked(int id, IconType type) {
        if (ModState::unlockIcons())
            return true;

        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (ModState::unlockColors())
            return true;

        return GameManager::isColorUnlocked(id, type);
    }

};

// Speedhack

class $modify(CMMScheduler, CCScheduler) {

    void update(float dt) {
        bool inLevel = PlayLayer::get() != nullptr;

        bool speedActive =
            ModState::speedhack() && inLevel;

        float mult = speedActive
            ? ModState::getSpeedMultiplier()
            : 1.0f;

        if (speedActive) {
            dt *= mult;
        }

        setAudioPitch(
            (speedActive && ModState::speedhackAudio())
                ? mult
                : 1.0f
        );

        // Update Physics HUD before the scheduler processes the frame.
        if (auto pl = PlayLayer::get()) {
            auto hudId = fmt::format(
                "{}/physics-hud",
                Mod::get()->getID()
            );

            if (auto hud = static_cast<PhysicsHUD*>(
                pl->getChildByID(hudId)
            )) {
                hud->refreshFromPlayLayer(pl);
            }
        }

        CCScheduler::update(dt);
    }

};
