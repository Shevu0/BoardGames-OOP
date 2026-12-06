#include "Memory_Game.h"

// Returns what the players SEE. The real X and O stay in "board".
std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> hidden = board;  // copy of the real board

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (hidden[i][j] != ' ') {
                hidden[i][j] = '#';  // hide the mark
            }
        }
    }
    return hidden;
}
