
# Complexity of the hard-level bot

L = number of lines (49), B = number of boxes (20), k = number of undrawn lines.

## Strategy
1. If k <= 20, search the remaining lines exactly (negamax with memoization on a bitmask of the drawn lines). This finds double-dealing on its own.
2. Otherwise, complete a box if one can be completed.
3. Otherwise, play a random safe move (a line that gives no box its 3rd side).
4. If no safe move exists, play the move that gives away the fewest boxes.

## Complexity
- Listing moves and the safe-move check: O(L).
- Minimum sacrifice: for each of the L moves, copy the game and simulate up to B captures, each scanning L lines: O(L * B * L).
- Endgame search without memoization: O(k!) in the worst case.
- Endgame search with memoization: O(k * 2^k) time and O(2^k) space.
- With the limit k = 20: 2^20 = 1,048,576 states, each trying up to 20 lines (about 21 million operations) and a 1 MB table.
