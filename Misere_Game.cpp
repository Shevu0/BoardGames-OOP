#include "Misere_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ============================ MisereBoard ============================

// 3 rows, 3 columns, every cell starts as BLANK
MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    // reject: outside the board, or cell already taken
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;                       // count moves to know when the board is full
    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Checks 3 rows, 3 columns and 2 diagonals for symbol s
bool MisereBoard::has_line(char s) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true; // row i
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true; // column i
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;     // main diagonal
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;     // other diagonal
    return false;
}

// Nobody wins by making a line in Misere
bool MisereBoard::is_win(const bgf::Player<char>&) const { return false; }

// The player who just moved LOSES if they completed a line.
// GameEngine then sets status = LOSE and announces the OPPONENT as winner.
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);   // copy of the whole board
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
    return moves;   // this alone makes RandomPlayer work for this game
}

// ========================= MisereMinimaxPlayer =========================

MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char MisereMinimaxPlayer::other() const { return symbol == 'X' ? 'O' : 'X'; }

// Score of a position for ME: positive = good, negative = bad, 0 = draw
int MisereMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, bool myTurn) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", other(), bgf::PlayerType::HUMAN);

    if (b.is_lose(me))  return depth - 10;  // I made a line -> bad, but losing later is less bad
    if (b.is_lose(opp)) return 10 - depth;  // opponent made a line -> good, sooner is better
    if (b.get_n_moves() == 9) return 0;     // full board -> draw

    char s = myTurn ? symbol : other();
    int best = myTurn ? -1000 : 1000;       // I maximize, the opponent minimizes
    for (const auto& m : b.get_valid_moves(s)) {
        b.update_board(m);                              // try
        int score = minimax(b, depth + 1, !myTurn);     // look deeper, other player's turn
        b.undo_move(m);                                 // take back
        best = myTurn ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;

    auto sim = real->clone();   // never test moves on the real board
    int best = -1000;
    std::optional<bgf::Move<char>> bestMove;

    for (const auto& m : sim->get_valid_moves(symbol)) {
        sim->update_board(m);
        int score = minimax(*sim, 1, false);   // after my move it's the opponent's turn
        sim->undo_move(m);
        if (score > best) { best = score; bestMove = m; }
    }
    return bestMove;
}

// =========================== MisereConsoleUI ===========================

MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    display_message("Misere Tic-Tac-Toe: whoever makes 3 in a row LOSES!");

    // asks for name + type, then creates the right kind of player
    auto make = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI)     return std::make_shared<MisereMinimaxPlayer>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };
    return { make("Player X", 'X'), make("Player O", 'O') };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";
    // keep asking until we get two numbers in range
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());   // engine checks if the cell is free
}
