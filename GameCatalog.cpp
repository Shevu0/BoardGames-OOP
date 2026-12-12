#include "GameCatalog.h"

#include "XO_Game.h"
#include "Numerical_Game.h"
#include "Memory_Game.h"
#include "SUS_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourInARow_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Infinity_Game.h"

namespace {

using CharSession = EngineSession<char>;
using CharPlayers = std::array<std::shared_ptr<bgf::Player<char>>, 2>;
using Configs = std::array<PlayerConfig, 2>;

// Most games: player 1 is X, player 2 is O, a click places your symbol.
template <typename BoardT, typename AIPlayer>
std::unique_ptr<GameSession> simple_xo_game(const Configs& cfg, CharSession::Hooks hooks = {}) {
    auto board = std::make_shared<BoardT>();
    CharPlayers players = {
        make_player<char, AIPlayer>(cfg[0], 'X'),
        make_player<char, AIPlayer>(cfg[1], 'O')
    };
    return std::make_unique<CharSession>(board, players, std::move(hooks));
}

std::vector<GameInfo> build_catalog() {
    std::vector<GameInfo> games;

    // 1. Classic X-O
    games.push_back({
        "Classic X-O",
        "The classic 3x3 game.",
        "Take turns placing X and O on a 3x3 board.\n"
        "The first player to get three in a row (horizontally, vertically or diagonally) wins.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) { return simple_xo_game<XOBoard, XOMinimaxPlayer>(cfg); }
    });

    // 2. Numerical Tic-Tac-Toe
    games.push_back({
        "Numerical Tic-Tac-Toe",
        "Odd vs. even numbers - make 15.",
        "Player 1 uses the odd numbers (1, 3, 5, 7, 9), Player 2 the even numbers (2, 4, 6, 8).\n"
        "Each number can be used only once. Pick a number, then click a square.\n"
        "The first player to complete a line (row, column or diagonal) that adds up to 15 wins.",
        { "Player 1 (odd)", "Player 2 (even)" },
        InputKind::Cell,
        [](const Configs& cfg) -> std::unique_ptr<GameSession> {
            auto board = std::make_shared<NumericalBoard>();
            std::array<std::shared_ptr<bgf::Player<int>>, 2> players = {
                make_player<int, NumericalAIPlayer>(cfg[0], 1),
                make_player<int, NumericalAIPlayer>(cfg[1], 2)
            };

            EngineSession<int>::Hooks hooks;
            // The numbers this player can still use: right parity and not on the board yet
            hooks.choices = [](const bgf::Board<int>& b, const bgf::Player<int>& p) {
                std::vector<Choice> list;
                for (int n = 1; n <= 9; n++) {
                    if (n % 2 != p.get_symbol() % 2) continue;
                    bool used = false;
                    for (int i = 0; i < b.get_rows(); i++)
                        for (int j = 0; j < b.get_columns(); j++)
                            if (b.get_cell(i, j) == n) used = true;
                    if (!used) list.push_back({ std::to_string(n), n });
                }
                return list;
            };
            hooks.make_move = [](int r, int c, int choice, std::optional<Square>, const bgf::Player<int>&) {
                return bgf::Move<int>(r, c, choice);
            };
            return std::make_unique<EngineSession<int>>(board, players, hooks);
        }
    });

    // 3. Memory Tic-Tac-Toe
    games.push_back({
        "Memory Tic-Tac-Toe",
        "X-O where the marks are hidden.",
        "Normal X-O rules, but every mark is hidden as soon as it is placed (shown as ?).\n"
        "Remember where you and your opponent played! Three in a row wins.\n"
        "The real board is revealed when the game ends.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) {
            CharSession::Hooks hooks;
            hooks.hidden_marks = true;
            return simple_xo_game<MemoryBoard, XOMinimaxPlayer>(cfg, hooks);
        }
    });

    // 4. SUS
    games.push_back({
        "SUS",
        "Spell S-U-S to score points.",
        "Player 1 always places S, Player 2 always places U.\n"
        "You get one point for every S-U-S line (row, column or diagonal) you complete.\n"
        "When the board is full, the player with the most points wins.",
        { "Player S", "Player U" },
        InputKind::Cell,
        [](const Configs& cfg) -> std::unique_ptr<GameSession> {
            auto board = std::make_shared<SUSBoard>();
            CharPlayers players = {
                make_player<char, SUSMinimaxPlayer>(cfg[0], 'S'),
                make_player<char, SUSMinimaxPlayer>(cfg[1], 'U')
            };
            CharSession::Hooks hooks;
            hooks.extra_info = [](const bgf::Board<char>& b) {
                const SUSBoard& sus = static_cast<const SUSBoard&>(b);
                return "Score  -  S: " + std::to_string(sus.get_score('S')) +
                       "    U: " + std::to_string(sus.get_score('U'));
            };
            return std::make_unique<CharSession>(board, players, hooks);
        }
    });

    // 5. Misere
    games.push_back({
        "Misere Tic-Tac-Toe",
        "Three in a row LOSES.",
        "Normal X-O board, but the goal is reversed:\n"
        "the player who makes three in a row LOSES. A full board with no line is a draw.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) { return simple_xo_game<MisereBoard, MisereMinimaxPlayer>(cfg); }
    });

    // 6. Diamond
    games.push_back({
        "Diamond Tic-Tac-Toe",
        "A diamond-shaped board.",
        "The board is shaped like a diamond (dark squares are not part of it).\n"
        "To win, make a line of 3 AND a line of 4 at the same time, in different directions.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) { return simple_xo_game<DiamondBoard, DiamondMinimaxPlayer>(cfg); }
    });

    // 7. Four-in-a-row
    games.push_back({
        "Four-in-a-row",
        "Drop pieces into a 6x7 grid.",
        "Click a column to drop your piece; it falls to the lowest free square.\n"
        "The first player to connect four in a row (horizontally, vertically or diagonally) wins.",
        { "Player X", "Player O" },
        InputKind::Column,
        [](const Configs& cfg) {
            CharSession::Hooks hooks;
            // The board finds the real row by itself, so the row is 0
            hooks.make_move = [](int, int c, int, std::optional<Square>, const bgf::Player<char>& p) {
                return bgf::Move<char>(0, c, p.get_symbol());
            };
            return simple_xo_game<FourInARowBoard, FourInARowAIPlayer>(cfg, hooks);
        }
    });

    // 8. 4x4 moving tokens
    games.push_back({
        "4x4 Tic-Tac-Toe",
        "Move your tokens to line up three.",
        "Each player starts with 4 tokens on the edges of a 4x4 board.\n"
        "On your turn, click one of your tokens, then click an empty square next to it "
        "(up, down, left or right - no diagonals or jumps).\n"
        "The first player to line up three tokens wins.",
        { "Player X", "Player O" },
        InputKind::MovePiece,
        [](const Configs& cfg) {
            CharSession::Hooks hooks;
            hooks.make_move = [](int r, int c, int, std::optional<Square> from, const bgf::Player<char>& p) {
                Square f = from.value_or(Square{ -1, -1 });
                return bgf::Move<char>(r, c, p.get_symbol(), f.first, f.second);
            };
            return simple_xo_game<FourByFourBoard, FourByFourAIPlayer>(cfg, hooks);
        }
    });

    // 9. Pyramid
    games.push_back({
        "Pyramid Tic-Tac-Toe",
        "A pyramid of 9 squares.",
        "The board is a pyramid: 1 square on top, 3 in the middle, 5 at the base.\n"
        "The first player to get three in a row (horizontally, vertically or diagonally) wins.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) { return simple_xo_game<PyramidBoard, PyramidMinimaxPlayer>(cfg); }
    });

    // 10. 5x5
    games.push_back({
        "5x5 Tic-Tac-Toe",
        "Most three-in-a-rows wins.",
        "Take turns on a 5x5 board until only one square is left (24 moves, 12 each).\n"
        "Then every three-in-a-row is counted (overlapping lines count too).\n"
        "The player with more three-in-a-rows wins.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) {
            CharSession::Hooks hooks;
            hooks.extra_info = [](const bgf::Board<char>& b) {
                const FiveByFiveBoard& fb = static_cast<const FiveByFiveBoard&>(b);
                return "Three-in-a-rows  -  X: " + std::to_string(fb.count_three_in_a_row('X')) +
                       "    O: " + std::to_string(fb.count_three_in_a_row('O')) +
                       "      (moves: " + std::to_string(b.get_n_moves()) + " / 24)";
            };
            return simple_xo_game<FiveByFiveBoard, FiveByFiveAIPlayer>(cfg, hooks);
        }
    });

    // 11. Word
    games.push_back({
        "Word Tic-Tac-Toe",
        "Spell a 3-letter word.",
        "Pick any letter, then click a square. Letters on the board can be used by both players.\n"
        "The first player to complete a valid 3-letter word (read left to right, top to bottom, "
        "or down a diagonal) wins. A full board with no word is a draw.",
        { "Player 1", "Player 2" },
        InputKind::Cell,
        [](const Configs& cfg) -> std::unique_ptr<GameSession> {
            auto board = std::make_shared<WordBoard>();
            // The symbol only identifies the player; the letter is chosen on every move
            CharPlayers players = {
                make_player<char, WordAIPlayer>(cfg[0], '1'),
                make_player<char, WordAIPlayer>(cfg[1], '2')
            };
            CharSession::Hooks hooks;
            hooks.choices = [](const bgf::Board<char>&, const bgf::Player<char>&) {
                std::vector<Choice> letters;
                for (char ch = 'A'; ch <= 'Z'; ch++) letters.push_back({ std::string(1, ch), ch });
                return letters;
            };
            hooks.make_move = [](int r, int c, int choice, std::optional<Square>, const bgf::Player<char>&) {
                return bgf::Move<char>(r, c, static_cast<char>(choice));
            };
            hooks.extra_info = [](const bgf::Board<char>&) {
                return WordBoard::dictionary_loaded()
                    ? std::string()
                    : std::string("Warning: dic.txt was not found - no word can win!");
            };
            return std::make_unique<CharSession>(board, players, hooks);
        }
    });

    // 12. Infinity
    games.push_back({
        "Infinity Tic-Tac-Toe",
        "Old marks vanish - no draws.",
        "Normal X-O, but at most 6 marks stay on the board.\n"
        "From the 7th move on, the oldest mark disappears after every move "
        "(the faded mark is the next one to go). The first player to get three in a row wins.",
        { "Player X", "Player O" },
        InputKind::Cell,
        [](const Configs& cfg) { return simple_xo_game<InfinityBoard, InfinityAIPlayer>(cfg); }
    });

    return games;
}

} // namespace

const std::vector<GameInfo>& game_catalog() {
    static const std::vector<GameInfo> games = build_catalog();
    return games;
}
