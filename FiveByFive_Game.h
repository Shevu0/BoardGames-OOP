#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// =====================================================================
// 5 x 5 Tic-Tac-Toe
//
// Players take turns placing X or O in an empty square until only one
// square is left empty (24 moves, 12 each).
// Then we count every "three in a row" (horizontal, vertical and
// diagonal) for each player. Overlapping lines count too, so
// X X X X in a row counts as 2 sequences.
// The player with MORE sequences wins; equal counts = draw.
// =====================================================================

// ------------------------- The Board -------------------------
class FiveByFiveBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';
    static const int MAX_MOVES = 24;   // the game stops with 1 empty square

public:
    FiveByFiveBoard();

    // Number of three-in-a-row sequences the symbol has on the board
    int count_three_in_a_row(char symbol) const;
    // Lines of 3 that still have room: 2 of `symbol` + 1 empty square
    int count_open_twos(char symbol) const;
    bool is_finished() const { return n_moves >= MAX_MOVES; }

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ------------------------- Smart AI Player -------------------------
// The full game tree of a 5x5 board is far too big, so the AI looks only
// a few moves ahead (minimax with alpha-beta) and scores the board by:
//     10 * (my sequences - opponent's sequences)
//      + (my open twos - opponent's open twos)   <- lines about to form
class FiveByFiveAIPlayer : public bgf::Player<char> {
private:
    static const int SEARCH_DEPTH = 3;

    char opponent_symbol() const;
    int evaluate(const FiveByFiveBoard& board) const;
    int minimax(FiveByFiveBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FiveByFiveAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ------------------------- Console UI -------------------------
class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
