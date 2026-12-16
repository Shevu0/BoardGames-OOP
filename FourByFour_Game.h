#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// =====================================================================
// 4x4 Tic-Tac-Toe
// - The board is 4x4.
// - Each player starts with 4 tokens already on the board.
// - On your turn you MOVE one of your tokens one step
//   (up, down, left or right) into an EMPTY square.
// - First player to get 3 tokens in a row (row, column or diagonal) wins.
// =====================================================================

// ------------------------- The Board -------------------------
class FourByFourBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';

    // The game could go on forever (players moving back and forth),
    // so we call it a draw after this many moves.
    static const int MAX_MOVES = 100;

    // Helper: true if the three cells all hold symbol s
    bool three_same(char a, char b, char c, char s) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ------------------------- Smart AI Player -------------------------
// Uses minimax, but only looks a few moves ahead (MAX_DEPTH),
// because this game has no fixed end like normal X-O.
class FourByFourAIPlayer : public bgf::Player<char> {
private:
    static const int MAX_DEPTH = 4;

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    FourByFourAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ------------------------- Console UI -------------------------
class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
