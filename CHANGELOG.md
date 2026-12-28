# Changelog

## 0.13.3 (2026-12-28)

0.13.0 to 0.13.2 were test builds. If you have one, please update: the installer of 0.13.2 could replace VISE's own `ViceHook.dll` if
you gave it Tequila's own folder instead of its mods folder.

### New

- **12 more languages:** French, German, Italian, Japanese, Korean, Polish, Portuguese (Brazil), Russian, Spanish, Turkish and Chinese
  (Simplified and Traditional), for the tab, the parts and the messages on the screen ([#4](../../issues/4)). They are in
  `crumple.asi`, so there are no extra files. The mod follows the language of Windows. Japanese, Korean, Russian and Chinese you
  choose yourself, because the game may not have their letters when it is in another language.
- **You can change the texts or add a language** with a text file in a folder `crumple-lang` beside `crumple.asi`, without building the
  plugin. The README says how.
- **A window says so when ViceHook is missing**, for example after you took VISE out. Before, the mod just did nothing. It needs a
  launcher that loads `crumple.asi` itself, as LMB and larp do.

### Changed

- **The installer finds Tequila**, and knows its folder if you type it instead of the mods folder. It does the same for any other
  launcher that has VISE in it.
- **The installer adds ViceHook beside VISE too**, if it isn't there, so the mod keeps working when you take VISE out. It still asks
  first, and with VISE you can say no.
- The installer downloads the newest ViceHook instead of 0.34.0, and checks it against the SHA-256 published with it.
- **If you have an older ViceHook, the installer asks whether to update it or keep it.** If yours isn't an official build, Enter keeps
  it, and if you replace it, the installer keeps a copy.
- If VISE's installer has put the real ViceHook aside, the installer says where it is.
- With VISE, the mod is installed even if ViceHook can't be downloaded.

### Tested, and not tested

- Checked outside the game: every language, choosing one, and files of your own, also broken ones. Also the installer with and
  without VISE and with several versions of ViceHook, and when the window shows up.
- Tested in the game: this version on Tequila 0.8.0, with VISE 1.2.0 and the real ViceHook 0.36.0 together, in one run of about two
  minutes. The mod ran on the real ViceHook. This was tested after the release, so the changelog in the zip doesn't have it.
- Tested in the game: French, with Windows in French, on Tequila 0.7.2 with VISE 1.2.0. That was the test build 0.13.0.
- Not tested in the game yet: the other translations, which letters the game's fonts have, and the window about ViceHook. No native
  speaker has checked the translations yet.

## 0.12.4 (2026-12-27)

**The mod works with VISE now**, on its own or together with ViceHook, whichever you install first.

### Fixed

- **With VISE installed, the mod did nothing:** no Durability tab, no stronger metal and no window fixes. The log said "the
  game could not be hooked". VISE brings its own `ViceHook.dll`, which can't change the game for other mods. If that one is in
  use, the mod now uses VISE's own functions.
- The names in the shop also work next to VISE now, whichever `ViceHook.dll` is in use.

### Changed

- You need VISE 0.9.9 or newer, **or** ViceHook 0.29.2 or newer, not both. The installer only offers to download ViceHook if
  you have neither.
- The installer puts a second copy of `crumple.asi` in the `plugins` folder beside the launcher's program, where VISE looks.
  It does this without VISE too, so you can add VISE later. Only one copy does the work, and `uninstall.bat` removes both.
- The installer no longer warns about VISE or asks whether to go on. It still stops if VISE is older than 0.9.9.
- If VISE is there but its copy of the mod is missing, a message in the game says so.

### Updating

Close the game and the launcher, and run the new `install.bat`. Parts you already bought stay on your cars.

### Tested, and not tested

- Tested in the game on LMB 0.8.1 with VISE 1.0.1: the tab, all names, braced metal, and bulletproof windows in crashes. The
  windscreen also kept someone in the car, which 0.12.3 had not shown in the game yet.
- A build just before this one was tested in the game with the real ViceHook 0.33.0 next to VISE.
- Checked only outside the game: 13 combinations of VISE 1.0.1 and ViceHook 0.29.2, 0.33.0 and 0.34.0, in different load orders.
- Not tested in the game: VODKA, larp, LMB 0.9 with this version, VISE 0.9.9, and Leonida Outfitters.

## 0.12.3 (2026-12-26)

**The mod no longer changes any game files.** It is one small plugin now, which adds the Durability tab while the game loads.
There is also a stronger grade of bumpers and panels, and bulletproof windows now hold in crashes.

### New

- **Braced bumpers and panels.** A second, stronger grade next to the reinforced ones. About a quarter of each new dent stays
  in braced metal, and about half in reinforced metal.
- **Bulletproof windows stay whole in crashes.** In the plain game a crash cracks them on the inside while they still look
  whole.
- **Nobody is thrown out through a bulletproof windscreen** while it is in its place.
- **LMB 0.9 works.** The tab, the parts and their names show up there too.

### Changed

- **Prices:**

  | Part | Before | Reinforced now | Braced |
  |---|---|---|---|
  | Front bumper | $30,000 | $15,000 | $30,000 |
  | Rear bumper | $30,000 | $15,000 | $30,000 |
  | Panels | $40,000 | $20,000 | $40,000 |

  Windows and tyres are still $25,000, and the chassis is still $50,000.
- The lists in the Durability tab are now called Front Bumper, Rear Bumper and Panels, because each holds both grades.
- **No changed game files.** The mod no longer needs a rebuilt `packs.rpf` of about 5 GB, a mod loader or 6 GB of free
  space.
- **Mods that change the same shop lists should no longer clash with this one**, because it adds its rows to whatever lists
  the game loads. Tested in the game with a mod that adds hairstyles and clothes. Leonida Outfitters is not tested yet.
- The installer only adds `crumple.asi`, and ViceHook if you don't have it. It now downloads ViceHook 0.34.0. If you already
  have 0.29.2 or newer, it keeps yours.
- `ViceHook.log` says more about each crash: how many metal blocks are reinforced or braced, how much they bent, and what the
  crash did to bulletproof windows.

### Fixed

- After a crash, bullets left no marks on bulletproof windows. Now they do.
- On some launchers the message that the tab is missing never showed. It now has a second way to reach you.

### Updating

Close the game and the launcher, and run the new `install.bat`. It takes out the files that older versions needed. Parts you
already bought stay on your cars.

### Tested, and not tested

- Tested in the game on LMB 0.8.1 with ViceHook 0.33.0: the tab, both grades, the prices, and bulletproof windows in crashes.
- The test before this one (0.12.2, without the braced parts and the window fixes) ran in the game on LMB 0.9.0. What is new
  in 0.12.3 was checked there only outside the game.
- ViceHook 0.34.0 was checked only outside the game.
- No test crash was hard enough for the game to throw someone out of a car with bulletproof windows, so that fix was checked
  only outside the game.
- Not tested: VODKA, larp and Leonida Outfitters.

0.12.0 to 0.12.2 were test versions and were never released.

## 0.11.4 (2026-12-26)

- LMB 0.8: the Durability tab shows up. The installer brings a build of the mod loader that works there.
- LMB and larp: bumpers and panels now reduce crumpling. In launchers that load the mods themselves, that part never switched
  on.
- The names come from the plugin, so ViceLua isn't needed any more.
- If the tab is missing, a message in the game says so, and `ViceHook.log` says more.

## 0.11.3 (2026-12-24)

- The installer asks for 6 GB of free disk space instead of 12 GB.

## 0.11.2 (2026-12-24)

- The installer no longer refuses to install next to VISE 0.9.9 or newer. It explains what to watch for and asks first.

## 0.11.1 (2026-12-24)

- The installer can scan your PC for the game and your launchers, and asks which launcher to use.
- It can download and install ViceHook and the mod loader if they are missing.

## 0.11.0 (2026-12-24)

- First release: a Durability tab in the mod shop with reinforced bumpers, panels and chassis, and bulletproof windows and
  tyres.
