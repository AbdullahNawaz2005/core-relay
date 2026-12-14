# Task 4 - Fixed mission traces

Full console traces are in `task4_traces.txt`. They were produced by `relay_checks.exe`.

## Successful plan

| Tick | Predicted | Observed |
|---|---|---|
| 1 | Engineer opens gate at B2, Scout freezes cart at E4, Runner to B3 | Same |
| 2 | Engineer waits, cart stays at E4, Runner enters gate C3 | Same |
| 3 | Engineer waits, cart stays at E4, Runner collects core at D3 | Same |
| 4 | Engineer returns to A2, Runner delivers at E3 | Same, Delivered on tick 4 |

## Broken plan (both Engineer waits removed)

Engineer: B2 → A2

- **Prediction:** the first blocked tick is tick 2. The Engineer moves before the Runner, so on tick 2 it leaves the plate and the gate closes. The Runner's move to C3 is then blocked, and C3 stays at the front of its queue.
- **Observed:** `Tick 2 | Runner at B3 | C3 blocked by closed gate | Move retained`. The Runner retries C3 every tick and the run fails at tick 12.

## Repaired plan

Engineer: B2 → Wait → A2. **One wait is the minimum.** It delivers on tick 4.

**Why the shorter plan fails:** the Runner enters the gate on tick 2. The Engineer is processed first in each tick, so it must still be on the plate when tick 2 starts. With zero waits it leaves on tick 2 and the gate closes just before the Runner moves. One wait keeps the gate open for tick 2. On tick 3 the Engineer can leave, because a robot already inside a closed gate may still leave it.

## Additional checks

| Change | Expected | Observed |
|---|---|---|
| Clear the Scout plan | The moving cart blocks E3 on tick 4. The Runner retries and wins on tick 5. | `Tick 4 \| Runner at D3 \| E3 blocked by cart`, Delivered on tick 5 |
| Delay the Scout by one tick | The switch freezes the cart on E3. The Runner cannot deliver before the deadline. | `cart frozen at E3` on tick 2, Failed at tick 12 |
| Append waypoint C2 | The wall destination is rejected and existing commands stay intact. | Rejected, Runner plan unchanged |
| Reset and repeat | Both runs produce the same events and outcome. | Identical history, Delivered on tick 4 both times |
