#include "Diamond.h"
#include <utility>
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>

// ==================== DiamondBoard ====================

// Initializes a 7x7 board with all cells set to BLANK
DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLANK) {
}


// Checks whether a cell is outside the playable Diamond shape
bool DiamondBoard::is_out(int x, int y) {
    return ((x == 0 || x == 6) && y != 3) ||
           ((x == 1 || x == 5) && (y < 2 || y > 4)) ||
           ((x == 2 || x == 4) && (y == 0 || y == 6));
}

// Extracts the coordinates and symbol from the given move.
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Rejects moves with invalid coordinates, occupied cells,
    // or cells outside the Diamond shape
    if (!in_bounds(x, y) || board[x][y] != BLANK || is_out(x,y) ) {
        return false;
    }

    // Places the player's symbol and updates the move counter
    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Removes a previously played move and restores the board state
bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

// Validates the move before undoing it
 if (!in_bounds(x, y) || board[x][y] != move.get_symbol() || is_out(x , y) ) {
        return false;
}
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Gets the player's symbol for checking winning combinations
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

     

     // Tracks matching lines of three symbols
     bool Vertical_3 = false;
     bool Horizontal_3 = false;
     bool Main_diagonal_3 = false; 
     bool Secondary_diagonal_3 = false;  

    // Tracks matching lines of  four symbols
     bool Vertical_4 = false;  
     bool Horizontal_4 = false;      
     bool Main_diagonal_4 = false;    
     bool Secondary_diagonal_4 = false;  
     
// Checks 4 Consecutive vertical cells
for (int i = 0 ; i < 4 ; i++)
    for (int j = 0 ; j < 7 ; j++)
            if (board[i][j] == s && board[i+1][j] == s && board[i+2][j] == s && board[i+3][j] == s )
         Vertical_4 = true;

// Checks 4 horizontal Consecutive cells
for (int i = 0 ; i < 7 ; i++)
    for (int j = 0 ; j < 4 ; j++)
            if (board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s && board[i][j+3] == s )
         Horizontal_4 = true;

// Checks 4 Main Diagonal Consecutive Cells
for (int i = 0 ; i < 4 ; i++)
    for (int j = 0 ; j < 4 ; j++)
            if (board[i][j] == s && board[i+1][j+1] == s && board[i+2][j+2] == s && board[i+3][j+3] == s )
         Main_diagonal_4 = true;

// 4 Secondary Consecutive Diagonal Cells
for (int i = 0 ; i < 4 ; i++)
    for (int j = 3 ; j < 7 ; j++)
            if (board[i][j] == s && board[i+1][j-1] == s && board[i+2][j-2] == s && board[i+3][j-3] == s )
         Secondary_diagonal_4 = true;

// Checks 3 Consecutive vertical cells
for (int i = 0 ; i < 5 ; i++)
    for (int j = 0 ; j < 7 ; j++)
            if (board[i][j] == s && board[i+1][j] == s && board[i+2][j] == s)
         Vertical_3 = true;


// Checks 3 horizontal Consecutive cells
for (int i = 0 ; i < 7 ; i++)
    for (int j = 0 ; j < 5 ; j++)
            if (board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s)
         Horizontal_3 = true; 

         
// Checks 3 Main Diagonal Consecutive Cells   
for (int i = 0 ; i < 5 ; i++)
    for (int j = 0 ; j < 5 ; j++)
            if (board[i][j] == s && board[i+1][j+1] == s && board[i+2][j+2] == s)
         Main_diagonal_3 = true;

// Checks 3 Secondary Diagonal Consecutive Cells   
for (int i = 0 ; i < 5 ; i++)
    for (int j = 2 ; j < 7 ; j++)
            if (board[i][j] == s && board[i+1][j-1] == s && board[i+2][j-2] == s)
         Secondary_diagonal_3 = true;

// initiates 4 variables that contains all winning conditions 
bool Vertical =   (Vertical_4 && (Horizontal_3 || Main_diagonal_3 || Secondary_diagonal_3));
bool Horizontal = (Horizontal_4 && (Vertical_3 || Main_diagonal_3 || Secondary_diagonal_3));
bool Main_Diagonal = (Main_diagonal_4 && (Horizontal_3 || Vertical_3 || Secondary_diagonal_3));
bool Secondary_Diagonal = (Secondary_diagonal_4 && (Vertical_3 || Main_diagonal_3 || Horizontal_3));

// Returns true if any of these conditions is met
return (Vertical || Horizontal || Main_Diagonal || Secondary_Diagonal);
}


// Declares a draw when all 25 playable cells are filled
// and the player has not won
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}


// Creates and returns an independent copy of the current board
std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}


// Generates all legal moves for the given symbol by
// collecting empty cells inside the Diamond shape.
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {

if (!is_out(i,j) && board[i][j] == BLANK ) {
         moves.emplace_back(i, j, symbol);
    }

        }
    }




    
    return moves;
}

// ==================== DiamondMinimaxPlayer ====================

DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
    bool is_maximizing , int alpha , int beta) const {

    // Creates temporary player objects to check winning states
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Evaluates terminal states, rewarding AI wins,
    // penalizing losses, and assigning zero to draws
    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000;
    if (sim_board.is_draw(self_probe)) return 0;

    // Chooses the search limit from the number of empty cells when the search started
    // (more empty cells -> shallower search, so the AI stays fast)
    int empty_at_root = 25 - sim_board.get_n_moves() + depth + 1;
    int limit = 25;
    if (empty_at_root >= 22) limit = 4;
    else if (empty_at_root >= 18) limit = 5;
    else if (empty_at_root >= 14) limit = 6;
    else if (empty_at_root >= 10) limit = 8;

    // When the limit is reached, scores the board heuristically instead of searching deeper
    if (depth >= limit) {
        const char me = this->symbol;
        const char opp = opponent_symbol();
        int score = 0;

        // Value of a partially filled line (4-lines are worth more than 3-lines)
        auto value = [](int count, int len) {
            if (len == 4) return count == 3 ? 10 : count == 2 ? 3 : count == 1 ? 1 : 0;
            return count == 2 ? 5 : count == 1 ? 1 : 0;
        };

        // Scores one possible line that starts at (r, c) in direction (dr, dc)
        auto score_line = [&](int r, int c, int dr, int dc, int len) {
            if (!sim_board.in_bounds(r + (len - 1) * dr, c + (len - 1) * dc)) return;

            int mine = 0, theirs = 0;
            for (int k = 0; k < len; ++k) {
                int x = r + k * dr, y = c + k * dc;

                // A line passing through a cell outside the Diamond can never be completed
                if (DiamondBoard::is_out(x, y)) return;

                char cell = sim_board.get_cell(x, y);
                if (cell == me) ++mine;
                else if (cell == opp) ++theirs;
            }

            if (theirs == 0) score += value(mine, len);
            else if (mine == 0) score -= value(theirs, len);
        };

        for (int i = 0; i < 7; ++i) {
            for (int j = 0; j < 7; ++j) {
                for (int len = 3; len <= 4; ++len) {
                    score_line(i, j, 0, 1, len);    // horizontal
                    score_line(i, j, 1, 0, len);    // vertical
                    score_line(i, j, 1, 1, len);    // diagonal down-right
                    score_line(i, j, 1, -1, len);   // diagonal down-left
                }
            }
        }

        // Bonus for the central 3x3 block
        for (int i = 2; i <= 4; ++i) {
            for (int j = 2; j <= 4; ++j) {
                char cell = sim_board.get_cell(i, j);
                if (cell == me) score += 2;
                else if (cell == opp) score -= 2;
            }
        }
        return score;
    }

    // Returns the valid moves sorted from the center outwards (better pruning)
    auto ordered_moves = [&](char sym) {
        auto moves = sim_board.get_valid_moves(sym);
        std::sort(moves.begin(), moves.end(),
            [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                int da = std::abs(a.get_x() - 3) + std::abs(a.get_y() - 3);
                int db = std::abs(b.get_x() - 3) + std::abs(b.get_y() - 3);
                return da < db;
            });
        return moves;
    };

    // Maximizing turn: searches for the highest possible score
    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

        // Iterates through all available moves for the AI.
        for (const auto& move : ordered_moves(this->symbol)) {
            sim_board.update_board(move);

            // Recursively evaluates the opponent's response
            // and keeps the maximum score
            best_score = std::max(best_score, minimax(sim_board, depth + 1,
                false, alpha, beta));

            // Undoes the tested move to restore the previous board state
            sim_board.undo_move(move);

            // Updates alpha with the best score found by the maximizing player
            alpha = std::max(alpha, best_score);

            // Prunes unnecessary branches when alpha is greater than or equal to beta.
            if (alpha >= beta) break;
        }

        return best_score;
    }

    // Minimizing turn: searches for the lowest possible score
    else {
        int best_score = std::numeric_limits<int>::max();

        // Iterates through all available moves for the opponent.
        for (const auto& move : ordered_moves(opponent_symbol())) {
            sim_board.update_board(move);

            // Recursively evaluates the AI's response
            // and keeps the minimum score
            best_score = std::min(best_score, minimax(sim_board, depth + 1,
                true, alpha, beta));

            // Restores the board after evaluating the opponent's move
            sim_board.undo_move(move);

            // Updates beta and prunes branches that cannot improve the result
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }


}
std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();

    if (!board) return std::nullopt;

    // Creates a separate board copy for AI move simulations
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    // Collects all valid moves and handles the case of no available moves
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    // Evaluates each candidate move by simulating the opponent's
    // best possible responses using Minimax
    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


// ==================== DiamondConsoleUI ====================


// Initializes the Diamond console interface using the base ConsoleUI
DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}
// Creates and returns the two players participating in the game
std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {

    // Defines a reusable lambda for creating players based on their input
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {

        // Prompts the user to enter the player's name and type
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        // Creates a player about use choice : Random player , AI player , Human Player 
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);


        case bgf::PlayerType::AI:
            return std::make_shared<DiamondMinimaxPlayer>(name, symbol);


        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    // Creates both players using the same player-creation logic    
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Displays the current game board matrix in Diamond shape
void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {

    // Prevents displaying an empty or invalid board matrix
    if (matrix.empty() || matrix[0].empty()) return;
    
    // Adds indentation to each row to visually create the Diamond shape
    for (int i = 0; i < 7; i++) {
        if (i == 0 || i == 6)
            std::cout << "            ";
        else if (i == 1 || i == 5)
            std::cout << "        ";
        else if (i == 2 || i == 4)
            std::cout << "    ";

        // Skips cells outside the playable Diamond shape
        for (int j = 0; j < 7; j++) {

            if (DiamondBoard::is_out(i,j)) {
                continue;
            }
            // Prints each valid cell and formats the board for console display
            std::cout << "[" << matrix[i][j] << "] ";
        }

        std::cout << std::endl;
    }

    std::cout << std::endl;
}

// Retrieves the coordinates of a move from the human player
std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    // Prompts the current player to enter the move coordinates
    std::cout << std::endl << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 6): ";

        // Repeatedly validates that the user enters two coordinates
        // within the board boundaries
    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {

        // Clears input errors and discards invalid characters from the input line.
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        // Displays an error message and asks the user to retry
        std::cout << "Invalid input. Please enter two numbers between 0 and 6 : ";
    }

    // Creates and returns a move using the validated coordinates and player symbol
    return bgf::Move<char>(x, y, player.get_symbol());  
}
