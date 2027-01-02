#include "Clickbot.hpp"
#include "ModState.hpp"
#include "ReplayBot.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fmt/format.h>
#include <map>
#include <random>
#include <vector>

namespace Clickbot {
    namespace {
        struct PackFiles {
            std::vector<std::string> clicks;
            std::vector<std::string> releases;
        };

        bool g_initialized = false;
        std::map<std::string, PackFiles> g_customPacks;
        std::vector<std::string> g_packNames;
        std::mt19937 g_rng{std::random_device{}()};

        std::string toLower(std::string s) {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return s;
        }

        bool isAudioFile(std::filesystem::path const& p) {
            auto ext = toLower(p.extension().string());
            return ext == ".wav" || ext == ".ogg";
        }

        bool isReleaseName(std::filesystem::path const& p) {
            auto stem = toLower(p.stem().string());
            return stem.find("release") != std::string::npos ||
                   stem.find("rel") != std::string::npos ||
                   stem.find("_up") != std::string::npos ||
                   stem == "up";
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
            return fu->fullPathForFilename(sprName, false);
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

        void scanFolderIntoPack(std::filesystem::path const& folder, PackFiles& outPack) {
            std::error_code ec;
            for (auto const& entry : std::filesystem::directory_iterator(folder, ec)) {
                if (ec || !entry.is_regular_file()) continue;
                if (!isAudioFile(entry.path())) continue;
                if (isReleaseName(entry.path())) {
                    outPack.releases.push_back(entry.path().string());
                } else {
                    outPack.clicks.push_back(entry.path().string());
                }
            }
        }
    }

    void reloadPacks() {
        g_customPacks.clear();
        g_packNames.clear();
        g_packNames.push_back("Default");

        auto dir = getClicksDir();
        std::error_code ec;
        if (std::filesystem::exists(dir, ec)) {
            PackFiles loosePack;
            for (auto const& entry : std::filesystem::directory_iterator(dir, ec)) {
                if (ec) break;
                if (entry.is_regular_file() && isAudioFile(entry.path())) {
                    if (isReleaseName(entry.path())) {
                        loosePack.releases.push_back(entry.path().string());
                    } else {
                        loosePack.clicks.push_back(entry.path().string());
                    }
                } else if (entry.is_directory()) {
                    PackFiles subPack;
                    scanFolderIntoPack(entry.path(), subPack);
                    if (!subPack.clicks.empty() || !subPack.releases.empty()) {
                        std::string packName = entry.path().filename().string();
                        if (!packName.empty() && packName != "Default" && packName != "Loose Files") {
                            g_customPacks[packName] = std::move(subPack);
                        }
                    }
                }
            }

            if (!loosePack.clicks.empty() || !loosePack.releases.empty()) {
                g_customPacks["Loose Files"] = std::move(loosePack);
                g_packNames.push_back("Loose Files");
            }

            for (auto const& [name, _] : g_customPacks) {
                if (name != "Loose Files") {
                    g_packNames.push_back(name);
                }
            }
        }

        // If the saved pack no longer exists, keep it safely resolved to Default
        g_initialized = true;
    }

    void init() {
        if (!g_initialized) {
            reloadPacks();
        }
    }

    std::vector<std::string> getAvailablePacks() {
        if (!g_initialized) init();
        return g_packNames;
    }

    std::string getSelectedPack() {
        if (!g_initialized) init();
        std::string saved = ModState::getClickbotPack();
        if (saved.empty() || saved == "Default") return "Default";
        if (g_customPacks.find(saved) != g_customPacks.end()) return saved;
        return "Default";
    }

    void selectPack(std::string const& packName) {
        if (!g_initialized) init();
        if (packName.empty() || packName == "Default" || g_customPacks.find(packName) == g_customPacks.end()) {
            ModState::setClickbotPack("Default");
        } else {
            ModState::setClickbotPack(packName);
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

        std::string selected = getSelectedPack();
        std::string path;

        if (selected != "Default") {
            auto it = g_customPacks.find(selected);
            if (it != g_customPacks.end()) {
                auto const& list = down ? it->second.clicks : it->second.releases;
                if (!list.empty()) {
                    path = pickRandom(list);
                }
            }
        }

        if (path.empty()) {
            if (down) {
                static constexpr std::array<char const*, 9> kBuiltInClicks = {
                    "Click3.ogg"_spr,
                    "Click4.ogg"_spr,
                    "Click5.ogg"_spr,
                    "Click6.ogg"_spr,
                    "Click7.ogg"_spr,
                    "Click8.ogg"_spr,
                    "Click9.ogg"_spr,
                    "Click10.ogg"_spr,
                    "Click11.ogg"_spr
                };
                std::uniform_int_distribution<size_t> dist(0, kBuiltInClicks.size() - 1);
                path = resolveBuiltInPath(kBuiltInClicks[dist(g_rng)]);
            } else {
                static constexpr std::array<char const*, 7> kBuiltInReleases = {
                    "Release3.ogg"_spr,
                    "Release4.ogg"_spr,
                    "Release5.ogg"_spr,
                    "Release6.ogg"_spr,
                    "Release7.ogg"_spr,
                    "Release8.ogg"_spr,
                    "Release9.ogg"_spr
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
        std::string selected = getSelectedPack();
        if (selected == "Default") {
            return "Active: Default / Clickpack1 (9 click, 7 rel)";
        }
        auto it = g_customPacks.find(selected);
        if (it != g_customPacks.end()) {
            return fmt::format("Active: {} ({} click, {} rel)", selected, it->second.clicks.size(), it->second.releases.size());
        }
        return "Active: Default / Clickpack1 (9 click, 7 rel)";
    }
}
