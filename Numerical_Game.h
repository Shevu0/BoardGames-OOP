#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ============================================================
// Numerical Tic-Tac-Toe
// - 3x3 board. Each cell holds an int (0 means empty).
// - Player 1 places odd numbers  (1, 3, 5, 7, 9).
// - Player 2 places even numbers (2, 4, 6, 8).
// - Every number can be used only once in the whole game.
// - A player wins by completing a row, column or diagonal of
//   three numbers that add up to exactly 15.
// - Board full with no line of 15 = draw.
//
// Player symbols: Player 1 has symbol 1 (odd), Player 2 has symbol 2 (even).
// A Move's symbol is the NUMBER being placed on the board.
// ============================================================

class NumericalBoard : public bgf::Board<int> {
private:
    static const int EMPTY = 0;

    bool is_number_used(int number) const;
    bool is_line_15(int a, int b, int c) const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalAIPlayer : public bgf::Player<int> {
private:
    int max_depth;  // how many moves ahead the AI looks

    int minimax(bgf::Board<int>& sim_board, int depth, bool ai_turn) const;

public:
    NumericalAIPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
private:
    std::shared_ptr<bgf::Player<int>> create_player(const std::string& label, int symbol);
    std::vector<int> get_available_numbers(const bgf::Player<int>& player) const;

public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
};
