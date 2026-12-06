# Task 1: Game Framework Design

**CS213: Object Oriented Programming, Assignment 3 (Part 1)**

This section covers:

1. The UML class diagram of the framework (`BoardGame_Framework.h`, `namespace bgf`).
2. The UML class diagram of the X-O game and how it extends the framework.
3. Sequence diagrams for the two ways the same game runs: the console version (`main.cpp`) and the Windows GUI version (`XO-Windows.cpp`).
4. Why the framework is designed this way.

> **Notation used in the diagrams**
>
> | Arrow | Meaning in this design |
> |---|---|
> | `A <\|-- B` (solid line, hollow triangle) | B inherits from A. Where the label says `T = char`, B inherits from the template instance `A<char>`. |
> | `A <\|.. B` (dashed line, hollow triangle) | B implements the pure interface A. |
> | `A o-- B` (hollow diamond) | A holds B through a `std::shared_ptr` (shared ownership, aggregation). |
> | `A *-- B` (filled diamond) | A owns B exclusively through a `std::unique_ptr` (composition). |
> | `A --> B` (solid arrow) | A keeps a pointer or reference to B without owning it (association). |
> | `A ..> B` (dashed arrow) | A uses or creates B but does not store it (dependency). |
> | `*` after a method | Pure virtual (abstract) method. |
> | `$` after a member | Static member. |
> | `#` / `+` / `-` | protected / public / private. |

---

## 1. Framework class diagram (`namespace bgf`)

```mermaid
classDiagram
direction TB

class PlayerType {
  <<enumeration>>
  HUMAN
  RANDOM
  AI
}

class GameStatus {
  <<enumeration>>
  IN_PROGRESS
  WIN
  LOSE
  DRAW
}

class Move~T~ {
  #int x
  #int y
  #T symbol
  #optional~pair~int,int~~ origin
  +Move(int x, int y, T symbol)
  +Move(int x, int y, T symbol, int from_x, int from_y)
  +Move(int x, int y, T symbol, optional origin)
  +get_x() int
  +get_y() int
  +get_symbol() T
  +get_origin() optional~pair~int,int~~
  +get_from_x() optional~int~
  +get_from_y() optional~int~
  +has_origin() bool
}

class Board~T~ {
  <<abstract>>
  #int rows
  #int columns
  #vector~vector~T~~ board
  #int n_moves
  +Board(int rows, int columns, T blank)
  +update_board(Move~T~ move)* bool
  +is_win(Player~T~ player)* bool
  +is_draw(Player~T~ player)* bool
  +is_lose(Player~T~ player) bool
  +game_is_over(Player~T~ player) bool
  +undo_move(Move~T~ move) bool
  +clone() unique_ptr~Board~T~~
  +get_valid_moves(T symbol) vector~Move~T~~
  +get_display_matrix() vector~vector~T~~
  +get_board_matrix() vector~vector~T~~
  +get_rows() int
  +get_columns() int
  +get_n_moves() int
  +get_cell(int x, int y) T
  +in_bounds(int x, int y) bool
}

class Player~T~ {
  #string name
  #T symbol
  #PlayerType type
  #const Board~T~ ptr boardPtr
  +Player(string name, T symbol, PlayerType type)
  +get_name() string
  +get_symbol() T
  +get_type() PlayerType
  +set_board_ptr(const Board~T~ ptr b) void
  +get_board_ptr() const Board~T~ ptr
  +choose_move() optional~Move~T~~
}

class RandomPlayer~T~ {
  -mt19937 rng
  +RandomPlayer(string name, T symbol)
  +choose_move() optional~Move~T~~
}

class UI~T~ {
  <<interface>>
  +display_message(string message)* void
  +display_board_matrix(vector~vector~T~~ matrix)* void
  +setup_players()* array~shared_ptr~Player~T~~,2~
  +get_human_move(Player~T~ player)* optional~Move~T~~
}

class ConsoleUI~T~ {
  <<abstract>>
  #int cell_width
  +ConsoleUI(int width)
  #prompt_player_name(string label) string
  #prompt_player_type(string label) PlayerType
  +display_message(string message) void
  +display_board_matrix(vector~vector~T~~ matrix) void
}

class GameEngine~T~ {
  <<final>>
  -shared_ptr~Board~T~~ boardPtr
  -array~shared_ptr~Player~T~~,2~ players
  -shared_ptr~UI~T~~ ui
  -int current_turn
  -GameStatus status
  -string status_message
  +GameEngine(shared_ptr~Board~T~~ b, array p, shared_ptr~UI~T~~ u)
  +get_board() Board~T~
  +get_current_player() Player~T~
  +get_status() GameStatus
  +get_status_message() string
  +submit_move(Move~T~ move) bool
  +step_ai() bool
  +run() void
}

Player <|-- RandomPlayer
UI <|.. ConsoleUI

GameEngine "1" o-- "1" Board : boardPtr
GameEngine "1" o-- "2" Player : players
GameEngine "1" o-- "0..1" UI : ui (nullptr in GUI)
Player "2" --> "1" Board : boardPtr (read-only, non-owning)

GameEngine --> GameStatus : status
Player --> PlayerType : type
GameEngine ..> Move : submits
Board ..> Move : applies / generates
UI ..> Move : creates (human input)
UI ..> Player : creates (setup_players)
Player ..> Move : creates (choose_move)
```

### What each framework class is for

| Class | Kind | Job |
|---|---|---|
| `Move<T>` | Concrete value class | One action: the target cell `(x, y)` and the symbol. It also has an optional `origin` for games where a piece slides from one cell to another (game #7). |
| `Board<T>` | Abstract class | Holds the grid (`vector<vector<T>>`) and the **rules** of one game. Every game must override `update_board`, `is_win` and `is_draw`. All other methods are virtual hooks with safe defaults. |
| `Player<T>` | Concrete base class | Holds a player's name, symbol and type. A plain `Player` is a **human**: `choose_move()` returns `nullopt`, so the engine asks the UI for the move. Computer players override `choose_move()`. |
| `RandomPlayer<T>` | Concrete subclass | Works for **every** game, because it only calls `Board::get_valid_moves()` and picks one of the moves at random. |
| `UI<T>` | Pure interface | Everything the engine needs from a screen: show a message, show the board, create the players, read a human move. |
| `ConsoleUI<T>` | Abstract partial implementation | Terminal code that every game can reuse: board printing (`display_board_matrix`), `display_message`, and the name and type prompts. It leaves `setup_players` and `get_human_move` to each game, because those depend on the game. |
| `GameEngine<T>` | Concrete, not for inheritance | The referee. It keeps track of whose turn it is, applies moves, checks win, lose and draw, and stores the result. It has a blocking `run()` loop for the console and the non-blocking `submit_move()` and `step_ai()` calls for the GUI. |
| `PlayerType`, `GameStatus` | Enumerations | `PlayerType` tells the engine where a move comes from (the UI or `choose_move()`). `GameStatus` is the state of the game. |

---

## 2. X-O game class diagram (extending the framework)

The framework classes appear in short form here; their full contents are in Diagram 1. The yellow notes label the two entry points (they are free-function files, not classes).

```mermaid
classDiagram
direction TB

class Board~T~ {
  <<abstract>>
  +update_board(Move~T~ move)* bool
  +is_win(Player~T~ player)* bool
  +is_draw(Player~T~ player)* bool
  +undo_move(Move~T~ move) bool
  +clone() unique_ptr~Board~T~~
  +get_valid_moves(T symbol) vector~Move~T~~
}

class Player~T~ {
  +choose_move() optional~Move~T~~
}

class RandomPlayer~T~ {
  +choose_move() optional~Move~T~~
}

class ConsoleUI~T~ {
  <<abstract>>
  #prompt_player_name(string label) string
  #prompt_player_type(string label) PlayerType
  +display_board_matrix(vector~vector~T~~ matrix) void
  +display_message(string message) void
}

class GameEngine~T~ {
  <<final>>
  +submit_move(Move~T~ move) bool
  +step_ai() bool
  +run() void
}

class XOBoard {
  -char BLANK$
  +XOBoard()
  +update_board(Move~char~ move) bool
  +undo_move(Move~char~ move) bool
  +is_win(Player~char~ player) bool
  +is_draw(Player~char~ player) bool
  +clone() unique_ptr~Board~char~~
  +get_valid_moves(char symbol) vector~Move~char~~
}

class XOMinimaxPlayer {
  +XOMinimaxPlayer(string name, char symbol)
  +choose_move() optional~Move~char~~
  -opponent_symbol() char
  -minimax(Board~char~ sim_board, int depth, bool is_maximizing) int
}

class XOConsoleUI {
  +XOConsoleUI()
  +setup_players() array~shared_ptr~Player~char~~,2~
  +get_human_move(Player~char~ player) optional~Move~char~~
}

class main_cpp {
  <<module>>
  +play_xo() void
  +main() int
}

class XO_Windows_cpp {
  <<module>>
  -HWND 3x3 g_cells
  -HWND g_statusText
  -HFONT g_bigFont
  -unique_ptr~GameEngine~char~~ g_game
  +UpdateScreen(HWND hwnd) void
  +StartGame(HWND hwnd, bool vsAI) void
  +WindowProc(HWND, UINT, WPARAM, LPARAM) LRESULT
  +WinMain(HINSTANCE, HINSTANCE, LPSTR, int) int
}

Board <|-- XOBoard : T = char
Player <|-- RandomPlayer
Player <|-- XOMinimaxPlayer : T = char
ConsoleUI <|-- XOConsoleUI : T = char

XOMinimaxPlayer ..> Board : clone() then simulate
XOConsoleUI ..> XOMinimaxPlayer : creates
XOConsoleUI ..> RandomPlayer : creates
XOConsoleUI ..> Player : creates (human)

main_cpp ..> XOConsoleUI : creates
main_cpp ..> XOBoard : creates
main_cpp ..> GameEngine : creates, run()

XO_Windows_cpp *-- GameEngine : g_game
XO_Windows_cpp ..> XOBoard : creates
XO_Windows_cpp ..> XOMinimaxPlayer : creates
XO_Windows_cpp ..> Player : creates (human)
```

`XOBoard`, `XOMinimaxPlayer` and `XOConsoleUI` each inherit from the framework instantiated with `T = char`, for example `bgf::Board<char>`. **`GameEngine` is used as is, with no subclass.**

---

## 3. Two front-ends, one engine

### 3a. Console version (`main.cpp` → `GameEngine::run()`)

```mermaid
sequenceDiagram
  actor User
  participant Main as main.cpp
  participant UI as XOConsoleUI
  participant Engine as GameEngine
  participant P as Active Player
  participant Board as XOBoard

  User->>Main: choose "1. Classic X-O"
  Main->>UI: make_shared XOConsoleUI()
  Main->>Board: make_shared XOBoard()
  Main->>UI: setup_players()
  UI->>User: ask name and type (Human / Random / Smart AI)
  UI-->>Main: 2 players (Player, RandomPlayer or XOMinimaxPlayer)
  Main->>Engine: GameEngine(board, players, ui)
  Engine->>P: set_board_ptr(board) for both players
  Main->>Engine: run()
  loop while status == IN_PROGRESS
    alt active player type is HUMAN
      Engine->>UI: get_human_move(active)
      UI->>User: "enter x and y (0 to 2)"
      UI-->>Engine: Move(x, y, symbol)
    else RANDOM or AI
      Engine->>P: choose_move()
      P->>Board: get_valid_moves() / clone()
      P-->>Engine: Move
    end
    Note over Engine,Board: submit_move(move)
    Engine->>Board: update_board(move)
    alt rejected (cell taken or out of range)
      Engine->>UI: display_message("Invalid move. Try again.")
    else accepted
      Engine->>Board: is_win / is_lose / is_draw (active player)
      Engine->>Engine: set status, or switch current_turn
    end
    Engine->>Board: get_display_matrix()
    Engine->>UI: display_board_matrix(matrix)
  end
  Engine->>UI: display_message(status_message)
```

### 3b. Windows GUI version (`XO-Windows.cpp` → `submit_move()` + `step_ai()`)

```mermaid
sequenceDiagram
  actor User
  participant Win as WindowProc (XO-Windows.cpp)
  participant Engine as GameEngine
  participant AI as XOMinimaxPlayer
  participant Board as XOBoard

  Note over Win,Engine: StartGame() builds XOBoard, a human Player and XOMinimaxPlayer,<br/>then GameEngine(board, {p1, p2}, nullptr). No UI object is used.
  User->>Win: click a cell button (id 100..108)
  Win->>Engine: get_current_player().get_symbol()
  Win->>Engine: submit_move(Move(row, col, sym))
  Engine->>Board: update_board, then is_win / is_lose / is_draw
  Engine-->>Win: true (move accepted)
  Win->>Engine: step_ai()
  alt current player is not HUMAN
    Engine->>AI: choose_move()
    AI->>Board: clone(), then update_board / undo_move (minimax)
    AI-->>Engine: best Move
    Engine->>Engine: submit_move(best Move)
  else HUMAN (2-player mode)
    Engine-->>Win: false (nothing to do)
  end
  Win->>Engine: get_board().get_display_matrix(), get_status()
  Win->>User: update the 9 button labels and the status text
```

---

## 4. How the framework was extended to build X-O

### 4.1 `XOBoard : bgf::Board<char>`: the rules

| Member | What it does | Why |
|---|---|---|
| `XOBoard()` | Calls `Board<char>(3, 3, ' ')` | The base constructor builds the 3×3 grid, so the subclass only states the size and the blank symbol. |
| `update_board` | Rejects the move if `in_bounds` fails or the cell is not blank. Otherwise it writes the symbol and increments `n_moves`. | **Required.** The board is the only class that knows what a legal move is, so it guards its own state (encapsulation). |
| `is_win` | Checks 3 rows, 3 columns and 2 diagonals for the player's symbol | **Required.** |
| `is_draw` | `n_moves == 9 && !is_win(player)` | **Required.** It reuses the inherited `n_moves` counter. |
| `undo_move` | Puts `' '` back in the cell and decrements `n_moves` | Optional hook, needed by the Minimax AI to backtrack. |
| `clone` | `make_unique<XOBoard>(*this)` | Optional hook (Prototype pattern). The default copy constructor gives a deep copy because `vector` copies its contents. |
| `get_valid_moves` | Returns a `Move` for every blank cell | Optional hook. Implementing it gives **`RandomPlayer` for free** and supplies the AI's candidate moves. |

Code inherited without writing it: the `board` grid, `rows`, `columns`, `n_moves`, `in_bounds`, `get_cell`, `get_display_matrix` (the default, which shows every cell) and `game_is_over`. `is_lose` keeps its default `false` because X-O has no losing condition apart from the other player winning.

### 4.2 `XOMinimaxPlayer : bgf::Player<char>`: the smart AI

* It overrides only `choose_move()`. The constructor passes `PlayerType::AI` to the base class, so the engine calls `choose_move()` instead of asking the UI.
* It reads the real board through the inherited read-only `boardPtr`. It calls **`clone()` once** and then searches the copy with **`update_board` → recurse → `undo_move`** (backtracking), so the real board is never changed.
* The score is `10 - depth` for an AI win, `depth - 10` for an opponent win and `0` for a draw. This makes the AI choose the fastest win and the slowest loss.
* `is_win` takes a `Player` rather than a symbol, so `minimax` creates two temporary "probe" `Player` objects to ask the board who has won.
* It contains no `cin` or `cout`, so the same class runs unchanged in both the console and the GUI.

### 4.3 `XOConsoleUI : bgf::ConsoleUI<char>`: the console screen

* Board printing and `display_message` are inherited from `ConsoleUI`. The constructor only sets the cell width (`3`).
* `setup_players()` is a small **factory**. It uses the inherited `prompt_player_name` and `prompt_player_type`, then creates a `Player` (human), a `RandomPlayer<char>` or an `XOMinimaxPlayer`. This is the only place in the console version that knows the concrete player classes.
* `get_human_move()` reads `x y` and repeats the prompt until it gets valid input in the range 0 to 2. Then it returns a `Move<char>`. Whether the cell is free is still decided by `XOBoard::update_board`; the UI only checks the input format.

### 4.4 Version 1, console (`main.cpp`)

`play_xo()` is the **composition root**. It creates the concrete objects (`XOConsoleUI`, `XOBoard`, players from `ui->setup_players()`), passes them to `bgf::GameEngine<char>` as base-class pointers, and calls `run()`. The menu in `main()` only selects which `play_...()` function to call, so adding a game means adding one menu entry and one function.

### 4.5 Version 2, Windows GUI (`XO-Windows.cpp`)

* The same `XOBoard`, `XOMinimaxPlayer`, `Player` and `GameEngine<char>` are used **without changing a single line**.
* The UI argument is `nullptr`. The window replaces `UI<T>`: it draws the board itself by reading `get_board().get_display_matrix()`, and it collects human moves itself from button clicks.
* A Win32 program must not block inside its message loop, so it cannot call `run()`. Each click calls `submit_move(...)` once, then `step_ai()` lets the computer reply, then `UpdateScreen()` redraws the window.
* `XOConsoleUI` is not used, because it contains `std::cout`. This is why console code is kept out of `Board` and `Player`.

---

## 5. Why the framework is designed this way

### 5.1 Separation of responsibilities

Each class has one reason to change:

| Concern | Class | Changes when… |
|---|---|---|
| Rules | `Board<T>` subclass | the game's rules change |
| Decisions | `Player<T>` subclass | the AI strategy changes |
| Presentation and input | `UI<T>` subclass or the GUI | the screen technology changes |
| Turn order and result | `GameEngine<T>` | never (it is shared by all games) |

Because rules, decisions and display are separate, one `XOBoard` can serve both a terminal and a window, and one `XOMinimaxPlayer` can play in both.

### 5.2 Open/Closed Principle

New games are added by **inheriting** from the framework classes, never by editing `BoardGame_Framework.h`. The engine only calls virtual methods on `Board<T>`, `Player<T>` and `UI<T>`, so it works with classes that did not exist when it was written. `GameEngine` itself has only private data members and no virtual methods. It is closed for inheritance so that every game has the same, already tested turn logic.

### 5.3 The four OOP principles ("A PIE")

* **Abstraction:** `Board<T>` and `UI<T>` are abstract. The engine knows *what* a board can do (`update_board`, `is_win`…) but not *how*.
* **Polymorphism:** `GameEngine` holds `shared_ptr<Board<T>>`, `shared_ptr<Player<T>>` and `shared_ptr<UI<T>>`. Calls such as `boardPtr->is_win(...)` and `active.choose_move()` go to `XOBoard` or `XOMinimaxPlayer` at run time through virtual functions. `RandomPlayer` calls `board->get_valid_moves()` and gets X-O moves without knowing about X-O.
* **Inheritance:** each X-O class reuses the grid storage, bounds checking, board printing, input prompts and the random player.
* **Encapsulation:** the grid is `protected` (only boards can change it), engine state is `private`, and players get only a **`const Board<T>*`**, so an AI can look at the board but cannot change it.

### 5.4 Two kinds of virtual methods in `Board<T>`

* **Pure virtual** (`update_board`, `is_win`, `is_draw`): every game must provide these, and the compiler reports an error if one is missing.
* **Virtual with a default** (`is_lose`, `undo_move`, `clone`, `get_valid_moves`, `get_display_matrix`): these are *hooks*. A game overrides one only when it needs the feature:
  * `is_lose` for Misère Tic-Tac-Toe (completing a line loses).
  * `get_valid_moves` to enable `RandomPlayer` and give the AI its candidates.
  * `clone` and `undo_move` for Minimax or backtracking.
  * `get_display_matrix` for Memory Tic-Tac-Toe (hide cells on screen while the real symbols stay in `board`, separating the model from the view).

  This keeps simple games short and still supports harder variants.

* `game_is_over()` is a small **template method**: it is written once in the base class from the three hooks `is_win`, `is_lose` and `is_draw`.

### 5.5 Templates (`<T>`)

The symbol type is a template parameter, so the same framework works for `char` boards (X-O, SUS, Word) and `int` boards (Numerical Tic-Tac-Toe) with full type checking and no casting. X-O uses `T = char`.

### 5.6 Design patterns that appear

| Pattern | Where |
|---|---|
| **Strategy** | `Player<T>::choose_move()`: human, random and minimax are interchangeable strategies. |
| **Prototype** | `Board<T>::clone()` lets the AI copy a board without knowing its concrete type (a "virtual copy constructor"). |
| **Template Method** | `Board<T>::game_is_over()` is built from the hooks `is_win`, `is_lose` and `is_draw`. |
| **Factory** | `XOConsoleUI::setup_players()` and `StartGame()` decide which concrete `Player` class to create. |
| **Dependency Inversion** | `GameEngine` depends only on the abstractions `Board`, `Player` and `UI`; concrete classes are passed into its constructor. |

### 5.7 Smart pointers and `std::optional`: why each one

| Choice | Reason |
|---|---|
| `shared_ptr` for board, players and UI in `GameEngine` | The caller and the engine both use these objects (for example, `main` creates the UI, uses it to set up players, then passes it in). Shared ownership means nobody has to know who deletes them. |
| `unique_ptr` from `clone()` | The copy is a private scratch board that only the AI owns. When `choose_move()` returns it is destroyed automatically. |
| Raw **`const Board<T>*`** in `Player` | The player does not own the board (the engine does). A raw non-owning pointer avoids a `shared_ptr` cycle, and `const` stops a player from changing the real board. |
| `optional<Move<T>>` return values | "No move" is a normal result (a human `Player` has no move of its own, or a bot finds no valid moves), and `optional` says this clearly instead of using a magic value such as `(-1, -1)`. |
| `optional<pair<int,int>> origin` in `Move` | One `Move` class works for both placing games and sliding games. Moves are passed **by value** (in `vector<Move<T>>` and `optional<Move<T>>`), so a `Move` subclass would be *sliced* (its extra data would be lost when copied into those containers). Putting the origin inside `Move` avoids that problem. |

### 5.8 Why humans are a plain `Player` and the UI reads their input

How a human enters a move depends on the screen: typed `x y` in the console, a button click in the GUI. If human input were inside `Player`, every human player class would be tied to one kind of screen. Instead, a human is the base `Player` with `PlayerType::HUMAN`. In `run()` the engine sees that type and calls `ui->get_human_move()`. In the GUI, the click handler calls `submit_move()` directly. Computer players do not depend on the screen, so they choose their own moves through `choose_move()`.

### 5.9 Why the engine has two modes

* **`run()`**, the pull model: a blocking loop that suits a terminal, where the program waits for the next input line.
* **`submit_move()` + `step_ai()`**, the push model: a GUI is event-driven and must return to its message loop after every event, so the engine processes one move at a time when the window asks.

`run()` itself calls `submit_move()`, so **both modes use the same code** to apply a move and check the result. The rules cannot behave differently between the console and the GUI.

### 5.10 Limitations we noticed

* `XOMinimaxPlayer::opponent_symbol()` assumes the symbols are `'X'` and `'O'`.
* `is_win` takes a `Player`, not a symbol, so the AI has to build temporary `Player` objects to ask about the opponent.
* `submit_move()` checks only the **active** player for a win. This is correct for X-O, but a game where one move could complete a line for the opponent would need its board to handle that.
* `step_ai()` makes only one AI move per call. The GUI therefore supports Human vs AI and Human vs Human; AI vs AI would need a timer or a loop.
* The default `clone()` returns `nullptr`, so an AI must check the result (the X-O AI does).
