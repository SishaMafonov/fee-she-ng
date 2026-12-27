# Ice Fishing

Install Git LFS and run `git lfs install` before cloning. If you already have a checkout, run `git lfs pull` in the project folder before opening Unreal or Blender. Git LFS stores Unreal packages and maps, Blender projects and PNGs under `Art/`.

Open **IceFishing.uproject** in Unreal Engine 4.27.2 and press **Play**. Both the editor and game load `/Game/Maps/WinterLake`.

Use **WASD** to walk, **mouse** to look around, **Left Shift** to run and **Space** to jump.

On Windows with the default UE 4.27 installation and the editor target built, double-click **PlayIceFishing.cmd** to start a windowed game.

**Winter Lake playtests**  [PlayWinterLake.cmd](PlayWinterLake.cmd) enables the new pike fight in your career. [PlayPikeTrial.cmd](PlayPikeTrial.cmd) starts an isolated practice outing with level 2 gear and guaranteed pike. See the [trial notes](Winter_Lake_Trials.md) for individual switches, evidence and open playtests.

## Pine & Fin tackle shop

Turn left at the starting bank and walk up to the door at either end of the red hut. Press **E** to enter. Walk up to Maya at the counter, face her and press **E** to open her catalogue. Click **Sell 1** next to a species or **Sell all** to empty your container. Each button shows what you can sell and the catalogue shows the total before you sell everything.

You start with **100.00 units** and **10 worms**. Click a jar in Maya’s catalogue to see its price and the fish it attracts. Use **−** and **+** to choose a quantity. Every jar covers **10 casts**, and Maya has **100 jars of each type** per session. **Buy & equip** spends **500.00** to replace your starter rod with the teal level 2 rod. Check your balance in the backpack or catalogue.

Press **Esc** to close the catalogue. Face the exit and press **E** near the door to return to the same side of the hut. Your wallet, gear, bait, backpack layout and unsold fish carry over. A new outing refreshes the shop, ice, weather and holes. If you have no usable bait, no saleable fish and cannot afford any stocked jar, Maya gives you three free worms in your starter jar. This works even if the shop sells out.

## Choosing bait

Press **B** and click a jar to equip it. With the rod ready, press **Q** before casting to cycle through bait you own. The rod display shows the bait and the number of casts left. Buying bait keeps your current choice unless it's empty. A cast never switches to another type on its own.

| Bait | Price per jar | Share of bites with this bait |
| --- | ---: | --- |
| Worms | 10.00 | Yellow perch 39%, crucian carp 33%, bream 28% |
| Sweetcorn | 25.00 | Bream 61%, carp 39% |
| Minnows | 55.00 | Yellow perch 54%, pike 23%, zander 23% |
| Shrimp | 120.00 | Yellow perch 75%, eel 13%, catfish 12% |
| Anchovies | 220.00 | Pike 84%, beluga sturgeon 8%, anglerfish 8% |

Weather determines whether you get a bite. The game then draws from the species that take your bait. Save up for the level 2 rod before spending much on anchovies because pike and beluga will break free from the starter rod.

The bait choices draw on the Canal & River Trust’s guides to [worms](https://canalrivertrust.org.uk/things-to-do/fishing/learn-to-fish/fishing-baits/chopped-worm), [sweetcorn](https://canalrivertrust.org.uk/things-to-do/fishing/learn-to-fish/fishing-baits/sweetcorn) and [baitfish](https://canalrivertrust.org.uk/things-to-do/fishing/learn-to-fish/fishing-baits/live-and-dead-baits), plus [Wisconsin DNR’s catfish bait guide](https://dnr.wisconsin.gov/sites/default/files/topic/Fishing/Species_purffect_choice.pdf). [Animal Diversity Web](https://animaldiversity.org/accounts/Huso_huso/) lists anchovies among beluga prey, and [MBARI](https://www.mbari.org/animal/deep-sea-anglerfish/) describes anglerfish eating small fish. The specific restrictions, prices and odds are game balance choices for Winter Lake.

## Fish almanac

[View the Winter Lake field guide](Art/FishGuide.png)

Press **P** outdoors to see all ten Winter Lake species. Each card lists compatible bait. Grey fish also show the minimum rod level you need to land them. Each first catch fills in the fish in colour and adds a check mark. A fish you land with a full box counts even when you release it. Escapes and duplicate catches do not advance the count.

**Catch all ten species to complete Winter Lake.** Select a species to see your landed count, longest fish and heaviest fish. Full-box releases also count. Selling and previewing never add a landing. The versioned `WinterCareer_WinterLake` save imports prior discoveries and the unlock from `FishAlmanac_WinterLake`, leaving that slot intact. Old sizes remain unknown until a measured landing. The count starts with measured play.

Click a caught fish or use the **arrow keys** and **Enter** to see it up close. **Left-click** cycles through Idle, Swim, Bite, Struggle, Caught and Flop. **Left Arrow** and **Right Arrow** switch between caught fish and keep the selected motion. **P** returns to the list. Press **P** or **Esc** in the list to close it. The almanac is unavailable while fishing with a line out, drilling, submerged, watching a rocket, in the shop or using the backpack.

The preview fits each fish to the camera. During play the fish use their own model sizes. The lengths below refer to the models. Each bite gets its own length and weight for records. Each fish's draw weight determines its share of bites relative to other fish that take the same bait. The preview and rod level have no effect on this draw.

| Species | Length | Draw weight | Minimum rod level to land | Units per fish |
| --- | ---: | ---: | ---: | ---: |
| Yellow perch | 30 cm | 23 | 1 | 40.00 |
| Crucian carp | 25 cm | 19 | 1 | 35.00 |
| Bream | 32 cm | 17 | 1 | 35.00 |
| Carp | 35 cm | 11 | 2 | 65.00 |
| Pike | 46 cm | 10 | 2 | 60.00 |
| Zander | 38 cm | 10 | 1 | 85.00 |
| Eel | 48 cm | 4 | 1 | 190.00 |
| Catfish | 43 cm | 4 | 2 | 95.00 |
| Beluga sturgeon | 50 cm | 1 | 2 | 335.00 |
| Anglerfish | 34 cm | 1 | 1 | 480.00 |

Maya pays a fixed amount per fish. The starting values use relative Polish prices per kilogram from [Certa](https://certatrzebiez.pl/?page_id=16) for most species and [Pogórze](https://www.ryby.cieszyn.pl/) for carp and sturgeon. European perch stands in for yellow perch, farmed sturgeon for beluga, and [monkfish tail](https://popularnaryba.com/pl/menu/zabnica-249.html) for the fantasy anglerfish. To balance the game, `PriceCents()` in `FishSpecies.h` caps the reference rate at 80, adds 20, multiplies by `sqrt(23 / draw weight)` for rarity and rounds to the nearest five units.

The [anglerfish](Art/AnglerPortrait.png) length includes the glowing lure. Like the beluga, it takes anchovies. Either rod can land the anglerfish.

Edit the five percentages in `FFishingFight::FishChance` in `Source/IceFishing/FishingFight.h` to rebalance bites by weather. Edit `Source/IceFishing/FishSpecies.h` for eligible bait, weights and rod levels, and `FishingBait.h` for jar prices. `IceFishing.Fishing.Bait` checks every percentage roll for each of the five baits.

## Backpack

Press **B** to open or close the backpack. Select an item to inspect it. Drag the rod, fish container, bait jar or rocket to move it and right-click to cancel a drag. An invalid drop leaves the item in place. The layout lasts for the current player session.

The 10 × 10 grid starts with a 1 × 10 simple fishing rod, a 3 × 2 container with space for ten fish, a 1 × 1 bait cell and a 1 × 1 Starburst rocket. The level 1 ice drill stays in Essentials and uses no grid space. Drill upgrades are planned for later.

Each bait cell holds up to **10 jars of one type (100 casts)**. A partly used jar still takes one spot. Purchases fill existing stacks of the same type first, then use the first free cells from left to right, starting in the top row. For example, buying two jars with 90 worms in your backpack leaves 100 worms in the first cell and 10 in the next free cell.

Drag each stack independently. Its badge counts pieces in that cell. Click a stack to equip that bait and see the fish it attracts. Dragging leaves your selection alone. Fishing uses the newest matching stack first and frees its cell when empty. The original worm jar stays visible for restocking.

The artwork ships in `Content/Backpack`. To regenerate it, run `node Tools/PackArt.cjs` with the sharp package installed, then use the Unreal authoring command below with `ImportPack.py` instead of `author.py`.

### Starburst rocket

Your starting kit includes one rocket. Placing it spends it for this career. Close the backpack and press **1** outdoors to place it on open snow or solid ice ahead of you. A successful placement frees its cell. Stand nearby, face the rocket and press **E** to light it. The camera follows the five-second countdown, launch and single burst, then hands control back to you.

To rebuild the rocket assets, run `node Tools/PackArt.cjs` and `python Tools/firework_art.py` with NumPy installed, then run `import_firework.py` via the Unreal authoring command.

## Winter Lake

The playable square extends 125 m in each direction from the origin. The lake surface is at Z = 0 and covers roughly three quarters of the square. A continuous snowbank rises above the ice along the shoreline. Distant trees and mountains continue beyond the playable area.

The player starts on the west bank beside the tackle shop and faces east across the ice. The shop interior shares the lake map, so visiting Maya leaves the lake undisturbed.

### Weather

Each game starts at random with clear skies, light flurries, steady snow, blowing snow or a heavy blizzard. Every **five minutes of game time**, the weather takes one step toward calmer or stormier conditions. The change takes **90 seconds**. Clear skies can only turn snowier, and a blizzard always eases at the next check.

**Steady snow is the best time to fish.** It represents wet snow on Winter Lake. As the wind picks up, the bonus fades. Even in a blizzard, fish bite a little more often than in clear weather. The shop stays sheltered while the weather continues outside.

| Weather | Chance per 5-second check | Chance of a bite across four checks |
|---|---:|---:|
| Clear skies | 35% | 82.1% |
| Light flurries | 40% | 87.0% |
| Steady wet snow | 50% | 93.8% |
| Blowing snow | 45% | 90.8% |
| Heavy blizzard | 38% | 85.2% |

The last column assumes the same weather for the whole cast and uses `1 − (1 − p)⁴`, where `p` is the chance per check. During a transition, each check uses the current weather, with the percentage rounded to the nearest whole number. Once a fish approaches, you still need to hook and land it. Weather leaves species shares, rod requirements, hole depletion and ice strength unchanged.

These are game balance choices. An [open-water study at Escanaba Lake](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0257882) found better walleye trip success under lower light and little support for precipitation alone. [Winter lake research](https://doi.org/10.1029/2020JG006237) describes how fish activity under ice varies with species and light conditions.

To start in a blizzard, run `.\PlayIceFishing.cmd -WeatherLevel=4` in PowerShell. Use 0 for clear skies or 1–3 for intermediate conditions. The usual five-minute checks still apply.

The rendered `IceFishing.Weather.` tests with `-LakePhotos` save all five views to `Saved/Screenshots/Windows/Weather0.png` through `Weather4.png`. To regenerate the sky material and snowfall assets, run the Unreal authoring command below with `import_weather.py` after the original lake assets exist.

## Drilling

Stand still on solid ice, look down about a metre ahead and hold **E** for 2.6 seconds. The drill in Essentials is ready without equipping it. Release E, move, turn away, jump or open the backpack to cancel. Weak ice, shallow water and land are off limits. Leave at least 1.05 metres between hole centres.

Each 28 cm opening stays for the current session. The ice material reveals the water and cut edge while the player can walk over the opening. The lake surface still blocks collision traces, so the rod uses the selected `AFishingHole` actor's `WaterPoint()` to locate the water.

## Fishing

A cast uses **one piece of the equipped bait** when the hook settles underwater and the wait for a bite begins. A missed bite, an escape, a release or reeling in early still costs that one piece. Invalid targets, canceled swings and the fish preview are free.

Check the backpack for remaining bait and the sale value of your catch. You can finish a cast with the last piece of bait. At **x0**, switch bait or visit Maya before casting again.

Press **F** to take out or put away the rod. Stand still on the ice, aim the centre dot into a drilled hole and **left-click**. The player lifts the rod, swings the bait over the opening and lowers the hook. The float settles on the water with the hook 20 cm below it.

1. **Watch the float.** At 5, 10, 15 and 20 seconds the game checks for a fish using the [current weather](#weather). The first success ends the search and a fish swims up to bite. After four misses the line comes back empty, costing one piece of bait in total. Left-clicking while waiting retrieves the line early.
2. **Set the hook.** When a fish bites, the marker moves back and forth for up to **10 seconds**, taking about **0.86 seconds** each way. Watch a few passes to find the rhythm, then left-click once in the green band in either direction. The band spans 43% to 57% of the meter, giving you 120 milliseconds on each of 12 passes. Before casting, press **H** with the rod equipped to switch between the 120 ms and 240 ms windows. Clicking outside the band or letting time run out loses the fish.
3. **Hold to reel in.** Keep the left mouse button down after setting the hook, or press and hold it again. The bar starts at **5%** on both rods. On the standard reel, releasing costs **1% per second**. Hold again to resume. In the pike trial, release during the warning and strong pull, then hold during calm water. At 100 tension the line snaps. At **0%** the fish swims away.
4. **Lift the fish.** At **100%**, an up arrow appears. Push the mouse forward or press **R** within **3 seconds**. You can let go of the button or keep holding it. The camera stays on the hole during the pull. If the countdown runs out, the fish escapes.
5. **Check the catch.** The fish comes up through the hole and wriggles on the line. A kept fish flops on the ice briefly and counts toward the container immediately. Press **B** and select the container to see totals by species. If all ten spaces are occupied, the fish is released back into the hole. Left-click on the hole to try again.

| Standard reel | Rod needed | Time per 1% | Uninterrupted hold from 5% |
|---|---|---|---|
| Small (perch, crucian carp, bream, zander, eel, anglerfish) | Either rod | 100 ms | 9.5 seconds |
| Big (carp, pike, catfish, beluga) | Level 2 | 350 ms | 33.25 seconds |

A big fish breaks free from the starter rod after you set the hook. Walking away, jumping or turning away retrieves the line. Opening the backpack, starting the drill or falling through the ice puts the rod away.

### When the fish move on

Each attempt that used bait has a **12% chance** of depleting its hole when it ends, even if you reel in early. A cancelled swing costs nothing and skips this roll. Depleted holes stay empty for the session. Trying one again costs no bait. Use another existing hole or drill on solid ice at least **8 metres** from any depleted hole. You can tune `DepletionChance` and `RestMetres` in `DrillComponent.h`.

## Thin ice

The map generator cuts 56 separate ice plates in deep water, at least 36 metres from the starting point. Each new game chooses 20 of them as weak spots. Their positions stay fixed until the map reloads. Use `-LakeSeed=773` to replay a particular layout.

Look for branching cracks. Stepping into the central 2.95 metres of a weak plate makes the cracks spread with a warning sound. Move clear or jump before 0.85 seconds of continuous pressure to prevent a break. A broken plate stays open, including after a fall. The player returns to the starting bank with their gear intact.

## Build and test

On a fresh checkout, use Visual Studio 2019 with the C++ game development workload and the Windows 10 SDK. To open C++ files from Unreal Editor, right-click `IceFishing.uproject` and choose **Generate Visual Studio project files**. This creates `IceFishing.sln` beside the project. The PowerShell commands below also generate the solution, then build and test the game from the repository root.

```powershell
$engine = 'C:\Program Files\Epic Games\UE_4.27\Engine'
$project = (Resolve-Path .\IceFishing.uproject).Path
& "$engine\Binaries\DotNET\UnrealBuildTool.exe" -ProjectFiles "-Project=$project" -Game -Rocket -2019
& "$engine\Build\BatchFiles\Build.bat" IceFishingEditor Win64 Development $project -WaitMutex
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project -game -NullRHI -NoSound -NoHMD -unattended -nop4 '-ExecCmds=Automation RunTests IceFishing.Lake.RoundTrip' '-TestExit=Automation Test Queue Empty'
```

The test checks the starting surface, four boundaries and the walk from shore onto ice and back. To capture the starting view, return view and aerial overview, replace `-NullRHI` with `-RenderOffscreen -dx11 -LakePhotos -windowed -ResX=1600 -ResY=900`. Screenshots go to `Saved/Screenshots`.

Use `Automation RunTests IceFishing.` in the rendered command to include the backpack, drilling, fishing, thin ice and forest tests. The backpack tests exercise grid placement, storage capacity, popup input and returning control to the player. The drilling test checks placement, cancellation, multiple holes and walking over a bore. `IceFishing.Fishing.RodAndHook` checks the rod controls, targeting, hook motion and depth, retrieval, stowing, landing and storing the selected species, losing a fish and releasing a catch when the container is full. `IceFishing.Fishing.Timing` checks the hook window, hold and release rates, rod strength, delayed frames and the three-second mouse pull. The thin ice test checks plate placement, backing away, breaking through, keeping gear and running into an existing hole.

`IceFishing.Fishing.Almanac` checks locked entries, mouse and keyboard controls, repeat catches, saving and the final unlock. With `-LakePhotos`, see `Saved/Screenshots/Windows/Almanac*.png`. The almanac, preview and rod tests use temporary save slots.

`IceFishing.Shop.Market` checks purchases, stock limits, sales and insufficient funds. `IceFishing.Shop.Visit` walks to the hut, checks both entrances, trades at the counter and equips the upgraded rod outside. With `-LakePhotos`, see `Saved/Screenshots/Windows/Shop*.png`.

## Forest detail

The five spruce meshes have four levels of detail. The four shoreline rocks have three. Unreal selects a mesh by its projected screen size, so larger trees retain detail farther away. The shared paint material uses dithered transitions. LOD0 remains the collision mesh for solid trees and rocks.

To check the LODs, run the rendered test above with `Automation RunTests IceFishing.Lake.` in place of `Automation RunTests IceFishing.Lake.RoundTrip`. The additional test validates triangle counts and estimates forest triangles in the starting camera frustum before occlusion, shadows and transition blending.

To retune the thresholds, edit `Tools/lods.py` and run the authoring command below with `lods.py` in place of `author.py`. This replaces the generated LODs on the nine existing assets without rebuilding the map.

## Authoring

Each `Art/<Id>.blend` contains an original rig, a packed texture and six looping actions. The game loads `Content/Fish/<Id>`. The procedural builder uses the profiles, markings and motion settings in `Tools/fish_species.py` for the nine additional species. The perch has its own profile in `Tools/perch.py`. The anglerfish has custom mouth and lure geometry in `Tools/angler.py`.

To regenerate from source, save any manual edits separately. These commands overwrite the respective Blender files, write FBXs and textures under `Saved/<Id>`, then reimport them using the engine variables above. The importer preserves existing material graphs. Run only the pair for the assets you want to rebuild.

```powershell
$blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
# Anglerfish only
& $blender -b --factory-startup --python-exit-code 1 --python Tools/school.py -- Angler
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\import_angler.py" -NullRHI -unattended -nop4

# All nine additional species, including the anglerfish
& $blender -b --factory-startup --python-exit-code 1 --python Tools/school.py
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\import_school.py" -NullRHI -unattended -nop4

# Original yellow perch
& $blender -b --factory-startup --python-exit-code 1 --python Tools/perch.py
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\import_perch.py" -NullRHI -unattended -nop4
```

Run `& $blender -b --factory-startup --python-exit-code 1 --python Tools/fish_guide.py` to check the ten saved rigs, action loops and packed textures and render `Saved/FishGuide.png`. Substitute `Tools/angler_portrait.py` for a close-up in `Saved/AnglerPortrait.png`. In Unreal, run `IceFishing.Fishing.FishPreview` with the rendered test options to exercise all 60 clips. With `-LakePhotos`, see `Saved/Screenshots/Windows/*Preview*.png`. The rod test uses controlled rolls to check a first-check anglerfish catch, four misses, a catfish escape on shrimp and an anglerfish on the final check with the last anchovy.

The map, meshes, textures and materials are included in `Content`. They can be edited directly in Unreal. The Python scripts and the LakeEditor module are only needed to regenerate the original scene.

To reproduce the initial assets, work in a separate clean copy containing the project descriptor, Config, Source and Tools, with an empty Content directory. After building the editor target, run the following with Python 3, NumPy and Pillow installed, using the PowerShell variables above for that copy.

```powershell
python Tools\geometry.py
python Tools\textures.py
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\author.py" -NullRHI -unattended -nop4
```

Geometry is authored in metres and converted to Unreal centimetres on import. The assembly script reuses existing assets and refuses to replace an existing map.

### Shop assets

To regenerate the four specialty jar textures and import missing baited hooks, use the commands below. The rod importer skips existing meshes.

```powershell
node Tools\PackArt.cjs
python Tools\geometry.py
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\ImportPack.py" -SpecialBait -NullRHI -unattended -nop4
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\import_rod.py" -NullRHI -unattended -nop4
```

With the lake materials in place, the following commands generate the room, Maya, signs, upgraded tackle and catalogue art. They require NumPy, Node with sharp, and the ten Blender projects in `Art`. The shop importer skips packages that already exist.

```powershell
python Tools\geometry.py
python Tools\shop_art.py
node Tools\PackArt.cjs
& $blender -b --factory-startup --python-exit-code 1 --python Tools/shop_icons.py
& "$engine\Binaries\Win64\UE4Editor-Cmd.exe" $project /Engine/Maps/Entry -run=pythonscript "-script=$PWD\Tools\import_shop.py" -NullRHI -unattended -nop4
```
