# **Ultimate Tic Tac Toe Documentation**

## **1. Game Overview**

Ultimate Tic Tac Toe is a two-player game played on a 9x9 board, divided into nine smaller 3x3 boards.

Each player is assigned a symbol, either `X` or `O`, and takes turns placing their markers inside the small boards.

The main rule is that **the cell you play in determines which small board your opponent must play in next.**

For example, if you place your marker in the top-right cell `(0, 2)` of a small board, your opponent must play in the top-right small board.

If the destination board is already completed, the opponent can choose any available small board.

To win, a player must win three small boards in a row, column, or diagonal on the main board.

## **2. Small Board Implementation**

The `SmallBoard` class handles each individual 3x3 board.

- **update_board:** Validates the coordinates and symbol, checks that the cell is empty and the board isn't finished, then places the marker.
- **undo_move:** Removes a marker. This is mainly used during AI simulations.
- **is_win:** Checks for three consecutive markers horizontally, vertically, or diagonally.
- **is_draw:** Checks whether all nine cells are occupied without a winner.
- **is_finished:** Checks whether the board has been won or drawn.
- **get_winner:** Returns the winning symbol or `BLANK` if there is no winner.
- **get_valid_moves:** Returns all available cells unless the board is already finished.

### **Evaluation Function**

The `evaluate` function estimates how good a small board is from the AI's perspective.

It checks all eight possible winning lines and assigns scores depending on how many markers belong to the AI or its opponent.

- Two markers in a line: `+10` or `-10`.
- One marker in a line: `+2` or `-2`.
- A line containing both symbols is ignored since it can no longer be won.

The center cell also receives an additional score because controlling it provides more winning opportunities.

## **3. Ultimate Board Implementation**

The `UltimateXOBoard` class manages the nine small boards and the main board.

It also handles the forced-board rule and keeps the visible 9x9 board synchronized with the individual small boards.

- **is_small_board_available:** Checks whether a small board is still available for playing.
- **update_big_board:** Updates the main board based on the result of a small board. If a player wins it, their symbol replaces the entire small board in the visible grid. Drawn boards are marked separately.
- **update_board:** Validates the move, converts global coordinates into small-board and local coordinates, applies the move, and updates the main board. It also determines which board the opponent must play in next.
- **undo_move:** Reverses the last move and restores the previous forced-board state.
- **is_win:** Checks whether a player has won three small boards in a row, column, or diagonal.
- **is_draw:** Checks whether all nine small boards are completed without a winner.
- **is_game_over:** Checks whether either player has won or the game has ended in a draw.
- **get_valid_moves:** Returns all valid moves while respecting the forced-board rule.
- **clone:** Creates a copy of the entire board for AI simulations.

### **Coordinate Conversion**

Since the game uses a 9x9 board divided into smaller boards, we need to convert between global coordinates and local coordinates.

We use integer division and modulo:

```
big_x = x / 3;
big_y = y / 3;

small_x = x % 3;
small_y = y % 3;
```

The first two values identify the small board, while the last two identify the cell inside it.

### **Move History**

The game uses a `MoveState` structure to store each move along with the previous forced-board coordinates.

This is important because undoing a move shouldn't only remove the marker. It should also restore the game state to exactly what it was before that move, including where the next player was required to play.

## **4. Evaluation Function**

Unlike normal Tic Tac Toe, evaluating Ultimate Tic Tac Toe requires considering both the small boards and the main board.

The `evaluate` function does this in two stages.

### **Main Board Evaluation**

First, it checks all eight possible winning lines on the main board.

- Two small boards owned by the AI in a line: `+1000`.
- One small board owned by the AI: `+100`.
- Two small boards owned by the opponent: `-1000`.
- One small board owned by the opponent: `-100`.

Lines containing both players' symbols or a drawn board are ignored.

### **Small Board Evaluation**

Next, it evaluates every unfinished small board using its own evaluation function.

However, not all small boards are equally important.

A small board that belongs to more possible winning lines on the main board is more strategically important.

So, we calculate its strategic weight by counting how many winning lines contain that board, then multiply its evaluation by that weight and by 2.

This allows the AI to prioritize small boards that contribute more towards winning the entire game.

## **5. Minimax AI**

The `UltimateXOMinimaxPlayer` uses Minimax with Alpha-Beta Pruning to find the best possible move.

Since the game has a much larger search space than normal Tic Tac Toe, we limit the search depth to 4 and use the evaluation function to estimate positions beyond that depth.

### **Minimax Function**

The algorithm explores possible moves recursively.

- **Maximizing:** The AI tries to get the highest possible evaluation.
- **Minimizing:** The opponent tries to get the lowest possible evaluation for the AI.

For every possible move, the algorithm:

1. Simulates the move on the board.
2. Recursively searches the opponent's response.
3. Undoes the move to restore the board.
4. Keeps the best score found.

Winning and losing positions receive special scores (`100000` and `-100000`), with the depth taken into account so the AI prefers winning sooner and delaying a loss.

### **Alpha-Beta Pruning**

Alpha-Beta Pruning helps reduce the number of positions Minimax needs to explore.

- **Alpha:** The best score the maximizing player can guarantee.
- **Beta:** The best score the minimizing player can guarantee.

If beta becomes less than or equal to alpha, there is no reason to continue exploring that branch, so we stop searching it.

This allows the AI to explore fewer positions without changing the result of the search.

### **Choosing a Move**

The `choose_move` function clones the original board so that simulations don't affect the actual game.

It then gets all valid moves, evaluates each one using Minimax, and returns the move with the highest score.

The search also carries alpha across the root moves, allowing pruning to happen between candidate moves as well.

## **6. Console UI**

The `UltimateXOConsoleUI` class handles player setup and human input.

- **setup_players:** Allows each player to choose between Human, Random, or AI, while assigning their respective symbols (`X` and `O`).
- **get_human_move:** Checks whether the player is restricted to a specific small board. If not, they can choose any available one.

The player then enters the local cell coordinates inside that board.

Finally, the coordinates are converted back into global 9x9 coordinates before returning the move.

The `get_forced_board_message` function also provides a message indicating whether the player can choose any available board or must play in a specific one.