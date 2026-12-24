# VI - Reinforced Vehicle Parts

A single-player mod for GTA VI that adds a **Durability** tab to the mod shop (at the end of Bodywork), with six parts
that make a car tougher in crashes and gunfights. The parts change how the metal behaves in the crash itself: the mod
never repairs the car or gives health back.

| Part | Price | What it does |
|---|---|---|
| Reinforced Front Bumper | $30,000 | Stronger metal in the front third. Less crumpling and wheel bending in front-end crashes. |
| Reinforced Rear Bumper | $30,000 | Stronger metal in the rear third. Less crumpling and wheel bending in rear-end crashes. |
| Reinforced Panels | $40,000 | Stronger metal along both sides, around the doors. Less crumpling in side impacts. |
| Bulletproof Windows | $25,000 | The game's own bulletproof glass, now for sale. |
| Bulletproof Tyres | $25,000 | The game's own bulletproof tyres, now for sale. |
| Reinforced Chassis | $50,000 | The game's own level 4 armor. Much less engine damage in crashes, and protection from gunfire. Doesn't reduce crumpling. |

In reinforced metal, about half of each new dent stays. Cars still crumple, bumpers still come off and wheels still
bend, just later.

**No game files are in this repository.** `patches` holds only this mod's changes (about 110 KB). The installer applies
them to files it takes from your own copy of the game.

## What you need

- GTA VI **1.0.2.1** (the installer checks this) and a launcher that runs it with a mods folder
- 12 GB of free disk space while installing. About 5 GB stays in use, because the game's `packs.rpf` is rebuilt as a
  copy in your mods folder.

The mod also needs [ViceHook](https://github.com/0x000NULL/vicehook) 0.29.2 or newer and the
[vicerpf mod loader](https://github.com/0x000NULL/vicerpf-modloader). If they are missing, the installer offers to
download and install them for you.

**Which launchers?** I have only tested it with larp-more-better (LMB).

| Launcher | Expected |
|---|---|
| LMB | Works, but needs a mod loader build with [this change](https://github.com/0x000NULL/vicerpf-modloader/pull/1). It is not in a release yet (checked with 0.2.6). |
| larp, VODKA | ViceHook and the released mod loader run with both, so it should work. Not tested with this mod. |
| Others | Not tested. |

## Install

1. **Back up your saves.** Taking the mod out while a saved car still has the parts is untested.
2. Run the game once, then close the game and the launcher.
3. Download this mod's zip from [Releases](../../releases), unpack it and run `install.bat`. It:
   - asks if it may scan your PC for the game and your launchers. Say no to type the folders yourself.
   - asks which launcher to use, if you have more than one
   - checks that launcher's mods folder for ViceHook and the mod loader, and asks before it downloads what is missing
   - builds the vehicle parts from your own game files and puts them in the mods folder
4. Start the game and go to any mod shop > Bodywork > Durability.

The downloads come only from the authors' own GitHub releases (ViceHook 0.29.2 and mod loader 0.2.6). The installer
checks that each file is exactly the expected one before using it. It adds only `ViceHook.dll`, `ViceLua.asi` and
`vicerpf_mods.dll` to the mods folder, without a trainer menu, and doesn't replace a ViceHook you already have. If you
want ViceHook's menu too, run ViceHook's own installer first.

**LMB:** the released mod loader doesn't work there yet (see the table above), so the installer warns you and doesn't
download it.

**VISE:** the mod can't run on VISE alone. VISE's own `ViceHook.dll` is a stand-in, and the function that this mod's
plugin needs does nothing there. Next to the real ViceHook it should work since VISE 0.9.9, but this mod has not been
tested in the game with both yet. The installer explains this and asks before it goes on. It stops if VISE is older. If
VISE's installer offers to move your mods to `plugins` and put ViceHook aside, answer No.

You can also give the folders yourself, from PowerShell in the unpacked folder:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -Game "D:\Games\GTA6" -Mods "D:\Launcher\mods"
```

`-Yes` answers yes to the scan and the downloads, `-SearchRoot "D:\Games;E:\"` scans only those folders, and
`-Vicerpf` names a `vicerpf.exe` you already have. `-Force` skips the checks for VISE and for conflicting mods.

**The game's own files are never changed.** The installer reads six data files from the game, changes copies of them,
and puts the copies in the mods folder, where the mod loader hands them to the game. It stops without installing
anything if a file is not the one it expects, or if another mod already has its own version of the same files. To
remove the mod, run `uninstall.bat`. After a game update the mod has to be updated too.

In `ViceHook.log`, `crumple: ready, half of each new dent stays in reinforced metal` means the plugin works.

## Tested, and not tested

- Tested: repeated head-on crashes at about 135 km/h in an Emerus and a Comet. The first crash squeezed the car roughly
  40 to 50% less than without the parts.
- Not tested yet: hard side and rear crashes, and other cars.
- **Very large vehicles:** the plugin leaves vehicles with more than 40 metal blocks alone. A normal car has about 30.
  Vehicles over the limit include the Contender, Marshall, Sandking, Bison 3800, Wastelander, Journey, Boxville, tow
  trucks and buses. They can still be fitted with the parts, but their dents are not halved.
- It can't be combined with another mod that changes the same shop files (`catalog_sp`, `catalog_price_sp`,
  `catalog_awards_sp`, `catalog_shop_sp`).

## What's in here

- `crumple.asi`: the ViceHook plugin that halves new dents. Source: `src/crumple.c`.
- `scripts/durability-upgrades`: a small Lua mod that gives the tab and the parts their names.
- `patches`: the changes to six game data files. Made with `src/tools/mkpatch.c`.
- `install.ps1`: the installer. `install.bat` and `uninstall.bat` start it.

To build the plugin yourself with [Zig](https://ziglang.org) and the SDK from ViceHook's download:

```
zig cc -target x86_64-windows-gnu -O2 -ffp-contract=off -std=c11 -I<SDK>\inc -shared -o crumple.asi src\crumple.c <SDK>\lib\ViceHook.lib
```

## Credits

[ViceHook, vicerpf and the mod loader](https://github.com/0x000NULL) do the heavy lifting. Their licence is in
`THIRD_PARTY_NOTICES.md`.

This is an unofficial fan mod, not connected to Rockstar Games or Take-Two Interactive.
