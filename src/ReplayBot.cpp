#include "ReplayBot.hpp"
#include "ModState.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fmt/format.h>
#include <iomanip>
#include <sstream>

namespace ReplayBot {
    Mode g_mode = Mode::Off;
    bool g_checkpointSync = true;
    bool g_isInjecting = false;
    uint64_t g_currentTick = 0;
    size_t g_playIndex = 0;
    size_t g_frameIndex = 0;
    std::vector<Action> g_actions;
    std::vector<FrameFix> g_frames;
    std::vector<std::pair<CheckpointObject*, uint64_t>> g_checkpoints;
    std::string g_lastStatus = "Ready";

    // Record exact post-step state EVERY physics sub-tick for frame-perfect wave spam
    static constexpr uint64_t kFrameFixInterval = 1;
    static constexpr float kDriftPosThreshold = 0.05f;
    static constexpr float kDriftRotThreshold = 0.1f;
    static constexpr double kDriftVelThreshold = 0.001;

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

    std::string getDefaultMacroName() {
        if (auto pl = PlayLayer::get()) {
            if (pl->m_level) {
                std::string levelName = sanitizeName(pl->m_level->m_levelName);
                if (!levelName.empty()) {
                    return fmt::format("Level_{}", levelName);
                }
                return fmt::format("Level_{}", pl->m_level->m_levelID.value());
            }
        }
        return "Level_Replay";
    }

    static void recordPlayerFrame(PlayerObject* p, bool isPlayer1) {
        if (!p) return;
        g_frames.push_back({
            g_currentTick,
            p->getPositionX(),
            p->getPositionY(),
            p->getRotation(),
            p->m_yVelocity,
            isPlayer1
        });
    }

    static void applyFrameFixExact(GJBaseGameLayer* layer, FrameFix const& fix) {
        auto* p = fix.player1 ? layer->m_player1 : layer->m_player2;
        if (!p) return;

        float dx = std::abs(p->getPositionX() - fix.x);
        float dy = std::abs(p->getPositionY() - fix.y);
        float dr = std::abs(p->getRotation() - fix.rotation);
        double dv = std::abs(p->m_yVelocity - fix.yVel);

        if (dx > kDriftPosThreshold || dy > kDriftPosThreshold || dr > kDriftRotThreshold || dv > kDriftVelThreshold) {
            p->setPosition({fix.x, fix.y});
            p->setRotation(fix.rotation);
            p->m_yVelocity = fix.yVel;
        }
    }

    static void trimToTick(uint64_t cpTick) {
        g_currentTick = cpTick;
        std::erase_if(g_actions, [cpTick](Action const& a) {
            return a.tick > cpTick;
        });
        std::erase_if(g_frames, [cpTick](FrameFix const& f) {
            return f.tick > cpTick;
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
        // Strip trailing .shreplay if someone typed it manually
        if (out.size() > 64) out.resize(64);
        return out;
    }

    Mode getMode() {
        return g_mode;
    }

    void setMode(Mode mode) {
        g_mode = mode;
        g_isInjecting = false;
        g_playIndex = 0;
        g_frameIndex = 0;
        g_checkpoints.clear();

        if (mode == Mode::Record) {
            g_lastStatus = "Recording (restart level)";
        } else if (mode == Mode::Play) {
            std::stable_sort(g_actions.begin(), g_actions.end(), [](Action const& a, Action const& b) {
                return a.tick < b.tick;
            });
            std::stable_sort(g_frames.begin(), g_frames.end(), [](FrameFix const& a, FrameFix const& b) {
                return a.tick < b.tick;
            });
            g_lastStatus = (g_actions.empty() && g_frames.empty())
                ? "No actions recorded"
                : "Playing (restart level)";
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
        g_frameIndex = 0;
        g_isInjecting = false;
    }

    void onResetLevel(bool isPracticeMode) {
        if (g_mode == Mode::Record) {
            if (isPracticeMode && isCheckpointSyncEnabled() && !g_checkpoints.empty()) {
                trimToTick(g_checkpoints.back().second);
            } else {
                g_currentTick = 0;
                g_actions.clear();
                g_frames.clear();
                g_checkpoints.clear();
                g_lastStatus = "REC (0 actions)";
            }
        } else if (g_mode == Mode::Play) {
            g_currentTick = 0;
            g_playIndex = 0;
            g_frameIndex = 0;
            g_lastStatus = fmt::format("PLAY ({} actions)", g_actions.size());
        }
    }

    void onLevelComplete() {
        if (g_mode == Mode::Off) return;
        auto prev = g_mode;
        g_mode = Mode::Off;
        g_isInjecting = false;
        g_checkpoints.clear();
        if (prev == Mode::Record) {
            g_lastStatus = fmt::format("Beat level! Bot OFF ({} act ready)", g_actions.size());
        } else {
            g_lastStatus = "Complete — bot OFF";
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

    // Called BEFORE GJBaseGameLayer::processCommands computes this tick's physics step
    void onPreProcessTick(GJBaseGameLayer* layer) {
        if (!layer || g_mode != Mode::Play) return;

        g_isInjecting = true;
        while (g_playIndex < g_actions.size() && g_actions[g_playIndex].tick <= g_currentTick) {
            auto const& act = g_actions[g_playIndex];
            layer->handleButton(act.down, act.button, act.player1);
            ++g_playIndex;
        }
        g_isInjecting = false;
    }

    // Called AFTER GJBaseGameLayer::processCommands computes this tick's physics step
    void onPostProcessTick(GJBaseGameLayer* layer) {
        if (!layer) return;

        if (g_mode == Mode::Record) {
            if (g_currentTick % kFrameFixInterval == 0) {
                recordPlayerFrame(layer->m_player1, true);
                if (layer->m_player2 && layer->m_player2->isVisible()) {
                    recordPlayerFrame(layer->m_player2, false);
                }
            }
            ++g_currentTick;
        } else if (g_mode == Mode::Play) {
            while (g_frameIndex < g_frames.size() && g_frames[g_frameIndex].tick <= g_currentTick) {
                applyFrameFixExact(layer, g_frames[g_frameIndex]);
                ++g_frameIndex;
            }
            ++g_currentTick;
        }
    }

    // Backwards-compatible wrapper
    void onProcessTick(GJBaseGameLayer* layer) {
        onPreProcessTick(layer);
        onPostProcessTick(layer);
    }

    void clear() {
        g_actions.clear();
        g_frames.clear();
        g_checkpoints.clear();
        g_currentTick = 0;
        g_playIndex = 0;
        g_frameIndex = 0;
        g_lastStatus = "Cleared";
    }

    bool saveNamed(std::string const& rawName) {
        std::string name = sanitizeName(rawName);
        if (name.empty()) {
            name = getDefaultMacroName();
        }

        std::ostringstream out;
        out << std::setprecision(17);
        out << "SHR2\n";
        out << "level=" << getCurrentLevelId() << '\n';
        out << "actions=" << g_actions.size() << '\n';
        out << "fixes=" << g_frames.size() << '\n';
        for (auto const& a : g_actions) {
            out << "A " << a.tick << ' ' << (a.down ? 1 : 0) << ' ' << a.button << ' ' << (a.player1 ? 1 : 0) << '\n';
        }
        for (auto const& f : g_frames) {
            out << "F " << f.tick << ' ' << f.x << ' ' << f.y << ' ' << f.rotation << ' ' << f.yVel << ' ' << (f.player1 ? 1 : 0) << '\n';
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
            name = getDefaultMacroName();
        }

        auto res = utils::file::readString(getMacroPath(name));
        if (!res) {
            g_lastStatus = "Replay not found";
            return false;
        }

        std::vector<Action> loadedActions;
        std::vector<FrameFix> loadedFrames;
        std::istringstream in(res.unwrap());
        std::string line;

        while (std::getline(in, line)) {
            if (line.empty() || line == "SHR1" || line == "SHR2" ||
                line.starts_with("level=") || line.starts_with("actions=") || line.starts_with("fixes=")) {
                continue;
            }

            if (line.starts_with("A ")) {
                std::istringstream ls(line.substr(2));
                uint64_t tick = 0;
                int down = 0;
                int button = 1;
                int p1 = 1;
                if (ls >> tick >> down >> button >> p1) {
                    loadedActions.push_back({tick, down != 0, button, p1 != 0});
                }
            } else if (line.starts_with("F ")) {
                std::istringstream ls(line.substr(2));
                uint64_t tick = 0;
                float x = 0.f;
                float y = 0.f;
                float rot = 0.f;
                double yVel = 0.0;
                int p1 = 1;
                if (ls >> tick >> x >> y >> rot >> yVel >> p1) {
                    loadedFrames.push_back({tick, x, y, rot, yVel, p1 != 0});
                }
            } else {
                std::istringstream ls(line);
                uint64_t tick = 0;
                int down = 0;
                int button = 1;
                int p1 = 1;
                if (ls >> tick >> down >> button >> p1) {
                    loadedActions.push_back({tick, down != 0, button, p1 != 0});
                }
            }
        }

        std::stable_sort(loadedActions.begin(), loadedActions.end(), [](Action const& a, Action const& b) {
            return a.tick < b.tick;
        });
        std::stable_sort(loadedFrames.begin(), loadedFrames.end(), [](FrameFix const& a, FrameFix const& b) {
            return a.tick < b.tick;
        });

        g_actions = std::move(loadedActions);
        g_frames = std::move(loadedFrames);
        g_currentTick = 0;
        g_playIndex = 0;
        g_frameIndex = 0;
        g_checkpoints.clear();
        g_lastStatus = fmt::format("Loaded {}.shreplay ({}a, {}f)", name, g_actions.size(), g_frames.size());
        return true;
    }

    bool renameNamed(std::string const& oldRawName, std::string const& newRawName) {
        std::string oldName = sanitizeName(oldRawName);
        std::string newName = sanitizeName(newRawName);
        if (oldName.empty() || newName.empty()) {
            g_lastStatus = "Enter a new replay name first";
            return false;
        }
        if (oldName == newName) {
            g_lastStatus = "Name unchanged";
            return false;
        }

        auto res = utils::file::readString(getMacroPath(oldName));
        if (!res || res.unwrap().empty()) {
            g_lastStatus = "Original replay not found";
            return false;
        }

        auto writeRes = utils::file::writeString(getMacroPath(newName), res.unwrap());
        if (!writeRes) {
            g_lastStatus = "Rename failed";
            return false;
        }

        (void)utils::file::writeString(getMacroPath(oldName), "");

        auto names = readIndexNames();
        std::erase(names, oldName);
        if (std::find(names.begin(), names.end(), newName) == names.end()) {
            names.push_back(newName);
        }
        writeIndexNames(names);

        g_lastStatus = fmt::format("Renamed to {}.shreplay", newName);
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
                } else if (line.starts_with("A ")) {
                    ++counted;
                } else if (!line.empty() && line != "SHR1" && line != "SHR2" &&
                           !line.starts_with("fixes=") && !line.starts_with("F ")) {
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
        return saveNamed(getDefaultMacroName());
    }

    bool loadCurrentLevel() {
        if (!PlayLayer::get()) {
            g_lastStatus = "Open a level first";
            return false;
        }
        return loadNamed(getDefaultMacroName());
    }

    std::string getStatusText() {
        if (g_mode == Mode::Play && !g_actions.empty()) {
            return fmt::format("PLAY {}/{} • {}", g_playIndex, g_actions.size(), g_lastStatus);
        }
        return g_lastStatus;
    }
}
