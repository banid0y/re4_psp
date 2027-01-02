# What is new

This is a fork of [bruder-grimm/re4_psp](https://github.com/bruder-grimm/re4_psp), on top of its version of 30 December 2026. It adds
Separate Ways, work on The Mercenaries, a test menu and some fixes. Your saves of the original version stay valid.

## How to update

**Convert your disc again with this zip**, as in the README. To save time, move the `build` folder of your last release (of this fork or
of the original) into the new one first: then only the new files are made, about 500 MB of movies, music and menus of Separate Ways. Then
copy `build/psp/PSP` to the memory stick, over the old one.

## 2 January, second build

- **Test menu, item page:** the list is now the one of the character you play. Ada gets her own weapons (Punisher,
  Blacktail, Shotgun, Semi-auto Rifle, TMP, Chicago Typewriter and the **Bowgun** with its bolts, both new in the list);
  weapons a character cannot use are no longer shown.
- **Ada's head** is now seen falling behind her when a chainsaw or a scythe takes it off (it only vanished).

## Fixed since the first build of this fork

- **Separate Ways froze past the cable car** (r508, coming back with the key): the villagers' search for a ladder read
  another kind of area as one. Found on a PSP Go.
- **Ada's shotgun** no longer repeats its pump motion for ever.
- **Ada's ribbon** (Separate Ways dress) swings as on the PS2; it used to hang stiff through her back.
- **Ada's head** comes off whole when a chainsaw kills her (a piece of it stayed).
- When the game hangs, log.txt now says where (the call chain, and ten seconds of samples with samp.prx beside the game).

Only the program changed: move your `build` folder into the new zip and run `build.sh` again, it takes a minute.

## New in this version

- **Separate Ways**, the PS2's extra campaign with Ada: all of its rooms, enemies, the boss, her weapons, the merchant, movies, music,
  chapter screens and Ada's Report. Title screen: Extras, Separate Ways. It saves in the same slots as the main game.
  **It has been checked room by room, not played from start to end.** It leaves about 3 MB of memory free on a PSP Go, so turn
  plugins off.
- **All extra modes are open from the start:** Separate Ways, Assignment Ada, The Mercenaries, Movie Browser.
- **The Mercenaries:** every character has the own music; the PS2's limits for enemies alive at once; the start point is random
  (it was always the same one); Ada, HUNK, Krauser and Wesker have their inventory models; Ada no longer carries the knife in her
  hand beside the gun. Krauser's arm transformation is on **d-pad up**.
- **Test menu:** hold SELECT and press START while you play. Three pages, Triangle changes the page: a jump to any room; options
  (fewer enemies in The Mercenaries, shadows, specular, scenery lights, FPS counter); and money, health, the attache case, weapons,
  ammunition and herbs.
- **Leaving with HOME** no longer powers off a PSP Go.
- **Ashley** sits down and gets up with the right motions when an armor grabs Leon (r20e, r216); the inventory, the map and the puzzle
  screen are no longer black while she is the player.
- **Mercenaries stage r402:** the camera of the intro and Ada's two ladders.
- **The inventory** needs less CPU time.

## Known problems

See the README and `docs/bugs.md`. Nothing of the original version's list has changed.
