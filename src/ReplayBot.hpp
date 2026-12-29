#pragma once

#include <Geode/Geode.hpp>
#include <cstdint>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace ReplayBot {
    enum class Mode {
        Off,
        Record,
        Play
    };

    struct Action {
        uint64_t tick = 0;
        bool down = false;
        int button = 1;
        bool player1 = true;
    };

    extern Mode g_mode;
    extern bool g_checkpointSync;
    extern bool g_isInjecting;
    extern uint64_t g_currentTick;
    extern size_t g_playIndex;
    extern std::vector<Action> g_actions;
    extern std::vector<uint64_t> g_checkpointTicks;
    extern std::string g_lastStatus;

    Mode getMode();
    void setMode(Mode mode);

    bool isCheckpointSyncEnabled();
    void setCheckpointSync(bool enabled);

    void onResetLevel(bool isPracticeMode);
    void onCreateCheckpoint();
    void onLoadCheckpoint();
    void onHandleButton(bool down, int button, bool isPlayer1);
    void onProcessTick(GJBaseGameLayer* layer);

    void clear();
    bool saveCurrentLevel();
    bool loadCurrentLevel();
    std::string getStatusText();
}
