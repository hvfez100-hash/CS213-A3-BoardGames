#include "5x5Game.h"
#include <algorithm>
#include <iostream>
#include <limits>


//Creating a 5x5 board and initializing each cell as a BLANK (' ').
Board5x5::Board5x5()
    : bgf::Board<char>(5, 5, BLANK)
{
}

//Placing the symbol and incrementing the number of moves.
bool Board5x5::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    //Checking the validity of the cell if the cell is outside the board or is not empty.
    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    //Places the symbol if the cell is valid and empty.
    board[x][y] = sym;

    //n_moves is increased so that the board knows when move 24 is reached.
    ++n_moves;
    return true;
}

//Used by the AI.
bool Board5x5::undo_move(const bgf::Move<char>& move)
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

//Function for counting the sequences and checking them.
int Board5x5::count_sequences(char s) const
{
    int count=0; //Declaring and initializing a variable to count the number of three-in-a-rows found

    for (int r=0; r<5; ++r)       // Every row
    {
        for(int c=0; c<5; ++c)   // Every column
        {

            //Checking rows three to the right
            //((0,0),(0,1),(0,2) then (0,1),(0,2),(0,3) then (0,2),(0,3),(0,4) then increment the row and so on ...)
            if(c<=2 && board[r][c]==s && board[r][c+1]==s && board[r][c+2]==s)
                count++;

            //Checking columns three down
            //((0,0),(1,0),(2,0) then (0,1),(1,1),(2,1) then (0,2),(1,2),(2,2) then increment the row and so on ...)
            if(r<=2 && board[r][c]==s && board[r+1][c]==s && board[r+2][c]==s)
                count++;

            //Checking diagonals three from up to down rightward
            //((0,0),(1,1),(2,2) then (0,1),(1,2),(2,3) then (0,2),(1,3),(2,4) then increment the row and so on ...)
            if(r<=2 && c<=2 && board[r][c]==s && board[r+1][c+1]==s && board[r+2][c+2]==s)
                count++;

            //Checking diagonals three from up to down leftward
            //((0,2),(1,1),(2,0) then (0,3),(1,2),(2,1) then (0,4),(1,3),(2,2) then increment the row and so on ...)
            if(r<=2 && c>=2 && board[r][c]==s && board[r+1][c-1]==s && board[r+2][c-2]==s)
                count++;
        }
    }
    return count;
}

//It returns true when 24 moves have been played and the player who just moved
//has more sequences than the opponent.
bool Board5x5::is_win(const bgf::Player<char>& player) const
{
    return n_moves == 24 &&
           ((player.get_symbol()=='X' && count_sequences('X') > count_sequences('O')) ||
            (player.get_symbol()=='O' && count_sequences('X') < count_sequences('O')));

}
//It returns true when 24 moves have been played and the player who just moved
//has fewer sequences than the opponent.
//The engine then announces the opponent.
bool Board5x5::is_lose(const bgf::Player<char>& player) const
{
    return n_moves == 24 &&
           ((player.get_symbol()=='X' && count_sequences('X') < count_sequences('O')) ||
            (player.get_symbol()=='O' && count_sequences('X') > count_sequences('O')));
}

//The number of moves finished and there is no winner and both scores are equal.
bool Board5x5::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 24 && !is_win(player) && !is_lose(player) && count_sequences('X') == count_sequences('O');
}

//Returns a copy of this board. The AI plays on the copy so the real
//game is never changed while it thinks.
std::unique_ptr<bgf::Board<char>> Board5x5::clone() const
{
    return std::make_unique<Board5x5>(*this);
}

//Returns one move for every empty cell.
//The random player and the AI both use this list.
std::vector<bgf::Move<char>> Board5x5::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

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

//Creates a computer player of type AI.
MinimaxPlayer5x5::MinimaxPlayer5x5(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

//Returns the other player's symbol.
char MinimaxPlayer5x5::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

//Trying the possible moves a few steps ahead, then choosing the best score for the AI player.
//The board here is the copy used for the simulation, and depth is how many moves we already tried.
//Turning true or false for whose turn is being imagined now.
int MinimaxPlayer5x5::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const
{

    //dynamic_cast gives access to count_sequences, which only Board5x5 has.
    const Board5x5& b = dynamic_cast<const Board5x5&>(sim_board);


    //This is the Base case.
    //The game is over, or we looked far enough ahead.
    if (b.get_n_moves() == 24 || depth == MAX_DEPTH)

        //The score of a position = AI sequences - opponent's sequences.
        return b.count_sequences(this->symbol) - b.count_sequences(opponent_symbol());

    //Checking whose move is being simulated.
    char current = is_maximizing ? this->symbol : opponent_symbol();

    //Start with the worst possible value so any real score replaces it
    //lowest for AI (maximizing), highest for the opponent (minimizing).
    int best_score = is_maximizing ? std::numeric_limits<int>::min()
                     : std::numeric_limits<int>::max();

    for (const auto& move : sim_board.get_valid_moves(current))
    {

        //Trying the move.
        sim_board.update_board(move);

        //Letting the other side reply.
        int score = minimax(sim_board, depth + 1, !is_maximizing);

        //Taking the move back.
        sim_board.undo_move(move);

        //Keeping the highest score for the AI and the lowest for the opponent.
        best_score = is_maximizing ? std::max(best_score, score)
                     : std::min(best_score, score);
    }
    return best_score;
}

//Choosing the best move for the AI by trying each cell on the copy board
//and asking the minimax how good is the position afterwards.
std::optional<bgf::Move<char>> MinimaxPlayer5x5::choose_move()
{
    const bgf::Board<char>* board = this->get_board_ptr();

    //No board connected.
    if (!board) return std::nullopt;

    //Working on the copy.
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);

    //No empty cell.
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


ConsoleUI5x5::ConsoleUI5x5()
    : bgf::ConsoleUI<char>(3)
{
}

//Asks for each player's name and type and creates the player.
std::array<std::shared_ptr<bgf::Player<char>>, 2> ConsoleUI5x5::setup_players()
{
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<MinimaxPlayer5x5>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return
    {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

//Reading the row and column (0 to 4) of a human move and checking its validity.
std::optional<bgf::Move<char>> ConsoleUI5x5::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 4): ";

    //The loop repeats until the input is a valid pair.
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
