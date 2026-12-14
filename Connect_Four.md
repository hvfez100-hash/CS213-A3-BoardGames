# **Connect Four (FIAR) Game Documentation**

## **1. Game Overview**

Connect Four is a two-player game played on a 6x7 board. Each player is assigned a symbol, either `X` or `O`, and takes turns dropping their markers into one of the seven columns.

The marker always falls to the lowest available cell in the selected column.

The goal is to connect four consecutive markers horizontally, vertically, or diagonally. The first player to achieve this wins. If the board becomes full without a winner, the game ends in a draw.

## **2. Board Implementation**

The `FIARBoard` class handles the board, validates moves, checks for wins, and manages the game state.

- **update_board:** Checks whether the selected column is valid and has available space, then places the marker in the lowest empty cell.
- **undo_move:** Removes the topmost marker from a column. This is mainly used when the AI simulates moves.
- **is_win (move-based):** Checks for a winning sequence starting from the newly placed marker. It checks all four directions (horizontal, vertical, and both diagonals), in both directions.
- **is_win (board-based):** Checks the entire board for four consecutive markers horizontally, vertically, and diagonally.
- **is_draw:** Checks whether all 42 cells are occupied without a winner.
- **get_valid_moves:** Returns the available columns along with the actual row where the marker would land.
- **clone:** Creates a copy of the board so the AI can simulate moves without affecting the actual game.

## **3. Minimax AI**

The `FIARMinmaxPlayer` uses Minimax to search for the best possible move. However, unlike smaller games, exploring every possible move until the game ends would be too expensive.

For this reason, the algorithm uses a depth limit and an evaluation function to estimate how good a board position is.

### **Evaluation Function**

The `evaluate` function calculates a score from the AI's perspective.

It considers two main things:

- **Center control:** Gives a higher score to markers placed in the center column, since it provides more opportunities to form winning sequences.
- **Groups of four:** Evaluates every possible group of four consecutive cells horizontally, vertically, and diagonally.

Each group is scored depending on how many markers belong to the AI, how many belong to the opponent, and how many cells are empty.

The AI is rewarded for creating opportunities and penalized for allowing the opponent to create them. Blocking the opponent's opportunities is also important.

### **Minimax Function**

The algorithm searches possible moves recursively until it reaches the depth limit or the board is full.

- **Maximizing:** The AI tries to get the highest possible evaluation.
- **Minimizing:** The opponent tries to get the lowest possible evaluation for the AI.

For every possible move, the algorithm:

1. Simulates the move.
2. Checks whether it immediately wins.
3. Otherwise, recursively searches the opponent's response.
4. Undoes the simulated move.
5. Keeps the best score found.

Winning and losing positions receive special scores (`1000` and `-1000`), with the depth taken into account so the AI prefers winning sooner and delaying a loss.

### **Choosing a Move**

The `choose_move` function clones the original board and searches for the best available move.

A few optimizations are also used to improve the search:

- **Move ordering:** Center columns are prioritized because they generally provide better opportunities.
- **Iterative deepening:** Instead of searching directly to the maximum depth, the AI gradually increases its search depth from 1 to 6.
- **Previous best move:** The best move from the previous iteration is searched first in the next one.

This helps the AI find better moves earlier and makes the search more efficient.

## **4. Console UI**

The `FIARConsoleUI` class handles player setup and human input.

- **setup_players:** Allows each player to choose between Human, Random, or AI, while assigning their respective symbols (`X` and `O`).
- **get_human_move:** Asks the player to enter a column between 0 and 6. Only the column is needed since the board automatically determines where the marker should land. Invalid inputs are handled without crashing the game.