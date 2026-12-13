
#include "Ultimate_XO.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ============================================================
// SMALL BOARD
// ============================================================

SmallBoard::SmallBoard()
{
    for (auto &row : cells)
        row.fill(BLANK);
}

// ------------------------------------------------------------
// Update
// ------------------------------------------------------------

bool SmallBoard::update_board(int x, int y, char symbol)
{
    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (cells[x][y] != BLANK || is_finished())
        return false;

    cells[x][y] = symbol;
    ++n_moves;

    return true;
}

// ------------------------------------------------------------
// Undo
// ------------------------------------------------------------

bool SmallBoard::undo_move(int x, int y)
{
    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return false;

    if (cells[x][y] == BLANK)
        return false;

    cells[x][y] = BLANK;
    --n_moves;

    return true;
}

// ------------------------------------------------------------
// Win
// ------------------------------------------------------------

bool SmallBoard::is_win(char symbol) const
{
    for (int i = 0; i < 3; ++i)
    {
        // Rows and columns.
        if (
            (cells[i][0] == symbol &&
             cells[i][1] == symbol &&
             cells[i][2] == symbol) ||

            (cells[0][i] == symbol &&
             cells[1][i] == symbol &&
             cells[2][i] == symbol))
        {
            return true;
        }
    }

    // Diagonals.
    return (cells[0][0] == symbol &&
            cells[1][1] == symbol &&
            cells[2][2] == symbol) ||

           (cells[0][2] == symbol &&
            cells[1][1] == symbol &&
            cells[2][0] == symbol);
}

// ------------------------------------------------------------
// Draw
// ------------------------------------------------------------

bool SmallBoard::is_draw() const
{
    return n_moves == 9 &&
           !is_win('X') &&
           !is_win('O');
}

// ------------------------------------------------------------
// Finished
// ------------------------------------------------------------

bool SmallBoard::is_finished() const
{
    return is_win('X') ||
           is_win('O') ||
           is_draw();
}

// ------------------------------------------------------------
// Winner
// ------------------------------------------------------------

char SmallBoard::get_winner() const
{
    if (is_win('X'))
        return 'X';

    if (is_win('O'))
        return 'O';

    return BLANK;
}

// ------------------------------------------------------------
// Get cell
// ------------------------------------------------------------

char SmallBoard::get_cell(int x, int y) const
{
    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return BLANK;

    return cells[x][y];
}

// ------------------------------------------------------------
// Valid moves
// ------------------------------------------------------------

std::vector<bgf::Move<char>>
SmallBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    if (is_finished())
        return moves;

    moves.reserve(9 - n_moves);

    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (cells[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

// ------------------------------------------------------------
// Evaluation
// ------------------------------------------------------------

int SmallBoard::evaluate(char symbol) const
{
    char opponent = (symbol == 'X') ? 'O' : 'X';

    if (is_win(symbol))
        return 100;

    if (is_win(opponent))
        return -100;

    if (is_draw())
        return 0;

    static constexpr int lines[8][3][2] =
        {
            {{0, 0}, {0, 1}, {0, 2}},
            {{1, 0}, {1, 1}, {1, 2}},
            {{2, 0}, {2, 1}, {2, 2}},

            {{0, 0}, {1, 0}, {2, 0}},
            {{0, 1}, {1, 1}, {2, 1}},
            {{0, 2}, {1, 2}, {2, 2}},

            {{0, 0}, {1, 1}, {2, 2}},
            {{0, 2}, {1, 1}, {2, 0}}};

    int score = 0;

    for (const auto &line : lines)
    {
        int own = 0;
        int enemy = 0;

        for (const auto &cell : line)
        {
            char value = cells[cell[0]][cell[1]];

            if (value == symbol)
                ++own;
            else if (value == opponent)
                ++enemy;
        }

        // A line containing both symbols is blocked.
        if (own > 0 && enemy > 0)
            continue;

        if (own == 2)
            score += 10;
        else if (own == 1)
            score += 2;

        if (enemy == 2)
            score -= 10;
        else if (enemy == 1)
            score -= 2;
    }

    // Center control.
    if (cells[1][1] == symbol)
        score += 3;
    else if (cells[1][1] == opponent)
        score -= 3;

    return score;
}

// ============================================================
// ULTIMATE XO BOARD
// ============================================================

UltimateXOBoard::UltimateXOBoard()
    : bgf::Board<char>(9, 9, BLANK)
{
    for (auto &row : macro_board)
        row.fill(BLANK);
}

// ------------------------------------------------------------
// Check small board availability
// ------------------------------------------------------------

bool UltimateXOBoard::is_small_board_available(
    int x,
    int y) const
{
    return x >= 0 && x < 3 &&
           y >= 0 && y < 3 &&
           macro_board[x][y] == BLANK;
}

// ------------------------------------------------------------
// Synchronize big board with small board
// ------------------------------------------------------------

void UltimateXOBoard::update_big_board(int x, int y)
{
    const SmallBoard &small = small_boards[x][y];
    char status = BLANK;

    if (small.is_win('X'))
        status = 'X';
    else if (small.is_win('O'))
        status = 'O';
    else if (small.is_draw())
        status = DRAW;

    macro_board[x][y] = status;

    // The inherited Board is the visible 9x9 grid used by the framework renderer.
    // Completed mini-boards are replaced by their result marker; active ones show cells.
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            board[x * 3 + i][y * 3 + j] =
                (status == BLANK) ? small.get_cell(i, j) : status;
        }
    }
}

// ------------------------------------------------------------
// Update board
// ------------------------------------------------------------

bool UltimateXOBoard::update_board(
    const bgf::Move<char> &move)
{
    if (is_game_over())
        return false;

    int x = move.get_x();
    int y = move.get_y();

    char symbol = move.get_symbol();

    // Global coordinate validation.
    if (x < 0 || x >= 9 || y < 0 || y >= 9)
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    // Convert global coordinates into board coordinates.
    int big_x = x / 3;
    int big_y = y / 3;

    int small_x = x % 3;
    int small_y = y % 3;

    // Enforce forced-board rule.
    if (forced_x != -1)
    {
        if (big_x != forced_x || big_y != forced_y)
            return false;
    }

    // Save previous routing state for undo.
    MoveState state{
        x,
        y,
        symbol,
        forced_x,
        forced_y};

    // Play inside the corresponding small board.
    if (!small_boards[big_x][big_y].update_board(
            small_x,
            small_y,
            symbol))
    {
        return false;
    }

    history.push_back(state);

    ++n_moves;

    // Update the visible 9x9 cell before refreshing the small-board display.
    board[x][y] = symbol;

    // Update the corresponding macro-board cell.
    update_big_board(big_x, big_y);

    // The local coordinates determine the next required board.
    //
    // Example:
    // Playing at local (1, 2) sends the opponent to
    // small board (1, 2).

    if (is_small_board_available(small_x, small_y))
    {
        forced_x = small_x;
        forced_y = small_y;
    }
    else
    {
        // The destination board is already completed.
        // The opponent may choose any available board.
        forced_x = -1;
        forced_y = -1;
    }

    return true;
}

// ------------------------------------------------------------
// Undo move
// ------------------------------------------------------------

bool UltimateXOBoard::undo_move(
    const bgf::Move<char> &move)
{
    if (history.empty())
        return false;

    const MoveState &state = history.back();

    int x = move.get_x();
    int y = move.get_y();

    char symbol = move.get_symbol();

    // Only undo the most recent matching move.
    if (state.x != x ||
        state.y != y ||
        state.symbol != symbol)
    {
        return false;
    }

    int big_x = x / 3;
    int big_y = y / 3;

    int small_x = x % 3;
    int small_y = y % 3;

    if (!small_boards[big_x][big_y].undo_move(
            small_x,
            small_y))
    {
        return false;
    }

    // Restore macro-board cell.
    update_big_board(big_x, big_y);

    // Restore previous forced-board state.
    forced_x = state.previous_forced_x;
    forced_y = state.previous_forced_y;

    history.pop_back();

    --n_moves;

    return true;
}

// ------------------------------------------------------------
// Big board win
// ------------------------------------------------------------

bool UltimateXOBoard::is_win(
    const bgf::Player<char> &player) const
{
    char symbol = player.get_symbol();

    for (int i = 0; i < 3; ++i)
    {
        // Rows and columns.
        if (
            (macro_board[i][0] == symbol &&
             macro_board[i][1] == symbol &&
             macro_board[i][2] == symbol) ||

            (macro_board[0][i] == symbol &&
             macro_board[1][i] == symbol &&
             macro_board[2][i] == symbol))
        {
            return true;
        }
    }

    // Diagonals.
    return (macro_board[0][0] == symbol &&
            macro_board[1][1] == symbol &&
            macro_board[2][2] == symbol) ||

           (macro_board[0][2] == symbol &&
            macro_board[1][1] == symbol &&
            macro_board[2][0] == symbol);
}

// ------------------------------------------------------------
// Big board draw
// ------------------------------------------------------------

bool UltimateXOBoard::is_draw(
    const bgf::Player<char> &player) const
{
    bgf::Player<char> x_probe(
        "X",
        'X',
        bgf::PlayerType::AI);

    bgf::Player<char> o_probe(
        "O",
        'O',
        bgf::PlayerType::AI);

    if (is_win(x_probe) || is_win(o_probe))
        return false;

    // Every small board must be completed.
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            if (macro_board[i][j] == BLANK)
                return false;
        }
    }

    return true;
}

// ------------------------------------------------------------
// Game over
// ------------------------------------------------------------

bool UltimateXOBoard::is_game_over() const
{
    bgf::Player<char> x_probe(
        "X",
        'X',
        bgf::PlayerType::AI);

    bgf::Player<char> o_probe(
        "O",
        'O',
        bgf::PlayerType::AI);

    return is_win(x_probe) ||
           is_win(o_probe) ||
           is_draw(x_probe);
}

// ------------------------------------------------------------
// Clone
// ------------------------------------------------------------

std::unique_ptr<bgf::Board<char>>
UltimateXOBoard::clone() const
{
    return std::make_unique<UltimateXOBoard>(*this);
}

// ------------------------------------------------------------
// Valid moves
// ------------------------------------------------------------

std::vector<bgf::Move<char>>
UltimateXOBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    if (is_game_over())
        return moves;

    int start_x = 0;
    int end_x = 2;

    int start_y = 0;
    int end_y = 2;

    // If a board is forced, restrict moves to that board.
    if (forced_x != -1 &&
        is_small_board_available(forced_x, forced_y))
    {
        start_x = end_x = forced_x;
        start_y = end_y = forced_y;
    }

    for (int bx = start_x; bx <= end_x; ++bx)
    {
        for (int by = start_y; by <= end_y; ++by)
        {
            if (!is_small_board_available(bx, by))
                continue;

            auto small_moves =
                small_boards[bx][by].get_valid_moves(symbol);

            for (const auto &move : small_moves)
            {
                int global_x = bx * 3 + move.get_x();
                int global_y = by * 3 + move.get_y();

                moves.emplace_back(
                    global_x,
                    global_y,
                    symbol);
            }
        }
    }

    return moves;
}

// ------------------------------------------------------------
// Accessors
// ------------------------------------------------------------

const SmallBoard &UltimateXOBoard::get_small_board(
    int x,
    int y) const
{
    return small_boards[x][y];
}

int UltimateXOBoard::get_forced_x() const
{
    return forced_x;
}

int UltimateXOBoard::get_forced_y() const
{
    return forced_y;
}

// ------------------------------------------------------------
// Ultimate board evaluation
// ------------------------------------------------------------

int UltimateXOBoard::evaluate(char symbol) const
{
    char opponent = (symbol == 'X') ? 'O' : 'X';

    static constexpr int lines[8][3][2] =
        {
            {{0, 0}, {0, 1}, {0, 2}},
            {{1, 0}, {1, 1}, {1, 2}},
            {{2, 0}, {2, 1}, {2, 2}},

            {{0, 0}, {1, 0}, {2, 0}},
            {{0, 1}, {1, 1}, {2, 1}},
            {{0, 2}, {1, 2}, {2, 2}},

            {{0, 0}, {1, 1}, {2, 2}},
            {{0, 2}, {1, 1}, {2, 0}}};

    int score = 0;

    // ========================================================
    // 1. Evaluate macro board.
    // ========================================================

    for (const auto &line : lines)
    {
        int own = 0;
        int enemy = 0;
        bool blocked = false;

        for (const auto &cell : line)
        {
            char value = macro_board[cell[0]][cell[1]];

            if (value == symbol)
                ++own;

            else if (value == opponent)
                ++enemy;

            else if (value == DRAW)
                blocked = true;
        }

        // Drawn cells and mixed-symbol lines cannot win.
        if (blocked || (own > 0 && enemy > 0))
            continue;

        if (own == 2)
            score += 1000;

        else if (own == 1)
            score += 100;

        if (enemy == 2)
            score -= 1000;

        else if (enemy == 1)
            score -= 100;
    }

    // ========================================================
    // 2. Evaluate micro boards.
    // ========================================================

    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            const SmallBoard &small = small_boards[i][j];

            if (small.is_finished())
                continue;

            int strategic_weight = 0;

            // Count macro winning lines containing this cell.
            for (const auto &line : lines)
            {
                for (const auto &cell : line)
                {
                    if (cell[0] == i && cell[1] == j)
                    {
                        ++strategic_weight;
                        break;
                    }
                }
            }

            score += small.evaluate(symbol) *
                     strategic_weight * 2;
        }
    }

    return score;
}

// ============================================================
// MINIMAX PLAYER
// ============================================================

UltimateXOMinimaxPlayer::UltimateXOMinimaxPlayer(
    std::string name,
    char symbol)
    : bgf::Player<char>(
          std::move(name),
          symbol,
          bgf::PlayerType::AI)
{
}

// ------------------------------------------------------------
// Opponent symbol
// ------------------------------------------------------------

char UltimateXOMinimaxPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

// ------------------------------------------------------------
// Minimax with alpha-beta pruning
// ------------------------------------------------------------

int UltimateXOMinimaxPlayer::minimax(
    UltimateXOBoard &sim_board,
    int depth,
    int alpha,
    int beta,
    bool is_maximizing) const
{
    bgf::Player<char> self_probe(
        name,
        symbol,
        bgf::PlayerType::AI);

    bgf::Player<char> opp_probe(
        "Opponent",
        opponent_symbol(),
        bgf::PlayerType::AI);

    // ========================================================
    // Terminal states
    // ========================================================

    if (sim_board.is_win(self_probe))
        return 100000 - depth * 100;

    if (sim_board.is_win(opp_probe))
        return -100000 + depth * 100;

    if (sim_board.is_draw(self_probe))
        return 0;

    // ========================================================
    // Depth limit
    // ========================================================

    constexpr int MAX_DEPTH = 4;

    if (depth >= MAX_DEPTH)
        return sim_board.evaluate(symbol);

    // ========================================================
    // Generate moves
    // ========================================================

    char current_symbol =
        is_maximizing ? symbol : opponent_symbol();

    auto moves =
        sim_board.get_valid_moves(current_symbol);

    if (moves.empty())
        return sim_board.evaluate(symbol);

    // ========================================================
    // Maximizing player
    // ========================================================

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();

        for (const auto &move : moves)
        {
            if (!sim_board.update_board(move))
                continue;

            int score = minimax(
                sim_board,
                depth + 1,
                alpha,
                beta,
                false);

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);

            alpha = std::max(alpha, best_score);

            // Alpha-beta cutoff.
            if (beta <= alpha)
                break;
        }

        return best_score;
    }

    // ========================================================
    // Minimizing player
    // ========================================================

    else
    {
        int best_score = std::numeric_limits<int>::max();

        for (const auto &move : moves)
        {
            if (!sim_board.update_board(move))
                continue;

            int score = minimax(
                sim_board,
                depth + 1,
                alpha,
                beta,
                true);

            sim_board.undo_move(move);

            best_score = std::min(best_score, score);

            beta = std::min(beta, best_score);

            // Alpha-beta cutoff.
            if (beta <= alpha)
                break;
        }

        return best_score;
    }
}

// ------------------------------------------------------------
// Choose move
// ------------------------------------------------------------

std::optional<bgf::Move<char>>
UltimateXOMinimaxPlayer::choose_move()
{
    const bgf::Board<char> *board_ptr =
        this->get_board_ptr();

    if (!board_ptr)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned_board =
        board_ptr->clone();

    if (!cloned_board)
        return std::nullopt;

    auto *sim_board =
        dynamic_cast<UltimateXOBoard *>(cloned_board.get());

    if (!sim_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> candidates =
        sim_board->get_valid_moves(symbol);

    if (candidates.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> best_move = std::nullopt;

    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto &move : candidates)
    {
        if (!sim_board->update_board(move))
            continue;

        int score = minimax(
            *sim_board,
            1,
            alpha,
            beta,
            false);

        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }

        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ============================================================
// CONSOLE UI
// ============================================================

UltimateXOConsoleUI::UltimateXOConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

// ------------------------------------------------------------
// Setup players
// ------------------------------------------------------------

std::array<std::shared_ptr<bgf::Player<char>>, 2>
UltimateXOConsoleUI::setup_players()
{
    auto create_player =
        [this](
            const std::string &label,
            char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:

            return std::make_shared<bgf::RandomPlayer<char>>(
                name,
                symbol);

        case bgf::PlayerType::AI:

            return std::make_shared<UltimateXOMinimaxPlayer>(
                name,
                symbol);

        case bgf::PlayerType::HUMAN:
        default:

            return std::make_shared<bgf::Player<char>>(
                name,
                symbol,
                bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

// ------------------------------------------------------------
// Human move
// ------------------------------------------------------------

std::optional<bgf::Move<char>>
UltimateXOConsoleUI::get_human_move(
    const bgf::Player<char> &player)
{
    std::cout << "\n"
              << player.get_name()
              << " (" << player.get_symbol() << ")\n";

    const bgf::Board<char> *base =
        player.get_board_ptr();

    const auto *game_board =
        dynamic_cast<const UltimateXOBoard *>(base);

    if (!game_board)
        return std::nullopt;

    int board_x = game_board->get_forced_x();
    int board_y = game_board->get_forced_y();

    // If no board is forced, let the player choose one.
    if (board_x == -1)
    {
        std::cout
            << "\nYou can play in any available small board.\n";

        while (true)
        {
            std::cout << "Choose a small board (x y): ";

            if (!(std::cin >> board_x >> board_y))
            {
                std::cin.clear();
                std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(),
                    '\n');

                std::cout << "Invalid input. Enter two numbers.\n";
                continue;
            }

            if (board_x < 0 || board_x > 2 ||
                board_y < 0 || board_y > 2)
            {
                std::cout << "Coordinates must be between 0 and 2.\n";
                continue;
            }

            const SmallBoard &selected =
                game_board->get_small_board(board_x, board_y);

            if (selected.is_finished())
            {
                std::cout << "That small board is already finished.\n";
                continue;
            }

            break;
        }
    }
    else
    {
        std::cout
            << "\nYou must play in small board ("
            << board_x << ", " << board_y << ").\n";
    }

    // Ask only for the cell coordinates.
    int cell_x, cell_y;

    while (true)
    {
        std::cout << "Choose a cell (x y): ";

        if (!(std::cin >> cell_x >> cell_y))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n');

            std::cout << "Invalid input. Enter two numbers.\n";
            continue;
        }

        if (cell_x < 0 || cell_x > 2 ||
            cell_y < 0 || cell_y > 2)
        {
            std::cout << "Coordinates must be between 0 and 2.\n";
            continue;
        }

        if (game_board->get_small_board(
                          board_x, board_y)
                .get_cell(cell_x, cell_y) != ' ')
        {
            std::cout << "That cell is already occupied. Try again.\n";
            continue;
        }

        break;
    }

    // Convert small-board and cell coordinates to global coordinates.
    int global_x = board_x * 3 + cell_x;
    int global_y = board_y * 3 + cell_y;

    return bgf::Move<char>(
        global_x,
        global_y,
        player.get_symbol());
}

// =======================================

std::string UltimateXOBoard::get_forced_board_message() const
{
    if (forced_x == -1)
        return "You can play in ANY available small board.";

    return "You must play in small board (" +
           std::to_string(forced_x) + ", " +
           std::to_string(forced_y) + ").";
}