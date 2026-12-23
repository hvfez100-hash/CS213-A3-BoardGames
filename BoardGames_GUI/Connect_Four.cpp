#include "Connect_Four.h"
#include <algorithm>
#include <limits>
#include <iostream>

// ==================== FIARBoard ====================

FIARBoard::FIARBoard()
    : bgf::Board<char>(6, 7, BLANK) // 6 Rows and 7 Columns
{
}

// For adding a move, we have to make the behavior of the markers to fall in its column,
// Meaning that the argument
bool FIARBoard::update_board(const bgf::Move<char> &move)
{
    int y = move.get_y();
    int x = -1; // Initialize to an invalid row as a safety check
    char sym = move.get_symbol();

    if ((y < 0 || y > 6)) // Check if the move is in bounds
    {
        return false;
    }

    if (board[0][y] != BLANK) // Check if the column has space in it for a new move by checking the top row in this column.
    {
        return false;
    }

    // When adding a move, we should make it acheive the effect of falling in the column.

    // For-loop to check the first free spot in the column
    // starting from bottom to top
    // Start at the bottom row (5) and move up to row 0
    for (int r = 5; r >= 0; r--)
    {
        if (board[r][y] == BLANK)
        {
            x = r; // Save the first free spot found
            break; // Stop immediately so we don't keep moving up
        }
    }

    if (x == -1)
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Undoing a move on the board
bool FIARBoard::undo_move(const bgf::Move<char> &move)
{
    int y = move.get_y(); // Get the column

    int x = -1; // Initialize to an invalid row as a safety check

    if ((y < 0 || y > 6)) // Check if the move is in bounds
    {
        return false;
    }

    // For-loop to check the first non-free spot in the column
    // starting from top to bottom
    // Start at the top row (0) and move down to row (5)
    for (int r = 0; r <= 5; r++)
    {
        if (board[r][y] != BLANK)
        {
            x = r; // Topmost piece in this column
            break; // Stop immediately once found
        }
    }

    // If x is still -1, the entire column was empty (nothing to undo)
    if (x == -1)
    {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FIARBoard::is_win(
    const bgf::Player<char> &player,
    const bgf::Move<char> &move) const
{
    char s = player.get_symbol();

    int x = move.get_x();
    int y = move.get_y();

    // The four directions:
    // Horizontal, vertical, main diagonal, counter-diagonal.
    const int directions[4][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}};

    for (const auto &direction : directions)
    {
        int dx = direction[0];
        int dy = direction[1];

        int count = 1; // Include the newly placed piece.

        // Check both directions along the same line.
        for (int sign : {-1, 1})
        {
            int r = x + dx * sign;
            int c = y + dy * sign;

            while (
                r >= 0 && r < rows &&
                c >= 0 && c < columns &&
                board[r][c] == s)
            {
                count++;

                r += dx * sign;
                c += dy * sign;
            }
        }

        if (count >= 4)
            return true;
    }

    return false;
}

// Checks for wins on the board itself by checking the rows, columns, and diagonals.
bool FIARBoard::is_win(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    // For the win condition, we are going to check after every new move from the postion of this move
    // Where we're going to check the row, column, and diagonal in sections of continuity of this marker, x or o.
    // Like till we encounter a blank or the other marker.

    // The other approach is to start checking for continuity by checking every row, column, and diagonal.

    // Rows
    for (int i = 0; i <= 5; i++)
    {
        auto row = board[i]; // The row
        int count = 0;
        for (int j = 0; j <= 6; j++) // Check from left to right
        {

            if (row[j] == s)
            {
                count += 1;
                if (count == 4)
                {
                    return true;
                }
            }
            else
            {
                count = 0; // reset the count
            }
        }
    }

    // Columns
    for (int i = 0; i <= 6; i++)
    {
        int count = 0;
        for (int j = 0; j <= 5; j++) // Check from top to bottom
        {

            if (board[j][i] == s) // The column is relative the outer loop, what changes is the row
            {
                count += 1;
                if (count == 4)
                {
                    return true;
                }
            }
            else
            {
                count = 0; // reset the count
            }
        }
    }

    // Diagonals

    // If you start from row n, then you have 6-n rows more to go!
    // ex: starting at row 0 means that you have 6 more rows to go and starting from row 6 means that you don't have any!
    // for the columns, you start from 0 till the number of rows needed or 6-n.

    // but to cover all of the diagonals, you'd have to do this once from right to left and another iteration from
    // left to right.

    // Note that only these rows are important --> 0,1,2 from left to right and 5,4,3 from right to left.
    // The rest of the diagonals don't even form a 4-lengthed consecutive sequence

    // Main diagonals (top-left to bottom-right)

    // First half: Left edge, starting from bottom to top.
    // Note that only rows 0, 1, and 2 are important.
    // Starting from row 3 or below cannot form a 4-length consecutive sequence.
    for (int i = 0; i <= 2; i++)
    {
        int count = 0;

        for (int x = 0; x < 6 - i; x++)
        {
            if (board[i + x][x] == s)
            {
                count += 1;

                if (count == 4)
                    return true;
            }
            else
            {
                count = 0;
            }
        }
    }

    // Second half: Top edge, starting from left to right.
    // Skip the first diagonal (column 0), since it is already covered
    // by the first loop.
    // Only columns 1, 2, and 3 can form a 4-length consecutive sequence.
    for (int i = 1; i <= 3; i++)
    {
        // J is the number of columns available from the current
        // starting column till the right edge.
        int j = 6 - i;

        // Track continuity.
        int count = 0;

        for (int x = 0; x <= 5 && x <= j; x++)
        {
            if (board[x][i + x] == s)
            {
                count += 1;

                if (count == 4)
                    return true;
            }
            else
            {
                count = 0; // Reset the count.
            }
        }
    }

    // Counter diagonals (top-right to bottom-left)

    // First half: Right edge, starting from bottom to top.
    // Note that only rows 0, 1, and 2 are important.
    // Starting from row 3 or below cannot form a 4-length consecutive sequence.
    for (int i = 0; i <= 2; i++)
    {
        int count = 0;

        for (int x = 0; x < 6 - i; x++)
        {
            if (board[i + x][6 - x] == s)
            {
                count += 1;

                if (count == 4)
                    return true;
            }
            else
            {
                count = 0;
            }
        }
    }

    // Second half: Top edge, starting from right to left.
    // Skip the first diagonal (column 6), since it is already covered
    // by the first loop.
    // Only columns 5, 4, and 3 can form a 4-length consecutive sequence.
    for (int i = 5; i >= 3; i--)
    {
        // J is the number of columns available from the current
        // starting column till the left edge.
        int j = i;

        // Track continuity.
        int count = 0;

        for (int x = 0; x <= 5 && x <= j; x++)
        {
            if (board[x][i - x] == s)
            {
                count += 1;

                if (count == 4)
                    return true;
            }
            else
            {
                count = 0; // Reset the count.
            }
        }
    }

    return false;
}

// Checks if all of the markers are placed on the board
// which means that no one has won and that there are no other legal moves!
bool FIARBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == (6 * 7) && !is_win(player);
}

// Returns a pointer to the board which is used when the AI is trying to simulate the
// game and make a decision on what move to make.
std::unique_ptr<bgf::Board<char>> FIARBoard::clone() const
{
    return std::make_unique<FIARBoard>(*this);
}

// Checks for the valid moves that could be played in the next turn and returning them as moves.
std::vector<bgf::Move<char>> FIARBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(7); // Max moves are 7 anyway unless a column is completely full but this guaruntees at least 7, which is the max.

    for (int j = 0; j < columns; ++j) // For each column
    {

        // We could just check if the top of the column is empty or no, but we will need to find the
        // actual move's position so that it can be used later in MinMax and etc as a valid move.
        for (int i = rows - 1; i >= 0; --i)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol); // Add the move
                break;                            // Stop immediately so we don't keep moving up
            }
        }
    }
    return moves;
}

// ==================== FIARMinmaxPlayer ====================

FIARMinmaxPlayer::FIARMinmaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char FIARMinmaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FIARBoard::evaluate(char ai_symbol) const
{
    char opp_symbol = (ai_symbol == 'X') ? 'O' : 'X';

    int score = 0;

    // Prefer controlling the center column.
    for (int r = 0; r < rows; r++)
    {
        if (board[r][3] == ai_symbol)
            score += 3;
        else if (board[r][3] == opp_symbol)
            score -= 3;
    }

    // Evaluate a group of four consecutive cells.
    auto evaluate_window = [&](char a, char b, char c, char d)
    {
        char window[4] = {a, b, c, d};

        int ai_count = 0;
        int opp_count = 0;
        int empty_count = 0;

        for (char cell : window)
        {
            if (cell == ai_symbol)
                ai_count++;
            else if (cell == opp_symbol)
                opp_count++;
            else
                empty_count++;
        }

        // AI opportunities.
        if (ai_count == 4)
            score += 100;
        else if (ai_count == 3 && empty_count == 1)
            score += 10;
        else if (ai_count == 2 && empty_count == 2)
            score += 4;

        // Opponent opportunities.
        if (opp_count == 4)
            score -= 100;
        else if (opp_count == 3 && empty_count == 1)
            score -= 12;
        else if (opp_count == 2 && empty_count == 2)
            score -= 4;
    };

    // Horizontal windows.
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c <= columns - 4; c++)
        {
            evaluate_window(
                board[r][c],
                board[r][c + 1],
                board[r][c + 2],
                board[r][c + 3]);
        }
    }

    // Vertical windows.
    for (int c = 0; c < columns; c++)
    {
        for (int r = 0; r <= rows - 4; r++)
        {
            evaluate_window(
                board[r][c],
                board[r + 1][c],
                board[r + 2][c],
                board[r + 3][c]);
        }
    }

    // Main diagonals.
    for (int r = 0; r <= rows - 4; r++)
    {
        for (int c = 0; c <= columns - 4; c++)
        {
            evaluate_window(
                board[r][c],
                board[r + 1][c + 1],
                board[r + 2][c + 2],
                board[r + 3][c + 3]);
        }
    }

    // Counter diagonals.
    for (int r = 0; r <= rows - 4; r++)
    {
        for (int c = 3; c < columns; c++)
        {
            evaluate_window(
                board[r][c],
                board[r + 1][c - 1],
                board[r + 2][c - 2],
                board[r + 3][c - 3]);
        }
    }

    return score;
}

int FIARMinmaxPlayer::minimax(
    FIARBoard &sim_board,
    int depth,
    int depth_limit,
    bool is_maximizing) const
{
    bgf::Player<char> self_probe(
        this->name,
        this->symbol,
        bgf::PlayerType::AI);

    bgf::Player<char> opp_probe(
        "Opponent",
        opponent_symbol(),
        bgf::PlayerType::HUMAN);

    // No valid moves means the board is full: draw.
    if (sim_board.get_valid_moves(this->symbol).empty())
        return 0;

    // Evaluate the position when the current iteration reaches its limit.
    if (depth >= depth_limit)
        return sim_board.evaluate(this->symbol);

    if (is_maximizing)
    {
        int best_score = std::numeric_limits<int>::min();

        for (const auto &move : sim_board.get_valid_moves(this->symbol))
        {
            sim_board.update_board(move);

            int score;

            if (sim_board.is_win(self_probe, move))
            {
                score = 1000 - (depth + 1);
            }
            else
            {
                score = minimax(
                    sim_board,
                    depth + 1,
                    depth_limit,
                    false);
            }

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return best_score;
    }
    else
    {
        int best_score = std::numeric_limits<int>::max();

        for (const auto &move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);

            int score;

            if (sim_board.is_win(opp_probe, move))
            {
                score = (depth + 1) - 1000;
            }
            else
            {
                score = minimax(
                    sim_board,
                    depth + 1,
                    depth_limit,
                    true);
            }

            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>> FIARMinmaxPlayer::choose_move()
{
    constexpr int MAX_DEPTH = 6;

    const bgf::Board<char> *board = this->get_board_ptr();

    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();

    FIARBoard *fiar_board =
        dynamic_cast<FIARBoard *>(sim_board.get());

    if (!fiar_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> candidates =
        fiar_board->get_valid_moves(this->symbol);

    if (candidates.empty())
        return std::nullopt;

    // Prefer center columns when searching moves.
    const int center_order[7] = {3, 2, 4, 1, 5, 0, 6};

    auto column_rank = [&](int column)
    {
        for (int i = 0; i < 7; i++)
        {
            if (center_order[i] == column)
                return i;
        }

        return 7;
    };

    std::stable_sort(
        candidates.begin(),
        candidates.end(),
        [&](const auto &a, const auto &b)
        {
            return column_rank(a.get_y()) < column_rank(b.get_y());
        });

    bgf::Player<char> self_probe(
        this->name,
        this->symbol,
        bgf::PlayerType::AI);

    std::optional<bgf::Move<char>> best_move = std::nullopt;

    // Iteratively increase the search depth.
    for (int current_depth = 1;
         current_depth <= MAX_DEPTH;
         current_depth++)
    {
        int iteration_best_score =
            std::numeric_limits<int>::min();

        std::optional<bgf::Move<char>> iteration_best_move =
            std::nullopt;

        // Search the previous iteration's best move first.
        std::vector<bgf::Move<char>> ordered_candidates = candidates;

        if (best_move.has_value())
        {
            auto previous_best = std::find_if(
                ordered_candidates.begin(),
                ordered_candidates.end(),
                [&](const auto &move)
                {
                    return move.get_y() == best_move->get_y();
                });

            if (previous_best != ordered_candidates.end())
            {
                std::iter_swap(
                    ordered_candidates.begin(),
                    previous_best);
            }
        }

        // Evaluate every possible root move at this depth.
        for (const auto &move : ordered_candidates)
        {
            fiar_board->update_board(move);

            int score;

            // Check for an immediate AI victory.
            if (fiar_board->is_win(self_probe, move))
            {
                score = 1000;
            }
            else
            {
                // Search the opponent's responses.
                score = minimax(
                    *fiar_board,
                    0,
                    current_depth,
                    false);
            }

            fiar_board->undo_move(move);

            if (score > iteration_best_score)
            {
                iteration_best_score = score;
                iteration_best_move = move;
            }
        }

        // Save the result only after completing the entire iteration.
        if (iteration_best_move.has_value())
            best_move = iteration_best_move;
    }

    return best_move;
}

// ==================== FIARConsoleUI ====================

// The FIARConsoleUI class provides a console-based user interface for the Memory game,
// allowing players to set up their names and types, and to input their moves.
FIARConsoleUI::FIARConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

// The setup_players function prompts the user to set up two players,
// allowing them to choose between human, random computer, or smart AI players.
std::array<std::shared_ptr<bgf::Player<char>>, 2> FIARConsoleUI::setup_players()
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
            return std::make_shared<FIARMinmaxPlayer>(name, symbol);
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
std::optional<bgf::Move<char>> FIARConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int y; // We only need the column argument in this game.
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 6): ";

    while (!(std::cin >> y) || y < 0 || y > 6) // 7 Columns
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }

    return bgf::Move<char>(0, y, player.get_symbol()); // We're going to pass the row argument as 0 since it has no usecase in this game.
}