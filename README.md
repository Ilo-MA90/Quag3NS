# Quagmire 3: Sammy Awakes (Nintendo Switch)

This repository only builds the Switch game (`Quagmire3.nro`, homebrew). The level editor and the Mac app live in the
other repository; the game code in `src/` is a copy of the editor's, so a change made there is copied here.

- `campaign/` the game's 100 levels, played in order (001-100)
- `levels/` sample levels, copied to the SD card's "My Levels" folder the first time
- `src/` the game code (the same as the Mac editor's)
- `switch/` the Switch build (Makefile, icon)
- `.github/workflows/switch.yml` the GitHub build (a copy is `switch-workflow.yml`)

To build: Actions -> Build Quagmire 3 for Switch -> Run workflow, then download the `Quagmire3-Switch` artifact and
copy its `Quagmire3` folder into the SD card's `switch` folder. Start it from the Homebrew Menu.

On the Switch: the title screen, + for a new game, the levels in order with a checkpoint every 5 levels (kept in
`sdmc:/switch/Quagmire3/progress.txt`), - for the menu (Level Select, My Levels, Sound, Picture, Scanlines, Controls).
