# Study Notes: How the Board Game Framework Works and How X-O Is Built on It

These notes are for understanding the code, so you can explain any part of it to the TA. The report version is `Task1_Framework_Design.md`.

---

## 1. The big idea in one paragraph

Every turn-based 2-player board game does the same things: **ask the current player for a move → check the move is legal → apply it → check win, lose or draw → switch turns → show the board**. The framework writes that loop **once** (`GameEngine<T>`). Everything that changes from game to game goes behind four abstract parts:

```
          ┌───────────── GameEngine<T> (the referee, written once) ─────────────┐
          │                                                                     │
   Board<T>                      Player<T>                          UI<T>
   "what are the rules?"         "which move do I pick?"            "how do I show / ask?"
   XOBoard                       Player (human), RandomPlayer,      XOConsoleUI  (or a Win32 window)
                                 XOMinimaxPlayer
```

The engine only calls **virtual functions** on these parts, so it never needs to know which game it is running.

---

## 2. Walking through one game, start to finish (console)

Follow the code in this order.

### Step 1. `main.cpp → play_xo()`
```cpp
auto ui      = std::make_shared<XOConsoleUI>();   // 1. make the screen
auto board   = std::make_shared<XOBoard>();       // 2. make the rules / grid
auto players = ui->setup_players();               // 3. the UI asks the user and builds 2 players
bgf::GameEngine<char> game(board, players, ui);   // 4. hand everything to the referee
game.run();                                       // 5. play
```
* The objects are created as **concrete** types (`XOBoard`) but the engine receives them as **base** types (`shared_ptr<Board<char>>`). That implicit upcast is where polymorphism starts.
* The UI is created first because `setup_players()` lives in the UI, since asking for names and types is input/output.

### Step 2. `XOConsoleUI::setup_players()`
* Calls `prompt_player_name()` and `prompt_player_type()`, which are **inherited** from `ConsoleUI`.
* Based on the type it creates one of:
  * `Player<char>(name, sym, HUMAN)`: a plain base `Player` **is** the human; no subclass is needed.
  * `RandomPlayer<char>`: from the framework, works for any game.
  * `XOMinimaxPlayer`: the X-O-specific smart AI.
* It returns `std::array<std::shared_ptr<Player<char>>, 2>`, so all three kinds look the same to the engine.

### Step 3. `GameEngine` constructor
```cpp
players[0]->set_board_ptr(boardPtr.get());
players[1]->set_board_ptr(boardPtr.get());
```
Each player gets a **`const Board<T>*`** so computer players can look at the board. Because it is `const`, they **cannot change** the real board. To "try" moves the AI must `clone()` it first.

### Step 4. `GameEngine::run()`: the loop
```cpp
ui->display_board_matrix(boardPtr->get_display_matrix());
while (status == GameStatus::IN_PROGRESS) {
    Player<T>& active = *players[current_turn];
    auto fetch_move = [&]() {                     // a lambda so it can be reused for retries
        return (active.get_type() == PlayerType::HUMAN)
             ? ui->get_human_move(active)         // a human's move comes from the UI
             : active.choose_move();              // a bot's move comes from the player object
    };
    std::optional<Move<T>> move = fetch_move();
    while (!move || !submit_move(*move)) {        // retry until the move is legal
        ui->display_message("Invalid move. Try again.");
        move = fetch_move();
    }
    ui->display_board_matrix(boardPtr->get_display_matrix());
}
ui->display_message(status_message);
```
Points to understand:
* `!move`: the optional is empty (no move was produced).
* `!submit_move(*move)`: the board rejected it (cell taken, out of range).
* Short-circuit evaluation: if `!move` is true, `*move` is never evaluated, so the code never dereferences an empty optional.
* The board is shown through `get_display_matrix()`, **not** the real `board`. That is the hook Memory Tic-Tac-Toe uses to hide cells.

### Step 5. `GameEngine::submit_move()`: the one place a move is applied
```cpp
if (status != IN_PROGRESS) return false;          // game already finished
if (!boardPtr->update_board(move)) return false;  // XOBoard decides if it is legal
if      (boardPtr->is_win(active))  { status = WIN;  msg = active   + " wins!"; }
else if (boardPtr->is_lose(active)) { status = LOSE; msg = opponent + " wins!"; }
else if (boardPtr->is_draw(active)) { status = DRAW; msg = "Draw!"; }
else    current_turn = 1 - current_turn;          // switch 0 <-> 1
return true;
```
* **The order matters**: win is checked before draw. That is why `XOBoard::is_draw` can be a simple `n_moves == 9 && !is_win(...)`.
* `is_lose` is for Misère Tic-Tac-Toe, where completing a line makes **you** lose, so the **opponent** is named as the winner.
* The turn switches only if the game continues, so `get_current_player()` names the last player to move once the game is over.

### Step 6. Moves inside `XOBoard`
* `update_board`: `if (!in_bounds(x,y) || board[x][y] != BLANK) return false;` then write the symbol and `++n_moves`.
* `is_win`: 3 rows + 3 columns (one loop) + 2 diagonals.
* `board`, `rows`, `columns` and `n_moves` are **`protected`** in `Board<T>`, so `XOBoard` can use them directly. Outside code can only read them through getters.

---

## 3. The same game in the Windows GUI: what changes and what doesn't

| | Console | GUI (`XO-Windows.cpp`) |
|---|---|---|
| Board | `XOBoard` | **same** `XOBoard` |
| AI | `XOMinimaxPlayer` | **same** `XOMinimaxPlayer` |
| Engine | `GameEngine<char>` | **same** `GameEngine<char>` |
| UI object | `XOConsoleUI` | **`nullptr`**: the window plays the UI's role |
| Who drives turns | `run()` loop | Each button click: `submit_move()` → `step_ai()` → `UpdateScreen()` |
| Human input | `get_human_move()` reads `cin` | The click gives the row and column directly |
| Showing the board | `display_board_matrix()` | `UpdateScreen()` reads `get_display_matrix()` and sets the button text |

Why the GUI can't use `run()`: a Windows program must keep returning to its **message loop** (`GetMessage`/`DispatchMessage`). If it waited in a `while` loop for input the window would freeze. So the engine also offers a **step-by-step API**:
* `submit_move(move)` applies one human move.
* `step_ai()`: if the player whose turn it is now is not human, it calls `choose_move()` and submits the result. If it is human (2-player mode), it returns `false` and does nothing.

`run()` also uses `submit_move()`, so **the rules are applied by exactly the same code in both versions**.

---

## 4. The Minimax AI, step by step

```
choose_move():
    sim = board->clone()                       // private copy (unique_ptr), the real board is untouched
    for each move m in sim->get_valid_moves(mySymbol):
        sim->update_board(m)                   // try it
        score = minimax(sim, depth 0, opponent's turn)
        sim->undo_move(m)                      // take it back (backtracking)
        keep the move with the highest score
```
```
minimax(sim, depth, maximizing):
    if I have won       -> return 10 - depth   (a quicker win scores higher)
    if opponent has won -> return depth - 10   (a later loss scores higher)
    if draw             -> return 0
    if maximizing: try each of my moves,       return the MAX of the children
    else:          try each opponent move,     return the MIN of the children
```
* Only **one** clone is made. The search then uses **update/undo** on it, which is cheaper than copying the board at every node.
* Why the "probe" players? `Board::is_win` takes a `Player<T>&`, not a symbol, so to ask "has the opponent won?" the AI builds a temporary `Player` that carries the opponent's symbol.
* X-O has at most 9! = 362,880 move sequences (fewer in practice, because games end early), so a full search with no depth limit is fast enough. Bigger games (Four-in-a-row, 5×5) need a **depth limit plus a heuristic score**, and often alpha-beta pruning.

---

## 5. Recipe: building any new game with this framework

1. `class MyBoard : public bgf::Board<char>` (or `<int>` for Numerical).
   * Constructor: `Board<char>(rows, cols, blank)`.
   * **Must** override: `update_board`, `is_win`, `is_draw`.
   * Override `get_valid_moves` to get `RandomPlayer` for free.
   * Override `clone` + `undo_move` if you write a smart AI.
   * Override `is_lose` (Misère) or `get_display_matrix` (Memory) only if the game needs it.
2. `class MyConsoleUI : public bgf::ConsoleUI<char>` overrides `setup_players()` (which players to create) and `get_human_move()` (what input to ask for, e.g. a letter too for SUS and Word, or a "from" cell for 4×4).
3. Optional: `class MyAIPlayer : public bgf::Player<char>` overrides `choose_move()`.
4. In `main.cpp` add a `play_mygame()` exactly like `play_xo()`, plus a menu entry.
5. **Never** edit `BoardGame_Framework.h` and never inherit from `GameEngine`.

Useful tricks for specific games:
* Need to store extra per-game state (scores in SUS, move history in Infinity, obstacles)? Add **private members to your Board subclass**.
* Move needs extra data (the letter in SUS/Word)? Use the `symbol` field: for Word Tic-Tac-Toe the symbol *is* the letter.
* Sliding pieces (4×4): use `Move(x, y, sym, from_x, from_y)` and check `move.has_origin()` in `update_board`.

---

## 6. Questions the TA might ask (with short answers)

**Q: Why is `Board` abstract?**
A board without rules is meaningless. The three pure virtuals force each game to define its rules, and a plain `Board` object cannot be created.

**Q: Why is a human player just `Player<T>` with no subclass?**
How a human enters a move depends on the screen (console or GUI). Keeping input in the UI means the same human `Player` works with any screen. `choose_move()` returns `nullopt`, and the engine sees `PlayerType::HUMAN` and asks the UI instead.

**Q: Why `std::optional<Move<T>>` instead of returning a `Move`?**
Sometimes there is no move (a human base player, or no valid moves left). `optional` represents "nothing" safely without fake values like `(-1,-1)`.

**Q: Why does `Player` hold a raw pointer, not a `shared_ptr`?**
It does not own the board. The engine does. A raw `const` pointer means "I can look but I don't own it and can't change it". It also avoids ownership cycles.

**Q: Why does `clone()` return `unique_ptr`?**
The copy belongs only to the AI that asked for it and is deleted automatically when the AI's function ends. Exactly one owner means `unique_ptr`.

**Q: How does `clone()` copy the right type when it is called through a `Board<char>*`?**
It is virtual. `XOBoard::clone()` runs and does `make_unique<XOBoard>(*this)`, which uses `XOBoard`'s copy constructor. This is the Prototype pattern, also called a "virtual copy constructor".

**Q: Why can't we inherit from `GameEngine`?**
Its methods are not virtual and its data is `private`, so it is designed as a finished class. Turn and result logic must be identical for all games, and keeping it fixed means it only needs testing once.

**Q: Where is the Open/Closed Principle?**
We added X-O (and will add more games) **without editing** `BoardGame_Framework.h`, only by inheriting. The framework is closed for modification and open for extension.

**Q: Why `get_display_matrix()` and not just `get_board_matrix()`?**
Separation of model and view. The real board keeps the true symbols (needed for `is_win`), and the screen can show something different (hidden cells in Memory Tic-Tac-Toe).

**Q: Why does `Move` have an `optional` origin instead of a `SlideMove` subclass?**
Moves are copied by value into `vector<Move<T>>` and `optional<Move<T>>`, and a subclass copied that way would be **sliced** (its extra fields lost). Built-in optional data avoids that.

**Q: In `run()`, why is `fetch_move` a lambda?**
The same "get a move from the human or the bot" logic is needed twice: the first attempt and each retry. The lambda captures `active` and `ui` by reference (`[&]`), so the logic is written once.

**Q: What happens in the GUI if two humans play?**
`step_ai()` sees a `HUMAN` current player and returns `false` immediately, so the next click comes from the other human.

**Q: What is `T`?**
The type stored in each cell and used as the player's symbol. X-O uses `char`. Numerical Tic-Tac-Toe could use `int`.
