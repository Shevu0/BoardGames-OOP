#include "MainWindow.h"

#include <QApplication>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace {

// Colours taken from the two logos
const char* MAROON = "#8b1d23";
const char* NAVY = "#1f2f56";
const char* CREAM = "#f6f2e7";

// Text colour of each player's marks (and a faded version)
QString owner_color(int owner, bool faded) {
    if (owner == 0) return faded ? "#e3a3a6" : "#b0232a";   // red
    if (owner == 1) return faded ? "#a3d6df" : "#138a9e";   // teal
    return faded ? "#9aa3b5" : NAVY;                        // letters (Word game)
}

QString type_name(bgf::PlayerType t) {
    switch (t) {
    case bgf::PlayerType::RANDOM: return "Random computer";
    case bgf::PlayerType::AI:     return "Smart AI";
    default:                      return "Human";
    }
}

QLabel* make_logo(const QString& resource, int height) {
    QLabel* logo = new QLabel;
    QPixmap pix(resource);
    logo->setPixmap(pix.scaledToHeight(height, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    return logo;
}

} // namespace

// =====================================================================
//                              Construction
// =====================================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("FCAI Board Games - Cairo University");
    setWindowIcon(QIcon(":/images/fcai.png"));
    resize(1150, 820);

    setStyleSheet(QString(R"(
        QMainWindow, QStackedWidget > QWidget { background: %1; }
        QLabel { color: %2; }
        QPushButton[class="action"] {
            background: %2; color: white; border: none; border-radius: 8px;
            padding: 10px 18px; font-size: 14px; font-weight: 600;
        }
        QPushButton[class="action"]:hover { background: #2d4377; }
        QPushButton[class="secondary"] {
            background: white; color: %2; border: 2px solid %2; border-radius: 8px;
            padding: 8px 16px; font-size: 14px; font-weight: 600;
        }
        QPushButton[class="secondary"]:hover { background: #e9edf6; }
        QPushButton[class="card"] {
            background: white; border: 1px solid #ddd5bf; border-radius: 12px; text-align: left;
        }
        QPushButton[class="card"]:hover { border: 2px solid %3; background: #fffdf6; }
        QGroupBox {
            background: white; border: 1px solid #ddd5bf; border-radius: 10px;
            margin-top: 14px; padding: 14px; font-size: 15px; font-weight: 600; color: %2;
        }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }
        QLineEdit, QComboBox {
            padding: 6px 8px; font-size: 14px; border: 1px solid #c9c2ae; border-radius: 6px;
            background: white; color: %2;
        }
        QFrame[class="panel"] { background: white; border: 1px solid #ddd5bf; border-radius: 12px; }
    )").arg(CREAM, NAVY, MAROON));

    QWidget* central = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    pages = new QStackedWidget;
    menu_page = build_menu_page();
    setup_page = build_setup_page();
    game_page = build_game_page();
    pages->addWidget(menu_page);
    pages->addWidget(setup_page);
    pages->addWidget(game_page);

    layout->addWidget(build_header());
    layout->addWidget(pages, 1);
    setCentralWidget(central);
}

// Logos on both sides, university / faculty / course / doctor in the middle
QWidget* MainWindow::build_header() {
    QWidget* header = new QWidget;
    header->setObjectName("header");
    header->setStyleSheet(QString("#header { background: white; border-bottom: 4px solid %1; }").arg(MAROON));

    QHBoxLayout* row = new QHBoxLayout(header);
    row->setContentsMargins(24, 10, 24, 10);

    QVBoxLayout* text = new QVBoxLayout;
    text->setSpacing(2);

    QLabel* uni = new QLabel("Cairo University  -  Faculty of Computers and Artificial Intelligence");
    uni->setStyleSheet("font-size: 14px; color: #5b6476;");
    QLabel* title = new QLabel("FCAI Board Games");
    title->setStyleSheet(QString("font-size: 30px; font-weight: 800; color: %1;").arg(NAVY));
    QLabel* course = new QLabel("CS213 Object Oriented Programming  -  Assignment 3");
    course->setStyleSheet("font-size: 14px; color: #5b6476;");
    QLabel* doctor = new QLabel("Supervised by Dr. Mohamed El Ramly");
    doctor->setStyleSheet(QString("font-size: 16px; font-weight: 700; color: %1;").arg(MAROON));

    for (QLabel* l : { uni, title, course, doctor }) {
        l->setAlignment(Qt::AlignCenter);
        text->addWidget(l);
    }

    row->addWidget(make_logo(":/images/cairo_university.png", 110));
    row->addStretch();
    row->addLayout(text);
    row->addStretch();
    row->addWidget(make_logo(":/images/fcai.png", 110));
    return header;
}

// =====================================================================
//                              Menu page
// =====================================================================

QWidget* MainWindow::build_menu_page() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(40, 24, 40, 24);

    QLabel* heading = new QLabel("Choose a game");
    heading->setStyleSheet("font-size: 22px; font-weight: 700;");
    layout->addWidget(heading);

    QGridLayout* grid = new QGridLayout;
    grid->setSpacing(16);

    const std::vector<GameInfo>& games = game_catalog();
    const int columns = 4;

    for (int i = 0; i < (int)games.size(); i++) {
        QPushButton* card = new QPushButton;
        card->setProperty("class", "card");
        card->setCursor(Qt::PointingHandCursor);
        card->setMinimumSize(220, 120);
        card->setMaximumHeight(150);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        // Labels inside the button (they let the clicks through to the button)
        QVBoxLayout* inside = new QVBoxLayout(card);
        inside->setContentsMargins(16, 12, 16, 12);

        QLabel* number = new QLabel(QString::number(i + 1));
        number->setFixedSize(30, 30);
        number->setAlignment(Qt::AlignCenter);
        number->setStyleSheet(QString("background: %1; color: white; border-radius: 15px; font-weight: 700;").arg(MAROON));

        QLabel* name = new QLabel(QString::fromStdString(games[i].title));
        name->setStyleSheet("font-size: 17px; font-weight: 700;");
        QLabel* tagline = new QLabel(QString::fromStdString(games[i].tagline));
        tagline->setStyleSheet("font-size: 13px; color: #5b6476;");
        tagline->setWordWrap(true);

        for (QLabel* l : { number, name, tagline }) {
            l->setAttribute(Qt::WA_TransparentForMouseEvents);
            inside->addWidget(l);
        }
        inside->addStretch();

        connect(card, &QPushButton::clicked, this, [this, i] { open_setup(i); });
        grid->addWidget(card, i / columns, i % columns);
    }

    layout->addLayout(grid);
    layout->addStretch();
    return page;
}

// =====================================================================
//                              Setup page
// =====================================================================

QWidget* MainWindow::build_setup_page() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(60, 24, 60, 24);
    layout->setSpacing(14);

    setup_title = new QLabel;
    setup_title->setStyleSheet("font-size: 26px; font-weight: 800;");
    setup_rules = new QLabel;
    setup_rules->setWordWrap(true);
    setup_rules->setStyleSheet("font-size: 15px; color: #3c4558; background: white; border: 1px solid #ddd5bf;"
                               "border-radius: 10px; padding: 14px;");

    layout->addWidget(setup_title);
    layout->addWidget(setup_rules);

    QHBoxLayout* players_row = new QHBoxLayout;
    players_row->setSpacing(20);
    for (int i = 0; i < 2; i++) {
        QGroupBox* box = new QGroupBox;
        QGridLayout* form = new QGridLayout(box);
        form->setVerticalSpacing(10);

        setup_labels[i] = new QLabel;
        setup_labels[i]->setStyleSheet(QString("font-size: 17px; font-weight: 700; color: %1;").arg(owner_color(i, false)));

        name_edits[i] = new QLineEdit;
        name_edits[i]->setMaxLength(24);

        type_boxes[i] = new QComboBox;
        type_boxes[i]->addItem("Human", static_cast<int>(bgf::PlayerType::HUMAN));
        type_boxes[i]->addItem("Random computer", static_cast<int>(bgf::PlayerType::RANDOM));
        type_boxes[i]->addItem("Smart AI", static_cast<int>(bgf::PlayerType::AI));

        form->addWidget(setup_labels[i], 0, 0, 1, 2);
        form->addWidget(new QLabel("Name"), 1, 0);
        form->addWidget(name_edits[i], 1, 1);
        form->addWidget(new QLabel("Type"), 2, 0);
        form->addWidget(type_boxes[i], 2, 1);
        players_row->addWidget(box);
    }
    layout->addLayout(players_row);
    layout->addStretch();

    QHBoxLayout* buttons = new QHBoxLayout;
    QPushButton* back = new QPushButton("Back to games");
    back->setProperty("class", "secondary");
    QPushButton* start = new QPushButton("Start game");
    start->setProperty("class", "action");
    for (QPushButton* b : { back, start }) b->setCursor(Qt::PointingHandCursor);

    connect(back, &QPushButton::clicked, this, [this] { show_menu(); });
    connect(start, &QPushButton::clicked, this, [this] { start_game(); });

    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(start);
    layout->addLayout(buttons);
    return page;
}

// =====================================================================
//                              Game page
// =====================================================================

QWidget* MainWindow::build_game_page() {
    QWidget* page = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(30, 20, 30, 20);
    layout->setSpacing(24);

    // ---------- left: turn banner, board, letter/number picker, hint
    QVBoxLayout* left = new QVBoxLayout;
    left->setSpacing(12);

    turn_label = new QLabel;
    turn_label->setAlignment(Qt::AlignCenter);
    turn_label->setWordWrap(true);

    board_widget = new QWidget;
    board_grid = new QGridLayout(board_widget);
    board_grid->setSpacing(6);
    board_grid->setContentsMargins(0, 0, 0, 0);

    choices_box = new QWidget;
    QVBoxLayout* choices_layout = new QVBoxLayout(choices_box);
    choices_layout->setContentsMargins(0, 0, 0, 0);
    choices_title = new QLabel;
    choices_title->setAlignment(Qt::AlignCenter);
    choices_title->setStyleSheet("font-size: 14px; font-weight: 600;");
    choices_grid = new QGridLayout;
    choices_grid->setSpacing(4);
    choices_layout->addWidget(choices_title);
    choices_layout->addLayout(choices_grid);

    hint_label = new QLabel;
    hint_label->setAlignment(Qt::AlignCenter);
    hint_label->setWordWrap(true);

    left->addWidget(turn_label);
    left->addStretch();
    left->addWidget(board_widget, 0, Qt::AlignCenter);
    left->addStretch();
    left->addWidget(choices_box);
    left->addWidget(hint_label);

    // ---------- right: game info panel
    QFrame* panel = new QFrame;
    panel->setProperty("class", "panel");
    panel->setFixedWidth(340);
    QVBoxLayout* right = new QVBoxLayout(panel);
    right->setContentsMargins(18, 18, 18, 18);
    right->setSpacing(12);

    game_title = new QLabel;
    game_title->setWordWrap(true);
    game_title->setStyleSheet("font-size: 21px; font-weight: 800;");

    players_label = new QLabel;
    players_label->setWordWrap(true);
    players_label->setTextFormat(Qt::RichText);
    players_label->setStyleSheet("font-size: 14px;");

    info_label = new QLabel;
    info_label->setWordWrap(true);
    info_label->setStyleSheet(QString("font-size: 14px; font-weight: 700; color: %1;").arg(MAROON));

    QLabel* rules_heading = new QLabel("How to play");
    rules_heading->setStyleSheet("font-size: 15px; font-weight: 700;");
    game_rules = new QLabel;
    game_rules->setWordWrap(true);
    game_rules->setStyleSheet("font-size: 13px; color: #3c4558;");

    QPushButton* restart = new QPushButton("New game");
    restart->setProperty("class", "action");
    QPushButton* change = new QPushButton("Change players");
    change->setProperty("class", "secondary");
    QPushButton* menu = new QPushButton("Main menu");
    menu->setProperty("class", "secondary");
    for (QPushButton* b : { restart, change, menu }) b->setCursor(Qt::PointingHandCursor);

    connect(restart, &QPushButton::clicked, this, [this] { start_game(); });
    connect(change, &QPushButton::clicked, this, [this] { open_setup(game_index); });
    connect(menu, &QPushButton::clicked, this, [this] { show_menu(); });

    right->addWidget(game_title);
    right->addWidget(players_label);
    right->addWidget(info_label);
    right->addWidget(rules_heading);
    right->addWidget(game_rules);
    right->addStretch();
    right->addWidget(restart);
    right->addWidget(change);
    right->addWidget(menu);

    layout->addLayout(left, 1);
    layout->addWidget(panel);
    return page;
}

// =====================================================================
//                              Navigation
// =====================================================================

void MainWindow::show_menu() {
    session_id++;          // cancel any computer move that is still waiting
    session.reset();
    pages->setCurrentWidget(menu_page);
}

void MainWindow::open_setup(int index) {
    session_id++;
    session.reset();

    const GameInfo& info = game_catalog()[index];
    bool same_game = (index == game_index);
    game_index = index;

    setup_title->setText(QString::number(index + 1) + ".  " + QString::fromStdString(info.title));
    setup_rules->setText(QString::fromStdString(info.rules));

    for (int i = 0; i < 2; i++) {
        QString label = QString::fromStdString(info.player_labels[i]);
        setup_labels[i]->setText(label);
        // Keep the names typed for the same game, otherwise suggest the label
        if (!same_game) {
            name_edits[i]->setText(label);
            type_boxes[i]->setCurrentIndex(0);
        }
    }
    pages->setCurrentWidget(setup_page);
}

void MainWindow::start_game() {
    const GameInfo& info = game_catalog()[game_index];

    for (int i = 0; i < 2; i++) {
        QString name = name_edits[i]->text().trimmed();
        if (name.isEmpty()) name = QString::fromStdString(info.player_labels[i]);
        configs[i].name = name.toStdString();
        configs[i].type = static_cast<bgf::PlayerType>(type_boxes[i]->currentData().toInt());
    }

    session = info.create(configs);
    session_id++;
    ai_pending = false;
    picked.reset();
    chosen.reset();
    shown_choice_values.clear();

    game_title->setText(QString::fromStdString(info.title));
    game_rules->setText(QString::fromStdString(info.rules));
    players_label->setText(player_line(0) + "<br>" + player_line(1));

    build_board();
    set_hint("");
    pages->setCurrentWidget(game_page);
    refresh();
    schedule_ai();
}

QString MainWindow::player_line(int i) const {
    const GameInfo& info = game_catalog()[game_index];
    return QString("<span style='color:%1; font-weight:700;'>%2</span>: %3 <span style='color:#5b6476;'>(%4)</span>")
        .arg(owner_color(i, false),
             QString::fromStdString(info.player_labels[i]).toHtmlEscaped(),
             QString::fromStdString(configs[i].name).toHtmlEscaped(),
             type_name(configs[i].type));
}

// =====================================================================
//                              The board
// =====================================================================

// One button per square, sized so that every board fits nicely
void MainWindow::build_board() {
    for (auto& row : cells)
        for (QPushButton* b : row) delete b;
    cells.clear();

    int rows = session->rows();
    int cols = session->cols();

    cells.assign(rows, std::vector<QPushButton*>(cols, nullptr));
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            QPushButton* b = new QPushButton;
            b->setObjectName(QString("cell_%1_%2").arg(r).arg(c));
            b->setFocusPolicy(Qt::NoFocus);
            connect(b, &QPushButton::clicked, this, [this, r, c] { on_cell_clicked(r, c); });
            board_grid->addWidget(b, r, c);
            cells[r][c] = b;
        }
    }
}

QString MainWindow::cell_style(const CellView& view, bool selected, bool clickable, int size) const {
    QString bg = "white";
    QString fg = owner_color(view.owner, false);
    QString border = "#c9c2ae";

    switch (view.kind) {
    case CellKind::Wall:   bg = "#2f3542"; border = "#2f3542"; break;
    case CellKind::Hidden: bg = "#dde6f0"; fg = "#7a8899"; break;
    case CellKind::Mark:   bg = "#fffdf7"; break;
    case CellKind::Fading: bg = "#f4f1ea"; fg = owner_color(view.owner, true); break;
    case CellKind::Empty:  break;
    }

    QString border_css = selected ? "4px solid #f1c40f" : QString("2px solid %1").arg(border);
    QString hover = clickable && view.kind != CellKind::Wall
        ? QString("QPushButton:hover { background: #fff3c4; border-color: %1; }").arg(MAROON)
        : QString();

    return QString("QPushButton { background: %1; color: %2; border: %3; border-radius: 10px;"
                   " font-size: %4px; font-weight: 800; } %5")
        .arg(bg, fg, border_css).arg(size * 45 / 100).arg(hover);
}

// Redraw everything from the session
void MainWindow::refresh() {
    if (!session) return;

    const GameInfo& info = game_catalog()[game_index];
    int rows = session->rows();
    int cols = session->cols();
    int size = std::clamp(460 / std::max(rows, cols), 54, 120);

    bool over = session->is_over();
    bool human_turn = !over && !ai_pending && session->current_is_human();

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            CellView view = session->cell(r, c);
            bool selected = picked && picked->first == r && picked->second == c;

            QPushButton* b = cells[r][c];
            b->setFixedSize(size, size);
            b->setText(QString::fromStdString(view.text));
            b->setStyleSheet(cell_style(view, selected, human_turn, size));
            b->setCursor(human_turn && view.kind != CellKind::Wall ? Qt::PointingHandCursor : Qt::ArrowCursor);
        }
    }

    // ---- banner: whose turn / result
    if (over) {
        turn_label->setText(QString::fromStdString(session->result_message()));
        turn_label->setStyleSheet(QString("font-size: 26px; font-weight: 800; color: white; background: %1;"
                                          " border-radius: 10px; padding: 12px;").arg(MAROON));
    }
    else {
        int i = session->current_index();
        QString who = QString::fromStdString(session->player_name(i)) + "  -  " +
                      QString::fromStdString(info.player_labels[i]);
        QString what = session->current_is_human() ? "your turn" : "computer is thinking...";
        turn_label->setText(who + "   (" + what + ")");
        turn_label->setStyleSheet(QString("font-size: 20px; font-weight: 700; color: white; background: %1;"
                                          " border-radius: 10px; padding: 10px;").arg(owner_color(i, false)));
    }

    QString extra = QString::fromStdString(session->extra_info());
    info_label->setText(extra);
    info_label->setVisible(!extra.isEmpty());

    refresh_choices();
}

// The letter / number picker under the board (only for a human's turn)
void MainWindow::refresh_choices() {
    bool human_turn = !session->is_over() && !ai_pending && session->current_is_human();
    std::vector<Choice> list = human_turn ? session->choices() : std::vector<Choice>();

    choices_box->setVisible(!list.empty());
    if (list.empty()) return;

    std::vector<int> values;
    for (const Choice& ch : list) values.push_back(ch.value);

    // Forget a choice that is no longer allowed
    if (chosen && std::find(values.begin(), values.end(), *chosen) == values.end()) chosen.reset();

    // Rebuild the buttons only when the list changed
    if (values != shown_choice_values) {
        for (QPushButton* b : choice_buttons) delete b;
        choice_buttons.clear();
        shown_choice_values = values;

        const int per_row = 13;
        for (int k = 0; k < (int)list.size(); k++) {
            QPushButton* b = new QPushButton(QString::fromStdString(list[k].label));
            b->setObjectName("choice_" + QString::fromStdString(list[k].label));
            b->setFixedSize(40, 40);
            b->setFocusPolicy(Qt::NoFocus);
            b->setCursor(Qt::PointingHandCursor);
            int value = list[k].value;
            connect(b, &QPushButton::clicked, this, [this, value] {
                chosen = value;
                refresh_choices();
            });
            choices_grid->addWidget(b, k / per_row, k % per_row);
            choice_buttons.push_back(b);
        }
    }

    bool numbers = game_catalog()[game_index].title.find("Numerical") != std::string::npos;
    choices_title->setText(numbers ? "Pick one of your numbers, then click a square"
                                   : "Pick a letter, then click a square");

    int color_owner = numbers ? session->current_index() : -1;
    for (int k = 0; k < (int)choice_buttons.size(); k++) {
        bool on = chosen && *chosen == shown_choice_values[k];
        choice_buttons[k]->setStyleSheet(QString(
            "QPushButton { background: %1; color: %2; border: 2px solid %3; border-radius: 8px;"
            " font-size: 17px; font-weight: 700; }"
            "QPushButton:hover { border-color: %4; }")
            .arg(on ? owner_color(color_owner, false) : "white",
                 on ? "white" : owner_color(color_owner, false),
                 on ? owner_color(color_owner, false) : "#c9c2ae",
                 MAROON));
    }
}

void MainWindow::set_hint(const QString& text, bool error) {
    hint_label->setText(text);
    hint_label->setStyleSheet(QString("font-size: 14px; font-weight: 600; color: %1;")
                                  .arg(error ? "#c0392b" : "#5b6476"));
}

// =====================================================================
//                              Moves
// =====================================================================

void MainWindow::on_cell_clicked(int r, int c) {
    if (!session || session->is_over() || ai_pending || !session->current_is_human()) return;

    const GameInfo& info = game_catalog()[game_index];
    CellView view = session->cell(r, c);
    if (view.kind == CellKind::Wall) {
        set_hint("That square is not part of the board.", true);
        return;
    }

    // ---- 4x4: first pick up one of your tokens, then choose where it goes
    if (info.input == InputKind::MovePiece) {
        if (session->can_pick_up(r, c)) {
            if (picked && picked->first == r && picked->second == c) picked.reset();   // put it back
            else picked = Square{ r, c };
            set_hint(picked ? "Now click an empty square next to it (no diagonals)." : "");
            refresh();
            return;
        }
        if (!picked) {
            set_hint("First click one of your own tokens.", true);
            return;
        }
        if (!session->play(r, c, 0, picked)) {
            set_hint("Invalid move: move one step up, down, left or right into an empty square.", true);
            return;
        }
        after_move();
        return;
    }

    // ---- games where you first choose a letter or number
    if (!session->choices().empty() && !chosen) {
        set_hint("Pick a letter / number below first.", true);
        return;
    }

    if (!session->play(r, c, chosen.value_or(0), std::nullopt)) {
        set_hint(info.input == InputKind::Column ? "That column is full - try another one."
                                                 : "Invalid move - try another square.", true);
        return;
    }
    after_move();
}

void MainWindow::after_move() {
    picked.reset();
    chosen.reset();
    set_hint("");
    refresh();
    schedule_ai();
}

// If it is a computer's turn, let it move after a short pause (so you can follow the game)
void MainWindow::schedule_ai() {
    if (!session || session->is_over() || session->current_is_human()) return;

    ai_pending = true;
    refresh();

    int id = session_id;
    QTimer::singleShot(450, this, [this, id] {
        if (id != session_id || !session) return;   // the game was closed or restarted

        QApplication::setOverrideCursor(Qt::WaitCursor);
        bool ok = session->play_ai();
        QApplication::restoreOverrideCursor();

        ai_pending = false;
        if (!ok) {
            set_hint("The computer player could not find a move.", true);
            refresh();
            return;
        }
        refresh();
        schedule_ai();
    });
}
