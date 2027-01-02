#include "Clickbot.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fmt/format.h>
#include <random>
#include <vector>

namespace Clickbot {
    namespace {
        bool g_initialized = false;
        std::vector<std::string> g_customClicks;
        std::vector<std::string> g_customReleases;
        std::mt19937 g_rng{std::random_device{}()};

        std::string toLower(std::string s) {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return s;
        }

        std::filesystem::path getClicksDir() {
            auto dir = std::filesystem::path(Mod::get()->getConfigDir().string()) / "clicks";
            std::error_code ec;
            std::filesystem::create_directories(dir, ec);
            return dir;
        }

        std::string resolveBuiltInPath(char const* sprName) {
            auto* fu = CCFileUtils::sharedFileUtils();
            if (!fu) return "";
            std::string full = fu->fullPathForFilename(sprName, false);
            return full;
        }

        float randomPitch(float variance) {
            if (variance <= 0.0001f) return 1.0f;
            std::uniform_real_distribution<float> dist(-variance, variance);
            return std::clamp(1.0f + dist(g_rng), 0.65f, 1.45f);
        }

        std::string pickRandom(std::vector<std::string> const& list) {
            if (list.empty()) return "";
            std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
            return list[dist(g_rng)];
        }
    }

    void reloadPacks() {
        g_customClicks.clear();
        g_customReleases.clear();

        auto dir = getClicksDir();
        std::error_code ec;
        if (!std::filesystem::exists(dir, ec)) return;

        for (auto const& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (ec || !entry.is_regular_file()) continue;
            auto ext = toLower(entry.path().extension().string());
            if (ext != ".wav" && ext != ".ogg") continue;

            auto stem = toLower(entry.path().stem().string());
            std::string pathStr = entry.path().string();

            if (stem.find("release") != std::string::npos ||
                stem.find("rel") != std::string::npos ||
                stem.find("_up") != std::string::npos ||
                stem == "up") {
                g_customReleases.push_back(pathStr);
            } else {
                g_customClicks.push_back(pathStr);
            }
        }

        g_initialized = true;
    }

    void init() {
        if (!g_initialized) {
            reloadPacks();
        }
    }

    void onButton(bool down, bool isPlayer1) {
        (void)isPlayer1;
        if (!ModState::clickbot()) return;
        if (!down && !ModState::clickbotRelease()) return;
        if (ModState::clickbotReplayOnly() && ReplayBot::getMode() != ReplayBot::Mode::Play) return;

        if (!g_initialized) init();

        auto* audio = FMODAudioEngine::sharedEngine();
        if (!audio) return;

        std::string path;
        if (down) {
            if (!g_customClicks.empty()) {
                path = pickRandom(g_customClicks);
            } else {
                static constexpr std::array<char const*, 2> kBuiltInClicks = {
                    "click_1.wav"_spr,
                    "click_2.wav"_spr
                };
                std::uniform_int_distribution<size_t> dist(0, kBuiltInClicks.size() - 1);
                path = resolveBuiltInPath(kBuiltInClicks[dist(g_rng)]);
            }
        } else {
            if (!g_customReleases.empty()) {
                path = pickRandom(g_customReleases);
            } else {
                static constexpr std::array<char const*, 2> kBuiltInReleases = {
                    "release_1.wav"_spr,
                    "release_2.wav"_spr
                };
                std::uniform_int_distribution<size_t> dist(0, kBuiltInReleases.size() - 1);
                path = resolveBuiltInPath(kBuiltInReleases[dist(g_rng)]);
            }
        }

        if (path.empty()) return;

        float vol = ModState::getClickbotVolume();
        float speed = randomPitch(ModState::getClickbotPitchVar());
        audio->playEffect(path, speed, 0.0f, vol);
    }

    std::string getPackSummary() {
        if (!g_initialized) init();
        if (!g_customClicks.empty() || !g_customReleases.empty()) {
            return fmt::format("Custom: {} click, {} rel", g_customClicks.size(), g_customReleases.size());
        }
        return "Built-in (2 click, 2 rel)";
    }
}