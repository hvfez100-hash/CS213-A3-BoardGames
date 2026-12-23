#include "Pyramid.h"

#include <algorithm>
#include <iostream>
#include <limits>

// ==================== PyramidBoard ====================
// The pyramid in 3x5 and the cells outside the pyramid are marked as #
PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, BLANK) {
    board[0][0] = '#';
    board[0][1] = '#';
    board[0][3] = '#';
    board[0][4] = '#';

    board[1][0] = '#';
    board[1][4] = '#';
}
// Place a symbol if the cell in bounds and empty, if not, return fasle
bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}
// Empties a played cell
bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == '#') {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}
// Player wins with 3 of their symbols in a line
bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
// Horizontal Lines wins checking
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j ) {
            if (board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s){
            return true;
            }
        }
    }
    // Vertical line through the middle columns only win
    if (board[0][2] == s && board[1][2] == s && board[2][2] == s) {
        return true;
    }
    // The two diagonals going down from the top of the pyramid win
    return (board[0][2] == s && board[1][1] == s && board[2][0] == s) ||
        (board[0][2] == s && board[1][3] == s && board[2][4] == s);
}
// True when all playable cells are filled and this player didn't win
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}
// Copies the board so AI can try moves without changing the original board
std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}
// Get empty cells that are valid moves
std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== PyramidMinimaxPlayer ====================
// Computer player that searches the whole game tree using minimax
PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}
// Returns the other player's symbol
char PyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Scores a position from this player's point of view:
// positive means winning, negative means losing, 0 means draw
int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    // Temporary players, needed because is_win() takes a Player
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Subtracting depth makes the AI prefer faster wins and slower losses
    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    // Our turn: pick the highest score
    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    // Opponent's turn: assume they pick the lowest score
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}
// Tries every legal move and returns the one with the best minimax score
std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== PyramidConsoleUI ====================
// Console interface for Pyramid Tic-Tac-Toe
PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}
// Asks for players' names and types
std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<PyramidMinimaxPlayer>(name, symbol);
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

// Reads a row and column, repeating until they are in the range and a valid cell
std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const bgf::Board<char>* board = player.get_board_ptr();
    int x, y;
    while (true) {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter x (0 to 2) and y (0 to 4): ";

        while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter two numbers between 0 and 2 for x and between 0 and 4 for y: ";
        }
        if (board && board->get_cell(x, y) == '#') {
            std::cout << "That cell isn't part of the pyramid, play another.\n";
            continue;
        }
        break;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}