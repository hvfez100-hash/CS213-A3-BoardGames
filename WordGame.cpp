#include "WordGame.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <fstream>
#include <cctype>

//Creating a 3x3 board and initializing each cell as a BLANK (' ').
WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
    std::ifstream file("dic.txt");//Opens the dic.txt file.
    std::string w;
    while (file >> w)//Reading the file's words.
    {
        words.insert(w);//Copies the word into the set until the words ends in the dic.txt.
    }
}
//Placing the letter and incrementing the number of moves.
bool WordBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    //Taking the letter and turns it into capital, it is useful for the GUI.
    char letter = std::toupper (static_cast<unsigned char>(move.get_symbol()));

    //Checking the validity of the cell if the cell is outside the board or is not empty.
    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    //Checking the validity of the letter.
    if(letter < 'A' || letter > 'Z')
    {
        return false;
    }

    //Places the symbol if the cell is valid and empty.
    board[x][y] = letter;

    //n_moves is increased so that the board knows when move 9 is reached.
    ++n_moves;
    return true;
}

//Used by the AI.
bool WordBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    //Checking the validity of the cell if the cell is outside the board or is empty.
    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    //Clears a cell.
    board[x][y] = BLANK;

    //n_moves is decreased so that the AI undo the moves it tried while searching.
    --n_moves;
    return true;
}


bool WordBoard::is_word(char x, char y, char z) const
{
    //An empty cell can not be part of a word.
    if(x == BLANK || y == BLANK || z == BLANK) return false;

    //Returns true if the three letters make a valid word.
    return words.count(std::string{x, y, z}) > 0;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const
{

    for (int i = 0; i < 3; ++i)
    {
        if (is_word(board[i][0], board[i][1], board[i][2]) ||//Checking the three rows.
                is_word(board[0][i], board[1][i], board[2][i]))//Checking the three columns.
        {
            return true;
        }
    }

    //Checking the two diagonals.
    return is_word(board[0][0], board[1][1], board[2][2]) ||
           is_word(board[0][2], board[1][1], board[2][0]);
}

//The number of moves finished and there is no winner.
bool WordBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && !is_win(player);
}

//Returns a copy of this board and the words set. The AI plays on the copy so the real
//game is never changed while it thinks.
std::unique_ptr<bgf::Board<char>> WordBoard::clone() const
{
    return std::make_unique<WordBoard>(*this);
}

//Returns one move for every empty cell.
//The random player and the AI both use this list.
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                for (char l = 'A'; l <= 'Z'; ++l)
                    moves.emplace_back(i, j, l);
            }
        }
    }
    return moves;
}


//Creates a computer player of type AI.
WordMinimaxPlayer::WordMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}
//the AI imagining its next move.
int WordMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const
{
    //A word on the board means the player who made the last move has won.
    //is_maximizing == true means it is the AI's turn now, so the opponent moved last and the AI lost.
    if (sim_board.is_win(*this)) return is_maximizing ? depth - 10 : 10 - depth;
    if (sim_board.is_draw(*this)) return 0;

    //Looked far enough ahead and nobody has a word yet then no result known, so the score is neutral.
    if (depth == MAX_DEPTH) return 0;

    //The letter is chosen by the move itself, so the symbol is not needed to list moves.
    if (is_maximizing)
    {
        //Start with the lowest possible integer. The AI wants the highest score,
        //so any real score will beat this starting value and replace it.
        int best_score = std::numeric_limits<int>::min();

        //Loop over every legal move.
        for (const auto& move : sim_board.get_valid_moves(this->symbol))
        {
            //Trying the move.
            sim_board.update_board(move);

            //Asking minimax how good the position is after this move then
            //keeping the highest score for the AI.
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));

            //Taking the move back.
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else//Opponent's turn.
    {
        //Start with the highest possible integer. The opponent wants the worst result for the AI,
        //so any real score will beat this and replace it.
        int best_score = std::numeric_limits<int>::max();

        //Loop over every legal move.
        for (const auto& move : sim_board.get_valid_moves(this->symbol))
        {
            //Trying the move.
            sim_board.update_board(move);

            //Asking minimax how good the position is after this move then
            //keeping the lowest score, because the opponent picks the move that is worst for the AI.
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));

            //Taking the move back.
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

//Choosing the best move for the AI by trying each cell on the copy board
//and asking the minimax how good is the position afterwards.
std::optional<bgf::Move<char>> WordMinimaxPlayer::choose_move()
{
    const bgf::Board<char>* board = this->get_board_ptr();

    //No board connected.
    if (!board) return std::nullopt;

    //Working on the copy.
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates)
    {
        //AI move.
        sim_board->update_board(move);

        //Opponent's move.
        int score = minimax(*sim_board, 0, false);

        //Restoring the copy.
        sim_board->undo_move(move);

        //Keeping the first best move.
        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

//Asks for each player's name and type and creates the player.
std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, char No) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, No);
        case bgf::PlayerType::AI:
            return std::make_shared<WordMinimaxPlayer>(name, No);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, No, bgf::PlayerType::HUMAN);
        }
    };

    return
    {
        //The labels 1 and 2 only tell the players apart.
        create_player("Player 1", 1),
        create_player("Player 2", 2)
    };
}

//Reading the row and column (0 to 2) and a letter of a human move and checking its validity.
std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name() << " enter x and y (0 to 2), and a letter (A-Z): ";

    //The loop repeats until the input is a valid pair.
    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||

            //If the letter is in lowercase it turns it to uppercase which is the valid version.
            (letter = std::toupper(static_cast<unsigned char>(letter))) < 'A' || letter > 'Z')
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2, and a letter between A and Z: ";
    }

    return bgf::Move<char>(x, y, letter);
}
