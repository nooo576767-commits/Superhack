
#include "HitboxOverlay.hpp"
#include "ModState.hpp"

#include <array>
#include <cmath>

HitboxOverlay* HitboxOverlay::create() {
    auto ret = new HitboxOverlay();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HitboxOverlay::init() {
    if (!CCNode::init())
        return false;

    m_draw = CCDrawNode::create();

    if (!m_draw)
        return false;

    this->addChild(m_draw);

    return true;
}

void HitboxOverlay::setDeadInAttempt(bool dead) {
    m_deadInAttempt = dead;
}

void HitboxOverlay::drawRect(
    CCRect const& r,
    ccColor3B color,
    bool filled,
    float borderW
) {
    if (
        !m_draw ||
        r.size.width <= 0.f ||
        r.size.height <= 0.f
    ) {
        return;
    }

    float x1 = r.origin.x;
    float y1 = r.origin.y;
    float x2 = x1 + r.size.width;
    float y2 = y1 + r.size.height;

    std::array<CCPoint, 4> verts = {{
        {x1, y1},
        {x2, y1},
        {x2, y2},
        {x1, y2}
    }};

    ccColor4F fillCol = filled
        ? ccColor4F{
            color.r / 255.f,
            color.g / 255.f,
            color.b / 255.f,
            0.28f
        }
        : ccColor4F{0.f, 0.f, 0.f, 0.f};

    ccColor4F lineCol = {
        color.r / 255.f,
        color.g / 255.f,
        color.b / 255.f,
        0.92f
    };

    m_draw->drawPolygon(
        verts.data(),
        4,
        fillCol,
        borderW,
        lineCol
    );
}

void HitboxOverlay::refreshFromPlayLayer(PlayLayer* pl) {
    if (!m_draw)
        return;

    m_draw->clear();

    if (!pl || !ModState::showHitboxes())
        return;

    if (ModState::hitboxOnDeath() && !m_deadInAttempt)
        return;

    bool filled = ModState::hitboxFill();

    auto hazardCol = ModState::getHitboxHazardColor();
    auto solidCol = ModState::getHitboxSolidColor();
    auto playerCol = ModState::getHitboxPlayerColor();

    float centerX = pl->m_player1
        ? pl->m_player1->getPositionX()
        : 0.f;

    if (pl->m_objects) {
        for (auto obj : CCArrayExt<GameObject*>(pl->m_objects)) {
            if (!obj || !obj->isVisible())
                continue;

            if (std::abs(obj->getPositionX() - centerX) > 420.f)
                continue;

            auto type = obj->m_objectType;

            if (
                type == GameObjectType::Hazard ||
                type == GameObjectType::AnimatedHazard
            ) {
                this->drawRect(
                    obj->getObjectRect(),
                    hazardCol,
                    filled,
                    0.9f
                );
            }
            else if (
                type == GameObjectType::Solid ||
                type == GameObjectType::Slope
            ) {
                this->drawRect(
                    obj->getObjectRect(),
                    solidCol,
                    filled,
                    0.8f
                );
            }
        }
    }

    if (pl->m_player1) {
        this->drawRect(
            pl->m_player1->getObjectRect(),
            playerCol,
            filled,
            1.1f
        );
    }

    if (pl->m_gameState.m_isDualMode && pl->m_player2) {
        this->drawRect(
            pl->m_player2->getObjectRect(),
            playerCol,
            filled,
            1.1f
        );
    }
}
