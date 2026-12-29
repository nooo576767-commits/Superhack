
#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class HitboxOverlay : public CCNode {
protected:
    CCDrawNode* m_draw = nullptr;
    bool m_deadInAttempt = false;

    bool init() override;

    void drawRect(
        CCRect const& rect,
        ccColor3B color,
        bool filled,
        float borderW = 1.0f
    );

public:
    static HitboxOverlay* create();

    void setDeadInAttempt(bool dead);

    void refreshFromPlayLayer(PlayLayer* pl);
};
