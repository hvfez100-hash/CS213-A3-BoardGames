# Connect Four — Board Implementation & Algorithmic Approach

## 1. Overview

The Connect Four implementation uses a 6 × 7 board, where two players take turns placing their markers into columns.

Unlike conventional grid-based games, players do not select an exact cell. Instead, they select a column, and the marker occupies the lowest available position in that column, simulating gravity.

The implementation is built around the `FIARBoard` class, which extends the framework's generic `bgf::Board<char>` class.

The main responsibilities of the board implementation are:

- Managing marker placement and removal.
- Enforcing board boundaries and column capacity.
- Detecting winning sequences.
- Detecting draws.
- Providing valid moves.
- Supporting board cloning for game simulations.

---

## 2. Board Representation

The board is initialized with six rows and seven columns:

```cpp
FIARBoard::FIARBoard()
    : bgf::Board<char>(6, 7, BLANK)
{
}
```

Each cell contains a character representing either player's marker or an empty cell.

The board uses two-dimensional indexing:

```cpp
board[row][column]
```

Rows are indexed from `0` to `5`, while columns are indexed from `0` to `6`.

Row `0` represents the top of the board, and row `5` represents the bottom.

This indexing convention is important when implementing gravity and diagonal traversal.

---

## 3. Marker Placement — `update_board()`

### Objective

Place a marker into the selected column at the lowest available position.

### Approach

Instead of accepting a specific row from the player, the implementation only uses the column coordinate.

The algorithm follows these steps:

1. Retrieve the selected column.
2. Validate that the column is within the board's boundaries.
3. Check whether the top cell of the column is occupied.
4. If the top cell is occupied, the column is full and the move is rejected.
5. Otherwise, traverse the column from bottom to top.
6. Find the first empty cell and place the marker there.
7. Increment the move counter.

The important part is traversing from the bottom upwards:

```cpp
for (int r = 5; r >= 0; r--)
{
    if (board[r][y] == BLANK)
    {
        x = r;
        break;
    }
}
```

This guarantees that the marker occupies the lowest available position.

The algorithm also uses `x = -1` as an invalid-position sentinel, providing an additional safety check before modifying the board.

---

## 4. Undoing a Move — `undo_move()`

### Objective

Remove the most recently placed marker from a selected column.

### Approach

Because markers always fall to the lowest available position, the most recently placed marker in a column is always its topmost occupied cell.

Therefore, the implementation traverses the column from top to bottom:

```cpp
for (int r = 0; r <= 5; r++)
{
    if (board[r][y] != BLANK)
    {
        x = r;
        break;
    }
}
```

Once the first occupied cell is found:

- Its contents are replaced with `BLANK`.
- The move counter is decremented.

If the entire column is empty, the operation is rejected.

This approach relies on the game's gravity constraint: valid board states cannot contain gaps between markers in the same column.

---

## 5. Win Detection — `is_win()`

### 5.1 Problem Definition

A player wins by placing four consecutive markers in any of the following directions:

- Horizontally.
- Vertically.
- Diagonally from top-left to bottom-right.
- Diagonally from top-right to bottom-left.

The implementation must determine whether the current board contains a winning sequence for the specified player.

### 5.2 Initial Algorithmic Idea

The initial approach was to examine the latest move and search up to three positions away in each direction.

For each direction, markers on both sides of the latest move would be counted and aggregated.

Conceptually:

```cpp
count = 1;

count += count_forward();
count += count_backward();

if (count >= 4)
    return true;
```

This approach would avoid scanning unrelated parts of the board.

However, it depends on knowing the coordinates of the latest move.

The framework's `is_win()` interface only provides the player and the board's current state. It does not provide the latest move's coordinates.

### 5.3 Chosen Approach: Board-Wide Scanning

Instead, the implementation uses a board-state-based algorithm.

Rather than checking only sequences associated with the latest move, it systematically examines every relevant row, column, and diagonal.

This has an important advantage: win detection does not depend on move history.

It can evaluate any valid board configuration, regardless of how that configuration was reached.

### 5.4 Horizontal Detection

Each row is traversed from left to right.

A counter tracks consecutive cells containing the player's marker.

- If the current cell matches the player's symbol, increment the counter.
- If it does not match, reset the counter to zero.
- If the counter reaches four, a winning sequence has been found.

This also handles longer sequences, such as five consecutive markers, because the algorithm returns as soon as four are reached.

### 5.5 Vertical Detection

The same continuity-counting approach is applied to columns.

Each column is traversed from top to bottom.

The only difference is the indexing:

```cpp
board[row][column]
```

The outer loop selects the column, while the inner loop changes the row.

### 5.6 Diagonal Detection

Diagonal detection requires additional consideration because diagonals can begin at different positions along the board's boundaries.

The implementation divides each diagonal orientation into two groups:

1. Diagonals originating from a vertical edge.
2. Diagonals originating from the top edge.

This ensures that diagonals are covered without repeatedly examining the same diagonal.

#### A. Main Diagonals — Top-Left to Bottom-Right

The diagonal direction is:

```cpp
board[start_row + x][start_column + x]
```

**First group: Left edge**

The starting column is fixed at zero.

Only starting rows `0`, `1`, and `2` need to be considered. Starting at row `3` or lower cannot produce four consecutive cells because fewer than four rows remain.

The intended traversal is:

```cpp
for (int i = 0; i <= 2; i++)
{
    int count = 0;

    for (int x = 0; x < 6 - i; x++)
    {
        // Examine board[i + x][x]
    }
}
```

**Second group: Top edge**

The starting row is fixed at zero.

Only columns `1`, `2`, and `3` need to be considered:

- Column `0` is already covered by the left-edge group.
- Columns `4`, `5`, and `6` cannot provide four cells in this diagonal direction.

The diagonal is traversed using:

```cpp
board[x][i + x]
```

The traversal continues while both row and column indices remain within the board.

#### B. Counter Diagonals — Top-Right to Bottom-Left

The diagonal direction is:

```cpp
board[start_row + x][start_column - x]
```

**First group: Right edge**

The starting column is fixed at `6`.

Only starting rows `0`, `1`, and `2` can produce a diagonal containing at least four cells.

The intended traversal is:

```cpp
for (int i = 0; i <= 2; i++)
{
    int count = 0;

    for (int x = 0; x < 6 - i; x++)
    {
        // Examine board[i + x][6 - x]
    }
}
```

**Second group: Top edge**

The starting row is fixed at zero.

Only columns `5`, `4`, and `3` need to be considered:

- Column `6` is already covered by the right-edge group.
- Columns `0`, `1`, and `2` cannot provide four cells in this direction.

The traversal uses:

```cpp
board[x][i - x]
```

Again, the counter is incremented for matching markers and reset whenever continuity is interrupted.

### 5.7 Why Split the Diagonal Traversal?

The main idea is to examine diagonals according to their starting boundaries.

For each orientation, a diagonal must originate from either:

- The left or right edge.
- The top edge.

The starting positions are restricted to those that can produce at least four cells.

This avoids scanning diagonals that are too short to ever satisfy the winning condition.

It also prevents duplicate checks at the top-left and top-right corners.

### 5.8 Design Trade-Off

The chosen algorithm prioritizes independence from move history over incremental efficiency.

| Property | Move-centered scan | Board-wide scan |
|---|---|---|
| Requires latest move | Yes | No |
| Checks unrelated sequences | No | Yes |
| Can inspect arbitrary board states | Yes, if given a position to check | Yes |
| Depends on framework move information | Yes | No |
| Suitable for the current interface | Requires additional information | Yes |

The board-wide scan is therefore a deliberate design choice based on the framework's available interface.

---

## 6. Draw Detection — `is_draw()`

The board is considered a draw when all 42 cells have been occupied and the supplied player has no winning sequence.

The implementation checks:

```cpp
return n_moves == (6 * 7) && !is_win(player);
```

The move counter is used to determine whether the board is full.

---

## 7. Board Cloning — `clone()`

The board provides a cloning operation that returns a dynamically allocated copy:

```cpp
return std::make_unique<FIARBoard>(*this);
```

This is useful for AI algorithms that need to simulate possible moves without modifying the original game board.

Because the board is copied, simulations can operate on independent board states.

---

## 8. Valid Move Generation — `get_valid_moves()`

In Connect Four, each non-full column has exactly one legal move: its lowest available cell.

The implementation iterates over all seven columns.

For each column:

1. Start from the bottom row.
2. Traverse upwards.
3. Find the first empty cell.
4. Create a move using that cell's coordinates and the supplied player symbol.
5. Stop examining that column.

Full columns are skipped because they contain no empty cells.

The vector reserves capacity for seven moves because there can never be more than one legal move per column.

---

## 9. Complexity Considerations

The board has a fixed size of 6 × 7.

For win detection:

- Horizontal scanning examines at most 42 cells.
- Vertical scanning examines at most 42 cells.
- Diagonal scanning examines only the diagonals that can contain at least four cells.

Consequently, the algorithm runs in constant time with respect to the board's fixed dimensions.

More generally, for an \(R \times C\) board, row and column scanning take \(O(RC)\), while diagonal scanning also takes \(O(RC)\) in the general case.

The auxiliary space used by win detection is \(O(1)\).

---

## 10. Implementation Notes and Known Issues

The current edge-diagonal loops require a bounds correction.

The implementation currently calculates:

```cpp
int j = i - 5;
```

while `i` ranges from `2` down to `0`.

This makes `j` negative in every iteration, meaning neither edge-diagonal loop executes.

The intended bound is:

```cpp
x < 6 - i
```

The corresponding starting-row loop can use `i = 0` through `2`.

The top-edge diagonal loops already use valid traversal bounds.

This correction is necessary before considering diagonal win detection complete.

---

## 11. Overall Design Philosophy

The implementation follows a few central ideas:

1. **Exploit game constraints.** Gravity makes placement, removal, and valid move generation simpler.
2. **Separate responsibilities.** Each board operation has a clear purpose.
3. **Prefer state-based validation when history is unavailable.** Win detection evaluates the board itself rather than depending on the latest move.
4. **Reduce unnecessary traversal.** Diagonal starting positions are restricted to those capable of producing a winning sequence.
5. **Keep the implementation compatible with the framework.** The chosen algorithms work with the information exposed by the framework's board interface.

The overall goal is to implement Connect Four mechanics in a way that is understandable, reusable, and compatible with the existing game framework.