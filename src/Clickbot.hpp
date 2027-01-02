#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace Clickbot {
    void init();
    void reloadPacks();
    void onButton(bool down, bool isPlayer1);
    std::vector<std::string> getAvailablePacks();
    std::string getSelectedPack();
    void selectPack(std::string const& packName);
    std::string getPackSummary();
}
