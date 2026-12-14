# **SUS Game Documentation**

## **1. Game Overview**

SUS is a two-player game played on a 3x3 board. Each player is assigned a symbol, either `S` or `U`, and takes turns placing their symbol in an empty cell.

The goal is to create as many **SUS sequences** as possible. A sequence is formed whenever `S-U-S` appears horizontally, vertically, or diagonally.

Unlike normal Tic Tac Toe, the game doesn't end when a player completes a sequence. Instead, players continue until the board is full, and the player with the highest score wins.

## **2. Board Implementation**

The `SUSBoard` class handles the board, validates moves, tracks scores, and checks the game state.

- **update_board:** Checks if the move is within bounds and the cell is empty, then places the symbol and updates the score.
- **count_sus_sequences:** Checks whether the newly placed symbol completes an `S-U-S` sequence horizontally, vertically, or diagonally. It only checks lines related to the move's position so that previous sequences aren't counted again.
- **update_score:** Adds the number of newly created sequences to the corresponding player's score.
- **undo_move:** Reverses a move during AI simulations, including removing the score gained from that move.
- **is_win:** Checks whether the board is full and compares the two players' scores.
- **is_draw:** Returns true when the board is full and both players have the same score.
- **get_valid_moves:** Returns all empty cells as possible moves.
- **clone:** Creates a copy of the board for the AI to simulate moves without affecting the actual game.

## **3. Minimax AI**

The `SUSMinimaxPlayer` uses the Minimax algorithm to find the best possible move.

Since the game is based on scores rather than completing a sequence, the AI evaluates the difference between the two players' final scores.

### **Evaluation Function**

The `evaluate` function calculates the score difference from the AI's perspective:

- If the AI plays `S`, it returns `S score - U score`.
- If the AI plays `U`, it returns `U score - S score`.

This way, a higher evaluation always means a better outcome for the AI.

### **Minimax Function**

The algorithm explores all possible future moves until the board is full.

- **Maximizing:** The AI tries to get the highest possible score difference.
- **Minimizing:** The opponent tries to get the lowest possible score difference for the AI.

For every possible move, the algorithm:

1. Simulates the move on the board.
2. Recursively calls Minimax for the other player.
3. Undoes the move to restore the board.
4. Keeps the best score found.

### **Choosing a Move**

The `choose_move` function first clones the original board so that simulations don't affect the actual game.

It then tries every available move, runs Minimax to evaluate its outcome, and returns the move with the highest score.

Since the board only has 9 cells, the AI can explore all possible future moves without needing additional optimizations like Alpha-Beta Pruning.

## **4. Console UI**

The `SUSConsoleUI` class handles player setup and human input.

- **setup_players:** Allows each player to choose between Human, Random, or AI, while assigning them their respective symbols (`S` and `U`).
- **get_human_move:** Takes the player's coordinates, validates the input, and returns the corresponding move. Invalid inputs are handled without crashing the game.