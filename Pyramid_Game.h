#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// =====================================================================
// Pyramid Tic-Tac-Toe
//
// The pyramid is stored inside a 3 x 5 grid. '#' marks squares that
// are NOT part of the pyramid. (row, column) of the real squares:
//
//   row 0:   #   #  (0,2)  #   #          <- top: 1 square
//   row 1:   #  (1,1) (1,2) (1,3)  #      <- middle: 3 squares
//   row 2:  (2,0) (2,1) (2,2) (2,3) (2,4) <- base: 5 squares
//
// Players take turns placing X or O in an empty square.
// First player to get 3 in a line wins.
// =====================================================================

// ------------------------- The Board -------------------------
class PyramidBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';   // empty square you can play on
    static const char WALL = '#';    // square that is not part of the pyramid

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ------------------------- Smart AI Player -------------------------
// Normal minimax (the pyramid only has 9 squares, so it is fast).
class PyramidMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    PyramidMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ------------------------- Console UI -------------------------
class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
