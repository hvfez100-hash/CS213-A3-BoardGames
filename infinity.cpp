#include "infinity.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== infinityBoard ====================

// Initializes a 3x3 board with all cells empty
infinityBoard::infinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// Places the player's mark and tracks its position
bool infinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Rejects moves outside the board or into occupied cells
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;

    // Selects the move history belonging to the current player
    auto& turns = (sym == 'X') ? x_turns : o_turns;
    turns.push_back({x,y});

    // Removes the oldest mark when the player exceeds the turn limit
    if (static_cast<int>(turns.size()) > max_turns)
    {
    std::pair<int,int> old_sym = turns.front();

    turns.pop_front();
    board[old_sym.first][old_sym.second] = BLANK;
    }
    ++n_moves;
    return true;
}

// Undo functionality is not implemented for this game
bool infinityBoard::undo_move(const bgf::Move<char>& move) {
   return false;
}


// Checks all rows, columns, and diagonals for a winning line
bool infinityBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

// Draw conditions are not implemented for this game
bool infinityBoard::is_draw(const bgf::Player<char>& player) const {
    return false;
}

// Creates an independent copy of the current board
std::unique_ptr<bgf::Board<char>> infinityBoard::clone() const {
    return std::make_unique<infinityBoard>(*this);
}

// Collects all empty cells as possible moves
std::vector<bgf::Move<char>> infinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// ==================== infinityConsoleUI ====================


// Initializes the console interface for a 3x3 board
infinityConsoleUI::infinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Creates both players and assigns X and O symbols
std::array<std::shared_ptr<bgf::Player<char>>, 2> infinityConsoleUI::setup_players() {

    // Creates a player based on the selected player type
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);


        // Selects the appropriate player implementation.
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Reads the human player's move from the console
std::optional<bgf::Move<char>> infinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";


    // Repeats input until valid coordinates are entered
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    // Creates a move using the validated coordinates and player symbol
    return bgf::Move<char>(x, y, player.get_symbol());
}