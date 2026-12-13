#include "FourByFour_Tic_Tac_Toe.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>
#include <optional>
#include <cstdlib>

// ==================== FourByFourBoard ====================

// Starting layout: X and O alternate on the top row and on the bottom row,
// and the two middle rows are empty.
FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK)
{
    board[0][0] = 'O';
    board[0][1] = 'X';
    board[0][2] = 'O';
    board[0][3] = 'X';

    board[3][0] = 'X';
    board[3][1] = 'O';
    board[3][2] = 'X';
    board[3][3] = 'O';
}

// Moves one piece from its origin to the destination, but only if the move is legal.
// If anything is wrong we return false and leave the board untouched.
bool FourByFourBoard::update_board(const bgf::Move<char> &move)
{
    // In this game every move needs to say which piece is moving
    if (!move.has_origin()) {
        return false;
    }
    int x = move.get_x();
    int y = move.get_y();
    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    char sym = move.get_symbol();

    // Both cells must be on the board, the destination must be empty,
    // and the piece being moved must belong to the player moving it
    if (!in_bounds(x, y) || !in_bounds(from_x, from_y)|| board[x][y] != BLANK || board[from_x][from_y] != sym)
    {
        return false;
    }
    // only one step up, down, right, or left (No diagonal or jumping)
    if (std::abs(x - from_x) + std::abs(y - from_y) != 1) {
        return false;
    }
    board[x][y] = sym;
    ++n_moves;
    board[from_x][from_y] = BLANK;
    return true;
}

// Puts the piece back to its original position
bool FourByFourBoard::undo_move(const bgf::Move<char> &move)
{
    if (!move.has_origin()) {
        return false;
    }
    int x = move.get_x();
    int y = move.get_y();
    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
// Makes sure the destination and original positions are in bounds and the old spot is empty and the symbol can be moved to
    if (!in_bounds(x, y) || !in_bounds(from_x, from_y) || board[from_x][from_y] != BLANK || board[x][y] != move.get_symbol())
    {
        return false;
    }

    board[from_x][from_y] = board[x][y];
    board[x][y] = BLANK;
    --n_moves;
    return true;
}
// A player wins if 3 of their pieces are in a row(horizontal, vertical, or diagonal)
bool FourByFourBoard::is_win(const bgf::Player<char> &player) const {
    char s = player.get_symbol();
// Checks for horizontal or vertical wins
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 2; ++j)
        {
            if ((board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s) ||
                (board[j][i] == s && board[j+1][i] == s && board[j+2][i] == s))
            {
                return true;
            }
        }
    }
    // Checks for diagonal win
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            if ((board[i][j] == s && board[i+1][j+1] == s && board[i+2][j+2] == s) ||
                   (board[i][j+2] == s && board[i+1][j+1] == s && board[i+2][j] == s))
            {
                return true;
            }
        }
    }
    return false;
}

// No draw is ever reached
bool FourByFourBoard::is_draw(const bgf::Player<char> &player) const
{
    return false;
}

//Copied the whole board
std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const
{
    return std::make_unique<FourByFourBoard>(*this);
}

// Returns a vector of all the valid moves that can be made on the board by
// checking for empty cells and returning them as moves.
std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i< 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (board[i][j] == symbol) {
                if (in_bounds(i, j+1) && board[i][j+1] == BLANK ) {
                    moves.emplace_back(i, j+1, symbol, i, j);
                }
                if (in_bounds(i, j-1) && board[i][j-1] == BLANK) {
                    moves.emplace_back(i, j-1, symbol, i, j);
                }
                if (in_bounds(i+1, j) && board[i+1][j] == BLANK) {
                    moves.emplace_back(i+1, j, symbol, i, j);
                }
                if (in_bounds(i-1, j) && board[i-1][j] == BLANK) {
                    moves.emplace_back(i-1, j, symbol, i, j);
                }
                }
            }
        }
    return moves;
}



// ==================== FourByFourMinimaxPlayer ====================

namespace {
    constexpr int INF = 100000;
    constexpr int WIN_SCORE = 1000;
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char FourByFourMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Scores a position that isn't finished yet, from this player's point of view.
// Checks all 24 lines of 3 cells: lines where I have pieces and the opponent has none
// count for me, the reverse counts against me. Center cells get a small bonus.
int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& board) const
{
    const char me = this->symbol;
    const char opp = opponent_symbol();
    int score = 0;

    auto score_line = [&](int r, int c, int dr, int dc) {
        int mine = 0, theirs = 0;
        for (int k = 0; k < 3; ++k) {
            char cell = board.get_cell(r + k * dr, c + k * dc);
            if (cell == me) ++mine;
            else if (cell == opp) ++theirs;
        }
        if (theirs == 0) {
            if (mine == 2) score += 10;
            else if (mine == 1) score += 1;
        }
        else if (mine == 0) {
            if (theirs == 2) score -= 10;
            else if (theirs == 1) score -= 1;
        }
    };

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 2; ++j) {
            score_line(i, j, 0, 1);   // horizontal
            score_line(j, i, 1, 0);   // vertical
        }
    }
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            score_line(i, j, 1, 1);       // diagonal down-right
            score_line(i, j + 2, 1, -1);  // diagonal down-left
        }
    }

    for (int i = 1; i <= 2; ++i) {
        for (int j = 1; j <= 2; ++j) {
            char cell = board.get_cell(i, j);
            if (cell == me) score += 2;
            else if (cell == opp) score -= 2;
        }
    }
    return score;
}

// Minimax with alpha-beta pruning, limited to MAX_DEPTH moves ahead because
// this game has no draw and could otherwise go on forever.
int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta,
                                     bool is_maximizing,
                                     const bgf::Player<char>& self_probe,
                                     const bgf::Player<char>& opp_probe) const
{
    if (sim_board.is_win(self_probe))  return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe))   return depth - WIN_SCORE;
    if (sim_board.is_draw(self_probe)) return 0;

    if (depth >= MAX_DEPTH) return evaluate(sim_board);

    const char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);

    // A player with no legal move is blocked and loses
    if (moves.empty()) {
        return is_maximizing ? (depth - WIN_SCORE) : (WIN_SCORE - depth);
    }

    if (is_maximizing)
    {
        int best = -INF;
        for (const auto& move : moves)
        {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false, self_probe, opp_probe));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else
    {
        int best = INF;
        for (const auto& move : moves)
        {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true, self_probe, opp_probe));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

// Tries every legal move, scores each with minimax, and picks randomly
// among the best ones so the AI doesn't repeat the same shuffle every game.
std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move()
{
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int best_score = -INF;
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, -INF, INF, false, self_probe, opp_probe);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// ==================== FourByFourConsoleUI ====================

// The FourByFourConsoleUI class provides a console-based user interface for the FourByFour game,
// allowing players to set up their names and types, and to input their moves.
FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

// The setup_players function prompts the user to set up two players,
// allowing them to choose between human, random computer, or smart AI players.
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players()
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
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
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
// and returns a Move object representing that move.
std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int from_x, from_y;
    int x, y;
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter origin x and origin y (0 to 3): ";

    while (!(std::cin >> from_x >> from_y) || from_x < 0 || from_x > 3 || from_y < 0 || from_y > 3)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 3: ";
    }

    std::cout << "\n"
                  << player.get_name() << " (" << player.get_symbol()
                  << "), enter new x and new y (0 to 3): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 3 || y < 0 || y > 3)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 3: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol(), from_x, from_y);
}