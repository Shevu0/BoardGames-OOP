#include "Diamond_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ============================ DiamondBoard ============================

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, BLANK) {
    // A cell is inside the diamond if its distance from the center (2,2) is <= 2.
    // Everything else becomes a WALL so update_board() will refuse it.
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j)
            if (std::abs(i - 2) + std::abs(j - 2) > 2) board[i][j] = WALL;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    // only an empty cell inside the diamond is allowed (WALL is not BLANK)
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == WALL) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Walks over the board in direction (dr, dc) and returns the longest
// streak of symbol s found in that direction.
int DiamondBoard::longest_run(char s, int dr, int dc) const {
    int best = 0;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            int count = 0, r = i, c = j;
            while (in_bounds(r, c) && board[r][c] == s) {  // count forward from (i,j)
                ++count;
                r += dr;
                c += dc;
            }
            best = std::max(best, count);
        }
    }
    return best;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    // the 4 directions: horizontal, vertical, diagonal \, diagonal /
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    int run[4];
    for (int d = 0; d < 4; ++d) run[d] = longest_run(s, dr[d], dc[d]);

    // need a line of 4 in direction a and a line of 3 in a DIFFERENT direction b.
    // Two lines in different directions can cross in at most one cell,
    // so the "may share one cell" rule is satisfied automatically.
    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b)
            if (a != b && run[a] >= 4 && run[b] >= 3) return true;
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 13 && !is_win(player);   // the diamond has 13 cells
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
    return moves;
}

// ========================= DiamondMinimaxPlayer =========================

DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char DiamondMinimaxPlayer::other() const { return symbol == 'X' ? 'O' : 'X'; }

// When we stop searching (depth limit) we still need a rough score.
// A line of 4 is only possible in the middle row or middle column,
// so owning cells there is good: +1 for each of mine, -1 for each of the opponent's.
int DiamondMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    int score = 0;
    for (int k = 0; k < 5; ++k) {
        char row = b.get_cell(2, k), col = b.get_cell(k, 2);
        if (row == symbol) ++score; else if (row == other()) --score;
        if (col == symbol) ++score; else if (col == other()) --score;
    }
    return score;
}

// alpha = best score I am already sure of, beta = best score the opponent is sure of.
// When alpha >= beta the rest of the branch can't change the result -> skip it (pruning).
int DiamondMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, bool myTurn,
                                  int alpha, int beta) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", other(), bgf::PlayerType::HUMAN);

    if (b.is_win(me))  return 100 - depth;    // win sooner = better
    if (b.is_win(opp)) return depth - 100;    // lose later = less bad
    if (b.get_valid_moves(symbol).empty()) return 0;     // board full -> draw
    if (depth == MAX_DEPTH) return evaluate(b);          // too deep -> estimate

    char s = myTurn ? symbol : other();
    int best = myTurn ? -1000 : 1000;
    for (const auto& m : b.get_valid_moves(s)) {
        b.update_board(m);
        int score = minimax(b, depth + 1, !myTurn, alpha, beta);
        b.undo_move(m);

        if (myTurn) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else        { best = std::min(best, score); beta  = std::min(beta,  best); }
        if (alpha >= beta) break;   // pruning
    }
    return best;
}

std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;

    auto sim = real->clone();   // test moves on a copy only
    int best = -1000;
    std::optional<bgf::Move<char>> bestMove;

    for (const auto& m : sim->get_valid_moves(symbol)) {
        sim->update_board(m);
        int score = minimax(*sim, 1, false, -1000, 1000);
        sim->undo_move(m);
        if (score > best) { best = score; bestMove = m; }
    }
    return bestMove;
}

// =========================== DiamondConsoleUI ===========================

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    display_message("Diamond Tic-Tac-Toe: make a line of 3 AND a line of 4 in different directions.");
    display_message("Cells marked # are outside the diamond and cannot be used.");

    auto make = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI)     return std::make_shared<DiamondMinimaxPlayer>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };
    return { make("Player X", 'X'), make("Player O", 'O') };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }
    // if the cell is '#' or taken, the engine says "Invalid move" and asks again
    return bgf::Move<char>(x, y, player.get_symbol());
}
