# Task 5 - Seeded iterative DFS maze

Output from `relay_checks.exe`, seed 2026:

```
#######
#...#.#
###.#.#
#.#.#.#
#.#.#.#
#.....#
#######
```

| Check | Expected | Observed |
|---|---|---|
| Visited rooms | 9 | 9 |
| Carved passages | 8 | 8 |
| Floor tiles reachable by BFS from (1, 1) | 17 | 17 |
| Outer border | Intact | Intact |
| Same seed, same build | Identical layout | Identical |
| 200 different seeds | All valid | All valid |
