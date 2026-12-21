// =====================================================================
// Windows GUI for all the games - same idea as XO-Windows.cpp:
// plain Windows API (WinMain + WindowProc), one BUTTON per square, and
// bgf::GameEngine with a nullptr UI (submit_move() and step_ai()).
//
//   Menu window -> one button per game
//   Game window -> mode buttons, status label, the board
// =====================================================================
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>

// Unchanged framework and game files
#include "BoardGame_Framework.h"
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

// =====================================================================
//                     What the window needs from a game
// =====================================================================

// Base class: the window works with any game through these functions.
class GuiGame {
public:
    virtual ~GuiGame() = default;

    virtual void start(bgf::PlayerType secondPlayer) = 0;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual std::string cellText(int r, int c) const = 0;
    virtual bool isWall(int r, int c) const = 0;      // square outside the board shape

    virtual bool humanTurn() const = 0;
    virtual bool click(int r, int c) = 0;             // true if a move was made
    virtual bool stepAI() = 0;

    virtual bool isOver() const = 0;
    virtual std::string result() const = 0;
    virtual std::string turnName() const = 0;
    virtual std::string info() const { return ""; }   // scores or a hint

    // Only for games where you pick a number / letter before clicking a square
    virtual std::string pickLabels() const { return ""; }   // one button per character
    virtual bool canPick(char) const { return false; }
    void pick(char p) { picked = p; }
    char getPicked() const { return picked; }

protected:
    char picked = 0;    // the chosen number / letter (0 = none)
};

// Connects a board class and its AI class to GuiGame using the framework's engine.
template <typename T, typename BoardT, typename AIPlayerT>
class EngineGame : public GuiGame {
protected:
    std::array<std::string, 2> names;
    std::array<T, 2> symbols;
    std::shared_ptr<BoardT> board;
    std::unique_ptr<bgf::GameEngine<T>> engine;

    T currentSymbol() const { return engine->get_current_player().get_symbol(); }

public:
    EngineGame(std::string name1, T symbol1, std::string name2, T symbol2)
        : names{ name1, name2 }, symbols{ symbol1, symbol2 } {
    }

    void start(bgf::PlayerType secondPlayer) override {
        picked = 0;
        board = std::make_shared<BoardT>();
        auto p1 = std::make_shared<bgf::Player<T>>(names[0], symbols[0], bgf::PlayerType::HUMAN);

        std::shared_ptr<bgf::Player<T>> p2;
        if (secondPlayer == bgf::PlayerType::AI)
            p2 = std::make_shared<AIPlayerT>("Smart AI", symbols[1]);
        else if (secondPlayer == bgf::PlayerType::RANDOM)
            p2 = std::make_shared<bgf::RandomPlayer<T>>("Random Computer", symbols[1]);
        else
            p2 = std::make_shared<bgf::Player<T>>(names[1], symbols[1], bgf::PlayerType::HUMAN);

        // Pass nullptr for UI because Windows handles the screen
        engine = std::make_unique<bgf::GameEngine<T>>(board, std::array{ p1, p2 }, nullptr);
    }

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }

    std::string cellText(int r, int c) const override {
        return std::string(1, static_cast<char>(board->get_display_matrix()[r][c]));
    }
    // Diamond and Pyramid mark the squares outside their shape with '#'
    bool isWall(int r, int c) const override { return board->get_cell(r, c) == '#'; }

    bool humanTurn() const override {
        return !isOver() && engine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }
    // Normal games: put the current player's symbol on the clicked square
    bool click(int r, int c) override {
        return engine->submit_move(bgf::Move<T>(r, c, currentSymbol()));
    }
    bool stepAI() override { return engine->step_ai(); }

    bool isOver() const override { return engine->get_status() != bgf::GameStatus::IN_PROGRESS; }
    std::string result() const override { return engine->get_status_message(); }
    std::string turnName() const override { return engine->get_current_player().get_name(); }
};

// Games with X and O where a click simply places the symbol
template <typename BoardT, typename AIPlayerT>
class SymbolGame : public EngineGame<char, BoardT, AIPlayerT> {
public:
    SymbolGame() : EngineGame<char, BoardT, AIPlayerT>("Player X", 'X', "Player O", 'O') {}
};

// =====================================================================
//                    Games that need something extra
// =====================================================================

// Pick a number first; 0 is an empty square
class NumericalGui : public EngineGame<int, NumericalBoard, NumericalAIPlayer> {
public:
    NumericalGui() : EngineGame("Player 1 (odd)", 1, "Player 2 (even)", 2) {}

    std::string cellText(int r, int c) const override {
        int n = board->get_cell(r, c);
        return n == 0 ? " " : std::to_string(n);
    }
    bool isWall(int, int) const override { return false; }

    std::string pickLabels() const override { return "123456789"; }
    bool canPick(char p) const override {
        int number = p - '0';
        for (const bgf::Move<int>& m : board->get_valid_moves(currentSymbol()))
            if (m.get_symbol() == number) return true;
        return false;
    }
    bool click(int r, int c) override {
        if (!canPick(picked)) return false;
        if (!engine->submit_move(bgf::Move<int>(r, c, picked - '0'))) return false;
        picked = 0;
        return true;
    }
    std::string info() const override {
        if (isOver()) return "";
        return picked ? "Now click a square" : "Pick one of your numbers below";
    }
};

// Pick a letter first
class WordGui : public EngineGame<char, WordBoard, WordAIPlayer> {
public:
    WordGui() : EngineGame("Player 1", '1', "Player 2", '2') {}

    std::string pickLabels() const override { return "ABCDEFGHIJKLMNOPQRSTUVWXYZ"; }
    bool canPick(char) const override { return true; }
    bool click(int r, int c) override {
        if (!picked || !engine->submit_move(bgf::Move<char>(r, c, picked))) return false;
        picked = 0;
        return true;
    }
    std::string info() const override {
        if (!WordBoard::dictionary_loaded()) return "Warning: dic.txt was not found!";
        if (isOver()) return "";
        return picked ? "Now click a square" : "Pick a letter below";
    }
};

// Marks are hidden until the game is over
class MemoryGui : public SymbolGame<MemoryBoard, XOMinimaxPlayer> {
public:
    std::string cellText(int r, int c) const override {
        if (isOver()) return std::string(1, board->get_cell(r, c));
        return board->get_cell(r, c) == ' ' ? " " : "?";
    }
};

class SUSGui : public EngineGame<char, SUSBoard, SUSMinimaxPlayer> {
public:
    SUSGui() : EngineGame("Player S", 'S', "Player U", 'U') {}

    std::string info() const override {
        return "Score   S: " + std::to_string(board->get_score('S')) +
               "   U: " + std::to_string(board->get_score('U'));
    }
};

class FiveByFiveGui : public SymbolGame<FiveByFiveBoard, FiveByFiveAIPlayer> {
public:
    std::string info() const override {
        return "Three-in-a-row   X: " + std::to_string(board->count_three_in_a_row('X')) +
               "   O: " + std::to_string(board->count_three_in_a_row('O'));
    }
};

// First click takes one of your tokens, second click moves it
class FourByFourGui : public SymbolGame<FourByFourBoard, FourByFourAIPlayer> {
private:
    int fromRow = -1, fromCol = -1;    // selected token (-1 = none)

public:
    void start(bgf::PlayerType secondPlayer) override {
        fromRow = fromCol = -1;
        SymbolGame::start(secondPlayer);
    }
    std::string cellText(int r, int c) const override {
        std::string text = SymbolGame::cellText(r, c);
        return (r == fromRow && c == fromCol) ? "[" + text + "]" : text;
    }
    bool click(int r, int c) override {
        if (board->get_cell(r, c) == currentSymbol()) {   // select (or change) the token
            fromRow = r;
            fromCol = c;
            return false;
        }
        if (fromRow < 0) return false;
        if (!engine->submit_move(bgf::Move<char>(r, c, currentSymbol(), fromRow, fromCol))) return false;
        fromRow = fromCol = -1;
        return true;
    }
    std::string info() const override {
        if (isOver()) return "";
        return fromRow < 0 ? "Click the token you want to move" : "Now click an empty square next to it";
    }
};

// =====================================================================
//                           The list of games
// =====================================================================

struct GameEntry {
    const char* title;
    const char* rules;
    std::unique_ptr<GuiGame> (*create)();
};

template <typename G>
std::unique_ptr<GuiGame> make() { return std::make_unique<G>(); }

const GameEntry GAMES[] = {
    { "Classic X-O (3x3)", "Three in a row wins.", make<SymbolGame<XOBoard, XOMinimaxPlayer>> },
    { "Numerical Tic-Tac-Toe", "A line of three numbers that adds up to 15 wins.", make<NumericalGui> },
    { "Memory Tic-Tac-Toe", "Three in a row wins, but the marks are hidden. Remember them!", make<MemoryGui> },
    { "SUS", "Each S-U-S line you complete is one point. Most points wins.", make<SUSGui> },
    { "Misere Tic-Tac-Toe", "The player who makes three in a row LOSES.", make<SymbolGame<MisereBoard, MisereMinimaxPlayer>> },
    { "Diamond Tic-Tac-Toe", "25-square diamond: make a line of 3 AND a line of 4 in different directions.", make<SymbolGame<DiamondBoard, DiamondMinimaxPlayer>> },
    { "Four-in-a-row", "Click a column to drop your piece. Four in a row wins.", make<SymbolGame<FourInARowBoard, FourInARowAIPlayer>> },
    { "4x4 Tic-Tac-Toe", "Move your tokens one step (not diagonally). Three in a row wins.", make<FourByFourGui> },
    { "Pyramid Tic-Tac-Toe", "Three in a row wins.", make<SymbolGame<PyramidBoard, PyramidMinimaxPlayer>> },
    { "5x5 Tic-Tac-Toe", "After 24 moves, the player with more three-in-a-rows wins.", make<FiveByFiveGui> },
    { "Word Tic-Tac-Toe", "Complete a valid 3-letter word to win.", make<WordGui> },
    { "Infinity Tic-Tac-Toe", "The oldest mark (small letter) vanishes after the next move.", make<SymbolGame<InfinityBoard, InfinityAIPlayer>> },
};
const int GAME_COUNT = sizeof(GAMES) / sizeof(GAMES[0]);

// =====================================================================
//                               Controls
// =====================================================================

// Control IDs
const int ID_VS_AI = 1, ID_TWO_PLAYERS = 2, ID_VS_RANDOM = 3, ID_MENU = 4;
const int ID_GAME = 50;     // menu buttons:   50, 51, ...
const int ID_CELL = 100;    // board squares: 100, 101, ...
const int ID_PICK = 200;    // number / letter buttons: 200, 201, ...

const int WINDOW_WIDTH = 560;
const int BOARD_TOP = 145;

// UI handles
HWND g_menuWindow;
std::vector<HWND> g_cells;
std::vector<HWND> g_picks;
HWND g_statusText;
HWND g_infoText;
HFONT g_textFont, g_titleFont, g_bigFont;

// Background color of every window - change the RGB values to change it
const COLORREF BACKGROUND_COLOR = RGB(225, 235, 245);   // light blue
HBRUSH g_backgroundBrush = CreateSolidBrush(BACKGROUND_COLOR);

// Paint labels (and the corners around buttons) with the background color
LRESULT PaintControlBackground(WPARAM wParam) {
    HDC dc = (HDC)wParam;
    SetBkColor(dc, BACKGROUND_COLOR);
    return (LRESULT)g_backgroundBrush;
}

int g_gameIndex = 0;
std::unique_ptr<GuiGame> g_game;

HWND AddControl(HWND parent, const char* type, const char* text, DWORD style,
    int x, int y, int w, int h, int id, HFONT font) {
    HWND control = CreateWindowA(type, text, WS_VISIBLE | WS_CHILD | style,
        x, y, w, h, parent, (HMENU)(INT_PTR)id, nullptr, nullptr);
    SendMessageA(control, WM_SETFONT, (WPARAM)font, TRUE);
    return control;
}

HFONT MakeFont(int height, int weight) {
    return CreateFontA(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
}

// Resize a window so that the area inside its border is width x height
void SetInsideSize(HWND hwnd, int width, int height) {
    RECT rect = { 0, 0, width, height };
    AdjustWindowRect(&rect, (DWORD)GetWindowLongA(hwnd, GWL_STYLE), FALSE);
    SetWindowPos(hwnd, nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
        SWP_NOMOVE | SWP_NOZORDER);
}

// Window style: normal window with minimize and maximize buttons (size not draggable)
const DWORD WINDOW_STYLE = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME;

// Remember the size of the content, then fit the window around it
void SetContentSize(HWND hwnd, int width, int height) {
    SetPropA(hwnd, "contentW", (HANDLE)(INT_PTR)width);
    SetPropA(hwnd, "contentH", (HANDLE)(INT_PTR)height);
    SetInsideSize(hwnd, width, height);
}

BOOL CALLBACK MoveChild(HWND child, LPARAM lParam) {
    POINT* delta = (POINT*)lParam;
    RECT rect;
    GetWindowRect(child, &rect);
    MapWindowPoints(nullptr, GetParent(child), (POINT*)&rect, 2);
    SetWindowPos(child, nullptr, rect.left + delta->x, rect.top + delta->y, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER);
    return TRUE;
}

// Keep the controls in the middle when the window is maximized or restored
void CenterContent(HWND hwnd) {
    int width = (int)(INT_PTR)GetPropA(hwnd, "contentW");
    int height = (int)(INT_PTR)GetPropA(hwnd, "contentH");
    if (width == 0 || height == 0) return;   // controls not created yet

    RECT client;
    GetClientRect(hwnd, &client);
    int newX = std::max(0, (int)(client.right - width) / 2);
    int newY = std::max(0, (int)(client.bottom - height) / 2);
    int oldX = (int)(INT_PTR)GetPropA(hwnd, "offsetX");
    int oldY = (int)(INT_PTR)GetPropA(hwnd, "offsetY");
    if (newX == oldX && newY == oldY) return;

    POINT delta = { newX - oldX, newY - oldY };
    EnumChildWindows(hwnd, MoveChild, (LPARAM)&delta);
    SetPropA(hwnd, "offsetX", (HANDLE)(INT_PTR)newX);
    SetPropA(hwnd, "offsetY", (HANDLE)(INT_PTR)newY);
    InvalidateRect(hwnd, nullptr, TRUE);
}

void RemoveContentProps(HWND hwnd) {
    RemovePropA(hwnd, "contentW");
    RemovePropA(hwnd, "contentH");
    RemovePropA(hwnd, "offsetX");
    RemovePropA(hwnd, "offsetY");
}

// =====================================================================
//                             Game window
// =====================================================================

// Update all the buttons and labels from the framework's board
void UpdateScreen(HWND hwnd) {
    bool isOver = g_game->isOver();

    for (int i = 0; i < (int)g_cells.size(); ++i) {
        SetWindowTextA(g_cells[i], g_game->cellText(i / g_game->cols(), i % g_game->cols()).c_str());
        EnableWindow(g_cells[i], !isOver);
    }

    std::string labels = g_game->pickLabels();
    for (int i = 0; i < (int)g_picks.size(); ++i) {
        EnableWindow(g_picks[i], g_game->humanTurn() && g_game->canPick(labels[i]));
        SendMessageA(g_picks[i], BM_SETCHECK, labels[i] == g_game->getPicked() ? BST_CHECKED : BST_UNCHECKED, 0);
    }

    SetWindowTextA(g_infoText, g_game->info().c_str());

    if (isOver) {
        std::string msg = g_game->result();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->turnName();
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

void StartGame(HWND hwnd, bgf::PlayerType secondPlayer) {
    g_game->start(secondPlayer);
    UpdateScreen(hwnd);
}

void CreateGameControls(HWND hwnd) {
    // Mode buttons
    AddControl(hwnd, "BUTTON", "New: Human vs AI", 0, 20, 15, 125, 35, ID_VS_AI, g_textFont);
    AddControl(hwnd, "BUTTON", "New: 2 Players", 0, 152, 15, 125, 35, ID_TWO_PLAYERS, g_textFont);
    AddControl(hwnd, "BUTTON", "New: vs Random", 0, 284, 15, 125, 35, ID_VS_RANDOM, g_textFont);
    AddControl(hwnd, "BUTTON", "Main Menu", 0, 416, 15, 125, 35, ID_MENU, g_textFont);

    // Labels: rules, whose turn, score / hint
    AddControl(hwnd, "STATIC", GAMES[g_gameIndex].rules, SS_CENTER,
        20, 60, WINDOW_WIDTH - 40, 22, 0, g_textFont);
    g_statusText = AddControl(hwnd, "STATIC", "", SS_CENTER,
        20, 84, WINDOW_WIDTH - 40, 28, 0, g_titleFont);
    g_infoText = AddControl(hwnd, "STATIC", "", SS_CENTER,
        20, 114, WINDOW_WIDTH - 40, 22, 0, g_textFont);

    // Board buttons, centered. Bigger boards get smaller squares.
    int rows = g_game->rows();
    int cols = g_game->cols();
    int size = std::min(100, 430 / std::max(rows, cols));
    int left = (WINDOW_WIDTH - (cols * (size + 5) - 5)) / 2;
    g_bigFont = MakeFont(size * 56 / 100, FW_BOLD);

    g_cells.clear();
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            HWND cell = AddControl(hwnd, "BUTTON", " ", 0,
                left + c * (size + 5), BOARD_TOP + r * (size + 5), size, size,
                ID_CELL + r * cols + c, g_bigFont);
            if (g_game->isWall(r, c)) ShowWindow(cell, SW_HIDE);
            g_cells.push_back(cell);
        }
    }
    int bottom = BOARD_TOP + rows * (size + 5) + 10;

    // Number / letter buttons (13 per row); BS_PUSHLIKE keeps the chosen one pressed
    std::string labels = g_game->pickLabels();
    int perRow = std::min(13, (int)labels.size());
    g_picks.clear();
    for (int i = 0; i < (int)labels.size(); ++i) {
        int pickLeft = (WINDOW_WIDTH - perRow * 40 + 4) / 2;
        g_picks.push_back(AddControl(hwnd, "BUTTON", std::string(1, labels[i]).c_str(),
            BS_CHECKBOX | BS_PUSHLIKE,
            pickLeft + (i % 13) * 40, bottom + (i / 13) * 40, 36, 36, ID_PICK + i, g_textFont));
    }
    bottom += ((int)labels.size() + 12) / 13 * 40;

    SetContentSize(hwnd, WINDOW_WIDTH, bottom + 10);
}

// Clicked a square: human move first, then the computer (if any) answers
void OnCellClicked(HWND hwnd, int row, int col) {
    if (!g_game->humanTurn()) return;

    bool moved = g_game->click(row, col);
    UpdateScreen(hwnd);
    if (!moved || g_game->isOver() || g_game->humanTurn()) return;

    // Draw the human's move now, because the AI may need a moment to think
    RedrawWindow(hwnd, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    g_game->stepAI();

    // Ignore clicks made while the AI was thinking
    MSG msg;
    while (PeekMessageA(&msg, nullptr, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE)) {}
    UpdateScreen(hwnd);
}

LRESULT CALLBACK GameWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_game = GAMES[g_gameIndex].create();
        g_game->start(bgf::PlayerType::AI);    // Human vs AI by default
        CreateGameControls(hwnd);
        UpdateScreen(hwnd);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == ID_VS_AI) StartGame(hwnd, bgf::PlayerType::AI);
        if (id == ID_TWO_PLAYERS) StartGame(hwnd, bgf::PlayerType::HUMAN);
        if (id == ID_VS_RANDOM) StartGame(hwnd, bgf::PlayerType::RANDOM);
        if (id == ID_MENU) DestroyWindow(hwnd);

        if (id >= ID_CELL && id < ID_CELL + (int)g_cells.size()) {
            int cell = id - ID_CELL;
            OnCellClicked(hwnd, cell / g_game->cols(), cell % g_game->cols());
        }
        if (id >= ID_PICK && id < ID_PICK + (int)g_picks.size()) {
            g_game->pick(g_game->pickLabels()[id - ID_PICK]);
            UpdateScreen(hwnd);
        }
        return 0;
    }

    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN) return PaintControlBackground(wParam);

    if (msg == WM_SIZE) {
        CenterContent(hwnd);
        return 0;
    }

    if (msg == WM_DESTROY) {
        // Closing a game goes back to the menu
        RemoveContentProps(hwnd);
        g_cells.clear();
        g_picks.clear();
        DeleteObject(g_bigFont);
        ShowWindow(g_menuWindow, SW_SHOW);
        SetForegroundWindow(g_menuWindow);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// =====================================================================
//                             Menu window
// =====================================================================

// Show a .bmp picture (nothing is shown if the file is missing)
void AddPicture(HWND hwnd, const char* file, int x, int y) {
    HANDLE picture = LoadImageA(nullptr, file, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    HWND label = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_BITMAP,
        x, y, 0, 0, hwnd, nullptr, nullptr, nullptr);
    SendMessageA(label, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)picture);
}

LRESULT CALLBACK MenuWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_textFont = MakeFont(17, FW_NORMAL);
        g_titleFont = MakeFont(26, FW_BOLD);

        // Header: university logo, titles, faculty logo
        AddPicture(hwnd, "assets\\cairo_university.bmp", 20, 15);
        AddPicture(hwnd, "assets\\fcai.bmp", WINDOW_WIDTH - 142, 15);
        AddControl(hwnd, "STATIC", "FCAI Board Games", SS_CENTER, 110, 25, 300, 32, 0, g_titleFont);
        AddControl(hwnd, "STATIC", "CS213 Object Oriented Programming", SS_CENTER, 110, 62, 300, 22, 0, g_textFont);
        AddControl(hwnd, "STATIC", "Dr. Mohamed El Ramly", SS_CENTER, 110, 86, 300, 22, 0, g_textFont);

        // One button per game, 3 in each row
        for (int i = 0; i < GAME_COUNT; ++i) {
            AddControl(hwnd, "BUTTON", GAMES[i].title, 0,
                20 + (i % 3) * 175, 145 + (i / 3) * 60, 170, 50, ID_GAME + i, g_textFont);
        }
        SetContentSize(hwnd, WINDOW_WIDTH, 145 + (GAME_COUNT + 2) / 3 * 60 + 10);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        if (id >= ID_GAME && id < ID_GAME + GAME_COUNT) {
            g_gameIndex = id - ID_GAME;
            RECT place;
            GetWindowRect(hwnd, &place);

            HWND game = CreateWindowA("GameWindow", GAMES[g_gameIndex].title,
                WINDOW_STYLE, place.left, place.top, 100, 100,
                nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
            // If the menu is maximized, open the game maximized too
            ShowWindow(game, IsZoomed(hwnd) ? SW_MAXIMIZE : SW_SHOW);
            ShowWindow(hwnd, SW_HIDE);
        }
        return 0;
    }

    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN) return PaintControlBackground(wParam);

    if (msg == WM_SIZE) {
        CenterContent(hwnd);
        return 0;
    }

    if (msg == WM_DESTROY) {
        RemoveContentProps(hwnd);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// =====================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = g_backgroundBrush;

    wc.lpfnWndProc = MenuWindowProc;
    wc.lpszClassName = "MenuWindow";
    RegisterClassA(&wc);

    wc.lpfnWndProc = GameWindowProc;
    wc.lpszClassName = "GameWindow";
    RegisterClassA(&wc);

    g_menuWindow = CreateWindowA("MenuWindow", "FCAI Board Games",
        WINDOW_STYLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 100, 100,
        nullptr, nullptr, hInstance, nullptr);
    ShowWindow(g_menuWindow, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
