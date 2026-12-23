#include "Misere.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== MisereBoard ====================

// Initializes a 3x3 board with all cells set to BLANK
MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// Extracts the coordinates and symbol from the given move
bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Rejects moves with out-of-bounds coordinates or occupied cells
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    // Places the player's symbol and increments the move counter
    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Retrieves the coordinates of the move to be undone
bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Validates the coordinates and symbol before undoing a move
    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) {
        return false;
    }

    // Removes the move and restores the previous board state
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Always returns false because completing a line causes a loss in Misere
bool MisereBoard::is_win(const bgf::Player<char>& player) const {
    return false;
}

// Retrieves the player's symbol to check for losing combinations
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Checks all rows and columns for three consecutive player symbols
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    // Checks both diagonals for three consecutive player symbols
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

// Declares a draw when all nine board cells are occupied
// and Losing Conditions are not be achieved
bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9  && !is_lose(player);
}

// Creates and returns an independent copy of the current board
std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

// Initializes a vector to store all available moves
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    // Collects and returns all empty cells as valid moves
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== MisereMinimaxPlayer ====================

// Initializes a Misere Minimax AI player
MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Returns the opponent's symbol
char MisereMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Recursively evaluates possible game states using Minimax
int MisereMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {

    // Creates temporary player objects for checking losing states
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Evaluates terminal states: rewards opponent losses,
    // penalizes AI losses, and assigns zero to draws
    if (sim_board.is_lose(self_probe)) return depth - 10;
    if (sim_board.is_lose(opp_probe)) return 10 - depth;
    if (sim_board.is_draw(self_probe)) return 0;

    // Maximizing turn: searches for the highest possible score
    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

        // Iterates through all available moves for the AI
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);

            // Evaluates the opponent's possible responses and keeps the maximum score
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));

            // Undoes the tested move to restore the previous board state
            sim_board.undo_move(move);
        }
        return best_score;
    }

    // Minimizing turn: searches for the lowest possible score
    else {
        int best_score = std::numeric_limits<int>::max();

        // Iterates through all available moves for the opponent
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);

            // Evaluates the AI's responses and keeps the minimum score
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));

            // Restores the board after evaluating the opponent's move
            sim_board.undo_move(move);
        }
        return best_score;
    }
}
 
// Retrieves the current game board
std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();

    // Returns no move if the board pointer is null
    if (!board) return std::nullopt;

    // Creates a separate simulation board and checks its validity
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    // Collects available moves and handles an empty candidate list
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    // Initializes the best score and best move before evaluation
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    // Tests each candidate move on the simulation board
    for (const auto& move : candidates) {
        sim_board->update_board(move);

        // Evaluates the candidate move by simulating future game states
        int score = minimax(*sim_board, 0, false);
        
        // Restores the simulation board before testing the next move
        sim_board->undo_move(move);

        // Updates the best move whenever a higher score is found
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== MisereConsoleUI ====================

// Initializes the Misere console interface
MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Creates and returns the two players participating in the game
std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {

    // Defines a reusable lambda for creating different player types
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {

        // Prompts the user for the player's name and type
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        // Creates a player about use choice : Random player , AI player , Human Player
        switch (type) {

        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);


        case bgf::PlayerType::AI:
            return std::make_shared<MisereMinimaxPlayer>(name, symbol);


        case bgf::PlayerType::HUMAN:


        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    // Creates both players using the shared player-creation logic
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Retrieves the move coordinates from the human player
std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    // Prompts the current player to enter two board coordinates
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

        // Validates that both coordinates are within the 3x3 board boundaries
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {

        // Clears input errors and discards invalid input characters
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        // Displays an error message and requests valid coordinates again
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    // Creates and returns a move using the validated coordinates
    return bgf::Move<char>(x, y, player.get_symbol());
}