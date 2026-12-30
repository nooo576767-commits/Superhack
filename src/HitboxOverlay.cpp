#include "HitboxOverlay.hpp"
#include "ModState.hpp"

#include <array>
#include <cmath>

namespace {
    constexpr size_t MAX_TRAIL_FRAMES = 18;
    constexpr size_t MAX_INPUT_MARKERS = 140;
}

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

void HitboxOverlay::clearTrail() {
    m_p1Trail.clear();
    m_p2Trail.clear();
}

void HitboxOverlay::clearInputMarkers() {
    m_inputMarkers.clear();
}

void HitboxOverlay::addInputMarker(CCPoint const& pos, bool down) {
    m_inputMarkers.push_back({pos, down});
    if (m_inputMarkers.size() > MAX_INPUT_MARKERS) {
        m_inputMarkers.pop_front();
    }
}

void HitboxOverlay::drawRect(
    CCRect const& r,
    ccColor3B color,
    bool filled,
    float borderW,
    float alphaScale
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
            0.28f * alphaScale
        }
        : ccColor4F{0.f, 0.f, 0.f, 0.f};

    ccColor4F lineCol = {
        color.r / 255.f,
        color.g / 255.f,
        color.b / 255.f,
        0.92f * alphaScale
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

    if (!pl) {
        this->clearTrail();
        return;
    }

    // Draw Input Indicator squares (world-space click/release markers)
    if (ModState::inputIndicator()) {
        auto accent = ModState::getAccentColor();
        constexpr float half = 4.5f;
        for (auto const& m : m_inputMarkers) {
            CCRect r(m.pos.x - half, m.pos.y - half, half * 2.f, half * 2.f);
            if (m.down) {
                this->drawRect(r, accent, true, 1.0f, 1.0f);
            } else {
                this->drawRect(r, {255, 80, 90}, false, 1.1f, 0.95f);
            }
        }
    }

    if (!ModState::showHitboxes()) {
        this->clearTrail();
        return;
    }

    if (ModState::hitboxOnDeath() && !m_deadInAttempt)
        return;

    bool filled = ModState::hitboxFill();
    bool showTrail = ModState::hitboxTrail();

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

            if (
                std::abs(obj->getPositionX() - centerX) > 420.f
            ) {
                continue;
            }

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

    // Player hitbox trail
    if (showTrail) {
        if (pl->m_player1 && !m_deadInAttempt) {
            m_p1Trail.push_back(
                pl->m_player1->getObjectRect()
            );

            if (m_p1Trail.size() > MAX_TRAIL_FRAMES)
                m_p1Trail.pop_front();
        }

        if (
            pl->m_gameState.m_isDualMode &&
            pl->m_player2 &&
            !m_deadInAttempt
        ) {
            m_p2Trail.push_back(
                pl->m_player2->getObjectRect()
            );

            if (m_p2Trail.size() > MAX_TRAIL_FRAMES)
                m_p2Trail.pop_front();
        }

        auto drawTrail = [&](std::deque<CCRect> const& trail) {
            size_t n = trail.size();

            for (size_t i = 0; i < n; ++i) {
                float fade = 0.12f + 0.50f *
                    (
                        static_cast<float>(i + 1) /
                        static_cast<float>(n)
                    );

                this->drawRect(
                    trail[i],
                    playerCol,
                    false,
                    0.8f,
                    fade
                );
            }
        };

        drawTrail(m_p1Trail);

        if (pl->m_gameState.m_isDualMode)
            drawTrail(m_p2Trail);
    }
    else {
        this->clearTrail();
    }

    // Current player hitboxes
    if (pl->m_player1) {
        this->drawRect(
            pl->m_player1->getObjectRect(),
            playerCol,
            filled,
            1.1f
        );
    }

    if (
        pl->m_gameState.m_isDualMode &&
        pl->m_player2
    ) {
        this->drawRect(
            pl->m_player2->getObjectRect(),
            playerCol,
            filled,
            1.1f
        );
    }
}
