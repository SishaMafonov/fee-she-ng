# Ice Fishing — Game Design Document

**Winter Lake · Version 0.1.1 · Career trial · Single-player · First-person 3D · Windows PC · Unreal Engine 4.27.2**

With a hand drill, a simple rod and ten worms, the player sets out to **land all ten species on Winter Lake**. A quiet wait over the float gives way to a timed click, a steady reel and a quick lift through the ice. Selling fish at Maya’s red hut pays for the next trip out onto the lake.

**Persistent career.** Gear, money, bait, unsold fish, discoveries and personal records carry over. Each launch starts a new outing at the west bank. Closing during a cast cancels it. Bait already spent stays spent. The [trial report](Winter_Lake_Trials.md) separates experiments awaiting player feedback from standard rules.

[Lake and weather](#winter-lake) · [Fishing](#from-cast-to-catch) · [Bait and species](#bait-and-species) · [Trade](#backpack-and-trade) · [Progression](#almanac-and-progression) · [Controls](#controls)

## Core loop

1. **Pick a target.** The almanac shows the bait and rod needed for each missing species. The starting kit can land all three species that take worms.
2. **Find a spot.** Avoid cracks and shallows, then drill. A good hole can support several casts.
3. **Fish.** Weather sets the odds of a bite. Bait determines which fish can appear. Rod strength and timing decide whether the player lands it.
4. **Choose when to return.** The box holds ten fish. Once it fills, further catches still count toward the almanac but earn no money.
5. **Trade and try again.** Sell fish, replenish bait and save for the level 2 rod. Revisit a good hole or move on when the fish leave.

## Winter Lake

The player faces east from the west bank, with the red **Pine & Fin** tackle shop on the left. Ice covers roughly three quarters of the 250 × 250 m play area. A snowbank, spruce forest, rocks and distant mountains frame the lake. Either end door leads into the shop. The player exits on the same side.

### Reading the ice

| Surface | Player cue | Consequence |
| --- | --- | --- |
| Solid ice over deep water | Aim down about a metre ahead for the drill prompt. | Hold **E** for 2.6 seconds to cut a 28 cm hole. Releasing, moving, looking away, jumping or opening the backpack cancels the cut. |
| Shallows or weak ice | The prompt identifies the unsafe or shallow spot. | Move farther out or find solid ice before drilling. |
| Weak plate underfoot | Hairline cracks spread with an audible snap within 2.95 m of the centre. | Step clear or jump to reset the warning. Continuous pressure for 0.85 seconds breaks the plate. |
| Broken plate | Open water remains visible. | Falling in returns the player to the starting bank with gear and catch intact. The opening remains hazardous for the session. |

At the start of each session, **20 of 56** plates become weak. Their centres are at least 36 m from the start, giving the player room to learn near shore. The layout stays fixed until restart.

Drilled holes are safe to walk over. Their centres must be at least **1.05 m** apart. Every cast that consumes bait has a **12% chance** to exhaust its hole when the attempt ends, including early retrievals. A depleted hole stays empty for the session. Other existing holes remain usable, but new holes must be at least **8 m** from every depleted one.

### Weather and bite frequency

Weather starts at random. Every five minutes it shifts one row up or down over 90 seconds, even while the player is inside the shop. Both directions are equally likely except at the ends of the table, where the weather can only move back toward the middle.

| Weather | Chance per 5-second check | Chance of a bite within four checks |
| --- | ---: | ---: |
| Clear skies | 35% | 82.1% |
| Light flurries | 40% | 87.0% |
| **Steady wet snow** | **50%** | **93.8%** |
| Blowing snow | 45% | 90.8% |
| Heavy blizzard | 38% | 85.2% |

The last column assumes unchanged weather and uses `1 − (1 − p)⁴`, where `p` is the chance per check. During transitions, each check uses the current chance rounded to a whole percent. **Steady snow offers the best fishing.** Stronger storms reduce visibility. Weather leaves species selection, ice strength and hole depletion unchanged.

## From cast to catch

| Phase | Player action and feedback | Outcome |
| --- | --- | --- |
| Cast | Stand still, aim the centre dot into a drilled hole and left-click. | The float settles on the water. The hook drops 20 cm below it and the wait begins. |
| Wait | Watch the float for checks at 5, 10, 15 and 20 seconds. Click before the bite to retrieve early. | The first success draws one fish, which takes 1.35 seconds to approach. Four misses return an empty line. |
| Set the hook | The float dips as a marker crosses the green band. Left-click once in the band in either direction. | The band spans 43–57% of the meter. Each of 12 passes offers 120 ms to click within a 10-second limit. H before casting doubles the window to 240 ms. A mistimed click or timeout loses the fish. |
| Reel | Keep holding the left mouse button or press and hold again. The bar starts at 5%. | Heavy fish break free from the starter rod. Otherwise, holding fills the bar. Releasing drains one percentage point per second. At zero the fish escapes. |
| Lift | At 100%, an arrow appears. Push forward or press R within 3 seconds. The camera stays on the hole. | The player may release the button. A late or incomplete lift loses the fish. A successful lift records the catch immediately. |
| Land | The player sees the species, any new almanac entry and any warning about bait or the hole. | A kept fish briefly flops on the ice. If the box is full, the fish dives back through the hole. |

**Bait cost.** Each cast consumes one piece when the wait begins, even if the player withdraws or the fish escapes. Invalid targets, depleted holes and swings cancelled before the hook settles are free.

Walking away, jumping or turning away retrieves the line. Opening the backpack, starting a drill cut or falling through the ice puts the rod away.

| Standard reel | Required rod | Time per percentage point | Uninterrupted reel from 5% |
| --- | --- | ---: | ---: |
| Light | Either rod | 0.10 s | 9.5 s |
| Heavy | Level 2 | 0.35 s | 33.25 s |

## Bait and species

Each purchased jar supplies **10 casts**. Once a fish bites, the game chooses among species that take the equipped bait. The rod has no effect on this draw.

| Bait | Units per jar | Share of bites |
| --- | ---: | --- |
| Worms | 10.00 | Yellow perch 39%, crucian carp 33%, bream 28% |
| Sweetcorn | 25.00 | Bream 61%, carp 39% |
| Minnows | 55.00 | Yellow perch 54%, pike 23%, zander 23% |
| Shrimp | 120.00 | Yellow perch 75%, eel 13%, catfish 12% |
| Anchovies | 220.00 | Pike 84%, beluga sturgeon 8%, anglerfish 8% |

### Winter Lake species

| Species | Model length | Compatible bait | Minimum rod level | Units per fish |
| --- | ---: | --- | ---: | ---: |
| Yellow perch | 30 cm | Worms, minnows, shrimp | 1 | 40.00 |
| Crucian carp | 25 cm | Worms | 1 | 35.00 |
| Bream | 32 cm | Worms, sweetcorn | 1 | 35.00 |
| Carp | 35 cm | Sweetcorn | 2 | 65.00 |
| Pike | 46 cm | Minnows, anchovies | 2 | 60.00 |
| Zander | 38 cm | Minnows | 1 | 85.00 |
| Eel | 48 cm | Shrimp | 1 | 190.00 |
| Catfish | 43 cm | Shrimp | 2 | 95.00 |
| Beluga sturgeon | 50 cm | Anchovies | 2 | 335.00 |
| Anglerfish | 34 cm | Anchovies | 1 | 480.00 |

**Completing the collection requires all five bait types and the level 2 rod.** Each bait attracts at least one species that takes no other bait. Each species has a fixed fight class. The 48 cm eel is light, while the 35 cm carp is heavy. Upgrading the rod enables heavy catches without speeding up light ones.

**Targeting a beluga.** In steady snow, a full wait gives a 93.75% chance of a bite. Beluga account for 8% of anchovy bites. That gives the player a **7.5% chance per uninterrupted cast** to encounter a beluga. Landing it still requires the level 2 rod and a successful hook, reel and lift.

## Backpack and trade

The player starts a new career with **100.00 units**, a level 1 rod, an empty fish container, ten worms, one Starburst rocket and a level 1 drill. The drill stays in **Essentials** outside the 10 × 10 backpack grid.

| Item | Grid space | Storage rule |
| --- | --- | --- |
| Rod | 1 × 10 | Buying the upgrade replaces the starter rod in its existing space. |
| Fish container | 3 × 2 | Holds ten fish of any mix. Its detail panel shows capacity and total sale value. |
| Bait stack | 1 × 1 | Holds up to ten jars of one type, or 100 casts. A partly used jar occupies one jar slot. |
| Starburst rocket | 1 × 1 | Successful placement frees the cell. |

Each stack moves independently. Purchases fill matching stacks first, then free cells from left to right and top to bottom. Adding two jars to 90 worms leaves 100 in one cell and 10 in the next free cell. Casts consume the newest matching stack first. Empty stacks disappear except for the original worm jar.

Clicking a jar equips its bait type. Dragging leaves the choice unchanged. A purchase switches bait only if the previous type is empty. The last piece covers a full cast. After that, the player must switch bait or restock.

### Pine & Fin tackle shop

Maya buys one fish or the entire catch at fixed prices. Her catalogue shows quantities, individual prices and the total payout. She stocks 100 jars of each type per session. **Buy & equip** spends 500.00 units on the teal level 2 rod.

**Running out of bait.** Selling ten yellow perch caught with the starting worms would earn 400.00 units. With the starting 100.00, the player would have exactly enough for the new rod. Buying it would leave no bait, fish or money. Maya offers **three free worms** if there is no usable bait, no saleable fish and no affordable stocked jar. She refills the original jar without consuming stock and rechecks every claim.

## Almanac and progression

The almanac displays ten cards in two rows. A grey, locked card shows the fish’s length, compatible bait and minimum rod level. The first successful landing adds colour, a check mark and an animated preview. Releases from a full box count. Escapes and repeat catches add no new species. Every landing, including a full-box release, counts toward the species total and can set separate length and weight records. Species ranges are in [FishSpecies.h](Source/IceFishing/FishSpecies.h). Sale prices stay fixed.

| Event | What carries forward |
| --- | --- |
| Sell a fish | Its almanac entry and preview remain available. |
| Visit the shop or fall through ice | The current inventory, wallet, shop stock, drilled holes and broken plates remain in the session. |
| Restart | The v1 `WinterCareer_WinterLake` save retains purchases, gear, bait stacks, layout, unsold fish, money, discoveries, records and the unlock. It reads the old `FishAlmanac_WinterLake` slot without changing it. The shop restocks and the lake, weather and holes reset. |
| Land the tenth distinct species | The game celebrates completion and points to personal records. The player can keep fishing on Winter Lake. |

**Current scope.** Winter Lake is the only playable map. The next-level unlock has no destination yet. Drill upgrades are planned. Only the level 1 drill is available.

## Presentation and feedback

The red hut stands out against blue ice and pale morning light. Inside, warm lamps light Maya’s wooden counter and a mounted perch. Out on the lake, orange mittens and a bright float draw the eye to the rod and line. Ice chips and the sound of the auger mark each cut. A sharp crack warns of danger before the splash of a fall.

The fishing meter sits left of the hole, keeping the float visible. Dark panels use gold for prompts and mint green for successful timing. Short result messages explain what went wrong and what to try next. Each fish has six preview motions — idle, swim, bite, struggle, caught and flop. The [anglerfish’s glowing lure](Art/AnglerPortrait.png) gives the collection a fantasy element.

**Optional Starburst rocket.** The starter kit includes a single rocket. The player can place it on open snow or solid ice and light it from nearby. The camera follows a five-second fuse, launch and single burst, then restores the original view and controls. The display has no effect on fishing or collection progress.

## Controls

| Context | Input |
| --- | --- |
| Travel | **WASD** to walk, **mouse** to look, **Left Shift** to run, **Space** to jump. Inside the shop, movement is limited to walking. |
| Interact | Hold **E** to drill. Press **E** at a shop door, facing Maya at the counter or facing a placed rocket. Press **1** to place the rocket. |
| Fish | **F** draws or stows the rod. **Q** cycles available bait before casting. **Left-click** casts, retrieves early or sets the hook. Press **H** before casting to change timing. Hold to reel, then push the mouse forward or press **R** to lift. |
| Backpack | **B** opens or closes. Click to inspect or equip bait, drag to move and right-click to cancel a drag. Invalid drops leave items in place. |
| Catalogue | Click a jar, adjust quantity with **− / +** and buy. Use **Sell 1**, **Sell all** or **Buy & equip**. **Esc** closes the catalogue. |
| Almanac | **P** opens the list outdoors. It is unavailable while the line is out, drilling, submerged, using another menu or watching the rocket. Click a caught fish or use **arrow keys** and **Enter** to preview. **P** or **Esc** closes the list. |
| Preview | **Left-click** changes motion. **Left / Right** switches caught fish while keeping the motion. **P** returns to the list. |

## Design references

The original snapshot was revision `121d2fd`. The [field guide](Art/FishGuide.png) now lists anchovies for anglerfish. They represent **8% of anchovy bites** on the standard lake.

### Open playtests

The pike trial starts at 5% progress and uses tension, stamina, an audible warning and a visible release prompt. A break at 100 tension takes priority over an otherwise successful reel. At 100 progress, the three-second lift freezes the fight. The nine other reel patterns are unchanged. Test whether a new player understands when to ease off before expanding them.

Habitat, pressure, local rescue and finder trials have separate development switches. The [trial notes](Winter_Lake_Trials.md) describe their settings and remaining decisions. Travel time, earnings, the incentive to return and the two-player trial still need player evidence.

- [Fishing timing and weather odds](Source/IceFishing/FishingFight.h) · [Species and prices](Source/IceFishing/FishSpecies.h) · [Bait prices](Source/IceFishing/FishingBait.h)
- [Backpack and trade](Source/IceFishing/BackpackComponent.cpp) · [Almanac save](Source/IceFishing/FishAlmanac.cpp) · [Input mappings](Config/DefaultInput.ini)
- [Drilling](Source/IceFishing/DrillComponent.cpp) · [Thin ice](Source/IceFishing/ThinIce.cpp) · [Weather](Source/IceFishing/LakeWeather.cpp) · [Project guide](README.md)
