#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CCScheduler.hpp>

#include "ModMenuPopup.hpp"
#include "ModState.hpp"

#include <fmt/format.h>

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
        if (g_lastAudioPitch == pitch) return;

        auto audio = FMODAudioEngine::sharedEngine();
        if (!audio || !audio->m_system) return;

        FMOD::ChannelGroup* masterGroup = nullptr;
        if (audio->m_system->getMasterChannelGroup(&masterGroup) == FMOD_OK && masterGroup) {
            masterGroup->setPitch(pitch);
            g_lastAudioPitch = pitch;
        }
    }

    void addCornerButton(CCLayer* layer, char const* idSuffix, CCPoint position, float scale = 0.62f) {
        if (!layer) return;

        auto fullMenuId = fmt::format("{}/{}", Mod::get()->getID(), idSuffix);
        if (layer->getChildByID(fullMenuId)) return;

        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!spr) return;
        spr->setScale(scale);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            &g_launcher,
            menu_selector(MenuLauncher::onOpenMenu)
        );
        btn->setID(fmt::format("{}/corner-btn", Mod::get()->getID()));

        auto menu = CCMenu::create();
        menu->setID(fullMenuId);
        menu->setPosition(position);
        menu->addChild(btn);

        layer->addChild(menu, 100);
    }
}

class $modify(CMMMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (ModState::shouldShowButton("show-in-main-menu")) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            addCornerButton(this, "corner-menu-main", {winSize.width - 28.f, winSize.height - 28.f});
        }

        return true;
    }
};

class $modify(CMMPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (ModState::shouldShowButton("show-in-pause-menu")) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            addCornerButton(this, "corner-menu-pause", {winSize.width - 28.f, winSize.height - 28.f});
        }
    }
};

class $modify(CMMEditorPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;

        if (ModState::shouldShowButton("show-in-editor-pause")) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            addCornerButton(this, "corner-menu-editor-pause", {winSize.width - 28.f, 28.f});
        }

        return true;
    }
};

class $modify(CMMLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (ModState::shouldShowButton("show-in-level-info")) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            addCornerButton(this, "corner-menu-level-info", {winSize.width - 28.f, winSize.height - 28.f});
        }

        return true;
    }
};

class $modify(CMMPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (ModState::noclip() && obj != m_anticheatSpike) {
            return;
        }
        PlayLayer::destroyPlayer(player, obj);
    }
};

class $modify(CMMGJGameLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (ModState::safeMode()) {
            return;
        }
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

class $modify(CMMGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (ModState::unlockIcons()) {
            return true;
        }
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (ModState::unlockColors()) {
            return true;
        }
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(CMMScheduler, CCScheduler) {
    void update(float dt) {
        bool inLevel = PlayLayer::get() != nullptr;
        bool speedActive = ModState::speedhack() && inLevel;
        float mult = speedActive ? ModState::getSpeedMultiplier() : 1.0f;

        if (speedActive) {
            dt *= mult;
        }

        setAudioPitch((speedActive && ModState::speedhackAudio()) ? mult : 1.0f);
        CCScheduler::update(dt);
    }
};
