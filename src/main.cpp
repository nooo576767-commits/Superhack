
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
#include "HitboxOverlay.hpp"

#include <fmt/format.h>
#include <array>
#include <algorithm>
#include <string>
#include <cmath>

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

    // Noclip statistics

    int g_noclipTotalFrames = 0;
    int g_noclipHitFrames = 0;
    int g_noclipDeathCount = 0;

    bool g_noclipHitThisFrame = false;
    bool g_noclipWasInHazard = false;

    float g_deathTintAlpha = 0.f;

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
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, dontCreateObjects))
            return false;

        // Physics HUD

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

        // Hitbox overlay

        if (m_objectLayer) {
            auto hb = HitboxOverlay::create();

            if (hb) {
                hb->setID(
                    fmt::format(
                        "{}/hitbox-overlay",
                        Mod::get()->getID()
                    )
                );

                m_objectLayer->addChild(hb, 500);
            }
        }

        // Death tint layer

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tint = CCLayerColor::create(
            {255, 45, 55, 0},
            winSize.width,
            winSize.height
        );

        tint->setID(
            fmt::format(
                "{}/noclip-tint",
                Mod::get()->getID()
            )
        );

        this->addChild(tint, 190);

        // Noclip statistics label

        auto ncLabel = CCLabelBMFont::create(
            "",
            "bigFont.fnt"
        );

        ncLabel->setScale(0.32f);
        ncLabel->setAnchorPoint({1.f, 1.f});

        ncLabel->setPosition({
            winSize.width - 10.f,
            winSize.height - 22.f
        });

        ncLabel->setID(
            fmt::format(
                "{}/noclip-hud",
                Mod::get()->getID()
            )
        );

        ncLabel->setVisible(false);

        this->addChild(ncLabel, 200);

        // Cheat Indicator

        auto cheatIndicator = CCLayerColor::create(
            {70, 225, 110, 220},
            8.f,
            8.f
        );

        cheatIndicator->setPosition({
            winSize.width - 18.f,
            winSize.height - 16.f
        });

        cheatIndicator->setID(
            fmt::format(
                "{}/cheat-indicator",
                Mod::get()->getID()
            )
        );

        cheatIndicator->setVisible(
            ModState::cheatIndicator()
        );

        this->addChild(cheatIndicator, 201);

        // Reset attempt statistics

        g_noclipTotalFrames = 0;
        g_noclipHitFrames = 0;
        g_noclipDeathCount = 0;

        g_noclipHitThisFrame = false;
        g_noclipWasInHazard = false;

        g_deathTintAlpha = 0.f;

        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (ModState::noclip() && obj != m_anticheatSpike) {
            g_noclipHitThisFrame = true;

            if (!g_noclipWasInHazard) {
                ++g_noclipDeathCount;
                g_noclipWasInHazard = true;
            }

            if (ModState::noclipDeathTint()) {
                g_deathTintAlpha = 95.f;
            }

            return;
        }

        auto hbId = fmt::format(
            "{}/hitbox-overlay",
            Mod::get()->getID()
        );

        if (m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(
                m_objectLayer->getChildByID(hbId)
            )) {
                hb->setDeadInAttempt(true);
            }
        }

        PlayLayer::destroyPlayer(player, obj);
    }

    void resetLevel() {
        g_noclipTotalFrames = 0;
        g_noclipHitFrames = 0;
        g_noclipDeathCount = 0;

        g_noclipHitThisFrame = false;
        g_noclipWasInHazard = false;

        g_deathTintAlpha = 0.f;

        auto hbId = fmt::format(
            "{}/hitbox-overlay",
            Mod::get()->getID()
        );

        if (m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(
                m_objectLayer->getChildByID(hbId)
            )) {
                hb->setDeadInAttempt(false);
                hb->clearTrail();
            }
        }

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

// Speedhack, HUD, hitboxes, and noclip statistics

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

        // Update the game first.
        // This prevents overlays from reading the previous frame.

        CCScheduler::update(dt);

        auto pl = PlayLayer::get();

        if (!pl)
            return;

        // Physics HUD

        auto hudId = fmt::format(
            "{}/physics-hud",
            Mod::get()->getID()
        );

        if (auto hud = static_cast<PhysicsHUD*>(
            pl->getChildByID(hudId)
        )) {
            hud->refreshFromPlayLayer(pl);
        }

        // Hitbox overlay

        auto hbId = fmt::format(
            "{}/hitbox-overlay",
            Mod::get()->getID()
        );

        if (pl->m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(
                pl->m_objectLayer->getChildByID(hbId)
            )) {
                hb->refreshFromPlayLayer(pl);
            }
        }

        // Cheat Indicator

        auto cheatId = fmt::format(
            "{}/cheat-indicator",
            Mod::get()->getID()
        );

        if (auto indicator = static_cast<CCLayerColor*>(
            pl->getChildByID(cheatId)
        )) {
            bool speedModified =
                ModState::speedhack() &&
                std::abs(
                    ModState::getSpeedMultiplier() - 1.0f
                ) > 0.001f;

            bool cheating =
                ModState::noclip() ||
                speedModified ||
                ReplayBot::getMode() == ReplayBot::Mode::Play;

            indicator->setColor(
                cheating
                    ? ccColor3B{235, 55, 65}
                    : ccColor3B{70, 225, 110}
            );

            indicator->setVisible(
                ModState::cheatIndicator()
            );
        }

        // Noclip statistics

        if (ModState::noclip()) {
            ++g_noclipTotalFrames;

            if (g_noclipHitThisFrame) {
                ++g_noclipHitFrames;
            }
            else {
                g_noclipWasInHazard = false;
            }

            g_noclipHitThisFrame = false;
        }

        // Death tint fade

        auto tintId = fmt::format(
            "{}/noclip-tint",
            Mod::get()->getID()
        );

        if (auto tint = static_cast<CCLayerColor*>(
            pl->getChildByID(tintId)
        )) {
            if (g_deathTintAlpha > 0.f) {
                g_deathTintAlpha = std::max(
                    0.f,
                    g_deathTintAlpha - dt * 380.f
                );
            }

            tint->setOpacity(
                static_cast<GLubyte>(g_deathTintAlpha)
            );
        }

        // Noclip statistics HUD

        auto ncId = fmt::format(
            "{}/noclip-hud",
            Mod::get()->getID()
        );

        if (auto ncLabel = static_cast<CCLabelBMFont*>(
            pl->getChildByID(ncId)
        )) {
            bool showAcc =
                ModState::noclip() &&
                ModState::noclipAccuracy();

            bool showD =
                ModState::noclip() &&
                ModState::noclipDeaths();

            if (showAcc || showD) {
                float acc = (
                    g_noclipTotalFrames > 0
                )
                    ? (
                        100.f *
                        static_cast<float>(
                            g_noclipTotalFrames - g_noclipHitFrames
                        ) /
                        static_cast<float>(g_noclipTotalFrames)
                    )
                    : 100.f;

                std::string labelText;

                if (showAcc && showD) {
                    labelText = fmt::format(
                        "{:.2f}% | {} deaths",
                        acc,
                        g_noclipDeathCount
                    );
                }
                else if (showAcc) {
                    labelText = fmt::format(
                        "{:.2f}%",
                        acc
                    );
                }
                else {
                    labelText = fmt::format(
                        "{} deaths",
                        g_noclipDeathCount
                    );
                }

                ncLabel->setString(labelText.c_str());
                ncLabel->setVisible(true);
            }
            else {
                ncLabel->setVisible(false);
            }
        }
    }

};
