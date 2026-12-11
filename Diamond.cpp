#include "Diamond.h"
#include <utility>
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

// Initializes a 5x5 board with all cells set to BLANK
DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

// Checks whether a cell is outside the playable Diamond shape
bool DiamondBoard::is_out(int x, int y) {
    return ((x == 0 || x == 4) && y != 2) ||
           ((x == 1 || x == 3) && (y == 0 || y == 4));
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


    if (!in_bounds(x, y) || board[x][y] != move.get_symbol() || is_out(x , y) ) {
        return false;
    }


    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Retrieves the player's symbol to check winning combinations
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

     // Checks whether the player has four consecutive Vertical symbols
     bool Vertical_4 = ((board[0][2] == s && board[1][2] == s &&
                         board[2][2] == s && board[3][2] == s ) || 
                        (board[4][2] == s && board[1][2] == s && 
                         board[2][2] == s && board[3][2] == s ));

     // Checks whether the player has four consecutive Horizontal symbols
     bool Horizontal_4 = ((board[2][0] == s && board[2][1] == s &&
                           board[2][2] == s && board[2][3] == s ) || 
                          (board[2][4] == s && board[2][1] == s && 
                           board[2][2] == s && board[2][3] == s ));

     // Initializes flags for detecting horizontal, vertical,
     // and diagonal three-symbol combinations
     bool Horizontal_3 = false;  
     bool Vertical_3 = false;      
     bool Main_diagonal= false;    
     bool Secondary_diagonal = false; 

     

       // Searches all rows for three consecutive matching symbols
    for (int i = 0 ; i < 5 ; i++)
    {
        for (int j = 0 ; j < 3 ; j++)
            {
              if(  board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s )
                Horizontal_3 = true;

            }
    }

     // Searches all columns for three consecutive matching symbols
    for (int i = 0 ; i < 3 ; i++)
    {
        for (int j = 0 ; j < 5 ; j++)
            {
              if(  board[i][j] == s && board[i+1][j] == s && board[i+2][j] == s )
              Vertical_3 = true;

            }
    }

     // Searches for three consecutive symbols along the Main diagonal
    for(int i = 0 ; i < 3 ; i++)
    {
        for (int j = 0; j < 3 ; j++)
            {
              if(  board[i][j] == s && board[i+1][j+1] == s && board[i+2][j+2] == s )
              Main_diagonal = true;

            }
    }

    // Searches for three consecutive symbols along the Secondary diagonal
    for(int i = 0 ; i < 3 ; i++)
    {
        for (int j = 2 ; j < 5 ; j++)
            {
              if(  board[i][j] == s && board[i+1][j-1] == s && board[i+2][j-2] == s )
              Secondary_diagonal = true;

            }
    }
// Determines win requirements by acheiving a four symbols Main line
// with an additional three symbols line or diagonal
return    (Vertical_4 && (Horizontal_3 || Main_diagonal || Secondary_diagonal)) 
        ||(Horizontal_4 && (Vertical_3 || Main_diagonal || Secondary_diagonal));
}


// Declares a draw when all 13 playable cells are filled
// and the player has not won
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 13 && !is_win(player);
}


// Creates and returns an independent copy of the current board
std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}


// Generates all legal moves for the given symbol by
// collecting empty cells inside the Diamond shape.
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(13 - n_moves);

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

// Initializes a Minimax AI player with its name and symbol
DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}


// Returns the opponent's symbol based on the AI's own symbol
char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}


// Recursively evaluates possible game states using
// Minimax with Alpha-Beta Pruning
int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
    bool is_maximizing , int alpha , int beta) const {

    // Creates temporary player objects to check winning states
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);


    // Evaluates terminal states, rewarding AI wins,
    // penalizing losses, and assigning zero to draws
    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;


    // Maximizing turn: searches for the highest possible score
    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

        // Iterates through all available moves for the AI.
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);

        // Recursively evaluates the opponent's response
        // and keeps the maximum score
            best_score = std::max(best_score, minimax(sim_board, depth + 1,
             false , alpha , beta));

             // Undoes the tested move to restore the previous board state
            sim_board.undo_move(move);

            // Updates alpha with the best score found by the maximizing player
            alpha = std::max(alpha , best_score);

            // Prunes unnecessary branches when alpha is greater than or equal to beta.
            if (alpha >= beta) break;
            
        }

        return best_score;
    }

    // Minimizing turn: searches for the lowest possible score

    else {
        int best_score = std::numeric_limits<int>::max();

        // Iterates through all available moves for the opponent.
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);

            // Recursively evaluates the AI's response
            // and keeps the minimum score
            best_score = std::min(best_score, minimax(sim_board, depth + 1,
            true , alpha , beta));

            // Restores the board after evaluating the opponent's move
            sim_board.undo_move(move);

            // Updates beta and prunes branches that cannot improve the result
            beta = std::min(beta , best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}
 // Retrieves the current game board without modifying it
std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();

    if (!board) return std::nullopt; // Returns no move if the AI is not connected to a board

    // Creates a separate board copy for AI move simulations
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    // Collects all valid moves and handles the case of no available moves
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    // Initializes the best score and best move before evaluation
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    
    // Evaluates each candidate move by simulating the opponent's
    // best possible responses using Minimax
    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0,false,std::numeric_limits<int>::min(),
    std::numeric_limits<int>::max());

        // Restores the simulated board before testing the next candidate
        sim_board->undo_move(move);

        // Updates the best move whenever a higher score is found
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;  // Returns the candidate move with the highest Minimax score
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
    for (int i = 0; i < 5; i++) {

        if (i == 0 || i == 4)
            std::cout << "        ";
        else if (i == 1 || i == 3)
            std::cout << "    ";

        // Skips cells outside the playable Diamond shape
        for (int j = 0; j < 5; j++) {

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
        << "), enter x and y (0 to 4): ";

        // Repeatedly validates that the user enters two coordinates
        // within the board boundaries
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {

        // Clears input errors and discards invalid characters from the input line.
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        // Displays an error message and asks the user to retry
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());  // Creates and returns a move using the validated coordinates and player symbol
}