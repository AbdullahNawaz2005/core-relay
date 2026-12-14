# Task 10 - Playtest and demonstrations

## Playtest walkthrough (broken Engineer plan)

The playtest procedure was run in `core_relay.exe` on the fixed map. Screenshots are in `screenshots/play1` to `play4`.

1. **Broken plan entered:** Engineer B2 A2, Scout B4, Runner B3 C3 D3 E3 (`play1_broken_plan.png`).
2. **Failed move identified:** after Run, C3 is outlined in red with "closed gate" from tick 2. The event list shows `Runner at B3 | C3 blocked by closed gate | Move retained`, and the run ends "Failed: deadline passed" at tick 12 (`play2_failed.png`).
3. **Reset and edit:** Reset returned to planning on the same map. The Engineer's plan was cleared and re-entered as B2, Wait, A2 (`play3_repaired_plan.png`).
4. **Mission completed:** Run delivered the core on tick 4 (`play4_win.png`).

**Observation:** the red outline and "closed gate" label on C3, together with the red event line, made the failed move easy to find. One point that can confuse a player: clicking a tile occupied by another robot selects that robot instead of planning a route there.

## Demonstrations

| Demonstration | Evidence |
|---|---|
| Pause and step | Paused for 5 s: the window stayed responsive and the tick stayed at 4. One Step moved it to exactly 5. |
| Compare two runs | The training plan run in the window printed a 19-line trace identical to the console trace from `relay_checks.exe`. |
| Change map size | On the 7 x 7 seed 2026 board, the Runner at F6 was selected and F3 was clicked next to the right border. The route F5 F4 F3 was drawn on exactly those cells. Clicking the border tile G4 was rejected (`edge_route.png`). |
| Repeat a seed | Seed 2026 generated twice gives the same board, accepted attempt 2 and delivery on tick 7 (`generated_win.png`). |
