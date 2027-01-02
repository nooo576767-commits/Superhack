#pragma once

#include <Geode/Geode.hpp>
#include <string>

using namespace geode::prelude;

namespace Clickbot {
    void init();
    void reloadPacks();
    void onButton(bool down, bool isPlayer1);
    std::string getPackSummary();
}