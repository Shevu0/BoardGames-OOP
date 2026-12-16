#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// =====================================================================
// Infinity Tic-Tac-Toe
//
// Normal 3x3 X-O, but the board holds at most 6 marks (3 per player).
// From the 7th move on, every time a mark is placed the OLDEST mark on
// the board disappears. So there is never a draw: the game only ends
// when a player gets three in a row.
//
// On screen, the mark that will vanish after the next move is shown in
// lower case (x / o), so players can plan around it.
// =====================================================================

// ------------------------- The Board -------------------------
class InfinityBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';
    static const int MAX_MARKS = 6;

    // Squares that hold a mark, oldest first
    std::deque<std::pair<int, int>> history;

    // For each move made: the mark it removed (if any).
    // Lets undo_move() put a vanished mark back (needed by the AI).
    std::vector<std::optional<bgf::Move<char>>> vanished;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Same board, but the mark that vanishes next is shown in lower case
    std::vector<std::vector<char>> get_display_matrix() const override;
};

// ------------------------- Smart AI Player -------------------------
// Minimax like the Pyramid AI, but the game never ends by itself, so
// the search stops after SEARCH_DEPTH moves and scores that as 0.
// With at most 9 (usually 3) empty squares this is still fast.
class InfinityAIPlayer : public bgf::Player<char> {
private:
    static const int SEARCH_DEPTH = 7;

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    InfinityAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ------------------------- Console UI -------------------------
class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
