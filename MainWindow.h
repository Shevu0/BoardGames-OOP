#pragma once

// =====================================================================
// MainWindow: the whole Qt GUI.
//
//   [ header: Cairo University logo | titles + doctor name | FCAI logo ]
//   [ page 1: menu of all games                                       ]
//   [ page 2: player setup (names + Human / Random / Smart AI)        ]
//   [ page 3: the game board                                          ]
//
// The window only talks to a GameSession (see GameSession.h), so the
// same code runs every game.
// =====================================================================

#include "GameCatalog.h"

#include <QMainWindow>
#include <QString>

#include <array>
#include <memory>
#include <optional>
#include <vector>

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    // ---- building the pages
    QWidget* build_header();
    QWidget* build_menu_page();
    QWidget* build_setup_page();
    QWidget* build_game_page();

    // ---- navigation
    void show_menu();
    void open_setup(int index);
    void start_game();

    // ---- playing
    void build_board();
    void refresh();
    void refresh_choices();
    void on_cell_clicked(int r, int c);
    void after_move();
    void schedule_ai();
    void set_hint(const QString& text, bool error = false);
    QString cell_style(const CellView& view, bool selected, bool clickable, int size) const;
    QString player_line(int i) const;

    // ---- widgets
    QStackedWidget* pages = nullptr;
    QWidget* menu_page = nullptr;
    QWidget* setup_page = nullptr;
    QWidget* game_page = nullptr;

    // setup page
    QLabel* setup_title = nullptr;
    QLabel* setup_rules = nullptr;
    std::array<QLabel*, 2> setup_labels{};
    std::array<QLineEdit*, 2> name_edits{};
    std::array<QComboBox*, 2> type_boxes{};

    // game page
    QLabel* game_title = nullptr;
    QLabel* game_rules = nullptr;
    QLabel* players_label = nullptr;
    QLabel* turn_label = nullptr;
    QLabel* hint_label = nullptr;
    QLabel* info_label = nullptr;
    QWidget* board_widget = nullptr;
    QGridLayout* board_grid = nullptr;
    std::vector<std::vector<QPushButton*>> cells;
    QWidget* choices_box = nullptr;
    QLabel* choices_title = nullptr;
    QGridLayout* choices_grid = nullptr;
    std::vector<QPushButton*> choice_buttons;
    std::vector<int> shown_choice_values;

    // ---- game state
    int game_index = -1;
    std::array<PlayerConfig, 2> configs;
    std::unique_ptr<GameSession> session;
    int session_id = 0;                 // changes on every new game (cancels old AI timers)
    bool ai_pending = false;
    std::optional<Square> picked;       // MovePiece games: the token picked up
    std::optional<int> chosen;          // selected letter / number
};
