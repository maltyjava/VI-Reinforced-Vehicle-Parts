# Changelog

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
