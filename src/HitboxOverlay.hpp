#pragma once

#include <Geode/Geode.hpp>
#include <deque>

using namespace geode::prelude;

class HitboxOverlay : public CCNode {
public:
    struct InputMarker {
        CCPoint pos;
        bool down = false;
    };

protected:
    CCDrawNode* m_draw = nullptr;
    bool m_deadInAttempt = false;

    std::deque<CCRect> m_p1Trail;
    std::deque<CCRect> m_p2Trail;
    std::deque<InputMarker> m_inputMarkers;

    bool init() override;

    void drawRect(
        CCRect const& rect,
        ccColor3B color,
        bool filled,
        float borderW = 1.0f,
        float alphaScale = 1.0f
    );

public:
    static HitboxOverlay* create();

    void setDeadInAttempt(bool dead);
    void clearTrail();
    void clearInputMarkers();
    void addInputMarker(CCPoint const& pos, bool down);

    void refreshFromPlayLayer(PlayLayer* pl);
};
