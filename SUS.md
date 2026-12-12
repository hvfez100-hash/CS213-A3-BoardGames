# SUS — Board Implementation & Algorithmic Approach

## 1. Overview

SUS is a two-player game played on a 3 × 3 board.

Players take turns placing their respective markers:

- Player S places `S`.
- Player U places `U`.

The objective is to create as many `S-U-S` sequences as possible.

A sequence can be formed horizontally, vertically, or diagonally. Once the board is full, the player who has created the greater number of sequences wins.

Unlike conventional games where completing a particular line immediately wins the game, SUS uses a scoring system. Each valid sequence contributes one point to the player who placed the marker that completed it.

The implementation is built around the `SUSBoard` class, which extends the framework's generic `bgf::Board<char>` class.

Its main responsibilities include:

- Managing marker placement and removal.
- Tracking each player's score.
- Detecting newly completed SUS sequences.
- Determining the winner after the board is full.
- Detecting draws.
- Generating valid moves.
- Supporting board cloning for game simulations.

---

## 2. Board Representation

The board is initialized with three rows and three columns:

```cpp
SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
}
```

Each cell contains either `S`, `U`, or the blank character.

The board uses two-dimensional indexing:

```cpp
board[row][column]
```

Both row and column indices range from `0` to `2`.

The implementation also maintains two separate score variables:

```cpp
int s_score;
int u_score;
```

These represent the total number of SUS sequences created by each player.

The scores are exposed through getter functions:

```cpp
int SUSBoard::get_s_score() const;
int SUSBoard::get_u_score() const;
```

This allows other parts of the application, such as the user interface, to retrieve the current scores without directly modifying them.

---

## 3. Marker Placement — `update_board()`

### Objective

Place a player's marker into a selected cell, provided that the coordinates are valid and the cell is empty.

### Approach

The algorithm follows these steps:

1. Retrieve the row, column, and marker from the supplied move.
2. Validate that the coordinates are within the board's boundaries.
3. Check whether the selected cell is already occupied.
4. Reject the move if either validation fails.
5. Place the marker in the selected cell.
6. Increment the move counter.
7. Update the player's score based on the sequences created by this move.

The placement logic is straightforward:

```cpp
if (!in_bounds(x, y) || board[x][y] != BLANK)
    return false;

board[x][y] = sym;
++n_moves;

update_score(move);
```

An important design decision is that scoring happens immediately after the marker is placed.

This allows the scoring function to inspect the updated board and identify any newly completed sequences.

---

## 4. Score Tracking

The game maintains independent scores for both players.

Whenever a move is successfully placed, the implementation determines how many SUS sequences were completed by that move.

The resulting number is added to the score of the player who placed the marker.

For example, if a player completes two sequences with a single move, they receive two points.

The scoring system is therefore based on the number of sequences created, not simply whether a player completed at least one sequence.

### 4.1 Updating Scores — `update_score()`

The function retrieves the coordinates of the move and calls:

```cpp
int sequences = count_sus_sequences(x, y);
```

The returned number represents the number of sequences completed by the newly placed marker.

The score is then updated according to the marker:

```cpp
if (move.get_symbol() == 'S')
    s_score += sequences;
else
    u_score += sequences;
```

This means a move can contribute multiple points if it completes multiple valid lines simultaneously.

---

## 5. SUS Sequence Detection — `count_sus_sequences()`

### 5.1 Problem Definition

A valid SUS sequence consists of exactly three consecutive cells in the following order:

```text
S U S
```

There are eight possible lines on a 3 × 3 board:

- Three horizontal lines.
- Three vertical lines.
- Two diagonal lines.

The challenge is to determine how many of these sequences were completed by a particular move.

### 5.2 Initial Observation

An important observation is that a newly completed sequence must contain the newly placed marker.

Why?

Before the move, the selected cell was empty. Therefore, no completed sequence could have contained that cell.

Once the marker is placed, any completed SUS sequence passing through that position must have been created by that move.

This means there is no need to scan the entire board for every possible SUS sequence.

Instead, the algorithm only needs to inspect the lines that pass through the newly occupied position.

This is the central idea behind the sequence-detection algorithm.

### 5.3 Horizontal Detection

Every cell belongs to exactly one horizontal line: its row.

Therefore, the algorithm checks whether the selected row contains:

```text
S U S
```

The implementation directly examines all three cells:

```cpp
if (
    board[x][0] == 'S' &&
    board[x][1] == 'U' &&
    board[x][2] == 'S')
{
    ++count;
}
```

There is no need to check whether the move is at a particular column because every position in that row belongs to the same horizontal sequence.

### 5.4 Vertical Detection

Similarly, every cell belongs to exactly one vertical line: its column.

The algorithm checks the three cells in the selected column:

```cpp
if (
    board[0][y] == 'S' &&
    board[1][y] == 'U' &&
    board[2][y] == 'S')
{
    ++count;
}
```

Again, the selected position determines which column needs to be examined.

### 5.5 Diagonal Detection

Unlike horizontal and vertical lines, not every cell belongs to both diagonals.

Therefore, the algorithm must first determine whether the selected position lies on a diagonal.

#### A. Main Diagonal — Top-Left to Bottom-Right

The main diagonal contains:

```text
(0,0)
(1,1)
(2,2)
```

A cell belongs to this diagonal when its row and column indices are equal:

```cpp
x == y
```

Only when this condition is satisfied does the implementation examine the diagonal:

```cpp
if (x == y &&
    board[0][0] == 'S' &&
    board[1][1] == 'U' &&
    board[2][2] == 'S')
{
    ++count;
}
```

#### B. Anti-Diagonal — Top-Right to Bottom-Left

The anti-diagonal contains:

```text
(0,2)
(1,1)
(2,0)
```

A cell belongs to this diagonal when the sum of its row and column indices equals `2`:

```cpp
x + y == 2
```

The implementation then checks the three diagonal cells:

```cpp
if (x + y == 2 &&
    board[0][2] == 'S' &&
    board[1][1] == 'U' &&
    board[2][0] == 'S')
{
    ++count;
}
```

### 5.6 Why Use Coordinate Conditions?

The diagonal checks use simple mathematical properties of a 3 × 3 grid.

For the main diagonal:

\[
x=y
\]

For the anti-diagonal:

\[
x+y=2
\]

These conditions eliminate the need to iterate through the board or manually identify every diagonal position.

They also ensure that diagonal sequences are only checked when the newly placed marker actually belongs to that diagonal.

### 5.7 Why This Approach Works

A 3 × 3 board has eight possible SUS sequences.

However, a single cell can belong to at most four of them:

- One horizontal line.
- One vertical line.
- One main diagonal, if applicable.
- One anti-diagonal, if applicable.

Therefore, the algorithm only checks the lines that could have been affected by the latest move.

The maximum number of sequence checks per move is four, regardless of how many moves have already been played.

This is an example of exploiting the relationship between a state change and the parts of the system that the change can affect.

---

## 6. Undoing a Move — `undo_move()`

### Objective

Remove a previously placed marker and reverse the score changes caused by that move.

Undoing a move requires more than simply clearing a cell.

Because placing a marker can create one or more sequences, removing that marker must also remove the corresponding points from the player's score.

### 6.1 Validation

The implementation first retrieves the move's coordinates and validates:

1. The coordinates are within the board.
2. The selected cell contains the same marker as the move being undone.

```cpp
if (!in_bounds(x, y) || board[x][y] != move.get_symbol())
    return false;
```

This prevents the function from undoing an invalid position or removing a different player's marker.

### 6.2 Recalculating the Created Sequences

Before removing the marker, the algorithm calls:

```cpp
int sequences = count_sus_sequences(x, y);
```

This is important because the board must still contain the marker while the function checks the completed sequences.

Remember that every completed sequence containing this cell must have been created when the marker was originally placed.

Therefore, the same sequence-detection function can be reused to determine how many points need to be reversed.

### 6.3 Reversing the Score

The number of sequences is subtracted from the corresponding player's score:

```cpp
if (move.get_symbol() == 'S')
    s_score -= sequences;
else
    u_score -= sequences;
```

### 6.4 Removing the Marker

Finally, the cell is cleared and the move counter is decremented:

```cpp
board[x][y] = BLANK;
--n_moves;
```

### 6.5 Why Reuse the Same Detection Function?

The scoring and undo operations are essentially opposites.

When placing a marker:

1. Place the marker.
2. Count the sequences containing it.
3. Add the resulting points.

When undoing a marker:

1. Count the sequences containing it while it is still present.
2. Subtract the resulting points.
3. Remove the marker.

Reusing `count_sus_sequences()` avoids maintaining a separate set of conditions for reversing scores.

It also keeps the scoring rules consistent between normal gameplay and undo operations.

---

## 7. Game Completion — `game_is_done()`

Unlike games where a completed line immediately determines the winner, SUS only determines the winner after all nine cells have been occupied.

The function checks:

```cpp
return n_moves == 9;
```

Its responsibility is simply to determine whether the game has ended.

It does not decide who won.

Separating game completion from winner determination makes the implementation easier to reason about.

---

## 8. Win Detection — `is_win()`

### Objective

Determine whether the supplied player has the higher score after the game has finished.

The implementation first checks whether the board is full:

```cpp
if (!game_is_done())
    return false;
```

If the game is not finished, the function cannot declare a winner.

Once the board is full, the player's score is compared with the opponent's score:

```cpp
char symbol = player.get_symbol();

if (symbol == 'S')
    return s_score > u_score;

return u_score > s_score;
```

A player wins only if their score is strictly greater than the opponent's.

If both players have the same score, neither player is considered the winner.

This is intentional because tied scores are handled by the draw-detection function.

---

## 9. Draw Detection — `is_draw()`

A draw occurs when:

1. The board is completely occupied.
2. Both players have the same score.

The implementation checks both conditions:

```cpp
return game_is_done() &&
       s_score == u_score;
```

This ensures that an equal score during an unfinished game is not prematurely considered a draw.

---

## 10. Board Cloning — `clone()`

The board provides a cloning operation:

```cpp
return std::make_unique<SUSBoard>(*this);
```

This creates a dynamically allocated copy of the current board.

Since the class contains both board state and score variables, copying the object also preserves the current scores and move count.

This is useful for AI algorithms that need to simulate possible moves without modifying the original game state.

---

## 11. Valid Move Generation — `get_valid_moves()`

Unlike Connect Four, SUS allows players to select any empty cell.

The implementation therefore traverses the entire board:

1. Iterate through every row.
2. Iterate through every column.
3. Check whether the current cell is empty.
4. If it is empty, construct a move using its coordinates and the supplied player symbol.
5. Add the move to the valid-moves vector.

The vector reserves capacity based on the number of remaining empty cells:

```cpp
moves.reserve((3 * 3) - n_moves);
```

This avoids unnecessary vector reallocations when generating the available moves.

---

## 12. Console User Interface — `SUSConsoleUI`

The console interface is responsible for collecting player information and human moves.

### 12.1 Player Setup

The setup function creates two players:

- Player S, using the `S` marker.
- Player U, using the `U` marker.

It supports the framework's player types:

- Human.
- Random computer.
- AI.

Currently, both the random and AI selections instantiate `bgf::RandomPlayer<char>`.

The AI option is therefore a placeholder rather than a dedicated intelligent SUS player.

### 12.2 Human Move Input

The human input function requests two coordinates:

```text
row column
```

Both values must be between `0` and `2`.

The input loop validates the entered values and handles invalid input by clearing the stream's error state and discarding the remaining input.

Once valid coordinates are entered, a `bgf::Move<char>` is constructed using those coordinates and the current player's symbol.

---

## 13. Complexity Considerations

The SUS board has a fixed size of 3 × 3.

### Sequence Detection

The sequence-detection function examines:

- One horizontal line.
- One vertical line.
- Up to two diagonals.

Therefore, it performs at most four line checks per move.

Each line contains exactly three cells, making the operation constant time:

\[
O(1)
\]

### Valid Move Generation

The valid-move generator traverses all nine cells:

\[
O(3 \times 3)=O(1)
\]

### Win and Draw Detection

Both functions perform a fixed number of comparisons, making them:

\[
O(1)
\]

The sequence-detection function also uses constant auxiliary space:

\[
O(1)
\]

---

## 14. Overall Design Philosophy

The SUS implementation follows several important ideas:

1. **Incremental scoring.** Instead of repeatedly scanning the entire board, the implementation checks only the sequences that could have been completed by the latest move.
2. **Exploit positional properties.** Simple coordinate equations identify whether a cell belongs to either diagonal.
3. **Reuse logic.** The same sequence-detection function handles both score updates and score reversal during undo.
4. **Separate responsibilities.** Game completion, winner determination, and draw detection are handled independently.
5. **Preserve game state.** Board cloning includes the board configuration, scores, and move count.

The central algorithmic idea is that a move can only affect sequences containing the cell where that move was placed.

By exploiting this property, the implementation avoids unnecessary board-wide scanning while keeping the scoring logic simple and reusable.