#include "ReplayBot.hpp"
#include "ModState.hpp"

#include <algorithm>
#include <cctype>
#include <fmt/format.h>
#include <sstream>

namespace ReplayBot {
    Mode g_mode = Mode::Off;
    bool g_checkpointSync = true;
    bool g_isInjecting = false;
    uint64_t g_currentTick = 0;
    size_t g_playIndex = 0;
    std::vector<Action> g_actions;
    std::vector<std::pair<CheckpointObject*, uint64_t>> g_checkpoints;
    std::string g_lastStatus = "Ready";

    static asp::fs::Path getReplaysDir() {
        auto dir = Mod::get()->getSaveDir() / "replays";
        (void)utils::file::createDirectoryAll(dir);
        return dir;
    }

    static asp::fs::Path getIndexPath() {
        return getReplaysDir() / "index.txt";
    }

    static asp::fs::Path getMacroPath(std::string const& cleanName) {
        return getReplaysDir() / fmt::format("{}.shreplay", cleanName);
    }

    static int getCurrentLevelId() {
        if (auto pl = PlayLayer::get()) {
            if (pl->m_level) {
                return pl->m_level->m_levelID.value();
            }
        }
        return 0;
    }

    static void trimToTick(uint64_t cpTick) {
        g_currentTick = cpTick;
        std::erase_if(g_actions, [cpTick](Action const& a) {
            return a.tick > cpTick;
        });
        g_lastStatus = fmt::format("REC cp@{} ({})", cpTick, g_actions.size());
    }

    static std::vector<std::string> readIndexNames() {
        std::vector<std::string> names;
        auto res = utils::file::readString(getIndexPath());
        if (!res) return names;

        std::istringstream in(res.unwrap());
        std::string line;
        while (std::getline(in, line)) {
            auto clean = sanitizeName(line);
            if (!clean.empty() && std::find(names.begin(), names.end(), clean) == names.end()) {
                names.push_back(clean);
            }
        }
        return names;
    }

    static void writeIndexNames(std::vector<std::string> const& names) {
        std::ostringstream out;
        for (auto const& n : names) {
            out << n << '\n';
        }
        (void)utils::file::writeString(getIndexPath(), out.str());
    }

    std::string sanitizeName(std::string const& raw) {
        std::string out;
        out.reserve(raw.size());
        for (unsigned char c : raw) {
            if (std::isalnum(c) || c == '_' || c == '-') {
                out.push_back(static_cast<char>(c));
            } else if (c == ' ') {
                out.push_back('_');
            }
        }
        if (out.size() > 32) out.resize(32);
        return out;
    }

    Mode getMode() {
        return g_mode;
    }

    void setMode(Mode mode) {
        g_mode = mode;
        g_isInjecting = false;
        g_playIndex = 0;
        g_checkpoints.clear();

        if (mode == Mode::Record) {
            g_lastStatus = "Recording (restart level)";
        } else if (mode == Mode::Play) {
            g_lastStatus = g_actions.empty() ? "No actions recorded" : "Playing (restart level)";
        } else {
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

    void onEnterLevel() {
        g_checkpoints.clear();
        g_currentTick = 0;
        g_playIndex = 0;
        g_isInjecting = false;
    }

    void onResetLevel(bool isPracticeMode) {
        if (g_mode == Mode::Record) {
            if (isPracticeMode && isCheckpointSyncEnabled() && !g_checkpoints.empty()) {
                trimToTick(g_checkpoints.back().second);
            } else {
                g_currentTick = 0;
                g_actions.clear();
                g_checkpoints.clear();
                g_lastStatus = "REC (0 actions)";
            }
        } else if (g_mode == Mode::Play) {
            g_currentTick = 0;
            g_playIndex = 0;
            g_lastStatus = fmt::format("PLAY ({} actions)", g_actions.size());
        }
    }

    void onCreateCheckpoint(CheckpointObject* cp) {
        if (!cp) return;
        if (g_mode == Mode::Record && isCheckpointSyncEnabled()) {
            g_checkpoints.emplace_back(cp, g_currentTick);
            g_lastStatus = fmt::format("REC +cp@{} ({})", g_currentTick, g_actions.size());
        }
    }

    void onRemoveCheckpoint(bool first) {
        if (g_checkpoints.empty()) return;
        if (first) {
            g_checkpoints.erase(g_checkpoints.begin());
        } else {
            g_checkpoints.pop_back();
        }
        if (g_mode == Mode::Record) {
            g_lastStatus = fmt::format("REC ({} cps, {} act)", g_checkpoints.size(), g_actions.size());
        }
    }

    void onLoadCheckpoint(CheckpointObject* cp) {
        if (g_mode != Mode::Record || !isCheckpointSyncEnabled() || g_checkpoints.empty()) return;

        for (auto it = g_checkpoints.rbegin(); it != g_checkpoints.rend(); ++it) {
            if (it->first == cp) {
                trimToTick(it->second);
                return;
            }
        }
        trimToTick(g_checkpoints.back().second);
    }

    void onHandleButton(bool down, int button, bool isPlayer1) {
        if (g_isInjecting || g_mode != Mode::Record) return;
        g_actions.push_back({g_currentTick, down, button, isPlayer1});
        g_lastStatus = fmt::format("REC ({} actions)", g_actions.size());
    }

    void onProcessTick(GJBaseGameLayer* layer) {
        if (!layer) return;

        if (g_mode == Mode::Play) {
            g_isInjecting = true;
            while (g_playIndex < g_actions.size() && g_actions[g_playIndex].tick <= g_currentTick) {
                auto const& act = g_actions[g_playIndex];
                layer->handleButton(act.down, act.button, act.player1);
                ++g_playIndex;
            }
            g_isInjecting = false;
        }

        if (g_mode == Mode::Record || g_mode == Mode::Play) {
            ++g_currentTick;
        }
    }

    void clear() {
        g_actions.clear();
        g_checkpoints.clear();
        g_currentTick = 0;
        g_playIndex = 0;
        g_lastStatus = "Cleared";
    }

    bool saveNamed(std::string const& rawName) {
        std::string name = sanitizeName(rawName);
        if (name.empty()) {
            name = fmt::format("level_{}", getCurrentLevelId());
        }

        std::ostringstream out;
        out << "SHR1\n";
        out << "level=" << getCurrentLevelId() << '\n';
        out << "actions=" << g_actions.size() << '\n';
        for (auto const& a : g_actions) {
            out << a.tick << ' ' << (a.down ? 1 : 0) << ' ' << a.button << ' ' << (a.player1 ? 1 : 0) << '\n';
        }

        auto res = utils::file::writeString(getMacroPath(name), out.str());
        if (!res) {
            g_lastStatus = "Save failed";
            return false;
        }

        auto names = readIndexNames();
        if (std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(name);
            writeIndexNames(names);
        }

        g_lastStatus = fmt::format("Saved {}.shreplay ({})", name, g_actions.size());
        return true;
    }

    bool loadNamed(std::string const& rawName) {
        std::string name = sanitizeName(rawName);
        if (name.empty()) {
            name = fmt::format("level_{}", getCurrentLevelId());
        }

        auto res = utils::file::readString(getMacroPath(name));
        if (!res) {
            g_lastStatus = "Replay not found";
            return false;
        }

        std::vector<Action> loaded;
        std::istringstream in(res.unwrap());
        std::string line;

        while (std::getline(in, line)) {
            if (line.empty() || line == "SHR1" || line.starts_with("level=") || line.starts_with("actions=")) {
                continue;
            }
            std::istringstream ls(line);
            uint64_t tick = 0;
            int down = 0;
            int button = 1;
            int p1 = 1;
            if (ls >> tick >> down >> button >> p1) {
                loaded.push_back({tick, down != 0, button, p1 != 0});
            }
        }

        g_actions = std::move(loaded);
        g_currentTick = 0;
        g_playIndex = 0;
        g_checkpoints.clear();
        g_lastStatus = fmt::format("Loaded {}.shreplay ({})", name, g_actions.size());
        return true;
    }

    bool deleteNamed(std::string const& rawName) {
        std::string name = sanitizeName(rawName);
        auto names = readIndexNames();
        auto oldSize = names.size();
        std::erase(names, name);
        if (names.size() == oldSize) return false;

        writeIndexNames(names);
        (void)utils::file::writeString(getMacroPath(name), "");
        g_lastStatus = fmt::format("Deleted {}.shreplay", name);
        return true;
    }

    std::vector<MacroInfo> listMacros() {
        std::vector<MacroInfo> out;
        auto names = readIndexNames();

        for (auto const& name : names) {
            auto res = utils::file::readString(getMacroPath(name));
            if (!res || res.unwrap().empty()) continue;

            MacroInfo info;
            info.name = name;
            std::istringstream in(res.unwrap());
            std::string line;
            size_t counted = 0;

            while (std::getline(in, line)) {
                if (line.starts_with("level=")) {
                    info.levelId = std::atoi(line.substr(6).c_str());
                } else if (line.starts_with("actions=")) {
                    info.actionCount = static_cast<size_t>(std::strtoull(line.substr(8).c_str(), nullptr, 10));
                } else if (!line.empty() && line != "SHR1") {
                    ++counted;
                }
            }
            if (info.actionCount == 0) info.actionCount = counted;
            out.push_back(info);
        }
        return out;
    }

    bool saveCurrentLevel() {
        if (!PlayLayer::get()) {
            g_lastStatus = "Open a level first";
            return false;
        }
        return saveNamed(fmt::format("level_{}", getCurrentLevelId()));
    }

    bool loadCurrentLevel() {
        if (!PlayLayer::get()) {
            g_lastStatus = "Open a level first";
            return false;
        }
        return loadNamed(fmt::format("level_{}", getCurrentLevelId()));
    }

    std::string getStatusText() {
        if (g_mode == Mode::Play && !g_actions.empty()) {
            return fmt::format("PLAY {}/{} • {}", g_playIndex, g_actions.size(), g_lastStatus);
        }
        return g_lastStatus;
    }
}
