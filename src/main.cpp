#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/CCCircleWave.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>

#include "ModMenuPopup.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"
#include "PhysicsHUD.hpp"
#include "HitboxOverlay.hpp"

#include <fmt/format.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <sstream>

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

    class DraggableButtonMenu : public CCMenu {
    protected:
        bool m_dragging = false;
        CCPoint m_touchStart = {0.f, 0.f};
        CCPoint m_menuStart = {0.f, 0.f};

    public:
        static DraggableButtonMenu* create() {
            auto ret = new DraggableButtonMenu();
            if (ret && ret->init()) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
            m_dragging = false;
            m_touchStart = touch->getLocation();
            m_menuStart = this->getPosition();
            return CCMenu::ccTouchBegan(touch, event);
        }

        void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
            if (ModState::freeMoveButton()) {
                CCPoint cur = touch->getLocation();
                float dist = ccpDistance(cur, m_touchStart);
                if (dist > 6.f || m_dragging) {
                    m_dragging = true;
                    auto winSize = CCDirector::sharedDirector()->getWinSize();
                    float half = 14.f * ModState::getButtonScale();
                    CCPoint next = {
                        std::clamp(m_menuStart.x + (cur.x - m_touchStart.x), half, winSize.width - half),
                        std::clamp(m_menuStart.y + (cur.y - m_touchStart.y), half, winSize.height - half)
                    };
                    this->setPosition(next);
                    return;
                }
            }
            CCMenu::ccTouchMoved(touch, event);
        }

        void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
            if (m_dragging) {
                ModState::setCustomButtonPos(this->getPosition());
                m_dragging = false;
                if (m_pSelectedItem) {
                    m_pSelectedItem->unselected();
                    m_pSelectedItem = nullptr;
                }
                m_eState = kCCMenuStateWaiting;
                return;
            }
            CCMenu::ccTouchEnded(touch, event);
        }

        void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
            m_dragging = false;
            CCMenu::ccTouchCancelled(touch, event);
        }
    };

    float g_lastAudioPitch = 1.0f;

    int g_noclipTotalFrames = 0;
    int g_noclipHitFrames = 0;
    int g_noclipDeathCount = 0;
    bool g_noclipHitThisFrame = false;
    bool g_noclipWasInHazard = false;
    bool g_noclipForceKill = false;
    float g_deathTintAlpha = 0.f;

    // Best Run tracking for Labels tab
    float g_runStartPercent = 0.f;
    float g_bestRunPercent = 0.f;
    float g_bestRunStart = 0.f;
    float g_bestRunEnd = 0.f;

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

    CCNode* createSharpButtonNode() {
        constexpr float boxSize = 28.f;
        auto accent = ModState::getAccentColor();
        auto alpha = ModState::getPanelAlpha();

        auto box = CCLayerColor::create({28, 30, 34, alpha}, boxSize, boxSize);
        box->ignoreAnchorPointForPosition(false);
        box->setAnchorPoint({0.5f, 0.5f});

        constexpr float t = 1.f;

        auto top = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, boxSize, t);
        top->setPosition({0.f, boxSize - t});
        box->addChild(top);

        auto bot = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, boxSize, t);
        bot->setPosition({0.f, 0.f});
        box->addChild(bot);

        auto left = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, t, boxSize);
        left->setPosition({0.f, 0.f});
        box->addChild(left);

        auto right = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, t, boxSize);
        right->setPosition({boxSize - t, 0.f});
        box->addChild(right);

        auto lbl = CCLabelBMFont::create("SH", "bigFont.fnt");
        lbl->setScale(0.36f);
        lbl->setColor({235, 238, 242});
        lbl->setPosition({boxSize / 2.f, boxSize / 2.f});
        box->addChild(lbl);

        box->setScale(ModState::getButtonScale());
        return box;
    }

    void addOrUpdateMenuButton(
        CCNode* layer,
        char const* idSuffix,
        char const* settingKey,
        char const* targetNodeMenuId
    ) {
        if (!layer) return;

        auto fullBtnId = fmt::format("{}/{}", Mod::get()->getID(), idSuffix);
        auto fullFallbackId = fmt::format("{}/{}-menu", Mod::get()->getID(), idSuffix);

        if (targetNodeMenuId) {
            if (auto nodeMenu = layer->getChildByID(targetNodeMenuId)) {
                if (auto oldBtn = nodeMenu->getChildByID(fullBtnId)) {
                    oldBtn->removeFromParent();
                    nodeMenu->updateLayout();
                }
            }
        }

        if (auto oldMenu = layer->getChildByID(fullFallbackId)) {
            oldMenu->removeFromParent();
        }

        if (!ModState::shouldShowButton(settingKey)) return;

        auto btnNode = createSharpButtonNode();

        auto btn = CCMenuItemSpriteExtra::create(
            btnNode,
            &g_launcher,
            menu_selector(MenuLauncher::onOpenMenu)
        );

        btn->setID(fullBtnId);

        if (!ModState::freeMoveButton() && targetNodeMenuId) {
            if (auto nodeMenu = layer->getChildByID(targetNodeMenuId)) {
                nodeMenu->addChild(btn);
                nodeMenu->updateLayout();
                return;
            }
        }

        auto menu = DraggableButtonMenu::create();
        menu->setID(fullFallbackId);

        float halfSize = 14.f * ModState::getButtonScale();
        CCPoint pos = ModState::freeMoveButton()
            ? ModState::getCustomButtonPos(halfSize, 10.f)
            : ModState::getCornerPosition(ModState::getButtonCorner(), halfSize, 10.f);

        menu->setPosition(pos);
        menu->addChild(btn);
        layer->addChild(menu, 100);
    }

}

void refreshCornerButtons() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene || !scene->getChildren()) return;

    struct Entry {
        char const* idSuffix;
        char const* settingKey;
        char const* nodeMenuId;
    };

    constexpr std::array<Entry, 9> entries = {{
        {"btn-main",          "show-in-main-menu",     "right-side-menu"},
        {"btn-pause",         "show-in-pause-menu",    "right-button-menu"},
        {"btn-editor-pause",  "show-in-editor-pause",  "settings-menu"},
        {"btn-level-info",    "show-in-level-info",    "left-side-menu"},
        {"btn-level-select",  "show-in-level-select",  nullptr},
        {"btn-garage",        "show-in-garage",        nullptr},
        {"btn-level-browser", "show-in-level-browser", nullptr},
        {"btn-creator",       "show-in-creator",       nullptr},
        {"btn-edit-level",    "show-in-edit-level",    nullptr}
    }};

    for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
        if (!child) continue;

        for (auto const& e : entries) {
            auto fullBtnId = fmt::format("{}/{}", Mod::get()->getID(), e.idSuffix);
            auto fullFallbackId = fmt::format("{}/{}-menu", Mod::get()->getID(), e.idSuffix);

            bool found = child->getChildByID(fullFallbackId) != nullptr;

            if (!found && e.nodeMenuId) {
                if (auto nodeMenu = child->getChildByID(e.nodeMenuId)) {
                    found = nodeMenu->getChildByID(fullBtnId) != nullptr;
                }
            }

            if (found) {
                addOrUpdateMenuButton(child, e.idSuffix, e.settingKey, e.nodeMenuId);
            }
        }
    }
}

class $modify(CMMMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addOrUpdateMenuButton(this, "btn-main", "show-in-main-menu", "right-side-menu");
        return true;
    }
};

class $modify(CMMPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        addOrUpdateMenuButton(this, "btn-pause", "show-in-pause-menu", "right-button-menu");
    }
};

class $modify(CMMEditorPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;
        addOrUpdateMenuButton(this, "btn-editor-pause", "show-in-editor-pause", "settings-menu");
        return true;
    }
};

class $modify(CMMLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        addOrUpdateMenuButton(this, "btn-level-info", "show-in-level-info", "left-side-menu");
        return true;
    }

    void onClone(CCObject* sender) {
        if (ModState::copyHack()) {
            this->confirmClone(sender);
            return;
        }
        LevelInfoLayer::onClone(sender);
    }
};

class $modify(CMMLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        addOrUpdateMenuButton(this, "btn-level-select", "show-in-level-select", nullptr);
        return true;
    }
};

class $modify(CMMGJGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;
        addOrUpdateMenuButton(this, "btn-garage", "show-in-garage", nullptr);
        return true;
    }
};

class $modify(CMMLevelBrowserLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* search) {
        if (!LevelBrowserLayer::init(search)) return false;
        addOrUpdateMenuButton(this, "btn-level-browser", "show-in-level-browser", nullptr);
        return true;
    }
};

class $modify(CMMCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        addOrUpdateMenuButton(this, "btn-creator", "show-in-creator", nullptr);
        return true;
    }
};

class $modify(CMMEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (ModState::verifyHack() && level) {
            level->m_isVerified = 1;
            level->m_isVerifiedRaw = true;
        }
        if (!EditLevelLayer::init(level)) return false;
        addOrUpdateMenuButton(this, "btn-edit-level", "show-in-edit-level", nullptr);
        return true;
    }

    void onShare(CCObject* sender) {
        // Keep m_isVerified set so the share/upload popup sees it as verified
        if (ModState::verifyHack() && m_level) {
            m_level->m_isVerified = 1;
            m_level->m_isVerifiedRaw = true;
        }
        EditLevelLayer::onShare(sender);
    }
};

class $modify(CMMPlayLayer, PlayLayer) {

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        if (auto hud = PhysicsHUD::create()) {
            hud->setID(fmt::format("{}/physics-hud", Mod::get()->getID()));
            this->addChild(hud, 200);
        }

        if (m_objectLayer) {
            auto hb = HitboxOverlay::create();
            hb->setID(fmt::format("{}/hitbox-overlay", Mod::get()->getID()));
            m_objectLayer->addChild(hb, 500);
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tint = CCLayerColor::create({255, 45, 55, 0}, winSize.width, winSize.height);
        tint->setID(fmt::format("{}/noclip-tint", Mod::get()->getID()));
        this->addChild(tint, 190);

        auto ncLabel = CCLabelBMFont::create("", "bigFont.fnt");
        ncLabel->setScale(0.32f);
        ncLabel->setAnchorPoint({1.f, 1.f});
        ncLabel->setPosition({winSize.width - 10.f, winSize.height - 22.f});
        ncLabel->setID(fmt::format("{}/noclip-hud", Mod::get()->getID()));
        ncLabel->setVisible(false);
        this->addChild(ncLabel, 200);

        auto labelsHud = CCLabelBMFont::create("", "bigFont.fnt");
        labelsHud->setScale(0.28f);
        labelsHud->setAnchorPoint({0.f, 1.f});
        labelsHud->setPosition({10.f, winSize.height - 10.f});
        labelsHud->setID(fmt::format("{}/labels-hud", Mod::get()->getID()));
        labelsHud->setVisible(false);
        this->addChild(labelsHud, 200);

        auto ci = CCLayerColor::create({70, 225, 110, 220}, 8.f, 8.f);
        ci->setPosition({winSize.width - 18.f, winSize.height - 16.f});
        ci->setID(fmt::format("{}/cheat-indicator", Mod::get()->getID()));
        ci->setVisible(false);
        this->addChild(ci, 201);

        g_noclipTotalFrames = 0;
        g_noclipHitFrames = 0;
        g_noclipDeathCount = 0;
        g_noclipHitThisFrame = false;
        g_noclipWasInHazard = false;
        g_noclipForceKill = false;
        g_deathTintAlpha = 0.f;

        g_runStartPercent = 0.f;
        g_bestRunPercent = 0.f;
        g_bestRunStart = 0.f;
        g_bestRunEnd = 0.f;

        ReplayBot::onEnterLevel();

        return true;
    }

    void levelComplete() {
        if (ModState::isSafeModeEffective()) {
            bool oldTest = m_isTestMode;
            int oldNormal = m_level ? m_level->m_normalPercent.value() : 0;
            int oldPractice = m_level ? m_level->m_practicePercent : 0;

            m_isTestMode = true;
            PlayLayer::levelComplete();
            m_isTestMode = oldTest;

            if (m_level) {
                m_level->m_normalPercent = oldNormal;
                m_level->m_practicePercent = oldPractice;
            }
            return;
        }

        PlayLayer::levelComplete();
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (ModState::noclip() && !g_noclipForceKill && obj != m_anticheatSpike) {
            g_noclipHitThisFrame = true;

            if (!g_noclipWasInHazard) {
                ++g_noclipDeathCount;
                g_noclipWasInHazard = true;

                // Death count kill limit
                if (ModState::noclipDeathLimitEnabled() && g_noclipDeathCount >= ModState::getNoclipDeathLimit()) {
                    g_noclipForceKill = true;
                    PlayLayer::destroyPlayer(player, obj);
                    g_noclipForceKill = false;
                    return;
                }
            }

            if (ModState::noclipDeathTint()) {
                g_deathTintAlpha = 95.f;
            }

            return;
        }

        if (m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(
                m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID()))
            )) {
                hb->setDeadInAttempt(true);
            }
        }

        PlayLayer::destroyPlayer(player, obj);
    }

    void delayedResetLevel() {
        if (ModState::instantRestart()) {
            this->resetLevel();
            return;
        }

        PlayLayer::delayedResetLevel();
    }

    void resetLevel() {
        g_noclipTotalFrames = 0;
        g_noclipHitFrames = 0;
        g_noclipDeathCount = 0;
        g_noclipHitThisFrame = false;
        g_noclipWasInHazard = false;
        g_noclipForceKill = false;
        g_deathTintAlpha = 0.f;

        if (m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(
                m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID()))
            )) {
                hb->setDeadInAttempt(false);
                hb->clearTrail();
                hb->clearInputMarkers();
            }
        }

        ReplayBot::onResetLevel(m_isPracticeMode);
        PlayLayer::resetLevel();

        g_runStartPercent = this->getCurrentPercent();

        if (ModState::noRespawnBlink()) {
            if (m_player1) m_player1->setOpacity(255);
            if (m_player2) m_player2->setOpacity(255);
        }
    }

    CheckpointObject* createCheckpoint() {
        auto cp = PlayLayer::createCheckpoint();
        ReplayBot::onCreateCheckpoint(cp);
        return cp;
    }

    void removeCheckpoint(bool first) {
        ReplayBot::onRemoveCheckpoint(first);
        PlayLayer::removeCheckpoint(first);
    }

    void loadFromCheckpoint(CheckpointObject* cp) {
        ReplayBot::onLoadCheckpoint(cp);
        PlayLayer::loadFromCheckpoint(cp);
    }
};

class $modify(CMMGJBaseGameLayer, GJBaseGameLayer) {

    void resetLevelVariables() {
        if (ModState::physics21() && m_levelSettings) {
            bool oldEnable22 = m_levelSettings->m_enable22Changes;
            bool oldFixGravity = m_levelSettings->m_fixGravityBug;
            bool oldStaticRot = m_levelSettings->m_allowStaticRotate;
            bool oldRevSync = m_levelSettings->m_reverseSync;

            m_levelSettings->m_enable22Changes = false;
            m_levelSettings->m_fixGravityBug = false;
            m_levelSettings->m_allowStaticRotate = false;
            m_levelSettings->m_reverseSync = false;

            GJBaseGameLayer::resetLevelVariables();

            m_levelSettings->m_enable22Changes = oldEnable22;
            m_levelSettings->m_fixGravityBug = oldFixGravity;
            m_levelSettings->m_allowStaticRotate = oldStaticRot;
            m_levelSettings->m_reverseSync = oldRevSync;
            return;
        }

        GJBaseGameLayer::resetLevelVariables();
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        ReplayBot::onHandleButton(down, button, isPlayer1);

        if (ModState::inputIndicator()) {
            if (auto pl = PlayLayer::get()) {
                if (pl->m_objectLayer) {
                    if (auto hb = static_cast<HitboxOverlay*>(
                        pl->m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID()))
                    )) {
                        PlayerObject* p = isPlayer1 ? pl->m_player1 : pl->m_player2;
                        if (p) {
                            hb->addInputMarker(p->getPosition(), down);
                        }
                    }
                }
            }
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (!isHalfTick) {
            ReplayBot::onProcessTick(this);
        }

        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (ModState::noShake()) return;

        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(CMMPlayerObject, PlayerObject) {
    void playDeathEffect() {
        if (ModState::noDeathEffect()) return;

        PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (ModState::noRespawnBlink()) return;

        PlayerObject::playSpawnEffect();
    }
};

class $modify(CMMHardStreak, HardStreak) {
    void updateStroke(float dt) {
        if (ModState::noWavePulse()) {
            m_pulseSize = 1.0f;
        }
        float origSize = m_waveSize;
        m_waveSize = origSize * ModState::getWaveThickness();
        HardStreak::updateStroke(dt);
        m_waveSize = origSize;
    }
};

class $modify(CMMCircleWave, CCCircleWave) {
    void draw() {
        if (ModState::noCircles() && PlayLayer::get()) return;

        CCCircleWave::draw();
    }
};

class $modify(CMMParticles, CCParticleSystemQuad) {
    void draw() {
        if (ModState::noParticles() && PlayLayer::get()) return;

        CCParticleSystemQuad::draw();
    }
};

class $modify(CMMGJGameLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (ModState::isSafeModeEffective()) return;

        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

class $modify(CMMGameManager, GameManager) {

    bool isIconUnlocked(int id, IconType type) {
        if (ModState::unlockIcons()) return true;

        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (ModState::unlockColors()) return true;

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

        if (auto pl = PlayLayer::get()) {
            // Update best run percentage for Labels tab
            float curPct = std::clamp(pl->getCurrentPercent(), 0.f, 100.f);
            float runLen = std::max(0.f, curPct - g_runStartPercent);
            if (runLen > g_bestRunPercent) {
                g_bestRunPercent = runLen;
                g_bestRunStart = g_runStartPercent;
                g_bestRunEnd = curPct;
            }

            auto hudId = fmt::format("{}/physics-hud", Mod::get()->getID());
            if (auto hud = static_cast<PhysicsHUD*>(pl->getChildByID(hudId))) {
                hud->refreshFromPlayLayer(pl);
            }

            auto hbId = fmt::format("{}/hitbox-overlay", Mod::get()->getID());
            if (pl->m_objectLayer) {
                if (auto hb = static_cast<HitboxOverlay*>(pl->m_objectLayer->getChildByID(hbId))) {
                    hb->refreshFromPlayLayer(pl);
                }
            }

            auto ciId = fmt::format("{}/cheat-indicator", Mod::get()->getID());
            if (auto ci = static_cast<CCLayerColor*>(pl->getChildByID(ciId))) {
                if (ModState::cheatIndicator()) {
                    bool cheating = ModState::isAnyCheatActive();
                    ci->setColor(cheating ? ccColor3B{235, 70, 75} : ccColor3B{70, 225, 110});
                    ci->setVisible(true);
                } else {
                    ci->setVisible(false);
                }
            }

            if (ModState::noclip()) {
                ++g_noclipTotalFrames;

                if (g_noclipHitThisFrame) {
                    ++g_noclipHitFrames;
                } else {
                    g_noclipWasInHazard = false;
                }

                g_noclipHitThisFrame = false;

                // Accuracy kill limit
                if (ModState::noclipAccLimitEnabled() && g_noclipTotalFrames >= 10 && pl->m_player1) {
                    float acc = 100.f * static_cast<float>(g_noclipTotalFrames - g_noclipHitFrames) / static_cast<float>(g_noclipTotalFrames);
                    if (acc < ModState::getNoclipAccLimit()) {
                        g_noclipForceKill = true;
                        pl->destroyPlayer(pl->m_player1, nullptr);
                        g_noclipForceKill = false;
                    }
                }
            }

            auto tintId = fmt::format("{}/noclip-tint", Mod::get()->getID());
            if (auto tint = static_cast<CCLayerColor*>(pl->getChildByID(tintId))) {
                if (g_deathTintAlpha > 0.f) {
                    g_deathTintAlpha = std::max(0.f, g_deathTintAlpha - dt * 380.f);
                }
                tint->setOpacity(static_cast<GLubyte>(g_deathTintAlpha));
            }

            float acc = (g_noclipTotalFrames > 0)
                ? (100.f * static_cast<float>(g_noclipTotalFrames - g_noclipHitFrames) / static_cast<float>(g_noclipTotalFrames))
                : 100.f;

            // Existing top-right Noclip HUD
            auto ncId = fmt::format("{}/noclip-hud", Mod::get()->getID());
            if (auto ncLabel = static_cast<CCLabelBMFont*>(pl->getChildByID(ncId))) {
                bool showAcc = ModState::noclip() && ModState::noclipAccuracy();
                bool showD = ModState::noclip() && ModState::noclipDeaths();

                if (showAcc || showD) {
                    std::string text;
                    if (showAcc && showD) {
                        text = fmt::format("{:.2f}% | {} deaths", acc, g_noclipDeathCount);
                    } else if (showAcc) {
                        text = fmt::format("{:.2f}%", acc);
                    } else {
                        text = fmt::format("{} deaths", g_noclipDeathCount);
                    }
                    ncLabel->setString(text.c_str());
                    ncLabel->setVisible(true);
                } else {
                    ncLabel->setVisible(false);
                }
            }

            // New top-left Labels HUD stack
            auto lblId = fmt::format("{}/labels-hud", Mod::get()->getID());
            if (auto labelsHud = static_cast<CCLabelBMFont*>(pl->getChildByID(lblId))) {
                std::ostringstream ss;
                bool any = false;

                if (ModState::labelAttempt()) {
                    ss << fmt::format("Attempt {}\n", pl->m_attempts);
                    any = true;
                }
                if (ModState::labelBestRun()) {
                    if (g_bestRunStart > 0.5f) {
                        ss << fmt::format("Best Run: {:.0f}-{:.0f}%\n", g_bestRunStart, g_bestRunEnd);
                    } else {
                        ss << fmt::format("Best Run: {:.0f}%\n", g_bestRunEnd);
                    }
                    any = true;
                }
                if (ModState::labelNoclipAcc()) {
                    ss << fmt::format("Acc: {:.2f}%\n", acc);
                    any = true;
                }
                if (ModState::labelNoclipDeaths()) {
                    ss << fmt::format("Deaths: {}\n", g_noclipDeathCount);
                    any = true;
                }

                if (any) {
                    std::string out = ss.str();
                    if (!out.empty() && out.back() == '\n') out.pop_back();
                    labelsHud->setString(out.c_str());
                    labelsHud->setVisible(true);

                    auto winSize = CCDirector::sharedDirector()->getWinSize();
                    float topY = ModState::physicsDisplay() ? (winSize.height - 102.f) : (winSize.height - 10.f);
                    labelsHud->setPosition({10.f, topY});
                } else {
                    labelsHud->setVisible(false);
                }
            }
        }
    }
};
