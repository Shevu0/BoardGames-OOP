#pragma once

#include "BoardGame_Framework.h"
#include <string>
#include <unordered_set>
#include <vector>

namespace wordttt {

class WordBoard : public bgf::Board<char> {
private:
    char blank_char = ' ';
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);
    bool is_valid_word(const std::string& w) const;
    bool has_any_winning_line() const;

public:
    explicit WordBoard(const std::string& dict_path = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordUI : public bgf::ConsoleUI<char> {
public:
    WordUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

} // namespace wordttt