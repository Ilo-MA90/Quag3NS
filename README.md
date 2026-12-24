# Quagmire 3: Sammy Awakes (Nintendo Switch)

This repository only builds the Switch game (`Quagmire3.nro`, homebrew). The level editor and the Mac app live in the
other repository; `src/` here is a copy of the editor's game code.

- `src/` the game code. The game's 100 levels are inside it (`src/campaign_levels.inc`), so there are no level files to upload.
- `switch/` the Switch build (Makefile, icon)
- `.github/workflows/switch.yml` the GitHub build (a copy is `switch-workflow.yml`)

To build: Actions -> Build Quagmire 3 for Switch -> Run workflow, then download the `Quagmire3-Switch` artifact and
copy its `Quagmire3` folder into the SD card's `switch` folder. Start it from the Homebrew Menu.

On the Switch: the title screen, + for a new game, the levels in order with a checkpoint every 5 levels (kept in
`sdmc:/switch/Quagmire3/progress.txt`), - for the menu (Level Select, My Levels, Sound, Picture, Scanlines, Controls).
My Levels plays level files copied from the Mac into `sdmc:/switch/Quagmire3/Levels`.
