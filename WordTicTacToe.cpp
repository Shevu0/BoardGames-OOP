#include "WordTicTacToe.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

namespace wordttt {

static char to_upper_ascii(char ch) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
}

WordBoard::WordBoard(const std::string& dict_path)
    : bgf::Board<char>(3, 3, ' ') {
    load_dictionary(dict_path);
}

void WordBoard::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    std::string word;
    while (file >> word) {
        std::string cleaned;
        for (char ch : word) {
            if (std::isalpha(static_cast<unsigned char>(ch))) {
                cleaned.push_back(to_upper_ascii(ch));
            }
        }
        if (cleaned.size() == 3) {
            dictionary.insert(cleaned);
        }
    }
}

bool WordBoard::is_valid_word(const std::string& w) const {
    if (w.size() != 3) return false;
    if (dictionary.find(w) != dictionary.end()) return true;

    std::string rev(w.rbegin(), w.rend());
    return dictionary.find(rev) != dictionary.end();
}

bool WordBoard::has_any_winning_line() const {
    // Rows
    for (int r = 0; r < 3; ++r) {
        if (board[r][0] != blank_char && board[r][1] != blank_char && board[r][2] != blank_char) {
            std::string line = { board[r][0], board[r][1], board[r][2] };
            if (is_valid_word(line)) return true;
        }
    }

    // Columns
    for (int c = 0; c < 3; ++c) {
        if (board[0][c] != blank_char && board[1][c] != blank_char && board[2][c] != blank_char) {
            std::string line = { board[0][c], board[1][c], board[2][c] };
            if (is_valid_word(line)) return true;
        }
    }

    // Main diagonal
    if (board[0][0] != blank_char && board[1][1] != blank_char && board[2][2] != blank_char) {
        std::string d1 = { board[0][0], board[1][1], board[2][2] };
        if (is_valid_word(d1)) return true;
    }

    // Anti-diagonal
    if (board[0][2] != blank_char && board[1][1] != blank_char && board[2][0] != blank_char) {
        std::string d2 = { board[0][2], board[1][1], board[2][0] };
        if (is_valid_word(d2)) return true;
    }

    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = to_upper_ascii(move.get_symbol());

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != blank_char) return false;
    if (!std::isalpha(static_cast<unsigned char>(letter))) return false;

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& /*player*/) const {
    // In GameEngine::submit_move, is_win is checked right after the active player's move.
    return has_any_winning_line();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == rows * columns) && !is_win(player);
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == blank_char) return false;

    board[x][y] = blank_char;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char /*symbol*/) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == blank_char) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.emplace_back(r, c, ch);
                }
            }
        }
    }
    return moves;
}

WordUI::WordUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    auto make_p = [](const std::string& n, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
        if (t == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(n, 'A');
        }
        return std::make_shared<bgf::Player<char>>(n, ' ', t);
    };

    return { make_p(name1, type1), make_p(name2, type2) };
}

std::optional<bgf::Move<char>> WordUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1, c = -1;
    char ch = ' ';
    std::cout << player.get_name() << ", enter row, col (0..2) and a letter (A-Z): ";
    if (!(std::cin >> r >> c >> ch)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, ch);
}

} // namespace wordttt