
#include "PhysicsHUD.hpp"
#include "ModState.hpp"

#include <algorithm>
#include <fmt/format.h>

PhysicsHUD* PhysicsHUD::create() {
    auto ret = new PhysicsHUD();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool PhysicsHUD::init() {
    if (!CCNode::init())
        return false;

    m_borderNode = CCNode::create();
    this->addChild(m_borderNode, 2);

    m_p1Header = CCLabelBMFont::create("P1", "bigFont.fnt");
    m_p1Header->setScale(0.28f);
    m_p1Header->setAnchorPoint({0.f, 1.f});
    this->addChild(m_p1Header, 3);

    m_p1Stats = CCLabelBMFont::create("", "chatFont.fnt");
    m_p1Stats->setScale(0.62f);
    m_p1Stats->setAnchorPoint({0.f, 1.f});
    m_p1Stats->setColor({230, 234, 240});
    this->addChild(m_p1Stats, 3);

    m_p2Header = CCLabelBMFont::create("P2", "bigFont.fnt");
    m_p2Header->setScale(0.28f);
    m_p2Header->setAnchorPoint({0.f, 1.f});
    this->addChild(m_p2Header, 3);

    m_p2Stats = CCLabelBMFont::create("", "chatFont.fnt");
    m_p2Stats->setScale(0.62f);
    m_p2Stats->setAnchorPoint({0.f, 1.f});
    m_p2Stats->setColor({230, 234, 240});
    this->addChild(m_p2Stats, 3);

    this->rebuildFrame(false);
    this->setVisible(false);

    return true;
}

void PhysicsHUD::rebuildFrame(bool showDual) {
    if (m_bg) {
        m_bg->removeFromParent();
        m_bg = nullptr;
    }

    if (m_divider) {
        m_divider->removeFromParent();
        m_divider = nullptr;
    }

    m_borderNode->removeAllChildren();

    auto accent = ModState::getAccentColor();

    GLubyte alpha = static_cast<GLubyte>(
        std::min(220, static_cast<int>(ModState::getPanelAlpha()))
    );

    constexpr float colW = 104.f;
    float width = showDual ? (colW * 2.f + 1.f) : colW;
    constexpr float height = 86.f;

    m_bg = CCLayerColor::create(
        {22, 24, 28, alpha},
        width,
        height
    );

    m_bg->setPosition({0.f, 0.f});
    this->addChild(m_bg, 0);

    // Sharp one-pixel border.
    constexpr float thickness = 1.f;

    auto top = CCLayerColor::create(
        {accent.r, accent.g, accent.b, 175},
        width,
        thickness
    );
    top->setPosition({0.f, height - thickness});
    m_borderNode->addChild(top);

    auto bottom = CCLayerColor::create(
        {accent.r, accent.g, accent.b, 175},
        width,
        thickness
    );
    bottom->setPosition({0.f, 0.f});
    m_borderNode->addChild(bottom);

    auto left = CCLayerColor::create(
        {accent.r, accent.g, accent.b, 175},
        thickness,
        height
    );
    left->setPosition({0.f, 0.f});
    m_borderNode->addChild(left);

    auto right = CCLayerColor::create(
        {accent.r, accent.g, accent.b, 175},
        thickness,
        height
    );
    right->setPosition({width - thickness, 0.f});
    m_borderNode->addChild(right);

    m_p1Header->setColor(accent);
    m_p1Header->setPosition({6.f, height - 5.f});

    m_p1Stats->setPosition({6.f, height - 18.f});

    if (showDual) {
        m_divider = CCLayerColor::create(
            {accent.r, accent.g, accent.b, 95},
            1.f,
            height - 6.f
        );

        m_divider->setPosition({colW, 3.f});
        this->addChild(m_divider, 1);

        m_p2Header->setVisible(true);
        m_p2Stats->setVisible(true);

        m_p2Header->setColor(accent);
        m_p2Header->setPosition({colW + 7.f, height - 5.f});

        m_p2Stats->setPosition({colW + 7.f, height - 18.f});
    }
    else {
        m_p2Header->setVisible(false);
        m_p2Stats->setVisible(false);
    }

    auto win = CCDirector::sharedDirector()->getWinSize();

    this->setPosition({
        8.f,
        win.height - height - 8.f
    });

    m_lastDualShown = showDual;
    m_lastAccentIdx = ModState::getAccentIndex();
    m_lastOpacity = ModState::getOpacityPercent();
}

static std::string formatPlayer(PlayerObject* player) {
    if (!player)
        return "N/A";

    return fmt::format(
        "X: {:.1f}\n"
        "Y: {:.1f}\n"
        "VY: {:.2f}\n"
        "SPD: {:.2f}\n"
        "ROT: {:.0f}\n"
        "GND:{} GRV:{}",
        player->getPositionX(),
        player->getPositionY(),
        player->m_yVelocity,
        player->m_playerSpeed,
        player->getRotation(),
        player->m_isOnGround ? "Y" : "N",
        player->m_isUpsideDown ? "F" : "N"
    );
}

void PhysicsHUD::refreshFromPlayLayer(PlayLayer* pl) {
    if (!pl || !ModState::physicsDisplay()) {
        this->setVisible(false);
        return;
    }

    bool showDual =
        ModState::dualInspector() &&
        pl->m_gameState.m_isDualMode &&
        pl->m_player2 != nullptr;

    if (
        showDual != m_lastDualShown ||
        ModState::getAccentIndex() != m_lastAccentIdx ||
        ModState::getOpacityPercent() != m_lastOpacity
    ) {
        this->rebuildFrame(showDual);
    }

    this->setVisible(true);

    m_p1Stats->setString(
        formatPlayer(pl->m_player1).c_str()
    );

    if (showDual) {
        m_p2Stats->setString(
            formatPlayer(pl->m_player2).c_str()
        );
    }
}
