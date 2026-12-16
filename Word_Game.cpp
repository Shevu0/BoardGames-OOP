#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>

// =====================================================================
//                               WordBoard
// =====================================================================

// Load dic.txt the first time it is needed and keep it for the whole program.
// Each word is cleaned (letters only, upper case) and only 3-letter words are kept.
const std::unordered_set<std::string>& WordBoard::dictionary() {
    static std::unordered_set<std::string> words;
    static bool loaded = false;

    if (!loaded) {
        loaded = true;
        std::ifstream file("dic.txt");
        std::string word;
        while (file >> word) {
            std::string cleaned;
            for (char ch : word) {
                if (std::isalpha(static_cast<unsigned char>(ch))) {
                    cleaned += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
            }
            if (cleaned.size() == 3) {
                words.insert(cleaned);
            }
        }
    }
    return words;
}

bool WordBoard::dictionary_loaded() {
    return !dictionary().empty();
}

bool WordBoard::is_word(const std::string& w) {
    return dictionary().count(w) > 0;
}

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// Check the 8 lines of the board. Each line is: row1, col1, row2, col2, row3, col3
bool WordBoard::has_word() const {
    int lines[8][6] = {
        { 0, 0,  0, 1,  0, 2 },   // rows (left -> right)
        { 1, 0,  1, 1,  1, 2 },
        { 2, 0,  2, 1,  2, 2 },
        { 0, 0,  1, 0,  2, 0 },   // columns (top -> bottom)
        { 0, 1,  1, 1,  2, 1 },
        { 0, 2,  1, 2,  2, 2 },
        { 0, 0,  1, 1,  2, 2 },   // diagonal from top-left
        { 0, 2,  1, 1,  2, 0 }    // diagonal from top-right
    };

    for (int i = 0; i < 8; i++) {
        std::string w = {
            board[lines[i][0]][lines[i][1]],
            board[lines[i][2]][lines[i][3]],
            board[lines[i][4]][lines[i][5]]
        };
        if (w.find(BLANK) == std::string::npos && is_word(w)) {
            return true;
        }
    }
    return false;
}

// Place a letter (any case is accepted, stored as upper case) in an empty square.
bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;
    if (!std::isalpha(static_cast<unsigned char>(letter))) return false;

    board[x][y] = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    n_moves++;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

// The engine calls is_win right after a player's move, so if a word now
// exists, it was made by that player (the game would have ended earlier otherwise).
bool WordBoard::is_win(const bgf::Player<char>& /*player*/) const {
    return has_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == rows * columns && !has_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char /*symbol*/) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ch++) {
                    moves.push_back(bgf::Move<char>(i, j, ch));
                }
            }
        }
    }
    return moves;
}

// =====================================================================
//                              WordAIPlayer
// =====================================================================

WordAIPlayer::WordAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

// Can the player to move complete a word right now?
bool WordAIPlayer::has_winning_move(WordBoard& board) {
    for (const bgf::Move<char>& m : board.get_valid_moves(' ')) {
        board.update_board(m);
        bool wins = board.has_word();
        board.undo_move(m);
        if (wins) return true;
    }
    return false;
}

std::optional<bgf::Move<char>> WordAIPlayer::choose_move() {
    const WordBoard* real_board = dynamic_cast<const WordBoard*>(get_board_ptr());
    if (real_board == nullptr) return std::nullopt;

    WordBoard sim_board = *real_board;
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    // Shuffle so the AI does not always play the same letters
    static std::mt19937 rng{ std::random_device{}() };
    std::shuffle(moves.begin(), moves.end(), rng);

    // 1. Winning move?
    for (const bgf::Move<char>& m : moves) {
        sim_board.update_board(m);
        bool wins = sim_board.has_word();
        sim_board.undo_move(m);
        if (wins) return m;
    }

    // 2. Safe move: the opponent cannot win right after it
    for (const bgf::Move<char>& m : moves) {
        sim_board.update_board(m);
        bool opponent_can_win = has_winning_move(sim_board);
        sim_board.undo_move(m);
        if (!opponent_can_win) return m;
    }

    // 3. Every move loses against perfect play: just play one
    return moves[0];
}

// =====================================================================
//                          WordConsoleUI
// =====================================================================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Ask for both players' names and types, then create them.
std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    if (!WordBoard::dictionary_loaded()) {
        display_message("Warning: dic.txt was not found or is empty - no word can win!");
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    // The symbol only identifies the player; the letter is chosen on every move
    char symbols[2] = { '1', '2' };
    std::string labels[2] = { "Player 1", "Player 2" };

    for (int i = 0; i < 2; i++) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
        else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<WordAIPlayer>(name, symbols[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

// Ask for row, column (0-2) and a letter, e.g. "1 2 C".
std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;

    std::cout << "\n" << player.get_name()
        << ", enter row (0-2), column (0-2) and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter: row column letter (e.g. 1 2 C): ";
    }

    // The board rejects a full square or a non-letter; the engine then asks again.
    return bgf::Move<char>(x, y, letter);
}
