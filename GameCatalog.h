#pragma once

// =====================================================================
// GameCatalog: the list of all games shown in the GUI menu.
// Each entry knows its name, rules, player labels and how to create a
// GameSession for the chosen players.
// =====================================================================

#include "GameSession.h"

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct GameInfo {
    std::string title;
    std::string tagline;                       // one line for the menu card
    std::string rules;                         // shown before and during the game
    std::array<std::string, 2> player_labels;  // e.g. "Player X", "Player O"
    InputKind input = InputKind::Cell;
    std::function<std::unique_ptr<GameSession>(const std::array<PlayerConfig, 2>&)> create;
};

const std::vector<GameInfo>& game_catalog();
