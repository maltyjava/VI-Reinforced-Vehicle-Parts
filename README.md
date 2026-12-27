# VI - Reinforced Vehicle Parts

A single-player mod for GTA VI that adds a **Durability** tab to the mod shop (at the end of Bodywork), with parts that
make a car tougher in crashes and gunfights. The parts change how the metal behaves in the crash itself: the mod
never repairs the car or gives health back.

| Part | Price | What it does |
|---|---|---|
| Reinforced Front Bumper | $15,000 | Stronger metal in the front third. Less crumpling and wheel bending in front-end crashes. |
| Braced Front Bumper | $30,000 | The same place, stronger again. |
| Reinforced Rear Bumper | $15,000 | Stronger metal in the rear third. Less crumpling and wheel bending in rear-end crashes. |
| Braced Rear Bumper | $30,000 | The same place, stronger again. |
| Reinforced Panels | $20,000 | Stronger metal along both sides, around the doors. Less crumpling in side impacts. |
| Braced Panels | $40,000 | The same place, stronger again. |
| Bulletproof Windows | $25,000 | The game's own bulletproof glass, now for sale, with three fixes for crashes (see below). |
| Bulletproof Tyres | $25,000 | The game's own bulletproof tyres, now for sale. |
| Reinforced Chassis | $50,000 | The game's own level 4 armor. Much less engine damage in crashes, and protection from gunfire. Doesn't reduce crumpling. |

In reinforced metal about half of each new dent stays, in braced metal about a quarter. Cars still crumple, bumpers still
come off and wheels still bend, just later. A place holds one of the two: buying the other one replaces it.

**Bulletproof windows in crashes.** In the plain game a crash cracks them on the inside while they still look whole. After
that, bullets leave no marks on them, and people can be thrown out through a windscreen that is still there. With this mod
they stay whole in crashes, they keep showing bullet marks, and nobody is thrown out while the bulletproof windscreen is in
its place. This goes for every car that has them. Normal windows break as before.

**No game files are changed, copied or included.** The mod is one plugin. While the game loads its shop and vehicle
lists, the plugin adds its own rows to them in memory.

## What you need

- GTA VI **1.0.2.1** and a launcher that runs it with a mods folder. With another game version the plugin adds nothing.
- One of these two. It doesn't matter which, or whether you install it before or after this mod:
  - [VISE](https://github.com/letilav0/VISE) 0.9.9 or newer (tested with 1.0.1)
  - [ViceHook](https://github.com/0x000NULL/vicehook) 0.29.2 or newer. If you have neither, the installer offers to download
    and install ViceHook 0.34.0 for you.

**Which launchers?**

| Launcher | State |
|---|---|
| LMB 0.8 | Works, tested with 0.8.1 and VISE 1.0.1. |
| VODKA | Should work, also with VISE. Not tested in the game yet. |
| LMB 0.9 | Works. An earlier version was tested in the game with 0.9.0, and what is new since then only outside the game. |
| larp and others | Should work, not tested. |

## Install

1. **Back up your saves.** Taking the mod out while a saved car still has the parts is untested.
2. Close the game and the launcher.
3. Download this mod's zip from [Releases](../../releases), unpack it and run `install.bat`. It:
   - asks if it may scan your PC for your launchers. Say no to type the folder yourself.
   - asks which launcher to use, if you have more than one
   - looks for VISE and ViceHook, and if both are missing, asks before it downloads ViceHook
   - puts `crumple.asi` in the mods folder, and a second copy in the `plugins` folder beside the launcher's program, where
     VISE looks for it. Only one of them does the work.
4. Start the game and go to any mod shop > Bodywork > Durability.

The download comes only from ViceHook's own GitHub release, and the installer checks that the file is exactly the
expected one before using it. It takes only `ViceHook.dll` from it, without a trainer menu, and doesn't replace a ViceHook
you already have. If you want ViceHook's menu too, run ViceHook's own installer first.

**By hand:** put `crumple.asi` in your launcher's mods folder. With VISE, also put it in VISE's `plugins` folder, which is
beside `vise_core.dll`. Without VISE, put `ViceHook.dll` in the mods folder too.

**Updating from 0.12.3:** run the new `install.bat`. If VISE stopped the mod from working, that is all you need to do.

**Updating from 0.11.4 or older:** run the new `install.bat`. Parts you already bought stay on your cars. It takes out the
files the old version needed, including the rebuilt `packs.rpf` of about 5 GB. If another mod is in that `packs.rpf` too, it
stays, which does no harm. The mod loader (`vicerpf_mods.dll`) also stays, because other mods may use it.

**Uninstall:** run `uninstall.bat`. It takes out both copies. ViceHook and VISE stay.

**VISE:** since 0.12.4 the mod runs on VISE itself. VISE brings its own `ViceHook.dll`, which can't change the game for
other mods, so with that one the mod uses VISE's own functions instead. With the real ViceHook it uses that. Some details:

- You can add VISE before or after this mod. Its copy of the mod is already in place.
- If VISE's installer offers to move your mods to `plugins` and put ViceHook aside, either answer is fine for this mod.
- If you take VISE out and have no real ViceHook, run this installer again. The mod then needs ViceHook.
- Before 0.9.9, VISE and ViceHook could crash the game together. The installer stops if your VISE is older.

You can also give the folder yourself, from PowerShell in the unpacked folder:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -Mods "D:\Launcher\mods"
```

`-Yes` answers yes to the scan and the download, `-SearchRoot "D:\Games;E:\"` scans only those folders, and `-Force` skips
the checks for VISE's version and for another mod's `crumple.asi`.

After a game update the mod has to be updated too.

## Other mods

Mods that change the same shop lists (`catalog_sp`, `catalog_price_sp`, `catalog_awards_sp`, `catalog_shop_sp`) are no
problem any more: this mod adds its rows to whatever lists the game loads. Tested in the game with a mod that adds
hairstyles and clothes. Leonida Outfitters should work for the same reason, but that is not tested yet.

## The Durability tab is missing

Soon after the game has loaded, the mod looks whether the car shop has its parts. If not, a message in the
game says so. The log says more: `vise.log` beside `vise_core.dll` if the mod runs on VISE, else `ViceHook.log` in the mods
folder.

| Line in the log | Meaning |
|---|---|
| `crumple: ready, half of each new dent stays in reinforced metal and a quarter in braced metal` | The plugin works. |
| `glass: ready, bulletproof windows stay whole in crashes and keep people in the car` | The fixes for bulletproof windows work. |
| `crumple: crash, 12 of the car's 30 metal blocks are reinforced and 0 braced: they bent 1.20 instead of 2.40, ...` | A line after each crash (the numbers differ): the reinforced parts did their work. |
| `crumple: crash of a car without reinforced metal: ...` | The car that crashed has no bumper or panels from this mod. The Reinforced Chassis protects the engine, not the bodywork. |
| `glass: a crash left the bulletproof windows whole (...)` | A crash would have cracked them, and the mod stopped it. |
| `glass: the bulletproof windscreen kept someone in the car` | Someone would have been thrown out. |
| `durability: 25 names set` or `durability: the game reads all 25 names` | The tab and the parts have their names. |
| `durability: parts: added (...)`, and the same for cars, shop menu, prices, unlocks and items | The six lists got the mod's rows. |
| `durability: the car shop has all six lists` or `durability: the game has read all six lists with the mod's rows` | The tab is there: any mod shop > Bodywork > Durability. |
| `durability: VISE runs in this launcher, but this mod is not in VISE's plugins folder, ...` | Run the installer again, or put `crumple.asi` in VISE's `plugins` folder too. |
| `durability: ... NOT ADDED (...)` | That list was not as expected. The reason is in the line. |
| `durability: this game build is not the one I know (1.0.2.1), so nothing is added` | The mod needs an update for your game version. |
| None of these lines | `crumple.asi` didn't load, or there is no VISE or ViceHook. Check that the files are in the folders your launcher and VISE use. |

If you ask for help, say which launcher and version you use, and add `vise.log` or `ViceHook.log`. They can have your Windows
user name in them.

## Tested, and not tested

- Tested: repeated head-on crashes at 130 to 145 km/h in an Emerus and a Comet. The first crash squeezed the whole car
  roughly 35 to 50% less than without the parts. The nose takes the most, so you still see it crumple there.
- Tested: a car with braced metal kept about a quarter of its dents. Bulletproof windows stayed whole in crashes and showed
  bullet marks afterwards.
- Tested: with VISE 1.0.1, both through VISE's own functions and with the real ViceHook 0.33.0 beside it. The test with
  ViceHook was done with a build just before the released one.
- Tested: the bulletproof windscreen kept someone in the car who would have been thrown out.
- Not tested yet: hard side and rear crashes, and other cars.
- **Very large vehicles:** the plugin leaves vehicles with more than 40 metal blocks alone. A normal car has about 30.
  Vehicles over the limit include the Contender, Marshall, Sandking, Bison 3800, Wastelander, Journey, Boxville, tow
  trucks and buses. They can still be fitted with the parts, but their dents stay as big as without them.

## What's in here

- `crumple.asi`: the plugin, for VISE and ViceHook. It adds the tab and the parts, gives them their names, and makes new dents smaller.
- `src`: its source. `crumple.c` is the plugin, `parts.h` says which rows it adds, `tables.h` adds them, `cars.h` lists
  the cars, `glass.h` looks after the bulletproof windows, and `hosts.h` chooses between ViceHook and VISE. `vise.h` is VISE's
  own header.
- `install.ps1`: the installer. `install.bat` and `uninstall.bat` start it.
- `CHANGELOG.md`: what changed in each version.

To build the plugin yourself with [Zig](https://ziglang.org) and the SDK from ViceHook's download:

```
zig cc -target x86_64-windows-gnu -O2 -ffp-contract=off -std=c11 -I<SDK>\inc -shared -o crumple.asi src\crumple.c
```

## Credits

[ViceHook](https://github.com/0x000NULL/vicehook) and [VISE](https://github.com/letilav0/VISE) do the heavy lifting. Their
licences are in `THIRD_PARTY_NOTICES.md`. The file
format notes of [vicerpf](https://github.com/0x000NULL/vicerpf) made the rest possible.

This is an unofficial fan mod, not connected to Rockstar Games or Take-Two Interactive.
