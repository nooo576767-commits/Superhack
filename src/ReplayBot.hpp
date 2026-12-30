#pragma once

#include <Geode/Geode.hpp>
#include <cstdint>
#include <string>
#include <utility>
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
    extern std::vector<std::pair<CheckpointObject*, uint64_t>> g_checkpoints;
    extern std::string g_lastStatus;

    Mode getMode();
    void setMode(Mode mode);

    bool isCheckpointSyncEnabled();
    void setCheckpointSync(bool enabled);

    void onEnterLevel();
    void onResetLevel(bool isPracticeMode);
    void onCreateCheckpoint(CheckpointObject* cp);
    void onRemoveCheckpoint(bool first);
    void onLoadCheckpoint(CheckpointObject* cp);
    void onHandleButton(bool down, int button, bool isPlayer1);
    void onProcessTick(GJBaseGameLayer* layer);

    void clear();
    bool saveCurrentLevel();
    bool loadCurrentLevel();
    std::string getStatusText();
}
