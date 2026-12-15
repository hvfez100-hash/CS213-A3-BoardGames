# SUS Game AI – Minimax Algorithm

## 1. Overview

The SUS game is played on a 3×3 board by two players, one using the symbol `S` and the other using `U`.

The objective is to create as many `SUS` sequences as possible. A sequence can be formed horizontally, vertically, or diagonally.

Unlike traditional tic-tac-toe, completing a sequence does not immediately end the game. Instead, the player receives a point for every new sequence created.

The game ends when all nine cells are occupied. The player with the higher score wins, while equal scores result in a draw.

To implement an intelligent computer opponent, the game uses the **Minimax algorithm**.

## 2. Board Representation and Score Management

The board is represented using a 3×3 character matrix inherited from the game framework.

Each cell can contain:
- `S`: A move made by the S player.
- `U`: A move made by the U player.
- `BLANK`: An unoccupied cell.

The board also maintains two separate score variables:

- `s_score`: The total number of SUS sequences created by the S player.
- `u_score`: The total number of SUS sequences created by the U player.

Whenever a move is made, the `update_board()` function places the player's symbol and calls `update_score()`.

The `update_score()` function uses `count_sus_sequences()` to determine whether the newly placed symbol completes any horizontal, vertical, or diagonal SUS sequences.

The resulting number of sequences is added to the appropriate player's score.

## 3. Undoing Moves

Minimax requires simulating multiple possible sequences of moves without modifying the actual game state.

To accomplish this, the board implements an `undo_move()` function.

When a simulated move is undone:
1. The function identifies the sequences involving the placed cell.
2. It subtracts those sequences from the corresponding player's score.
3. It restores the cell to `BLANK`.
4. It decrements the move counter.

This allows the algorithm to reuse the same simulation board across multiple search branches instead of creating a new board for every possible move.

The ability to reverse both the board state and its scores is essential for correct Minimax execution.

## 4. Cloning the Board

The `clone()` function creates an independent copy of the current board using `std::make_unique<SUSBoard>(*this)`.

The AI uses this copy for all simulations.

This ensures that searching through possible moves does not affect the actual game currently being played.

## 5. Valid Move Generation

The `get_valid_moves()` function iterates through all nine cells and identifies unoccupied positions.

For every empty cell, it creates a `Move` object containing:
- The row coordinate.
- The column coordinate.
- The symbol of the player making the move.

The resulting vector contains every legal move available to the current player.

This function is used by Minimax to explore the possible moves at each stage of the game.

## 6. Minimax Algorithm

### 6.1. Introduction

Minimax is a recursive decision-making algorithm used in two-player, turn-based games.

It assumes that both players make optimal decisions:

- The maximizing player attempts to obtain the highest possible evaluation score.
- The minimizing player attempts to obtain the lowest possible evaluation score.

In this implementation, the computer player is always the maximizing player, while its opponent is the minimizing player.

The algorithm explores all possible future moves until the game reaches a terminal state.

### 6.2. Evaluation Function

Unlike the Connect Four implementation, SUS does not require a heuristic evaluation function because the entire game tree is small enough to explore.

Instead, the algorithm evaluates the final score difference.

The evaluation is calculated from the AI's perspective:

If the AI plays `S`:

`Evaluation = S Score - U Score`

If the AI plays `U`:

`Evaluation = U Score - S Score`

A positive result indicates an advantage for the AI, a negative result indicates an advantage for the opponent, and zero indicates equal scores.

This evaluation allows the algorithm to compare the final outcomes of different move sequences.

### 6.3. Recursive Search

The `minimax()` function receives:
- The current simulation board.
- A boolean indicating whether the current player is maximizing or minimizing.

At each recursive call:

1. The function determines which player's turn it is.
2. It generates all valid moves for that player.
3. If no valid moves remain, the game is over and the final score difference is returned.
4. Otherwise, it simulates each available move.
5. It recursively evaluates the resulting board.
6. It undoes the simulated move to restore the previous state.
7. It selects the highest score if maximizing, or the lowest score if minimizing.

The maximizing player uses `std::numeric_limits<int>::min()` as its initial best score, while the minimizing player uses `std::numeric_limits<int>::max()`.

This ensures that the first evaluated move can always become the current best move.

### 6.4. Choosing the Best Move

The `choose_move()` function is responsible for selecting the AI's actual move.

It performs the following operations:

1. Retrieves the current game board.
2. Clones the board to create an independent simulation.
3. Generates all valid moves for the AI.
4. Simulates each candidate move.
5. Calls Minimax to evaluate the opponent's best possible response.
6. Undoes the candidate move.
7. Compares the resulting evaluations.
8. Returns the move with the highest evaluation.

Because the AI is the maximizing player, it selects the move that provides the best guaranteed final score difference, assuming the opponent also plays optimally.

## 7. Why the Algorithm Searches the Entire Game

The SUS board contains only nine cells.

Consequently, even though Minimax explores multiple possible branches, the total search space remains manageable.

There are at most nine possible choices for the first move, eight for the second, and so on.

The maximum number of complete move sequences is:

`9! = 362,880`

This is small enough to allow the AI to explore the entire game without requiring:
- A maximum search depth.
- Iterative deepening.
- A heuristic evaluation function.

Searching until the board is full guarantees that the algorithm evaluates actual final scores instead of estimating the potential value of an unfinished position.

## 8. Backtracking and State Restoration

The implementation uses backtracking to avoid creating a new board for every simulated move.

For each candidate move, the algorithm:

1. Applies the move using `update_board()`.
2. Explores the resulting position recursively.
3. Restores the board using `undo_move()`.

Since `undo_move()` also reverses the score changes, each branch starts from the correct previous state.

This reduces unnecessary memory allocation and keeps the implementation straightforward.

## 9. Summary

The SUS AI uses a complete Minimax search to determine the best possible move.

Its main characteristics are:

- The AI can play as either `S` or `U`.
- The computer player acts as the maximizing player.
- The opponent acts as the minimizing player.
- The evaluation function calculates the final score difference from the AI's perspective.
- The algorithm searches until all nine cells are occupied.
- The board is cloned before simulation to protect the actual game state.
- Backtracking restores both the board and its scores after every simulated move.

By exploring all possible future move sequences and assuming optimal play from both players, the algorithm selects the move that maximizes the AI's guaranteed final score advantage.