# Connect Four (Four-in-a-Row) — AI Implementation

## Minimax AI with Iterative Deepening

### 1. Overview

The Connect Four AI is implemented through the `FIARMinmaxPlayer` class, which inherits from the framework's `bgf::Player<char>` class.

Its purpose is to select a move by simulating possible future game states and evaluating their outcomes. It uses the Minimax algorithm, a heuristic evaluation function, and iterative deepening to make increasingly informed decisions.

The AI operates on a cloned board rather than modifying the actual game board during its search. This allows it to simulate moves, explore possible responses, and undo those moves without affecting the ongoing game.

### 2. Board Cloning and Move Simulation

The AI begins by obtaining the current board and creating a copy through the virtual `clone()` function.

The returned pointer is initially typed as `bgf::Board<char>`. Since the search requires Connect Four-specific functionality, `dynamic_cast` is used to obtain an `FIARBoard` pointer.

The AI then retrieves all legal moves through `get_valid_moves()`.

Each candidate move is temporarily applied to the cloned board using `update_board()`. After the search evaluates that position, `undo_move()` restores the board to its previous state.

This approach allows the AI to explore many possible game sequences using a single cloned board.

### 3. Move-Centered Win Detection

Instead of scanning the entire board after every simulated move, the AI uses the move-aware overload:

`is_win(player, move)`

This function checks for four consecutive matching markers around the most recently placed piece.

It examines four directions:

- Horizontal.
- Vertical.
- Main diagonal.
- Counter diagonal.

For each direction, it counts matching pieces in both opposite directions, including the newly placed piece.

If the combined count reaches four or more, the move is considered a winning move.

This reduces unnecessary board-wide win scans during recursive search.

The original board-wide `is_win(player)` implementation is retained for compatibility with the game framework and general board-state checks.

### 4. Minimax Algorithm

Minimax is a recursive search algorithm used in two-player, turn-based games.

It assumes that both players make decisions optimally:

- The maximizing player attempts to obtain the highest possible score.
- The minimizing player attempts to obtain the lowest possible score.

In this implementation, the AI is the maximizing player, while its opponent is the minimizing player.

The algorithm explores possible moves by alternating between these two roles.

For every simulated move, the AI checks whether that move immediately wins the game. If it does, the search returns a terminal score without exploring further.

Winning scores are based on the search depth:

- AI victory: `1000 - depth`
- Opponent victory: `depth - 1000`

This encourages the AI to win as early as possible and delay inevitable losses.

If the board becomes full without a winner, the position receives a score of zero.

### 5. Heuristic Evaluation Function

Searching every possible game sequence until the game ends is computationally expensive. Therefore, the AI uses a heuristic evaluation function when it reaches its current search-depth limit.

The function is implemented as:

`FIARBoard::evaluate(char ai_symbol)`

It evaluates the board from the AI's perspective:

- Positive scores indicate favorable positions for the AI.
- Negative scores indicate favorable positions for the opponent.
- A score of zero represents a neutral evaluation.

The evaluation considers two main factors.

**Center-column preference**

Pieces occupying the center column receive a positive or negative score depending on which player owns them.

The center column is strategically valuable because it participates in more possible winning combinations.

**Four-cell window evaluation**

The board is examined through groups of four consecutive cells in every possible horizontal, vertical, and diagonal direction.

Each group is evaluated according to the number of AI pieces, opponent pieces, and empty cells it contains.

The initial heuristic weights are:

| Pattern | Score |
|---|---:|
| Four AI pieces | +100 |
| Three AI pieces and one empty cell | +10 |
| Two AI pieces and two empty cells | +4 |
| Four opponent pieces | -100 |
| Three opponent pieces and one empty cell | -12 |
| Two opponent pieces and two empty cells | -4 |

These weights are initial heuristic values and can be adjusted through testing.

Actual wins and losses receive much larger scores in Minimax, ensuring that terminal outcomes take priority over positional advantages.

### 6. Iterative Deepening

Rather than using one fixed search depth, the AI uses iterative deepening.

Iterative deepening repeatedly executes Minimax with progressively larger depth limits.

For example, with a maximum depth of ten, the AI performs searches at depths one through ten.

After each completed iteration, the best move found at that depth is saved. The next iteration then searches the previously selected best move first.

This provides two useful properties:

1. **Progressive search:** The AI examines increasingly distant future game states.
2. **Move ordering:** The best move found in a previous iteration is prioritized in the next iteration, potentially allowing more effective pruning in future improvements.

The AI only replaces its saved best move after completing an entire iteration. This ensures that it always retains the result of the deepest fully completed search.

The current implementation searches all iterations up to its configured maximum depth. It does not yet have a time limit, but iterative deepening provides a foundation for adding time-controlled searches later.

### 7. Move Ordering

Connect Four has seven columns, but not all moves are equally valuable.

The AI initially prioritizes columns in the following order:

`{3, 2, 4, 1, 5, 0, 6}`

This searches the center column first, followed by progressively more distant columns.

After the first iteration, the best move from the previous iteration is moved to the front of the candidate list.

Move ordering is particularly useful when alpha-beta pruning is introduced because examining strong moves earlier can eliminate more unnecessary branches.

### 8. Search Complexity and Future Improvements

Minimax has exponential search growth. If each position has up to seven possible moves, the worst-case number of explored paths grows approximately as \(O(7^d)\), where \(d\) is the search depth.

The current implementation improves decision quality through heuristic evaluation and iterative deepening, but deeper searches can still become computationally expensive.

Potential future improvements include:

- Alpha-beta pruning to eliminate branches that cannot influence the final decision.
- Time-limited iterative deepening to control response time.
- More advanced move ordering.
- Improved heuristic weights and gravity-aware position evaluation.
- Transposition tables to reuse evaluations of previously encountered board states.

Together, these techniques can significantly improve both the playing strength and performance of the Connect Four AI.