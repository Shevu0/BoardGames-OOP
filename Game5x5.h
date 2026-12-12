#pragma once

#include "BoardGame_Framework.h"
#include <string>
#include <vector>

namespace game5x5 {

class FiveByFiveBoard : public bgf::Board<char> {
private:
    char blank_char = ' ';
    static constexpr int MAX_MOVES = 24;

    int count_three_in_a_row(char sym) const;

public:
    FiveByFiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FiveByFiveUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

} // namespace game5x5