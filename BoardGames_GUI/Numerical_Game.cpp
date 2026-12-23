#include "Numerical_Game.h"
#include <algorithm>

// Initialize an empty 3x3 board and make all numbers available.
NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK), available_numbers{1, 2, 3, 4, 5, 6, 7, 8, 9}
{
}

bool NumericalBoard::update_board(const bgf::Move<int>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    // Reject moves outside the board, occupied cells, or numbers outside 1-9.
    if (!in_bounds(x, y) || board[x][y] != BLANK|| !(sym >= 1 && sym <= 9))
    {
        return false;
    }

    // Make sure the player uses a number from their assigned set.
    if (sym%2 != (odd_turn ? 1 : 0))
    {
        return false;
    }

    // A number can only be used once during the game.
    auto it = std::find(available_numbers.begin(), available_numbers.end(), sym);
    if (it == available_numbers.end())
    {
        return false;
    }

    // Place the number and update the game state.
    board[x][y] = sym;
    ++n_moves;
    available_numbers.erase(it);

    // Switch between the odd and even players.
    odd_turn = !odd_turn;
    return true;
}

// Checks the different win condition where it is different from the traditional xo
bool NumericalBoard::is_win(const bgf::Player<int>& player) const
{

    // Check every row and column for a complete line that sums to 15.
    for (int i = 0; i < 3; ++i)
    {
        if (((board[i][0] !=BLANK && board[i][1] !=BLANK && board[i][2] != BLANK) && (board[i][0] + board[i][1] + board[i][2] == 15)) ||
                (board[0][i] !=BLANK && board[1][i] !=BLANK && board[2][i] !=BLANK ) && (board[0][i] + board[1][i] + board[2][i] == 15))
        {
            return true;
        }
    }

    // Check both diagonals as well.
    return ((board[0][0] !=BLANK && board[1][1] !=BLANK && board[2][2] !=BLANK) && (board[0][0] + board[1][1] + board[2][2] == 15)) ||
           ((board[0][2] !=BLANK && board[1][1] !=BLANK && board[2][0] != BLANK) && (board[0][2] + board[1][1] + board[2][0] == 15));
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const
{

    // If all nine cells are filled and nobody has won, the game is a draw.
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const
{
    std::vector<bgf::Move<int>> moves;
    moves.reserve(9 - n_moves);

    // Try every empty cell with each available number belonging to this player.
    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                for (int nums:available_numbers)
                {
                    if (nums%2 == symbol%2)
                    {
                        moves.emplace_back(i, j, nums);
                    }
                }
            }
        }
    }
    return moves;
}


NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3)
{
}
// Function that runs once and returns the two players.
std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        // Checking if the type of the player is human, else it will be a random player.
        if(type==bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);

        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);


    };
    // Creating the players.
    return
    {
        create_player("Player 1 (Odd)", 1),
        create_player("Player 2 (Even)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player)
{

    // Checks if the player is odd or even.
    bool odd = (player.get_symbol()%2==1);

    // row, column, the number to place.
    int x, y, num;

    //Displaying player name and telling the player to enter the number and where to place it.
    std::cout << "\n" << player.get_name() << " (" << (odd?"odd":"even")
              << " numbers), enter x and y (0 to 2) and number: ";

    // Loop for reading the inputs and checks their validity.
    while (!(std::cin >> x >> y>>num) || x < 0 || x > 2 || y < 0 || y > 2 || num < 1 || num > 9 || (num%2==1) !=odd )
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2 and an "<<(odd ? "odd" : "even")<< " number between 1 and 9: ";
    }
    // Placing the chosen valid number in the chosen valid place.
    return bgf::Move<int>(x, y, num);
}