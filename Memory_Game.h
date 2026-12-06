#pragma once

#include "XO_Game.h"
#include <vector>

// ============================================================
// Memory Tic-Tac-Toe
// Same rules as X-O, but every mark is hidden after it is placed.
// On the screen:  ' ' = empty cell,  '#' = taken cell (X or O).
// ============================================================

class MemoryBoard : public XOBoard {
public:
    std::vector<std::vector<char>> get_display_matrix() const override;
};
