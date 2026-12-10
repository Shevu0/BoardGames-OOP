#pragma once
// ======================================================================
//  Diamond Tic-Tac-Toe  (Game #6)
//  Board: 5x5 grid, but only the diamond-shaped cells are playable:
//
//              (0,2)
//        (1,1) (1,2) (1,3)
//  (2,0) (2,1) (2,2) (2,3) (2,4)
//        (3,1) (3,2) (3,3)
//              (4,2)
//
//  Win: at the same time have a line of 3 AND a line of 4 of your symbol,
//       in two DIFFERENT directions (they may share one cell).
//  Draw: all 13 cells filled and nobody won.
// ======================================================================
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char WALL  = '#';   // cells outside the diamond (never playable)

    int longest_run(char s, int dr, int dc) const;  // longest line of s in one direction

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI: minimax with alpha-beta pruning and a depth limit
class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 5;   // how many moves ahead the AI looks
    char other() const;
    int evaluate(const bgf::Board<char>& b) const;   // guess for unfinished boards
    int minimax(bgf::Board<char>& b, int depth, bool myTurn, int alpha, int beta) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
