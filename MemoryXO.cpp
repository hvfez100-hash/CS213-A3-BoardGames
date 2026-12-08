#include "MemoryXO.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
}

// We update the board normally since we only need to manipulate the display and not the actual board.
bool MemoryBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Undoing a move on the board
bool MemoryBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Checks for wins on the board itself by checking the rows, columns, and diagonals.
bool MemoryBoard::is_win(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) || // Rows
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))   // Columns
        {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) || // Diagonals
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

// Checks if all of the markers are placed on the board
// which means that no one has won and that there are no other legal moves!
bool MemoryBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

// Returns a pointer to the board which is used when the AI is trying to simulate the
// game and make a decision on what move to make.
std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const
{
    return std::make_unique<MemoryBoard>(*this);
}

// Returns a vector of all the valid moves that can be made on the board by
// checking for empty cells and returning them as moves.
std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// Instead of normally returning the board itself directly,
// it returns a manipulated version to hide all the markers on the board.
std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const
{
    auto display = board;
    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (display[i][j] != BLANK)
            {
                // display[i][j] = BLANK;
                display[i][j] = '*'; // Hide the symbol for display purposes
            }
        }
    }
    return display;
}

// ==================== MemoryMinimaxPlayer ====================
/*
MemoryMinimaxPlayer::MemoryMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

// Returns the symbol of the opponent player based on the current player's symbol.
char MemoryMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

// The minimax function recursively evaluates the game tree to determine the best move for the AI player.
int MemoryMinimaxPlayer::minimax(bgf::Board<char> &sim_board, int depth, bool is_maximizing) const
{
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
        return 10 - depth;
    if (sim_board.is_win(opp_probe))
        return depth - 10;
    if (sim_board.is_draw(self_probe))
        return 0;

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();
        for (const auto &move : sim_board.get_valid_moves(this->symbol))
        {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();
        for (const auto &move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

// The choose_move function uses the minimax algorithm to select the best move for the AI player.
std::optional<bgf::Move<char>> MemoryMinimaxPlayer::choose_move()
{
    const bgf::Board<char> *board = this->get_board_ptr();
    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}
*/

// ==================== MemoryConsoleUI ====================

// The MemoryConsoleUI class provides a console-based user interface for the Memory game,
// allowing players to set up their names and types, and to input their moves.
MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

// The setup_players function prompts the user to set up two players,
// allowing them to choose between human, random computer, or smart AI players.
std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players()
{
    auto create_player = [this](const std::string &label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            // return std::make_shared<MemoryMinimaxPlayer>(name, symbol); // Instead of using the MemoryMinimaxPlayer, we can use a RandomPlayer for now.
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

// The get_human_move function prompts the human player to input their move
// coordinates (x, y) and returns a Move object representing that move.
std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
