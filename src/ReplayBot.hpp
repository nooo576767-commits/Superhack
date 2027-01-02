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

    struct FrameFix {
        uint64_t tick = 0;
        float x = 0.f;
        float y = 0.f;
        float rotation = 0.f;
        double yVel = 0.0;
        bool player1 = true;
    };

    struct MacroInfo {
        std::string name;
        int levelId = 0;
        size_t actionCount = 0;
    };

    extern Mode g_mode;
    extern bool g_checkpointSync;
    extern bool g_isInjecting;
    extern uint64_t g_currentTick;
    extern size_t g_playIndex;
    extern size_t g_frameIndex;
    extern std::vector<Action> g_actions;
    extern std::vector<FrameFix> g_frames;
    extern std::vector<std::pair<CheckpointObject*, uint64_t>> g_checkpoints;
    extern std::string g_lastStatus;

    Mode getMode();
    void setMode(Mode mode);

    bool isCheckpointSyncEnabled();
    void setCheckpointSync(bool enabled);

    void onEnterLevel();
    void onResetLevel(bool isPracticeMode);
    void onLevelComplete();
    void onCreateCheckpoint(CheckpointObject* cp);
    void onRemoveCheckpoint(bool first);
    void onLoadCheckpoint(CheckpointObject* cp);
    void onHandleButton(bool down, int button, bool isPlayer1);

    // Symmetric sub-tick hooks for exact spam/wave playback
    void onPreProcessTick(GJBaseGameLayer* layer);
    void onPostProcessTick(GJBaseGameLayer* layer);
    void onProcessTick(GJBaseGameLayer* layer);

    void clear();
    bool saveCurrentLevel();
    bool loadCurrentLevel();

    // Named .shreplay macro management
    std::string sanitizeName(std::string const& raw);
    std::string getDefaultMacroName();
    bool saveNamed(std::string const& rawName);
    bool loadNamed(std::string const& rawName);
    bool renameNamed(std::string const& oldRawName, std::string const& newRawName);
    bool deleteNamed(std::string const& rawName);
    std::vector<MacroInfo> listMacros();

    std::string getStatusText();
}
