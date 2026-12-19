#pragma once

#include "BoardGame_Framework.h"
//#include <array>
//#include <memory>
//#include <optional>
//#include <string>
//#include <vector>

// ============================================================
// SUS Game
// - 3x3 board.
// - Player 1 always places 'S'. Player 2 always places 'U'.
// - A player gets 1 point for each S-U-S line he completes.
// - The game ends when the board is full. Most points wins.
// ============================================================

// The board: stores the letters, the scores and the rules
class SUSBoard : public bgf::Board<char> {
private:
    int s_score;  // points of the player who places 'S'
    int u_score;  // points of the player who places 'U'

    bool is_sus(char a, char b, char c) const;  // are these 3 letters S-U-S?
    int count_sus() const;                      // how many S-U-S lines are on the board?

public:
    SUSBoard();

    int get_score(char symbol) const;           // points of the player with this letter

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// The smart computer player
class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    int minimax(bgf::Board<char>& sim_board, bool my_turn) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// The console screen: asks the users for their names and moves
class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> create_player(std::string label, char symbol);

public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
