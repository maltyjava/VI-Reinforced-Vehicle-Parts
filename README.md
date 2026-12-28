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

**In 13 languages.** The texts follow the language of Windows, and you can change them or add a language. See
[Languages](#languages).

## What you need

- GTA VI **1.0.2.1** and a launcher that runs it with a mods folder. With another game version the plugin adds nothing.
- One of these two. It doesn't matter which, or whether you install it before or after this mod:
  - [VISE](https://github.com/letilav0/VISE) 0.9.9 or newer (tested with 1.0.1 and 1.2.0)
  - [ViceHook](https://github.com/0x000NULL/vicehook) 0.29.2 or newer. The installer can download and install it for you.

  Both have a file called `ViceHook.dll`, but these are two different files. See
  [VISE and ViceHook.dll](#vise-and-vicehookdll).

**Which launchers?**

| Launcher | State |
|---|---|
| LMB 0.8 | Works, tested with 0.8.1 and VISE 1.0.1. |
| Tequila 0.8 | Works. Tested with 0.8.0, with VISE 1.2.0 and ViceHook 0.36.0 together. |
| Tequila 0.7 | Works. Tested with 0.7.2, once with VISE 1.2.0 and once with ViceHook 0.34.0. |
| VODKA | Should work, also with VISE. Not tested in the game yet. |
| LMB 0.9 | Works. An earlier version was tested in the game with 0.9.0, and what is new since then only outside the game. |
| larp and others | Should work, not tested. |

## Install

1. **Back up your saves.** Taking the mod out while a saved car still has the parts is untested.
2. Close the game and the launcher.
3. Download this mod's zip from [Releases](../../releases), unpack it and run `install.bat`. It:
   - asks if it may scan your PC for your launchers. It knows VODKA, Tequila, larp, LMB, VIctory and darner. Say no to type
     the folder yourself.
   - asks which launcher to use, if you have more than one. For another launcher, run it again.
   - looks for VISE and ViceHook, and asks before it downloads or updates ViceHook
   - puts `crumple.asi` in the mods folder, and a second copy in the `plugins` folder beside the launcher's program, where
     VISE looks for it. Only one of them does the work.
4. Start the game and go to any mod shop > Bodywork > Durability.

**By hand:** put `crumple.asi` in your launcher's mods folder. With VISE, also put it in VISE's `plugins` folder, which is
beside `vise_core.dll`. Without VISE, put the real `ViceHook.dll` in the mods folder too.

**Updating from 0.12.3 or newer:** run the new `install.bat`. Parts you already bought stay on your cars.

**Updating from 0.11.4 or older:** run the new `install.bat`. Parts you already bought stay on your cars. It takes out the
files the old version needed, including the rebuilt `packs.rpf` of about 5 GB. If another mod is in that `packs.rpf` too, it
stays, which does no harm. The mod loader (`vicerpf_mods.dll`) also stays, because other mods may use it.

**Uninstall:** run `uninstall.bat`. It takes out both copies. ViceHook and VISE stay.

You can also give the folder yourself, from PowerShell in the unpacked folder:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -Mods "D:\Launcher\mods"
```

`-Yes` answers yes to the scan and to downloading or updating ViceHook, `-SearchRoot "D:\Games;E:\"` scans only those folders,
and `-Force` skips the checks for VISE's version, for another mod's `crumple.asi` and for a `ViceHook.dll` of VISE without VISE.

After a game update the mod has to be updated too.

## VISE and ViceHook.dll

The mod runs on the real ViceHook or on VISE, whichever you have:

| You have | What happens |
|---|---|
| Only ViceHook | The mod runs on ViceHook. |
| Only VISE | The mod runs on VISE's own functions. You don't need the real ViceHook. |
| Both | The mod runs on the real ViceHook. |
| Neither | The mod does nothing. A window says so about a minute after the game starts, if your launcher loads `crumple.asi` itself, as LMB and larp do. |

**There are two files called `ViceHook.dll`:**

| File | Where it is | What it is |
|---|---|---|
| The real ViceHook | In your launcher's `mods` folder | It runs mods made for ViceHook. This mod's installer can download and update it. |
| VISE's own | Beside `vise_core.dll`, in the folder of the launcher's program | A part of VISE that lets mods made for ViceHook run on VISE. Don't delete it, and don't replace it with the real one. |

VISE's own file can't change the game's code for other mods. That is why this mod uses VISE's functions there.

**What the installer does with them:**

- If the real ViceHook is missing, it offers to download the newest one. With VISE you can say no. If you say yes, the mod keeps
  working when you take VISE out later.
- If yours is older than the newest one, it asks whether to update it or keep it.
- If yours isn't an official build, another mod may need it. Enter then keeps it. If you do replace it, a copy goes in a folder
  `ViceHook-backup` beside the mods folder.
- It never replaces VISE's own `ViceHook.dll`.
- The download comes only from ViceHook's own GitHub releases, and is checked against the SHA-256 published with it. The installer
  takes only `ViceHook.dll` from it, without a trainer menu. If you want ViceHook's menu too, or have it and want to update it, use
  ViceHook's own installer, so that both files come from the same release.

**If VISE's installer put the real one aside:** it can offer to move your mods to `plugins`, and the real `ViceHook.dll` to
`mods_disabled_external`, where it isn't used. Either answer is fine for this mod as long as VISE is there. This mod's installer
tells you if it finds the real one in that folder.

**If you take VISE out later:** run `install.bat` again, unless both `crumple.asi` and the real `ViceHook.dll` are still in the
mods folder. The mod can't always warn you about this, because VISE's installer may have moved its file.

**Both at once:** VISE says it works beside ViceHook since 0.9.9. This mod was tested that way on LMB, with VISE 1.0.1 and ViceHook
0.33.0, and in one short run on Tequila 0.8.0, with VISE 1.2.0 and ViceHook 0.36.0. VODKA is not tested yet. If the game crashes with
both, close it and take `ViceHook.dll` out of the `mods` folder. The mod then runs on VISE. With a VISE older than 0.9.9, the two could
crash the game together, so the installer stops.

## Languages

The tab, the parts and the messages on the screen are in 13 languages. All of them are in `crumple.asi`, so there is nothing to
add. The log and the installer are in English only.

| | Languages |
|---|---|
| Used by itself, if Windows is in that language | English (`en`), French (`fr`), German (`de`), Italian (`it`), Polish (`pl`), Portuguese of Brazil (`pt-BR`), Spanish (`es`), Turkish (`tr`) |
| You have to choose it | Chinese, Simplified (`zh-CN`) and Traditional (`zh-TW`), Japanese (`ja`), Korean (`ko`), Russian (`ru`) |

It is the display language of Windows that counts, not the language of the game. With any other language the texts are in English.
The ones you have to choose have letters that the game may not have when it is in another language itself. The names would then be
blank.

**To choose a language yourself:**

1. Make a folder `crumple-lang` beside `crumple.asi`.
2. Put a text file `language.txt` in it, with only the code from the table above, for example `ja`.
3. Start the game again.

**To change texts, or add a language:** take a file from [crumple-lang](crumple-lang), change what is after the `=` signs, and put it in
that same folder `crumple-lang` beside `crumple.asi`. Its texts replace the built-in ones, and what you leave out stays as it was. For a
new language, name the file by its code, as `nl.txt`, and choose it in `language.txt` if Windows isn't in it. A text can have 240 bytes:
about 240 letters in most languages, 120 in Russian and 80 in Chinese, Japanese and Korean.

**Which `crumple.asi`?** The installer puts it in two places, `mods` and `plugins`. Only one of them does the work, and which one
depends on your launcher, so put the folder `crumple-lang` beside both. The installer never touches it, also not when it takes the
mod out.

**To get it into the mod for everyone:** change or add the file in [crumple-lang](crumple-lang) here and open a pull request. It is built
into the next version.

Only French has been seen in the game so far, and no native speaker has checked any of the translations yet. If letters are missing
in the shop, please open an issue and say which language Windows and the game are in.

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
| `durability: the texts are in tr, 29 of 29` | The built-in language that is in use. Without this line the texts are English. |
| `durability: texts from crumple-lang\tr.txt: 3` | Your own file is in use too, and this many texts are from it. |
| `durability: lines of crumple-lang\tr.txt that can't be used: 2. ...` | Those lines have an unknown name, or a text that is too long or not UTF-8. They stay as they were. |
| `durability: Windows is in ru, but the game may not have its letters, ...` | Choose the language yourself, see [Languages](#languages). |
| `durability: parts: added (...)`, and the same for cars, shop menu, prices, unlocks and items | The six lists got the mod's rows. |
| `durability: the car shop has all six lists` or `durability: the game has read all six lists with the mod's rows` | The tab is there: any mod shop > Bodywork > Durability. |
| `durability: VISE runs in this launcher, but this mod is not in VISE's plugins folder, ...` | Run the installer again, or put `crumple.asi` in VISE's `plugins` folder too. |
| `durability: ... NOT ADDED (...)` | That list was not as expected. The reason is in the line. |
| `durability: this game build is not the one I know (1.0.2.1), so nothing is added` | The mod needs an update for your game version. |
| None of these lines | `crumple.asi` didn't load, or there is no VISE or ViceHook. Run the installer again, or check that the files are in the folders your launcher and VISE use. |

If you ask for help, say which launcher and version you use, and add `vise.log` or `ViceHook.log`. They can have your Windows
user name in them.

## Tested, and not tested

- Tested: repeated head-on crashes at 130 to 145 km/h in an Emerus and a Comet. The first crash squeezed the whole car
  roughly 35 to 50% less than without the parts. The nose takes the most, so you still see it crumple there.
- Tested: a car with braced metal kept about a quarter of its dents. Bulletproof windows stayed whole in crashes and showed
  bullet marks afterwards.
- Tested: with VISE 1.0.1, both through VISE's own functions and with the real ViceHook 0.33.0 beside it. The test with
  ViceHook was done with a build just before the released one.
- Tested: 0.13.3 on Tequila 0.8.0, with VISE 1.2.0 and the real ViceHook 0.36.0 together, in one run of about two minutes. The tab
  and all names were there, braced metal kept a quarter of the dent, and the bulletproof windows stayed whole.
- Tested: on Tequila 0.7.2, once with VISE 1.2.0 (with the texts in French) and once with ViceHook 0.34.0. These tests were done
  with a build before the released one.
- Tested: the bulletproof windscreen kept someone in the car who would have been thrown out.
- Not tested yet: hard side and rear crashes, other cars, VODKA, and the languages other than English and French.
- **Very large vehicles:** the plugin leaves vehicles with more than 40 metal blocks alone. A normal car has about 30.
  Vehicles over the limit include the Contender, Marshall, Sandking, Bison 3800, Wastelander, Journey, Boxville, tow
  trucks and buses. They can still be fitted with the parts, but their dents stay as big as without them.

## What's in here

- `crumple.asi`: the plugin, for VISE and ViceHook. It adds the tab and the parts, gives them their names, and makes new dents smaller.
- `crumple-lang`: the translations, a text file for each language. They are built into `crumple.asi`.
- `src`: its source. `crumple.c` is the plugin, `parts.h` says which rows it adds, `tables.h` adds them, `cars.h` lists
  the cars, `glass.h` looks after the bulletproof windows, `lang.h` chooses the language, `languages.h` lists the ones that
  are built in, and `hosts.h` chooses between ViceHook and VISE. `vise.h` is VISE's own header.
- `install.ps1`: the installer. `install.bat` and `uninstall.bat` start it.
- `CHANGELOG.md`: what changed in each version.

To build the plugin yourself with [Zig](https://ziglang.org) and the SDK from ViceHook's download:

```
zig cc -target x86_64-windows-gnu -O2 -ffp-contract=off -std=c11 -I<SDK>\inc -shared -o crumple.asi src\crumple.c
```

This needs Zig 0.14 or newer (made with 0.17.1), and it builds in the languages from `crumple-lang` as they are then. For a new
language, also add its file to `src\languages.h`, in two places.

## Credits

[ViceHook](https://github.com/0x000NULL/vicehook) and [VISE](https://github.com/letilav0/VISE) do the heavy lifting. Their
licences are in `THIRD_PARTY_NOTICES.md`. The file
format notes of [vicerpf](https://github.com/0x000NULL/vicerpf) made the rest possible.

This is an unofficial fan mod, not connected to Rockstar Games or Take-Two Interactive.
