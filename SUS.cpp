#include "SUS.h"
#include <iostream>
#include <limits>

// ==================== SUS BOARD ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
}

// Score getters

int SUSBoard::get_s_score() const
{
    return s_score;
}

int SUSBoard::get_u_score() const
{
    return u_score;
}

// Update the board and scores
bool SUSBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    board[x][y] = sym;
    ++n_moves;

    update_score(move);

    return true;
}

// Undoing a move on the board and also the score
bool SUSBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol())
        return false;

    // Recalculate the sequences created by this move.
    int sequences = count_sus_sequences(x, y);

    // Reverse the score changes.
    if (move.get_symbol() == 'S')
        s_score -= sequences;
    else
        u_score -= sequences;

    // Remove the marker.
    board[x][y] = BLANK;
    --n_moves;

    return true;
}

// Instead of normally checking if the user has won by completing a sequence
// We should now check instead if the game has no more moves, and then check who created the most sequences.
bool SUSBoard::is_win(
    const bgf::Player<char> &player) const
{
    if (!game_is_done())
        return false;

    char symbol = player.get_symbol();

    if (symbol == 'S')
        return s_score > u_score;

    return u_score > s_score;
}

// This checks if the a move creates a SUS sequence with respect to where it was placed so that it doesn't count
// previous sequences
int SUSBoard::count_sus_sequences(
    int x,
    int y) const
{
    int count = 0;

    // Check the rows and columns with respect to the move's position

    // Horizontal
    if (
        board[x][0] == 'S' &&
        board[x][1] == 'U' &&
        board[x][2] == 'S')
    {
        ++count;
    }

    // Vertical
    if (
        board[0][y] == 'S' &&
        board[1][y] == 'U' &&
        board[2][y] == 'S')
    {
        ++count;
    }

    // Check if the move lies on a diagonal and what diagonal

    // Main diagonal
    if (x == y &&
        board[0][0] == 'S' &&
        board[1][1] == 'U' &&
        board[2][2] == 'S')
    {
        ++count;
    }

    // Anti-diagonal
    if (x + y == 2 &&
        board[0][2] == 'S' &&
        board[1][1] == 'U' &&
        board[2][0] == 'S')
    {
        ++count;
    }

    return count;
}

void SUSBoard::update_score(
    const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    int sequences = count_sus_sequences(x, y);

    if (move.get_symbol() == 'S')
        s_score += sequences;
    else
        u_score += sequences;
}

bool SUSBoard::is_draw(
    const bgf::Player<char> &player) const
{
    return game_is_done() &&
           s_score == u_score;
}

// We need a function to check if the game has ended and if there are no more legal moves
// It doesn't conclude a winner yet, just checks if the game is done or not.
bool SUSBoard::game_is_done() const
{
    if (n_moves == 9)
    {

        return true;
    }
    return false;
}

// Returns a pointer to the board which is used when the AI is trying to simulate the
// game and make a decision on what move to make.
std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const
{
    return std::make_unique<SUSBoard>(*this);
}

// Returns a vector of all the valid moves that can be made on the board by
// checking for empty cells and returning them as moves.
std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve((3 * 3) - n_moves);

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

/////

// Evaluates the final score difference from the AI's perspective.
int SUSMinimaxPlayer::evaluate(const SUSBoard &sim_board) const
{
    int s_score = sim_board.get_s_score();
    int u_score = sim_board.get_u_score();

    // The AI always wants to maximize its own score difference.
    if (this->symbol == 'S')
        return s_score - u_score;

    return u_score - s_score;
}

// Searches all possible future moves until the game ends.
// The maximizing player is the AI, while the minimizing player is the opponent.
int SUSMinimaxPlayer::minimax(
    SUSBoard &sim_board,
    bool is_maximizing) const
{
    char current_symbol = is_maximizing
                              ? this->symbol
                              : opponent_symbol();

    // Get all possible moves for the current player.
    std::vector<bgf::Move<char>> valid_moves =
        sim_board.get_valid_moves(current_symbol);

    // If there are no valid moves, the game is over.
    // Evaluate the final score difference.
    if (valid_moves.empty())
        return evaluate(sim_board);

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();

        for (const auto &move : valid_moves)
        {
            // Simulate the AI's move.
            sim_board.update_board(move);

            // Let the opponent play next.
            int score = minimax(sim_board, false);

            // Undo the simulated move.
            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();

        for (const auto &move : valid_moves)
        {
            // Simulate the opponent's move.
            sim_board.update_board(move);

            // Let the AI play next.
            int score = minimax(sim_board, true);

            // Undo the simulated move.
            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move()
{
    // Get the original board.
    const bgf::Board<char> *board = this->get_board_ptr();

    if (!board)
        return std::nullopt;

    // Clone the board so that simulations don't affect the actual game.
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();

    // Convert the cloned board into a SUSBoard.
    SUSBoard *sus_board = dynamic_cast<SUSBoard *>(sim_board.get());

    if (!sus_board)
        return std::nullopt;

    // Get all available moves for the AI.
    std::vector<bgf::Move<char>> candidates =
        sus_board->get_valid_moves(this->symbol);

    if (candidates.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> best_move = std::nullopt;

    // Try every possible move.
    for (const auto &move : candidates)
    {
        // Simulate the AI's move.
        sus_board->update_board(move);

        // The opponent plays next, so we start by minimizing.
        int score = minimax(*sus_board, false);

        // Restore the board to its original state.
        sus_board->undo_move(move);

        // Keep the move that produces the best final score.
        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== MemoryConsoleUI ====================

// The MemoryConsoleUI class provides a console-based user interface for the Memory game,
// allowing players to set up their names and types, and to input their moves.
SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

// The setup_players function prompts the user to set up two players,
// allowing them to choose between human, random computer, or smart AI players.
std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players()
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
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
            ;
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player S", 'S'), // Set each player as an S or U.
        create_player("Player U", 'U')};
}

// The get_human_move function prompts the human player to input their move
// coordinates (x, y) and returns a Move object representing that move.
std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char> &player)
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