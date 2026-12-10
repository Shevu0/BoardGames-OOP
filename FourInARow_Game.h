#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ============================================================
// Four-in-a-row
// - 6 rows and 7 columns. Row 0 is the top, row 5 is the bottom.
// - Player 1 uses 'X' and Player 2 uses 'O'.
// - A player chooses a COLUMN only. The mark goes to the lowest
//   empty cell of that column.
// - The first player with 4 marks in a row wins
//   (horizontal, vertical or diagonal).
// - Board full with no winner = draw.
// ============================================================

// The board: stores the marks and the rules
class FourInARowBoard : public bgf::Board<char> {
private:
    int find_empty_row(int column) const;  // lowest empty row, or -1 if the column is full

    // Are there 4 equal marks starting at (x, y) and moving by (step_x, step_y)?
    bool has_four(int x, int y, int step_x, int step_y, char symbol) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// The smart computer player
class FourInARowAIPlayer : public bgf::Player<char> {
private:
    int max_depth;  // how many moves the AI looks ahead

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool my_turn) const;

public:
    FourInARowAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// The console screen: asks the users for their names and moves
class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(std::string label, char symbol);

public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
