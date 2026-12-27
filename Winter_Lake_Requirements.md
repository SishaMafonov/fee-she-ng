# Winter Lake · Gameplay requirements and playtest plan

**Draft 1.0 · 27 December 2026 · Ice Fishing · Windows PC · Unreal Engine 4.27.2**

Based on `GDD Ice Fishing.md` v0.1.0, snapshot `121d2fd`. See [playable builds, evidence and pending observations](Winter_Lake_Trials.md). A checked task indicates implemented behaviour with technical evidence. Phase exits remain open until observed with a player. No human sessions have been recorded yet.

> **First playable change** — Give Maya a way to rescue a stranded player. Then build one pike encounter where letting go of the mouse is the right move. Leave the other nine species alone until that encounter feels good.

## 1. What the next build should prove

Keep the quiet wait, the bright float, the satisfying lift through the ice and the warm return to Pine & Fin. A new player should be able to catch a perch near shore. An experienced player should be able to explain where they went, how they fought the fish and why they want another cast.

| Question for the product owner | Evidence to look for | Work |
|---|---|---|
| Why release the button? | A player spots a surge and eases off before the line snaps. | F-01 to F-03 |
| Why cross the lake? | A clue changes where the player drills for a target species. | L-01 to L-03 |
| Why fish after ten discoveries? | A player pursues a personal record or tries a different setup. | F-04, P-01 to P-03 |
| Why bring a friend? | One player's discovery or action changes what the other does. | M-01 to M-03 |

### Delivery checklist

Complete one numbered item per change where practical. In each phase, run the acceptance checks, attach evidence and mark the phase complete only after its exit test passes. If the experiment fails, revert or retune that change before expanding it.

- [ ] **0 · Capture the baseline** — Make the current experience reproducible.
- [ ] **1 · Improve the catch** — Rescue stranded players, then test one active fight and personal records.
- [ ] **2 · Give the lake purpose** — Test habitats, regional fishing pressure and ice recovery separately.
- [ ] **3 · Validate progression** — Decide what survives a restart and measure purchasing choices.
- [ ] **4 · Run a two-player trial** — Share a lake and test a reason to cooperate.

```mermaid
flowchart TD
    A["0 · Record current play"] --> B["1 · Perch and pike test"]
    B --> C{"Can the player explain the fight?"}
    C -->|No| B
    C -->|Yes| D["2 · Test two fishing areas"]
    D --> E{"Does a clue change the route?"}
    E -->|No| D
    E -->|Yes| F["3 · Test a returning player"]
    F --> G["4 · Try two players on one lake"]
```

**Scope guard.** Stay on Winter Lake with the ten existing species. Keep the current backpack, bait types and shop. Defer extra maps, inventory expansion, player trading and tournaments until the corresponding player need appears in testing.

## 2. Phase 0 · Establish the baseline

- [x] **B-01 · Record one cast from start to finish.** Log a local session ID, build, seed, cast ID, region or coordinates, weather, bait, rod, bite time, species, hook result, reel time, longest continuous hold, lift result, final outcome, bait spent and sale value. Record shop transactions, falls and discoveries separately. Keep logs local for the prototype.
- [x] **B-02 · Make comparison runs repeatable.** Provide a development-only way to fix weather, choose a fish, load a wallet and inventory, and replay a resistance pattern. Keep forced encounters out of ordinary playtest statistics.
- [x] **B-03 · Protect working rules.** Test an invalid cast, early withdrawal, empty wait, missed hook, incompatible rod, failed lift, full box and reload. An invalid cast costs nothing. A settled cast spends one bait exactly once. A successful release from a full box grants discovery and no saleable fish.
- [x] **B-04 · Align the field guide.** Remove the unconditional “1%” anglerfish label. At baseline the correct value is 8% of anchovy bites. Once habitats vary the odds, use habitat hints or derive percentages from the same data as the draw.

**Exit test.** Save a short unassisted first session and a controlled perch and pike run. Reconcile cast outcomes, bait and wallet changes. Keep this build available for comparison.

## 3. Phase 1 · Make the catch worth playing

### S-01 · Recover from an empty wallet

- [x] Offer emergency worms at Maya's counter when the player has zero usable bait, no saleable fish and cannot afford any stocked bait. Include the case where all ordinary bait is sold out.
- [x] Start with three loose worms in the retained starter jar. Charge nothing and leave ordinary stock unchanged. Recheck eligibility on claim, including repeated clicks.
- [x] Test the documented case with 500 units, no bait and no fish. Buy the level 2 rod, claim once, cast and sell a catch without restarting. Also lose all three attempts and verify recovery is available again.

### F-01 · Prototype one pike fight

- [x] Preserve the current cast, wait, timed hook and final lift. Enable the new reel logic for pike behind a development switch. Use perch as the easy comparison.
- [x] Track progress, tension and stamina on bounded scales from 0 to 100. Apply rates per elapsed second. Cue a surge through rod movement and sound before tension accelerates. Include a visible warning that works without sound or colour.
- [x] Let tired fish resist less. A player who responds to a warning must have enough time to recover. A player who releases indefinitely must eventually lose the fish.

| Fight state | Hold | Release | What the player sees |
|---|---|---|---|
| Calm | Gain progress, wear down the fish | Ease tension, lose a little progress | Steady rod and line |
| Surge warning | Continue at rising risk | Prepare for the pull | Rod bends and warning appears |
| Surge | Gain little progress, tension rises quickly | Shed tension, give up some line | Strong pull and visible tension change |
| Tired | Finish reeling with less resistance | Recover safely at a small cost | Pulls become shorter |

```mermaid
flowchart TD
    A["Hook with compatible rod"] --> B["Reel and read the rod"]
    B --> C{"First matching condition"}
    C -->|"1 · Tension reaches 100"| D["Line breaks"]
    C -->|"2 · Progress reaches zero"| E["Fish escapes"]
    C -->|"3 · Progress reaches 100"| F["Lift within 3 seconds"]
    C -->|"4 · Fight continues"| B
    F -->|Success| G["Record one landing"]
    F -->|Miss| E
```

**Proposed edge rule.** Resolve simultaneous line break and landing in the order shown. Start at the existing 5% progress. Once the lift begins, freeze fight values and allow the button to be released. End every cast once, even if a menu or movement interrupts it.

### F-02 · Prove that the controls matter

- [x] Replay the same pike pattern three ways. Continuous holding breaks the line on the test surge, permanent release loses the fish, and releasing on cue then reeling lands it. An ordinary perch remains easy to land.
- [x] Replay timed inputs at 30, 60 and 120 FPS. Check that results match and elapsed fight times differ by at most one frame of the slowest run, allowing for input sampling.
- [x] Test the existing 120 ms hook band and an optional wider band. Offer a button alternative to the forward lift gesture. Explain missed hook, weak rod, broken line, slack line and late lift separately.

### F-03 · Expand only after the pike test

- [ ] Use shared tuning data for strength, surge interval, warning duration, stamina and recovery. Keep rod compatibility separate from behaviour. Give each species a recognisable pattern.

| First tuning group | Species and signature |
|---|---|
| Gentle | Perch gives brief pulls, crucian carp twitches frequently, bream pulls steadily. |
| Bursts | Carp opens strongly, pike surges abruptly, zander alternates calm and resistance. |
| Sustained | Catfish keeps pressure on the line, beluga has long endurance. |
| Irregular | Eel changes rhythm, anglerfish pauses before a strong pull. |

**Trial durations for the reel phase** — Common 4–8 seconds, uncommon 8–15, rare 15–25 and trophy 25–45. Treat these as hypotheses. Shorten a fight if players have already learned its pattern and are waiting for it to end.

### F-04 · Give repeat catches a purpose

- [x] Roll length and weight once per fish from configurable species ranges. Store total landed and the largest and heaviest specimens separately. Keep prices fixed during this trial to isolate the effect of records.
- [x] Count full-box releases. Confirm a smaller repeat increases the count without overwriting a record. Selling, previewing and reloading must never count a catch twice.
- [x] Preserve existing discoveries during save migration. Display missing historical sizes as unknown until the next measured catch.

**Exit test.** Without coaching, a tester can land a perch, recognise a pike surge and explain when to ease off. Ask what made them cast again. If the answer is only “the bar had to fill”, revisit F-01 before expanding the roster.

## 4. Phase 2 · Make location matter

### L-01 · Compare two habitats

- [x] Start with the western shore and eastern trench. Give each a visible landmark and an almanac hint. For example, Maya might suggest trying anchovies beyond the eastern ridge for beluga.
- [x] Keep weather responsible for bite checks. After a bite, filter species by bait, apply the region's weights and normalise them. Preserve the existing rule that rod strength affects landing, not selection. Fall back to the original bait table if a configuration has no valid weight.
- [x] Compare the following candidate distributions with the baseline. Each row represents **anchovy bites**, not casts. Keep all other bait tables unchanged for the first trial.

| Location | Pike | Beluga | Anglerfish | Beluga per full cast in steady snow |
|---|---:|---:|---:|---:|
| Original lake | 84% | 8% | 8% | 7.50% |
| Western shore | 94% | 3% | 3% | 2.81% |
| Eastern trench | 65% | 28% | 7% | 26.25% |
| Future deep basin | 78% | 10% | 12% | 9.38% |

**Watch the trade-off.** The trench strongly favours beluga and slightly reduces anglerfish odds against baseline. Test travel time and earnings before adopting these weights. Add the basin only if the two-region trial changes player behaviour. Later candidates include reeds for carp, rocks for predators and adjustable hook depth.

### L-02 · Close the pre-drilling loophole

The current 12% exhaustion roll allows about 8.33 attempts per hole on average. Twenty pre-drilled holes can support about 167 attempts because the 8 m exclusion affects only new holes.

- [x] In a separate experiment, replace permanent per-hole exhaustion with recoverable fishing pressure shared by holes in the same patch. Use patches smaller than a habitat. Show reduced activity before the player spends bait.
- [x] Start with one pressure increase per settled cast that reaches its first bite check. Cap the penalty and restore activity over idle time. Early retrieval still spends bait. Drilling alone adds no pressure.
- [x] Compare 20 casts through one hole with one cast through each of 20 nearby holes using identical timing. Both must produce the same patch pressure. Test the patch boundary, departure and recovery. Nearby players must always have a viable alternative.

### L-03 · Remove the shortcut through the ice

- [x] Retain the crack warning and safe starting area. Preserve stress briefly across jumps on the same weak plate. Let moving away relieve it.
- [x] Rescue a fallen player on nearby verified stable ice with gear and catch intact. Use the starting bank only when no safe local point exists. Prevent repeated falls during recovery.
- [x] Test a full box on the far shore, repeated jumping, a legitimate escape and a blocked rescue point. Verify that a fall cannot grant a catch or charge bait twice.

**Exit test.** Ask a tester to target a beluga without naming a location. Record the clue they used and their route. Compare shore and trench results per minute including travel. Revisit the weights if one spot dominates every objective.

## 5. Phase 3 · Make progress last

### P-01 · Decide what survives a restart

**Owner decision · 27 December 2026** — Use a persistent fishing career. A fresh-start expedition remains a possible alternative for future competitions.

| State | Career trial | Fresh expedition |
|---|---|---|
| Almanac and personal records | Keep | Keep |
| Owned gear, wallet and bait | Keep | Reset to starter kit |
| Unsold fish | Keep until sold | Reset after explicit expedition end |
| Weather, ice, holes and shop stock | Refresh on a new outing | Refresh on a new expedition |

- [x] Define how the player ends an outing. Closing the application mid-trip must have a documented resume policy. For the career trial, preserve purchases and unsold fish, cancel an active cast and retain any settled bait cost.
- [x] Version the save and test migration on a copy. Preserve the ten discovery flags and unlock. Test a restart immediately after buying, selling, landing a record and using the last bait. Verify no duplicate funds, starter grants or fish.
- [x] When the tenth species lands, celebrate the completed lake and surface personal records. Avoid promising travel to an unavailable map.

### P-02 · Test the economy before adding equipment

The following baseline assumes ten uninterrupted casts, constant steady snow, level 2 gear, every bite landed and enough storage. Values are in shop units. Profit subtracts bait only.

| Bait | Jar cost | Expected sales | Expected profit |
|---|---:|---:|---:|
| Worms | 10 | 346.41 | 336.41 |
| Sweetcorn | 25 | 437.81 | 412.81 |
| Minnows | 55 | 515.16 | 460.16 |
| Shrimp | 120 | 619.69 | 499.69 |
| Anchovies | 220 | 1083.75 | 863.75 |

`Expected sales = 10 × bite probability × sum(species share × sale price)`

- [ ] Compare net earnings per **real minute**, including travel, failures, duplicate releases and shopping. Separate starter and upgraded rod results. Repeat after changing habitat weights or fight duration.
- [ ] Check the first upgrade with ordinary catches. The 500-unit rod is reachable from the starting 100 and ten worms alone only if all ten become yellow perch. Measure typical time to buy the rod and still afford another cast.
- [x] Test one optional purchase after the rod. Try a flexible rod with easier timing but slower heavy fights, or a depth finder that reveals activity without naming the next fish. Keep the existing inventory grid until capacity forces an interesting choice.

### P-03 · Check the reason to return

- [ ] Load a completed almanac, offer no new objective and observe what the player chooses. Record attempts to beat a personal best, explore or change equipment. Ask what would make a second outing worthwhile.
- [ ] Compare two short sessions with one uninterrupted session of equal total duration. Record time spent repeating purchases and time until the player can resume targeting their chosen fish.

**Exit test.** A returning player understands what was retained, can continue fishing without an enforced restart and can name a reason for their next outing. If no voluntary goal emerges, revisit records and discovery before adding more equipment.

## 6. Phase 4 · Two players, one lake

Keep fishing rules separate from camera and UI during solo development. Defer network implementation until the single-player tests pass. Start with two players, one map, independent inventories and one shared objective.

### M-01 · Define state ownership

| Authority | Responsibilities |
|---|---|
| Server | Time, weather, ice, holes, pressure, bite schedule, fish roll, outcome, inventory, transactions and records |
| Local player | Camera, input, immediate animation, sound and meter presentation |
| Shared view | Nearby drilling, lines, visible struggles, landings, records and optional location markers |

- [ ] Give each cast an ID and one terminal outcome. Send the hook timeline to the client and validate input against bounded server time. Test the 120 ms window with simulated latency and jitter. Compare equal timed inputs across host and guest.
- [ ] Exercise simultaneous drilling, casting at one hole, repeated purchase requests, disconnect during a fight and reconnect after a sale. Each player keeps their own bait, catch and wallet. No duplicate reward or abandoned reservation may remain.

### M-02 · Protect the shared experience

- [ ] Allow both players to use an existing hole with independent lines during the trial. Keep shop allowances per player. Cap shared pressure and verify one player cannot permanently empty a fishing area.
- [ ] Show the Starburst rocket to nearby players while keeping their cameras and controls independent. Test firing it during someone else's hook and lift.
- [ ] Verify a broken plate cannot trap a returning player. Confirm a guest can leave and return with the agreed progression intact.

### M-03 · Test one reason to cooperate

- [ ] Let one player mark a productive area and the other follow it. Show both players the resulting catch. Record whether either changes plans because of the other.
- [ ] If this succeeds, try a shared trophy landing or a timed smallest-fish contest. Keep player trading and public competitive rankings out of this build.

**Exit test.** Two players complete an outing, observe each other's catches and describe one decision they made together. Compare owner and guest outcomes under the same test conditions.

## 7. Balance reference · How long can the last two fish take?

The graph shows the chance of landing **both** anchovy-exclusive species by a given cast count under the original rules. Assumptions are independent draws, steady snow throughout, full waits, level 2 rod, no player mistakes and sufficient bait. Real weather changes and missed fish will alter these results.

```mermaid
xychart-beta
    title "Probability of collecting both rare fish"
    x-axis "Completed anchovy casts" [0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50]
    y-axis "Probability (%)" 0 --> 100
    line [0.0, 8.9, 28.0, 46.6, 61.8, 73.2, 81.5, 87.3, 91.3, 94.1, 96.0]
```

| Completed casts | At least one beluga | Both beluga and anglerfish |
|---:|---:|---:|
| 10 | 54.1% | 28.0% |
| 20 | 79.0% | 61.8% |
| 30 | 90.4% | 81.5% |
| 40 | 95.6% | 91.3% |
| 50 | 98.0% | 96.0% |

- Each target has a per-cast probability of `0.9375 × 0.08 = 0.075`.
- After `n` casts, the chance of both is `1 − 2 × 0.925^n + 0.85^n`.
- The mean time to both is `1 / 0.15 + 1 / 0.075 = 20 casts`. Reaching a 95% chance takes **48 casts**.
- If players reel in every pike, the expected pike count before both discoveries is `20 × 0.9375 × 0.84 = 15.75`. At 33.25 seconds each, that is **8 minutes 44 seconds of pike reeling alone**.

**What to compare.** Track total minutes to both species, the median and 95th percentile of casts, and minutes spent on unwanted pike. Keep incomplete sessions visible as a separate count. If the slowest runs still consist mostly of repeated pike, test clearer habitat hints or voluntary early release before raising rare fish probabilities globally.

## 8. Playtest checklist and change log

### Observe before explaining

- [ ] Give a new player the controls and a goal. Let them choose the first hole without coaching.
- [ ] Watch for missed cues, idle holding, repeated failures, unnecessary travel and the moment they decide to stop.
- [ ] Ask “What told you to let go?”, “Where would you drill next?” and “What would you come back for?”
- [ ] Pair the observations with the session log. Separate technical failures from preferences. Record the sample size and avoid treating a single enthusiastic player as proof.

| Measure | Starting hypothesis | If the result disappoints |
|---|---|---|
| Time to first landing | Under 2 minutes | Inspect aiming, prompt visibility and hook timing. |
| First shop transaction | 5–10 minutes | Check the return cue and shop discovery. |
| First meaningful upgrade | 10–20 minutes | Check earnings, missed hooks and restocking costs. |
| Voluntary first session | 20–40 minutes | Ask why the player stopped or continued. |
| Meaningful exploration | Both prototype areas, later 3+ regions | Check whether the player noticed a reason to travel. |
| Unrecoverable bait shortages | Zero | Reproduce and fix before continuing. |
| Longest uninterrupted hold | Compare with the original 33.25 s heavy reel | Look for a missing decision or an unreadable cue. |
| Continued play after completion | Establish a baseline | Note which self-chosen goals actually lead to a cast. |

Timing and exploration figures are trial targets. A satisfying short outing is a valid result. Record why a target was missed before adjusting mechanics.

### Copy for each change

| Field | Entry |
|---|---|
| Requirement ID and build | |
| Player problem and single change | |
| Seed, setup and comparison build | |
| Testers, attempts and incomplete runs | |
| Expected behaviour | |
| Observed behaviour and evidence | |
| Decision | Keep / retune / revert |
| Next change and owner | |

- [ ] Acceptance checks passed and baseline rules still hold.
- [ ] Product owner reviewed the playable result.
- [x] Update the GDD with accepted behaviour, numbers and remaining questions.

### Navigation for implementation

The original GDD points to these locations. Confirm paths against the working revision before editing.

| Topic | Starting point from the GDD |
|---|---|
| Fight and automated fishing tests | `Source/IceFishing/FishingFight.h`, `Source/IceFishing/FishingTests.cpp` |
| Draw weights, prices and bait | `Source/IceFishing/FishSpecies.h`, `Source/IceFishing/FishingBait.h` |
| Inventory and saves | `Source/IceFishing/BackpackComponent.cpp`, `Source/IceFishing/FishAlmanac.cpp` |
| Lake behaviour | `Source/IceFishing/DrillComponent.cpp`, `Source/IceFishing/ThinIce.cpp`, `Source/IceFishing/LakeWeather.cpp` |
| Controls and guide artwork | `Config/DefaultInput.ini`, `Art/FishGuide.png` |
