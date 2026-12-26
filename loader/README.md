# The mod loader for larp-more-better (LMB)

`vicerpf_mods.dll` is the [vicerpf mod loader](https://github.com/0x000NULL/vicerpf-modloader) by Ethan Aldrich (MIT, see
`LICENSE` and `THIRD_PARTY_NOTICES.md`). It hands a mod's changed files to the game.

The released versions, up to 0.2.7, don't work with this mod in LMB: LMB reads the game's archives in a way of its own,
which they don't cover. [Pull request 1](https://github.com/0x000NULL/vicerpf-modloader/pull/1) by DarthPotato adds that,
but it is in no release yet. This file is built from it:

- Source: version 0.2.7 plus that change, commit `e1a0a23095ba` of the pull request
- My only change: one more line in its log, `build for larp-more-better: v0.2.7 with the change of pull request 1`
- Built with Zig 0.17.1 (`zig c++ -target x86_64-windows-gnu -std=c++17 -O2`) and MinHook 1.3.3

The installer uses it for larp, LMB and launchers it doesn't know. VODKA gets the official release. When a released
version has the change, use that one instead.
