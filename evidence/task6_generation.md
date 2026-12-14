# Task 6 - Objective placement and winning replay

Output from `relay_checks.exe`.

**Seed 2026, accepted attempt 2, delivery tick 7**

```
#######
#K#EPS#
#X#W#.#
#.#.#.#
#.###.#
#CG..R#
#######
```

Key: R Runner, E Engineer, S Scout, P plate, W switch, G gate, C core, X exit, K cart parking.

| Check | Result |
|---|---|
| Runner route, parking removed | F6 → E6 → D6 → C6 → B6 → B5 → B4 → B3 (L = 7 moves) |
| Gate at index floor(7/2) = 3, core at index 4 | Gate C6, core B6 |
| Core reachable with the gate blocked | No |
| Engineer → plate and Scout → switch with the gate closed | Both reachable |
| Winning replay | Delivered on tick 7, within 12 |
| Same seed generated twice | Identical layout and attempt number |
| Forced rejection | Failed after 100 attempts; the fixed map still runs and delivers on tick 4 |
| Seeds 0 to 49 | All 50 produce an accepted level |

In this replay the Engineer holds the plate at E2, which blocks the Scout's only path to the switch. The cart keeps moving and is back on its parking tile B2 when the Runner reaches the exit at B3 on tick 7. The helper accepts the board because the trial delivers by tick 12.
