
#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class PhysicsHUD : public CCNode {
protected:
    CCLayerColor* m_bg = nullptr;
    CCNode* m_borderNode = nullptr;
    CCLayerColor* m_divider = nullptr;

    CCLabelBMFont* m_p1Header = nullptr;
    CCLabelBMFont* m_p1Stats = nullptr;
    CCLabelBMFont* m_p2Header = nullptr;
    CCLabelBMFont* m_p2Stats = nullptr;

    bool m_lastDualShown = false;
    int m_lastAccentIdx = -1;
    int m_lastOpacity = -1;

    bool init() override;
    void rebuildFrame(bool showDual);

public:
    static PhysicsHUD* create();
    void refreshFromPlayLayer(PlayLayer* pl);
};
