
#include "ReplayBot.hpp"
#include "ModState.hpp"

#include <algorithm>
#include <fmt/format.h>
#include <sstream>

namespace ReplayBot {

    Mode g_mode = Mode::Off;
    bool g_checkpointSync = true;
    bool g_isInjecting = false;

    uint64_t g_currentTick = 0;
    size_t g_playIndex = 0;

    std::vector<Action> g_actions;
    std::vector<uint64_t> g_checkpointTicks;

    std::string g_lastStatus = "Ready";

    static asp::fs::Path getReplayPath() {
        int levelId = 0;

        if (auto pl = PlayLayer::get()) {
            if (pl->m_level) {
                levelId = pl->m_level->m_levelID.value();
            }
        }

        auto dir = Mod::get()->getSaveDir() / "replays";

        (void)utils::file::createDirectoryAll(dir);

        return dir / fmt::format("level_{}.txt", levelId);
    }

    Mode getMode() {
        return g_mode;
    }

    void setMode(Mode mode) {
        g_mode = mode;
        g_isInjecting = false;
        g_playIndex = 0;
        g_checkpointTicks.clear();

        if (mode == Mode::Record) {
            g_lastStatus = "Recording (restart level)";
        }
        else if (mode == Mode::Play) {
            g_lastStatus = g_actions.empty()
                ? "No actions recorded"
                : "Playing (restart level)";
        }
        else {
            g_lastStatus = "Off";
        }
    }

    bool isCheckpointSyncEnabled() {
        return ModState::getBool("replay-checkpoint-sync", true);
    }

    void setCheckpointSync(bool enabled) {
        g_checkpointSync = enabled;

        ModState::setBool("replay-checkpoint-sync", enabled);
    }

    void onResetLevel(bool isPracticeMode) {
        if (g_mode == Mode::Record) {

            if (
                isPracticeMode &&
                isCheckpointSyncEnabled() &&
                !g_checkpointTicks.empty()
            ) {
                uint64_t cpTick = g_checkpointTicks.back();

                g_currentTick = cpTick;

                std::erase_if(g_actions, [cpTick](Action const& a) {
                    return a.tick > cpTick;
                });

                g_lastStatus = fmt::format(
                    "REC cp@{} ({})",
                    cpTick,
                    g_actions.size()
                );
            }
            else {
                g_currentTick = 0;
                g_actions.clear();
                g_checkpointTicks.clear();

                g_lastStatus = "REC (0 actions)";
            }
        }
        else if (g_mode == Mode::Play) {
            g_currentTick = 0;
            g_playIndex = 0;

            g_lastStatus = fmt::format(
                "PLAY ({} actions)",
                g_actions.size()
            );
        }
    }

    void onCreateCheckpoint() {
        if (
            g_mode == Mode::Record &&
            isCheckpointSyncEnabled()
        ) {
            g_checkpointTicks.push_back(g_currentTick);
        }
    }

    void onLoadCheckpoint() {
        if (
            g_mode == Mode::Record &&
            isCheckpointSyncEnabled() &&
            !g_checkpointTicks.empty()
        ) {
            uint64_t cpTick = g_checkpointTicks.back();

            g_currentTick = cpTick;

            std::erase_if(g_actions, [cpTick](Action const& a) {
                return a.tick > cpTick;
            });

            g_lastStatus = fmt::format(
                "REC cp@{} ({})",
                cpTick,
                g_actions.size()
            );
        }
    }

    void onHandleButton(bool down, int button, bool isPlayer1) {
        if (g_isInjecting || g_mode != Mode::Record)
            return;

        g_actions.push_back({
            g_currentTick,
            down,
            button,
            isPlayer1
        });

        g_lastStatus = fmt::format(
            "REC ({} actions)",
            g_actions.size()
        );
    }

    void onProcessTick(GJBaseGameLayer* layer) {
        if (!layer)
            return;

        if (g_mode == Mode::Play) {
            g_isInjecting = true;

            while (
                g_playIndex < g_actions.size() &&
                g_actions[g_playIndex].tick <= g_currentTick
            ) {
                auto const& act = g_actions[g_playIndex];

                layer->handleButton(
                    act.down,
                    act.button,
                    act.player1
                );

                ++g_playIndex;
            }

            g_isInjecting = false;
        }

        if (
            g_mode == Mode::Record ||
            g_mode == Mode::Play
        ) {
            ++g_currentTick;
        }
    }

    void clear() {
        g_actions.clear();
        g_checkpointTicks.clear();

        g_currentTick = 0;
        g_playIndex = 0;

        g_lastStatus = "Cleared";
    }

    bool saveCurrentLevel() {
        if (!PlayLayer::get()) {
            g_lastStatus = "Open a level first";
            return false;
        }

        std::ostringstream out;

        for (auto const& a : g_actions) {
            out
                << a.tick << ' '
                << (a.down ? 1 : 0) << ' '
                << a.button << ' '
                << (a.player1 ? 1 : 0)
                << '\n';
        }

        auto res = utils::file::writeString(
            getReplayPath(),
            out.str()
        );

        if (res) {
            g_lastStatus = fmt::format(
                "Saved {} actions",
                g_actions.size()
            );

            return true;
        }

        g_lastStatus = "Save failed";
        return false;
    }

    bool loadCurrentLevel() {
        if (!PlayLayer::get()) {
            g_lastStatus = "Open a level first";
            return false;
        }

        auto res = utils::file::readString(getReplayPath());

        if (!res) {
            g_lastStatus = "No saved replay";
            return false;
        }

        std::vector<Action> loaded;

        std::istringstream in(res.unwrap());

        uint64_t tick = 0;
        int down = 0;
        int button = 1;
        int p1 = 1;

        while (in >> tick >> down >> button >> p1) {
            loaded.push_back({
                tick,
                down != 0,
                button,
                p1 != 0
            });
        }

        g_actions = std::move(loaded);

        g_currentTick = 0;
        g_playIndex = 0;

        g_checkpointTicks.clear();

        g_lastStatus = fmt::format(
            "Loaded {} actions",
            g_actions.size()
        );

        return true;
    }

    std::string getStatusText() {
        if (g_mode == Mode::Play && !g_actions.empty()) {
            return fmt::format(
                "PLAY {}/{} • {}",
                g_playIndex,
                g_actions.size(),
                g_lastStatus
            );
        }

        return g_lastStatus;
    }

}
