# Winter Lake · Playtest build

27 December 2026 · Unreal Engine 4.27.2 · Windows · Based on `121d2fd`

The [requirements checklist](Winter_Lake_Requirements.md) tracks technical checks separately from phase exits. Human participants so far **0**. The first open exit is an unassisted baseline outing. The product owner chose persistent careers. Roster expansion and network implementation await playtest feedback.

## Start a session

| Use | Launch from the project directory |
| --- | --- |
| Original reel and fresh inventory for comparison, separate copy | [Baseline launcher](Saved/Comparisons/LakeBaseline121d2fd/PlayIceFishing.cmd) |
| Career with the standard reel | [PlayIceFishing.cmd](PlayIceFishing.cmd) |
| Career with the new pike fight and normal draws | [PlayWinterLake.cmd](PlayWinterLake.cmd) |
| Practice with a level 2 rod, minnows, steady snow and guaranteed pike | [PlayPikeTrial.cmd](PlayPikeTrial.cmd) |
| Compare a guaranteed perch from the starter rod | `.\PlayWinterLake.cmd -LakeFixedWeather=2 -LakeSeed=773 -LakeFish=Perch` |
| Buy the last affordable rod at Maya's counter | `.\PlayIceFishing.cmd -LakeWallet=500 -LakeUnits=0` |
| Isolated two-area test | `.\PlayIceFishing.cmd -LakeHabitats -LakeRod=2 -LakeBait=Anchovies -LakeUnits=50 -LakeSeed=773` |
| Pressure only | `.\PlayIceFishing.cmd -LakePressure` |
| Local rescue only | `.\PlayIceFishing.cmd -LakeRescue -LakeSeed=773` |
| Try a post-upgrade purchase | `.\PlayIceFishing.cmd -LakeFinder -LakeRod=2 -LakeWallet=200` |
| Completed almanac with a late-game kit | `.\PlayWinterLake.cmd -LakeComplete -LakeRod=2 -LakeWallet=300 -LakeBait=Anchovies` |

The baseline is a local copy with its own Content, Binaries, Source, Config, logs and saves under `Saved/Comparisons`. Keep that folder if clearing generated files. All launchers use the installed UE4 editor in game mode. No packaged release is required.

**Controls.** Walk with WASD, hold E to drill, equip with F, point at the hole and left-click. H before casting switches the hook window. Click in the band, then use left mouse to reel. Push the mouse forward or press R at the arrow. Use P for records and B for the pack. Give uncoached testers only the controls and a goal.

**Development setup.** `-LakeSeed=773` repeats the ice, weather stream, encounter draws and measurement stream given the same inputs. `-LakeFixedWeather=0` through `4` freezes weather. `-LakeFish=Pike` forces the first check, including rod compatibility checks afterward. The pike rhythm is fixed relative to the hook. `-LakeBait=Minnows`, `-LakeUnits=10` (0–100), `-LakeRod=2`, `-LakeWallet=500` (whole units) and `-LakeBox=Perch+Pike` set up a kit. Use asset IDs from [FishSpecies.h](Source/IceFishing/FishSpecies.h) and bait names from [FishingBait.h](Source/IceFishing/FishingBait.h).

Forced weather, fish, kits, completion and unattended automation use a disposable in-memory career and the **Controlled** journal. A seed or a gameplay switch by itself still uses the normal career. The baseline copy uses the original almanac-only rules. Avoid running two regular games against the same local career at once.

## What was tested

### B-01 through B-04 · Reference build

The reference build passed the rendered Almanac, RodAndHook, Timing and Baseline tests. The controlled comparison used seed 773, level 2, ten minnows and steady snow. Two paid casts produced a perch and a pike, two discoveries, eight remaining minnows and one sale of 100 units. Wallet 100 → 200. The automated comparison advances the encounter clock directly. Its wall time cannot stand in for a player's outing.

[Reference log](Saved/Comparisons/LakeBaseline121d2fd/Saved/Logs/Baseline.log) · [Controlled journal](Saved/Comparisons/LakeBaseline121d2fd/Saved/LakeSessions/Controlled/E5A7990D4936B107CB9E6A925C90AAB9.jsonl) · [Regenerated field guide](Art/FishGuide.png)

### S-01 · Recovery

From 500 units, no fish and no bait, buying the rod leaves zero. Maya checks all stocks, wallet, all bait stacks and saleable catch. A claim adds three loose worms to the retained jar, equips it and leaves the stock unchanged. Repeating the claim fails until eligible. Automated coverage includes a perch sale for 40, losing all three attempts, unaffordable stock and a completely sold-out shop.

### F-01 and F-02 · One active reel

The pike trial starts at 5 progress, 0 tension and 100 stamina. Each five-second cycle starts with 2.5 seconds of calm, one second of warning and a pull of up to 1.5 seconds. The rod dips and the display changes from HOLD TO REEL to RELEASE NOW. After release it says GIVE LINE. The warning uses a higher-pitched version of the game's IceCrack sound. A listening pass is still needed. The test runs disabled audio.

| Same timed inputs | 30 FPS | 60 FPS | 120 FPS | Result |
| --- | ---: | ---: | ---: | --- |
| Hold continuously | 4.667 s | 4.650 s | 4.650 s | Line snapped |
| Release immediately | 1.667 s | 1.667 s | 1.667 s | Fish escaped |
| Release on three cues and resume | 16.067 s | 16.067 s | 16.067 s | Reached lift and landed |

The three pike rows use simulated input clocks, with a maximum spread of 17 ms. The perch uses the unchanged 100 ms per point. Time to lift excludes waiting, hooking and the lift gesture. Tension at 100 takes priority, then zero progress, then full progress. The three-second lift freezes the fight. H toggles 120 and 240 ms. R works as an alternative to the swipe.

[Replay log](Saved/Logs/CareerPike.log) · [Surge warning](Saved/Screenshots/Windows/PikeWarning.png) · [Landing](Saved/Screenshots/Windows/PikeRecord.png)

**F-03 remains open.** Observe a new player landing a perch and reading the pike. Ask what told them to ease off and what motivated the next cast. Keep the nine other reels unchanged until this is understood.

### F-04 and P-01 · Records and career

Each encounter gets a single measurement from a separate random stream. The trial ranges are balance values in millimetres and grams. The art and fixed prices stay unchanged. A full box still earns one landing and any new record. The selected almanac card shows the count and separate maxima. Earlier discoveries are preserved with unknown measurements. History before the first measured landing cannot be reconstructed.

Ending the application ends the outing. Reopening starts at the bank with fresh ice, weather, holes and shop stock. The active cast is cancelled. A settled bait cost is saved immediately, even when it was the last unit. Trades and landings also save immediately. The pack retains layout, selected bait, stack order, owned gear, the starter rocket if unspent, unsold catch and wallet. A placed rocket is spent. The optional finder is retained and its readout is visible with the finder trial enabled.

Career version 1 writes `WinterCareer_WinterLake.sav`. If absent, the game reads `FishAlmanac_WinterLake.sav` without modifying it. The automation copied a 1,323-byte legacy slot with two discoveries and separately checked all ten flags and the unlock. Reload cases include purchase, last bait, landing, smaller repeat, independent weight record and sale. The tenth species points to records. No other map is advertised.

### L-01 through L-03 · Separate experiments

| Development switch | Trial setting | Technical evidence |
| --- | --- | --- |
| `-LakeHabitats` | West of X=0, Pine & Fin marks the shore. East of the boundary, follow the ridge toward the trench. The almanac gives anchovy hints. | All 100 percentile rolls checked. Pike / beluga / anglerfish shares are 84 / 8 / 8 on the original lake, 94 / 3 / 3 west and 65 / 28 / 7 east. The other four bait tables are unchanged. |
| `-LakePressure` | World-owned 16 m squares. Each first bite check adds 3 percentage points of penalty for subsequent casts, up to 20. After 25 idle seconds, recover one point every five seconds. | Twenty evenly timed casts in one hole or twenty nearby holes reach the same cap. The adjacent square starts fresh. Full recovery takes 125 seconds. The angler sees reduced activity before spending bait. |
| `-LakeRescue` | Retain pressure through up to one second in the air above the same weak centre. Stepping clear resets it. Search rings at 6.5, 8.5 and 11 metres for stable ice, hazard clearance and space for the capsule. Fall back to the bank if none qualifies. | Tested a far-side full box, two jumps, stepping clear, a blocked candidate, a point outside the lake, repeated falls and interruption of a settled cast. |

The [initial rendered experiment](Saved/Logs/LakeExperiments.log) passed nine tests. The [final run](Saved/Logs/LakeFinalSwitches.log) passed all ten with the pike, habitat, pressure, rescue and finder switches active, fixed steady snow and a level 2 pike kit. Player choice of route, clue recognition and real earnings including travel remain open. No basin was added.

### P-02 and P-03 · Economy and return visits

The finder costs 150 units and uses no extra backpack cell. When testing `-LakeFinder`, reopen Maya's catalogue with the level 2 rod equipped. Aim at a usable hole to see the bite chance per check. The finder never names the next fish.

**Simulated earnings.** These are estimates for choosing tests. No player earnings or real travel times have been measured. Each scenario uses 1,000 seeded outings of 20 casts in steady snow, ten storage spaces, one drill and one return. Assumptions include 90% successful hooks, 95% successful lifts, ideal pike response, 6.4 m/s travel over 25 m each way or 150 m for the trench, and 15 seconds of shop time. The model includes empty waits, rod failures, late lifts and releases. It omits re-drilling, ice detours and changing weather. Net value deducts the nominal cost of all bait and excludes equipment purchases.

| Setup | Starter units/min | Level 2 units/min | Level 2 beluga/min |
| --- | ---: | ---: | ---: |
| Worms, original lake | 40.43 | 40.43 | 0 |
| Anchovies, original lake and standard pike | 27.18 | 48.79 | 0.087 |
| Anchovies, original lake and active pike | 27.18 | 67.73 | 0.121 |
| Anchovies, western shore and active pike | −37.50 | 35.51 | 0.043 |
| Anchovies, eastern trench and active pike | 12.81 | 99.38 | 0.364 |

The model favours the trench for both upgraded earnings and beluga. Keep the weights experimental. Compare actual routes and early returns to sell a full box before adopting them. Separate worm runs return every ten casts, replenish one jar and buy the rod as soon as possible. The simulated median was **9.08 minutes**, with 95% at or below **9.77 minutes**. All 1,000 runs reached the upgrade. The real-minute and voluntary purchase checks are still open.

[Simulation source](Source/IceFishing/LakeTrialTests.cpp) · [Results in the full test log](Saved/Logs/WinterFull.log)

### Measuring player sessions

Logs stay on this machine in `Saved/LakeSessions/Play` and `Saved/LakeSessions/Controlled`. One JSONL file represents one outing. Coordinates are centimetres, wallet and transaction values are cents, weather is intensity 0–1, and a bite time of −1 means the bite never arrived. A settled row opens a paid cast. Its matching cast row is the single terminal result. An abrupt process kill can leave an unmatched settlement and the analyzer flags the incomplete outing.

```powershell
python Tools\lake_sessions.py
python Tools\lake_sessions.py --controlled
```

[The analyzer](Tools/lake_sessions.py) checks wallet, bait and terminal cast IDs. It reports shopping time, purchases, first cast, landing, upgrade, longest hold, area visits and earned value per elapsed minute by rod. It credits kept fish at landing and subtracts each piece of bait at its nominal replacement cost, including free supplies. Actual wallet movement is separate. Fixtures that inject inventory mid-session can trigger reconciliation warnings. Controlled sessions never contribute to ordinary results. The anchovy summary counts completed and unfinished attempts separately, with median and p95 for completed runs.

For a new player, pair the session ID with a short note on the first hole, earliest missed cue, reason to stop and reason to cast again. After the pike decision, try the two-area test and ask the player to target beluga without naming a place. For a returning player, compare two short outings with one equally long continuous outing. Record any repeat purchases, time to the first chosen cast and the player's own next goal.

### Phase 4

Network work is deferred by the checklist until solo playtests pass. No host/guest validation, multiplayer rewards, shared markers or cooperation results are claimed.

## Decisions and next observations

The technical comparison uses seed 773 unless noted. The owner selected the career option. All other tuning is provisional. No human attempts or review decisions have been entered.

| ID | Player problem and comparison | Observed outcome | Decision and next owner |
| --- | --- | --- | --- |
| B-01–04 | Reproduce an outing on the archived reference | Two controlled catches and one sale reconciled | Keep reference. Tester to choose a first hole unaided. |
| S-01 | Recover after the 500-unit upgrade or no stock | Three worms once, new claim after three losses | Keep. Tester to find the offer unaided. |
| F-01–02 | Replace one continuous hold with a readable decision | Nine timed pike replays, three terminal outcomes | Keep behind switch. Tester to explain release and listen for the cue. |
| F-04 | Give repeats value without changing prices | A smaller repeat increased the count, maxima survived reload | Keep for trial. Tester to identify their next record goal. |
| L-01 | Give anglers a reason to cross the ice | Checked every draw in three tables. Model favours the trench. | Hold weights. Tester to choose a beluga route. |
| L-02 | Prevent stockpiling nearby holes | Two sequences of 20 checks reached the same pressure | Compare perceived activity with the standard lake separately. |
| L-03 | Remove free travel after a fall | Local recovery and blocked position checks passed | Tester to check return distance on unfamiliar ice. |
| P-01 | Retain purchases and unsold catch | Legacy copy and complete collection migrated | Keep career. Tester to resume a trip after closing mid-cast. |
| P-02–03 | Measure purchases and voluntary replay | Simulation and optional finder available | Observe purchases and a return session before tuning. |

For each player, record the session ID, build, switches, first hole, cue or clue noticed, stopping reason and unanswered questions. Mark unfinished attempts separately. The observer should distinguish input failures from preferences. Record the owner's keep, retune or revert decision against each requirement.

## Reproduce the checks

The reference build ran four tests. The updated build ran the 26-test `IceFishing.` suite with screenshots. The first run passed 25. The capture two tenths of a sweep before the scheduled click coincided with a late hook in RodAndHook. I moved that screenshot two passes earlier without changing the gameplay timing, scheduled strike or assertions. Both RodAndHook and Timing passed in the focused rerun at 1280 × 720 with screenshots. All 26 distinct Unreal tests have a passing result across those runs.

[Full run](Saved/Logs/WinterFull.log) · [Rod and timing rerun](Saved/Logs/WinterRodPhotos.log) · [Completed almanac](Saved/Screenshots/Windows/AlmanacComplete.png) · [Full-box release](Saved/Screenshots/Windows/HoleDepleted.png)

From the repository root in PowerShell, with UE4.27 installed and the project closed, run the following.

```powershell
$engine = 'C:\Program Files\Epic Games\UE_4.27\Engine'
$project = (Resolve-Path .\IceFishing.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" IceFishingEditor Win64 Development $project -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3 -NoUBTMakefiles
$game = @($project,'-game','-RenderOffscreen','-dx11','-windowed','-ResX=1280','-ResY=720','-LakeSeed=773','-LakePhotos','-NoSound','-NoHMD','-unattended','-nop4','-TestExit=Automation Test Queue Empty')
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" @game '-ExecCmds=Automation RunTests IceFishing.' '-Log=LakeRegression.log'
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" @game -LakeRescue -LakePressure -LakeHabitats -LakePike -LakeFinder '-ExecCmds=Automation RunTests IceFishing.Trials+IceFishing.Hazards.ThinIce' '-Log=LakeSwitches.log'
python Tools\test_lake_sessions.py
```

Check each `Test Completed` result in the logs because this editor can return exit code zero even when an assertion failed. The three Python checks cover a sale and upgrade, free worms with a missing terminal row, and duplicate or inconsistent records.
