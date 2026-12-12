#include "Game5x5.h"
#include <iostream>
#include <limits>

namespace game5x5 {

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, ' ') {}

int FiveByFiveBoard::count_three_in_a_row(char sym) const {
    int count = 0;

    // 1. Horizontal (rows 0..4, cols 0..2)
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == sym &&
                board[r][c + 1] == sym &&
                board[r][c + 2] == sym) {
                ++count;
            }
        }
    }

    // 2. Vertical (rows 0..2, cols 0..4)
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c] == sym &&
                board[r + 2][c] == sym) {
                ++count;
            }
        }
    }

    // 3. Main diagonal direction (down-right: +1, +1)
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c + 1] == sym &&
                board[r + 2][c + 2] == sym) {
                ++count;
            }
        }
    }

    // 4. Anti-diagonal direction (down-left: +1, -1)
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 2; c < columns; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c - 1] == sym &&
                board[r + 2][c - 2] == sym) {
                ++count;
            }
        }
    }

    return count;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    if (n_moves >= MAX_MOVES) return false;

    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != blank_char) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) == count_three_in_a_row(opp);
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == blank_char) return false;

    board[x][y] = blank_char;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) return moves;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_char) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

FiveByFiveUI::FiveByFiveUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1 (X)");

    std::string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2 (O)");

    auto make_p = [](const std::string& n, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
        if (t == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(n, sym);
        }
        return std::make_shared<bgf::Player<char>>(n, sym, t);
    };

    return { make_p(name1, 'X', type1), make_p(name2, 'O', type2) };
}

std::optional<bgf::Move<char>> FiveByFiveUI::get_human_move(const bgf::Player<char>& player) {
    int r = -1, c = -1;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (0..4): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}

} // namespace game5x5