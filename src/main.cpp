#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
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
#include "MegaHackPCMenu.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"
#include "Clickbot.hpp"
#include "PhysicsHUD.hpp"
#include "HitboxOverlay.hpp"

#include <fmt/format.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <deque>
#include <sstream>
#include <string>

using namespace geode::prelude;

namespace {

    void toggleSuperhackMenu() {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (scene) {
            if (auto existing = scene->getChildByID("superhack-pc-menu")) {
                existing->removeFromParent();
                return;
            }
            if (auto existingTab = scene->getChildByID("superhack-tab-menu")) {
                existingTab->removeFromParent();
                return;
            }
        }

        if (ModState::shouldUsePCUI()) {
            if (auto pcMenu = MegaHackPCMenu::create()) {
                pcMenu->setID("superhack-pc-menu");
                pcMenu->show();
                return;
            }
        }
        if (auto popup = ModMenuPopup::create()) {
            popup->setID("superhack-tab-menu");
            popup->show();
        }
    }

    enumKeyCodes getConfiguredKeybind() {
        std::string k = ModState::getMenuKeybind();
        if (k == "F1") return enumKeyCodes::KEY_F1;
        if (k == "RightShift") return enumKeyCodes::KEY_RightShift;
        if (k == "Insert") return enumKeyCodes::KEY_Insert;
        return enumKeyCodes::KEY_Tab;
    }

    class SuperhackKeyDelegate : public cocos2d::CCObject, public cocos2d::CCKeyboardDelegate {
    public:
        void keyDown(enumKeyCodes key, double) override {
            if (key == getConfiguredKeybind()) {
                toggleSuperhackMenu();
                return;
            }
            if (key == enumKeyCodes::KEY_Escape) {
                if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
                    if (auto pcMenu = scene->getChildByID("superhack-pc-menu")) {
                        pcMenu->removeFromParent();
                        return;
                    }
                }
            }
        }
    };

    void registerKeyDelegate() {
        static bool s_registered = false;
        static SuperhackKeyDelegate* s_delegate = nullptr;
        if (s_registered) return;
        if (auto* disp = cocos2d::CCKeyboardDispatcher::get()) {
            s_delegate = new SuperhackKeyDelegate();
            disp->forceAddDelegate(s_delegate);
            s_registered = true;
        }
    }

    class MenuLauncher : public CCObject {
    public:
        void onOpenMenu(CCObject*) {
            toggleSuperhackMenu();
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
                if (ccpDistance(cur, m_touchStart) > 6.f || m_dragging) {
                    m_dragging = true;
                    auto winSize = CCDirector::sharedDirector()->getWinSize();
                    float half = 14.f * ModState::getButtonScale();
                    this->setPosition({
                        std::clamp(m_menuStart.x + (cur.x - m_touchStart.x), half, winSize.width - half),
                        std::clamp(m_menuStart.y + (cur.y - m_touchStart.y), half, winSize.height - half)
                    });
                    return;
                }
            }
            CCMenu::ccTouchMoved(touch, event);
        }

        void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
            if (m_dragging) {
                ModState::setCustomButtonPos(this->getPosition());
                m_dragging = false;
                if (m_pSelectedItem) { m_pSelectedItem->unselected(); m_pSelectedItem = nullptr; }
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
    float g_customDeathFlashAlpha = 0.f;
    bool g_pendingInstantRestart = false;

    bool g_bypassRestartConfirm = false;
    bool g_bypassPracticeConfirm = false;

    float g_sessionTime = 0.f;
    float g_attemptTime = 0.f;
    float g_fpsSmoothed = 60.f;
    int g_totalDeaths = 0;
    int g_tpsCounter = 0;
    float g_tpsTimer = 0.f;
    int g_tpsDisplay = 0;
    std::deque<float> g_clickTimes;
    std::deque<std::string> g_runHistory;

    float g_runStartPercent = 0.f;
    float g_bestRunPercent = 0.f;
    float g_bestRunStart = 0.f;
    float g_bestRunEnd = 0.f;
    float g_rgbHue = 0.f;

    ccColor3B hsvToRgb(float h, float s, float v) {
        h = std::fmod(h, 360.f);
        if (h < 0.f) h += 360.f;
        float c = v * s;
        float x = c * (1.f - std::abs(std::fmod(h / 60.f, 2.f) - 1.f));
        float m = v - c;
        float r = 0.f, g = 0.f, b = 0.f;
        if (h < 60.f)       { r = c; g = x; }
        else if (h < 120.f) { r = x; g = c; }
        else if (h < 180.f) { g = c; b = x; }
        else if (h < 240.f) { g = x; b = c; }
        else if (h < 300.f) { r = x; b = c; }
        else                { r = c; b = x; }
        return {
            static_cast<GLubyte>((r + m) * 255.f),
            static_cast<GLubyte>((g + m) * 255.f),
            static_cast<GLubyte>((b + m) * 255.f)
        };
    }

    char const* getPlayerModeName(PlayerObject* p) {
        if (!p) return "Cube";
        if (p->m_isShip) return "Ship";
        if (p->m_isBall) return "Ball";
        if (p->m_isBird) return "UFO";
        if (p->m_isDart) return "Wave";
        if (p->m_isRobot) return "Robot";
        if (p->m_isSpider) return "Spider";
        if (p->m_isSwing) return "Swing";
        return "Cube";
    }

    void recordRunHistory(float startPct, float endPct) {
        if (endPct <= startPct + 0.1f) return;
        std::string entry = (startPct > 0.5f)
            ? fmt::format("{:.0f}-{:.0f}%", startPct, endPct)
            : fmt::format("{:.0f}%", endPct);
        g_runHistory.push_front(entry);
        if (g_runHistory.size() > 3) g_runHistory.pop_back();
    }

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
        top->setPosition({0.f, boxSize - t}); box->addChild(top);
        auto bot = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, boxSize, t);
        bot->setPosition({0.f, 0.f}); box->addChild(bot);
        auto left = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, t, boxSize);
        left->setPosition({0.f, 0.f}); box->addChild(left);
        auto right = CCLayerColor::create({accent.r, accent.g, accent.b, 200}, t, boxSize);
        right->setPosition({boxSize - t, 0.f}); box->addChild(right);

        auto lbl = CCLabelBMFont::create("SH", "bigFont.fnt");
        lbl->setScale(0.36f); lbl->setColor({235, 238, 242}); lbl->setPosition({boxSize / 2.f, boxSize / 2.f});
        box->addChild(lbl);

        box->setScale(ModState::getButtonScale());
        return box;
    }

    void addOrUpdateMenuButton(CCNode* layer, char const* idSuffix, char const* settingKey, char const* targetNodeMenuId) {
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
        if (auto oldMenu = layer->getChildByID(fullFallbackId)) oldMenu->removeFromParent();
        if (!ModState::shouldShowButton(settingKey)) return;

        auto btn = CCMenuItemSpriteExtra::create(createSharpButtonNode(), &g_launcher, menu_selector(MenuLauncher::onOpenMenu));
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
        menu->setPosition(ModState::freeMoveButton()
            ? ModState::getCustomButtonPos(halfSize, 10.f)
            : ModState::getCornerPosition(ModState::getButtonCorner(), halfSize, 10.f));
        menu->addChild(btn);
        layer->addChild(menu, 100);
    }

    void applyTransparentBG(CCNode* layer) {
        if (!ModState::transparentBG() || !layer) return;
        if (auto bg = layer->getChildByID("background")) {
            if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(bg)) {
                rgba->setOpacity(110);
            }
        }
    }
}

void refreshCornerButtons() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene || !scene->getChildren()) return;

    struct Entry { char const* idSuffix; char const* settingKey; char const* nodeMenuId; };
    constexpr std::array<Entry, 10> entries = {{
        {"btn-main",          "show-in-main-menu",     "right-side-menu"},
        {"btn-pause",         "show-in-pause-menu",    "right-button-menu"},
        {"btn-end-level",     "show-in-end-level",     nullptr},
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
            if (found) addOrUpdateMenuButton(child, e.idSuffix, e.settingKey, e.nodeMenuId);
        }
    }
}

class $modify(CMMMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        registerKeyDelegate();
        addOrUpdateMenuButton(this, "btn-main", "show-in-main-menu", "right-side-menu");
        applyTransparentBG(this);
        return true;
    }
};

class $modify(CMMPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        addOrUpdateMenuButton(this, "btn-pause", "show-in-pause-menu", "right-button-menu");
    }

    void onRestart(CCObject* sender) {
        if (ModState::confirmRestart() && !g_bypassRestartConfirm) {
            geode::createQuickPopup("Restart", "Are you sure you want to restart?", "Cancel", "Restart",
                [this, sender](auto*, bool btn2) {
                    if (btn2) { g_bypassRestartConfirm = true; PauseLayer::onRestart(sender); g_bypassRestartConfirm = false; }
                });
            return;
        }
        PauseLayer::onRestart(sender);
    }

    void onRestartFull(CCObject* sender) {
        if (ModState::confirmRestart() && !g_bypassRestartConfirm) {
            geode::createQuickPopup("Restart Level", "Are you sure you want to fully restart?", "Cancel", "Restart",
                [this, sender](auto*, bool btn2) {
                    if (btn2) { g_bypassRestartConfirm = true; PauseLayer::onRestartFull(sender); g_bypassRestartConfirm = false; }
                });
            return;
        }
        PauseLayer::onRestartFull(sender);
    }

    void onPracticeMode(CCObject* sender) {
        if (ModState::confirmPractice() && !g_bypassPracticeConfirm) {
            geode::createQuickPopup("Practice Mode", "Toggle Practice Mode?", "Cancel", "Confirm",
                [this, sender](auto*, bool btn2) {
                    if (btn2) { g_bypassPracticeConfirm = true; PauseLayer::onPracticeMode(sender); g_bypassPracticeConfirm = false; }
                });
            return;
        }
        PauseLayer::onPracticeMode(sender);
    }
};

class $modify(CMMEndLevelLayer, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        addOrUpdateMenuButton(this, "btn-end-level", "show-in-end-level", nullptr);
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
        applyTransparentBG(this);
        return true;
    }

#ifndef GEODE_IS_WINDOWS
    void onClone(CCObject* sender) {
        if (ModState::copyHack()) { this->confirmClone(sender); return; }
        LevelInfoLayer::onClone(sender);
    }
#endif
};

class $modify(CMMLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        addOrUpdateMenuButton(this, "btn-level-select", "show-in-level-select", nullptr);
        applyTransparentBG(this);
        return true;
    }
};

class $modify(CMMGJGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;
        addOrUpdateMenuButton(this, "btn-garage", "show-in-garage", nullptr);
        applyTransparentBG(this);
        return true;
    }
};

class $modify(CMMLevelBrowserLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* search) {
        if (!LevelBrowserLayer::init(search)) return false;
        addOrUpdateMenuButton(this, "btn-level-browser", "show-in-level-browser", nullptr);
        applyTransparentBG(this);
        return true;
    }
};

class $modify(CMMCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        addOrUpdateMenuButton(this, "btn-creator", "show-in-creator", nullptr);
        applyTransparentBG(this);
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
        applyTransparentBG(this);
        return true;
    }

    void onShare(CCObject* sender) {
        if (ModState::verifyHack() && m_level) {
            m_level->m_isVerified = 1;
            m_level->m_isVerifiedRaw = true;
        }
        EditLevelLayer::onShare(sender);
    }
};

class $modify(CMMPlayLayer, PlayLayer) {

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (ModState::autoLDM() && level && level->m_lowDetailMode) {
            level->m_lowDetailModeToggled = true;
        }

        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        registerKeyDelegate();

        if (ModState::autoPractice() && !m_isPracticeMode) {
            this->togglePracticeMode(true);
        }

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

        auto dc = ModState::getDeathEffectColor();
        auto deathFlash = CCLayerColor::create({dc.r, dc.g, dc.b, 0}, winSize.width, winSize.height);
        deathFlash->setID(fmt::format("{}/custom-death-flash", Mod::get()->getID()));
        this->addChild(deathFlash, 191);

        auto ncLabel = CCLabelBMFont::create("", "bigFont.fnt");
        ncLabel->setScale(0.32f); ncLabel->setAnchorPoint({1.f, 1.f});
        ncLabel->setPosition({winSize.width - 10.f, winSize.height - 22.f});
        ncLabel->setID(fmt::format("{}/noclip-hud", Mod::get()->getID()));
        ncLabel->setVisible(false);
        this->addChild(ncLabel, 200);

        auto labelsHud = CCLabelBMFont::create("", "bigFont.fnt");
        labelsHud->setScale(0.25f); labelsHud->setAnchorPoint({0.f, 1.f});
        labelsHud->setPosition({10.f, winSize.height - 10.f});
        labelsHud->setID(fmt::format("{}/labels-hud", Mod::get()->getID()));
        labelsHud->setVisible(false);
        this->addChild(labelsHud, 200);

        auto ci = CCLayerColor::create({70, 225, 110, 220}, 8.f, 8.f);
        ci->setPosition({winSize.width - 18.f, winSize.height - 16.f});
        ci->setID(fmt::format("{}/cheat-indicator", Mod::get()->getID()));
        ci->setVisible(false);
        this->addChild(ci, 201);

        g_noclipTotalFrames = 0; g_noclipHitFrames = 0; g_noclipDeathCount = 0;
        g_noclipHitThisFrame = false; g_noclipWasInHazard = false; g_noclipForceKill = false;
        g_deathTintAlpha = 0.f; g_customDeathFlashAlpha = 0.f; g_pendingInstantRestart = false;

        g_sessionTime = 0.f; g_attemptTime = 0.f; g_totalDeaths = 0;
        g_tpsCounter = 0; g_tpsTimer = 0.f; g_tpsDisplay = 0;
        g_clickTimes.clear(); g_runHistory.clear();
        g_runStartPercent = 0.f; g_bestRunPercent = 0.f; g_bestRunStart = 0.f; g_bestRunEnd = 0.f;

        Clickbot::init();
        ReplayBot::onEnterLevel();
        return true;
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (ModState::noNewBestPopup()) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }

    void levelComplete() {
        ReplayBot::onLevelComplete();
        recordRunHistory(g_runStartPercent, 100.f);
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
                ++g_noclipDeathCount; ++g_totalDeaths; g_noclipWasInHazard = true;
                if (ModState::noclipDeathLimitEnabled() && g_noclipDeathCount >= ModState::getNoclipDeathLimit()) {
                    g_noclipForceKill = true;
                    PlayLayer::destroyPlayer(player, obj);
                    g_noclipForceKill = false;
                    return;
                }
            }
            if (ModState::noclipDeathTint()) g_deathTintAlpha = 95.f;
            return;
        }

        float pct = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
        if (obj != m_anticheatSpike) {
            ++g_totalDeaths;
            recordRunHistory(g_runStartPercent, pct);
            if (ModState::customDeathEffect()) g_customDeathFlashAlpha = 140.f;
        }

        if (m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID())))) {
                hb->setDeadInAttempt(true);
            }
        }

        PlayLayer::destroyPlayer(player, obj);

        if (obj != m_anticheatSpike && (ModState::instantRestart() || (ModState::condAutoRetry() && pct < 10.f))) {
            g_pendingInstantRestart = true;
        }
    }

    void delayedResetLevel() {
        if (ModState::instantRestart()) { this->resetLevel(); return; }
        PlayLayer::delayedResetLevel();
    }

    void resetLevel() {
        g_pendingInstantRestart = false;
        g_attemptTime = 0.f;
        g_noclipTotalFrames = 0; g_noclipHitFrames = 0; g_noclipDeathCount = 0;
        g_noclipHitThisFrame = false; g_noclipWasInHazard = false; g_noclipForceKill = false;
        g_deathTintAlpha = 0.f;

        if (m_objectLayer) {
            if (auto hb = static_cast<HitboxOverlay*>(m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID())))) {
                hb->setDeadInAttempt(false); hb->clearTrail(); hb->clearInputMarkers();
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
        if (ReplayBot::getMode() == ReplayBot::Mode::Play && !ReplayBot::g_isInjecting) {
            return;
        }

        ReplayBot::onHandleButton(down, button, isPlayer1);
        Clickbot::onButton(down, isPlayer1);

        if (down) g_clickTimes.push_back(g_sessionTime);

        if (ModState::inputIndicator()) {
            if (auto pl = PlayLayer::get(); pl && pl->m_objectLayer) {
                if (auto hb = static_cast<HitboxOverlay*>(pl->m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID())))) {
                    if (PlayerObject* p = isPlayer1 ? pl->m_player1 : pl->m_player2) {
                        hb->addInputMarker(p->getPosition(), down);
                    }
                }
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        ReplayBot::onPreProcessTick(this);
        if (!isHalfTick) ++g_tpsCounter;
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        ReplayBot::onPostProcessTick(this);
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
    void playSpiderDashEffect(CCPoint from, CCPoint to) {
        if (ModState::noSpiderDash()) return;
        PlayerObject::playSpiderDashEffect(from, to);
    }
};

class $modify(CMMHardStreak, HardStreak) {
    void updateStroke(float dt) {
        if (ModState::noWaveTrail()) {
            this->setVisible(false);
            return;
        }
        this->setVisible(true);
        if (ModState::noWavePulse()) m_pulseSize = 1.0f;
        if (ModState::solidWaveTrail()) this->setOpacity(255);
        else this->setOpacity(static_cast<GLubyte>(ModState::getTrailOpacity() * 255 / 100));

        float origSize = m_waveSize;
        m_waveSize = origSize * ModState::getWaveThickness();
        HardStreak::updateStroke(dt);
        m_waveSize = origSize;
    }
};

class $modify(CMMCircleWave, CCCircleWave) {
    void draw() {
        if ((ModState::noCircles() || ModState::noOrbPulse()) && PlayLayer::get()) return;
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
        float realDt = std::max(dt, 0.0001f);
        g_fpsSmoothed = g_fpsSmoothed * 0.9f + (1.0f / realDt) * 0.1f;

        bool inLevel = PlayLayer::get() != nullptr;
        bool speedActive = ModState::speedhack() && inLevel;
        float mult = speedActive ? ModState::getSpeedMultiplier() : 1.0f;
        if (speedActive) dt *= mult;

        setAudioPitch((speedActive && ModState::speedhackAudio()) ? mult : 1.0f);

        CCScheduler::update(dt);

        if (auto pl = PlayLayer::get()) {
            if (g_pendingInstantRestart) {
                g_pendingInstantRestart = false;
                pl->resetLevel();
                return;
            }

            g_sessionTime += realDt;
            g_attemptTime += realDt;
            g_tpsTimer += realDt;
            if (g_tpsTimer >= 1.0f) {
                g_tpsDisplay = g_tpsCounter;
                g_tpsCounter = 0;
                g_tpsTimer = 0.f;
            }
            while (!g_clickTimes.empty() && (g_sessionTime - g_clickTimes.front()) > 1.0f) {
                g_clickTimes.pop_front();
            }

            if (pl->m_uiLayer) {
                if (auto pauseMenu = pl->m_uiLayer->getChildByID("pause-button-menu")) {
                    pauseMenu->setVisible(!ModState::hidePauseButton());
                }
            }

            auto applyPlayerTweaks = [&](PlayerObject* p, float hueOffset) {
                if (!p) return;
                if (ModState::forceGhost()) p->toggleGhostEffect(static_cast<GhostType>(1));
                if (ModState::forceTrail() && p->m_regularTrail) p->m_regularTrail->resumeStroke();
                if (p->m_regularTrail) {
                    p->m_regularTrail->setOpacity(ModState::longerTrail() ? 255 : static_cast<GLubyte>(ModState::getTrailOpacity() * 255 / 100));
                }
                if (ModState::noShipFire() && p->m_shipClickParticles) p->m_shipClickParticles->setVisible(false);
                if (ModState::noRobotFire() && p->m_robotBurstParticles) p->m_robotBurstParticles->setVisible(false);
                if (ModState::noDashFire() && p->m_dashFireSprite) p->m_dashFireSprite->setVisible(false);
                if (ModState::noGlow() && p->m_iconGlow) p->m_iconGlow->setVisible(false);

                // Soggy icon replacement
                if (p->m_iconSprite) {
                    if (auto parent = p->m_iconSprite->getParent()) {
                        auto soggyId = fmt::format("{}/soggy-sprite", Mod::get()->getID());
                        auto soggy = static_cast<CCSprite*>(parent->getChildByID(soggyId));
                        if (ModState::soggyIcon()) {
                            if (!soggy) {
                                soggy = CCSprite::create("soggy.png"_spr);
                                if (soggy) {
                                    soggy->setID(soggyId);
                                    float sz = std::max(soggy->getContentSize().width, soggy->getContentSize().height);
                                    if (sz > 0.f) soggy->setScale(30.f / sz);
                                    parent->addChild(soggy, p->m_iconSprite->getZOrder() + 5);
                                }
                            }
                            if (soggy) {
                                soggy->setVisible(true);
                                soggy->setPosition(p->m_iconSprite->getPosition());
                                soggy->setRotation(p->m_iconSprite->getRotation());
                            }
                            p->m_iconSprite->setVisible(false);
                        } else {
                            if (soggy) soggy->setVisible(false);
                            p->m_iconSprite->setVisible(true);
                        }
                    }
                }

                if (ModState::rgbIcons()) {
                    ccColor3B c1 = hsvToRgb(g_rgbHue + hueOffset, 0.92f, 1.0f);
                    ccColor3B c2 = hsvToRgb(g_rgbHue + hueOffset + 120.f, 0.92f, 1.0f);
                    p->setColor(c1);
                    p->setSecondColor(c2);
                    if (ModState::iconEffects() && p->m_iconGlow) p->m_iconGlow->setColor(c1);
                    if (ModState::customTrailColors() && p->m_regularTrail) p->m_regularTrail->setColor(c1);
                } else if (ModState::customTrailColors() && p->m_regularTrail) {
                    p->m_regularTrail->setColor(ModState::getAccentColor());
                }
            };

            if (ModState::rgbIcons()) {
                g_rgbHue = std::fmod(g_rgbHue + realDt * 95.f * ModState::getIconEffectSpeed(), 360.f);
            }

            applyPlayerTweaks(pl->m_player1, 0.f);
            if (pl->m_gameState.m_isDualMode) {
                applyPlayerTweaks(pl->m_player2, ModState::separateDualIcons() ? 180.f : 0.f);
            }

            float curPct = std::clamp(pl->getCurrentPercent(), 0.f, 100.f);
            float runLen = std::max(0.f, curPct - g_runStartPercent);
            if (runLen > g_bestRunPercent) {
                g_bestRunPercent = runLen; g_bestRunStart = g_runStartPercent; g_bestRunEnd = curPct;
            }

            if (auto hud = static_cast<PhysicsHUD*>(pl->getChildByID(fmt::format("{}/physics-hud", Mod::get()->getID())))) {
                hud->refreshFromPlayLayer(pl);
            }
            if (pl->m_objectLayer) {
                if (auto hb = static_cast<HitboxOverlay*>(pl->m_objectLayer->getChildByID(fmt::format("{}/hitbox-overlay", Mod::get()->getID())))) {
                    hb->refreshFromPlayLayer(pl);
                }
            }
            if (auto ci = static_cast<CCLayerColor*>(pl->getChildByID(fmt::format("{}/cheat-indicator", Mod::get()->getID())))) {
                if (ModState::cheatIndicator()) {
                    ci->setColor(ModState::isAnyCheatActive() ? ccColor3B{235, 70, 75} : ccColor3B{70, 225, 110});
                    ci->setVisible(true);
                } else {
                    ci->setVisible(false);
                }
            }

            if (ModState::noclip()) {
                ++g_noclipTotalFrames;
                if (g_noclipHitThisFrame) ++g_noclipHitFrames;
                else g_noclipWasInHazard = false;
                g_noclipHitThisFrame = false;

                if (ModState::noclipAccLimitEnabled() && g_noclipTotalFrames >= 10 && pl->m_player1) {
                    float acc = 100.f * static_cast<float>(g_noclipTotalFrames - g_noclipHitFrames) / static_cast<float>(g_noclipTotalFrames);
                    if (acc < ModState::getNoclipAccLimit()) {
                        g_noclipForceKill = true;
                        pl->destroyPlayer(pl->m_player1, nullptr);
                        g_noclipForceKill = false;
                    }
                }
            }

            if (auto tint = static_cast<CCLayerColor*>(pl->getChildByID(fmt::format("{}/noclip-tint", Mod::get()->getID())))) {
                if (g_deathTintAlpha > 0.f) g_deathTintAlpha = std::max(0.f, g_deathTintAlpha - dt * 380.f);
                tint->setOpacity(static_cast<GLubyte>(g_deathTintAlpha));
            }
            if (auto flash = static_cast<CCLayerColor*>(pl->getChildByID(fmt::format("{}/custom-death-flash", Mod::get()->getID())))) {
                flash->setColor(ModState::getDeathEffectColor());
                if (g_customDeathFlashAlpha > 0.f) g_customDeathFlashAlpha = std::max(0.f, g_customDeathFlashAlpha - realDt * 420.f);
                flash->setOpacity(static_cast<GLubyte>(g_customDeathFlashAlpha));
            }

            float acc = (g_noclipTotalFrames > 0)
                ? (100.f * static_cast<float>(g_noclipTotalFrames - g_noclipHitFrames) / static_cast<float>(g_noclipTotalFrames))
                : 100.f;

            if (auto ncLabel = static_cast<CCLabelBMFont*>(pl->getChildByID(fmt::format("{}/noclip-hud", Mod::get()->getID())))) {
                bool showAcc = ModState::noclip() && ModState::noclipAccuracy();
                bool showD = ModState::noclip() && ModState::noclipDeaths();
                if (showAcc || showD) {
                    ncLabel->setString((showAcc && showD ? fmt::format("{:.2f}% | {} deaths", acc, g_noclipDeathCount) : (showAcc ? fmt::format("{:.2f}%", acc) : fmt::format("{} deaths", g_noclipDeathCount))).c_str());
                    ncLabel->setVisible(true);
                } else {
                    ncLabel->setVisible(false);
                }
            }

            if (auto labelsHud = static_cast<CCLabelBMFont*>(pl->getChildByID(fmt::format("{}/labels-hud", Mod::get()->getID())))) {
                std::ostringstream ss;
                bool any = false;
                if (ModState::labelAttempt())      { ss << fmt::format("Attempt {}\n", pl->m_attempts); any = true; }
                if (ModState::labelBestRun())      { ss << (g_bestRunStart > 0.5f ? fmt::format("Best Run: {:.0f}-{:.0f}%\n", g_bestRunStart, g_bestRunEnd) : fmt::format("Best Run: {:.0f}%\n", g_bestRunEnd)); any = true; }
                if (ModState::labelNoclipAcc())    { ss << fmt::format("Acc: {:.2f}%\n", acc); any = true; }
                if (ModState::labelNoclipDeaths()) { ss << fmt::format("NC Deaths: {}\n", g_noclipDeathCount); any = true; }
                if (ModState::labelFPS())          { ss << fmt::format("FPS: {:.0f}\n", g_fpsSmoothed); any = true; }
                if (ModState::labelCPS())          { ss << fmt::format("CPS: {}\n", g_clickTimes.size()); any = true; }
                if (ModState::labelTPS())          { ss << fmt::format("TPS: {}\n", g_tpsDisplay); any = true; }
                if (ModState::labelPctAcc())       { ss << fmt::format("Progress: {:.2f}%\n", curPct); any = true; }
                if (ModState::labelBestPct() && pl->m_level) { ss << fmt::format("Best: {}%\n", pl->m_level->m_normalPercent.value()); any = true; }
                if (ModState::labelSessionTimer()) { int ts = static_cast<int>(g_sessionTime); ss << fmt::format("Session: {:02d}:{:02d}\n", ts / 60, ts % 60); any = true; }
                if (ModState::labelGameTime())     { int ta = static_cast<int>(g_attemptTime); ss << fmt::format("Time: {:02d}:{:02d}\n", ta / 60, ta % 60); any = true; }
                if (ModState::labelTotalDeaths())  { ss << fmt::format("Deaths: {}\n", g_totalDeaths); any = true; }
                if (ModState::labelLevelID() && pl->m_level) { ss << fmt::format("ID: {}\n", pl->m_level->m_levelID.value()); any = true; }
                if (ModState::labelObjCount() && pl->m_objects) { ss << fmt::format("Objects: {}\n", pl->m_objects->count()); any = true; }
                if (ModState::labelGameMode())     { ss << fmt::format("Mode: {}\n", getPlayerModeName(pl->m_player1)); any = true; }
                if (ModState::labelSpeed() && pl->m_player1) { ss << fmt::format("Speed: {:.2f}x\n", pl->m_player1->m_playerSpeed); any = true; }
                if (ModState::labelRunHistory() && !g_runHistory.empty()) {
                    ss << "Runs: ";
                    for (size_t i = 0; i < g_runHistory.size(); ++i) { if (i > 0) ss << ", "; ss << g_runHistory[i]; }
                    ss << "\n"; any = true;
                }

                if (any) {
                    std::string out = ss.str();
                    if (!out.empty() && out.back() == '\n') out.pop_back();
                    labelsHud->setString(out.c_str());
                    labelsHud->setVisible(true);
                    auto winSize = CCDirector::sharedDirector()->getWinSize();
                    labelsHud->setPosition({10.f, ModState::physicsDisplay() ? (winSize.height - 102.f) : (winSize.height - 10.f)});
                } else {
                    labelsHud->setVisible(false);
                }
            }
        }
    }
};
