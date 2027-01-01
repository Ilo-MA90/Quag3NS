# Quagmire 3: engine and level editor

A new game engine for Quagmire 3, written from scratch in C++ with SDL2, with the level editor built in.
It is separate from the Sammy port: nothing in `emu/` or `switch/` is used or changed.

The Mac app opens in the editor. Press **P** to play the level you are editing, and **Esc** to go back.

## Sammy's look

The level is drawn at Sammy's own 640 x 480 with Sammy's own art, taken from the original game's resources and
built into the program (`src/sammy_art.inc`, made by `tools/make_sammy_art.py`):
the robot and all its frames (rolling, setting off, turning round, jumping, ducking, throwing, rotor),
the level backgrounds (Sammy's 10, picked per level with **K**), the status bar (health, gas, lives, rocks),
the teleporter domes (start and exit), the fuel can, the rocks (Quagmire 3's are grey, light and dark, not Sammy's blue), the lock buttons, the signs and Sammy's arm.
Quagmire 3's Sammy is older: his palette is swapped (in `src/look.cpp`, as the art loads) - the yellow body
old brass with its orange shadow gone to rust, the blue arms and legs silver, the green joint bands red. Only
colours change, never pixels; his raised arm and the small Sammy in the lives counter match. The red twin and the
blue hunter's flash are still tinted from his old colours, and the blue hunter and white twin are made from them, so
they look as before.
Backgrounds 11 to 67 are Quagmire 3's own tiles (Redwood bark through Swamp cells). They live in
`art/backgrounds/` and are built into the program as `src/q3_backgrounds.inc` by `tools/make_q3_backgrounds.py`;
to add more, drop new `Q3_bgNN_name_tile.png` files there, run the script and raise `kBackgroundCount` in
`src/world.h`. The status line under the level shows the background's number and name.
Floors, walls and lifts are drawn with Sammy's five platform tile sets (red and white, grey metal, wood, neon,
stone), one per level: **Y** in the editor (or the Platforms button) picks it. Floors are 8 px deep under their top,
pieced together as Sammy does (a left end, middle pieces, a right end); on a sloping or curved floor each column of
the pattern goes under the floor where it is, so a flat floor looks exactly like Sammy's. The status bar covers
y 396-447, as in Sammy, so floors belong above it.

## Sounds

Sammy's own sounds (all 59 of them, taken from the original game into `src/sammy_sounds.inc` by
`tools/make_sammy_sounds.py`) play when the game plays them: jumps, landings, throws, hits, each enemy's sounds,
pick-ups, teleporters, the lock, extra lives... As in Sammy there are two voices; a new sound takes a free one, or
cuts off the one playing at a lower priority. The rolling sound, as in Sammy, only starts when no other sound of its
priority is still playing. Every sound the game asks for is checked tick by tick against the original (in the
side-by-side checks below).

Sammy's sounds are 8-bit at 11 or 22 kHz; played at 44.1/48 kHz they are read with smooth (cubic) interpolation and
gently filtered at just under half their own rate, as the Mac's output did, so they don't pick up a gritty buzz. The
Switch opens its sound at its own 48 kHz stereo with a longer buffer, so the sound never runs dry between frames.

## Carousels (Quagmire 3's own)

A carousel is a wheel turning about its hub, with a lift's platform at the end of each spoke (1 to 8 arms, any size,
either way round, narrow or wide platforms). The platforms stay level as they go round and carry Sammy as a lift does;
the hub and spokes are only drawn, and nothing collides with them. Level file: `wheel x y radius arms speed wide|narrow
start` (speed in degrees a second, + clockwise; start: the first arm's angle, 0 = to the right). Editor: the Carousel
tool; selected, 9 / 0 speed, X the other way round, - / = size, Shift - / = arms, Z wide. Each platform is a lift after
the level's own (Sammy's limit of 5 lifts doesn't count them). First in 002 Merry-go-round (two turning opposite ways in 092 Big Wheel).

## Platform looks (Quagmire 3's own)

Besides Sammy's five tile sets there are fourteen more: 6 Rust, 7 Sandstone, 8 Ice, 9 Gold, 10 Moss, 11 Crimson,
12 Amethyst, and, with a texture over them, 13 Marble, 14 Lava, 15 Circuit, 16 Checker, 17 Bamboo, 18 Crystal,
19 Rivets (Y in the editor goes round all nineteen). Each is one of Sammy's sets recoloured by `tools/make_tile_sets.py`,
its pixel art kept, with two colours as his have: the first for floors rocks pass through, pillars and lifts, the
second for solid floors and rails.

## Keys and locked walls, targets and target gates (Quagmire 3's own)

The key is an item (`item key x y`): picked up, it shows on the status bar (up to three), and rolling into a locked
wall with one opens the wall and uses the key up. A wall is made locked or a target gate with `locked` or `targets` at
the end of its line (editor: Shift+X on a selected wall goes plain, locked, target gate). A target (enemy 34) hangs
anywhere; a rock lights it, and lit it lets rocks by. When every target in the level is lit, and any gold ninja is
down, the target gates open (and stay open). First in 006 Lock & Key (the key) and 005 Firearms Training (targets).

## The gold ninja (enemy 33, Quagmire 3's own boss)

The ninja in gold (`ninjag`, the ninja recoloured). Ten rocks put him down; each one makes him flinch, and every second
one he leaps away from Sammy instead, leaving three rocks where he stood, waits there watching, then comes again. He
lands a little further off than the ninja does, which gives a moment to throw; his blows take half your health. When
Sammy loses a life he goes back to his own place. A target gate in his level opens when he is down. First in
037 Combat Training (with the ninja scroll), then 094 Golden Fist.

## The zombie (enemy 27, Quagmire 3's own)

Placed as its gravestone (20 x 20, on a floor; the stone never goes). When Sammy comes within 120 px of it, on about its
level (the setting: x10 px), the zombie rises out of the ground in front of the stone (0.8 s, with a groan) and
shuffles after him along its floor at 20 px a second, moaning now and then. Its touch slows him (his steps and jumps
go half as far while it touches and for 1.5 s after; he turns a sickly green) and drains him (1 health every 4
ticks, about 7 a second), with a moan as it grabs. Rocks to its body only make it stagger back; a rock to its head
(its top 13 px) puts it down, and it sinks back into the ground: 5 s later it can rise again. A level throw from 70-100
px away is a headshot; closer, rocks fly past. Art: `quagmire_art.inc` "zombie" (the artist's 6 frames, 24 x 36, and
the stone); sounds 480-484 (`src/zombie_sounds.inc`, from the recording supplied for it: rising, two moans, the
grab, its end), on the ninja's three voices.

## Back a level by the start teleporter (as in Sammy)

As in the original, X under the start teleporter's dome beams Sammy back to the level before, except on level 1
and on the checkpoint levels (6, 11, 16 ...: you can't go back past a checkpoint). He beams in under that level's
exit, with the level fresh (its items all back), and keeps his score, lives, health, gas and rocks; through the
exit again, he is on to the level he left, fresh too. So it also resets a level's items, which stops some soft
locks. (Between levels on the Switch: the same blur and crossfade.)

## The angel (enemy 28, Quagmire 3's own)

She flies anywhere (floors don't stop her), drifting about the level at her ease, bobbing as her wings beat. When
Sammy is within half a level (320 px) she floats after him, slower than he runs (45 px a second; 22 drifting),
singing phrase after phrase (sounds 490-499, `src/angel_sounds.inc`: the singing supplied for her, cut at its breaths
into ten phrases, kept in tune). Her singing is quiet half a level off and grows louder, with more echo, as she nears
(`Sound::angelVoice`, set each frame from the nearest singing angel; the echo is on her voice alone). Within 70 px of
her he weakens (60 health a second); touching her he drains (150 a second, a little more than the 120 of Sammy's own
enemies' touch). Shot, she cries out (sound 489, the
recording supplied for it), which cuts her singing off. A rock makes her fade out and come back at the far side of the level from him; she drifts 3 s before she
sings again. She can't be killed, only driven off, and is worth no points. Art: `quagmire_art.inc` "angel" (the
artist's 6 frames, 24 x 40). Placed anywhere in the air.

## The item reset button (Quagmire 3's own)

A sign whose text is `[reset]` is drawn green and is the item reset button: X at it (as reading a sign) puts every
item of the level back where it was, each in a puff, with no message. For levels that can't be finished once their
items are gone. Use it sparingly: a puzzle piece for where it's truly needed, mainly a checkpoint level (no going
back) or where going back a level and returning would be a faff or impossible. Most levels can be reset by going
back through the start teleporter, so most shouldn't have one. (None in the campaign yet.)

## Between levels (Switch)

When Sammy has beamed out, the last picture of the level blurs over 0.3 s (the next level loads behind it, so its
loading isn't seen), then crossfades into the new level over 0.4 s. The status bar stays sharp. The blur is a real one
(`src/softblur.h`: the picture read back once, then a soft box blur a frame, which adds up to a smooth blur); the first
try shrank the picture and stretched it back, which made blocks and shimmer.

## The whole 16:9 screen played (Switch)

On the Switch the play area is the whole wide screen, -107 to 747, not just Sammy's 640: Sammy (walking or with the
rotor) goes right out to the screen's edges, his rocks fly on to them, and the enemies that come in from, turn at or
leave by the sides of the screen do so at the wide screen's sides (`gPlayL` and `gPlayR` in `world.h`, with `playL` and
`playR` for places by the edges). Levels are still made 640 wide in the editor, so the sides are open air. The Mac
build, the editor's test play and all the checks keep Sammy's own 0 to 640, so Sammy's play there is unchanged.

## The level drawn 16:9 (Switch)

On the Switch the level is drawn 854 px wide with its background continued at the sides (`Look::setWide`): what
moves past the level's 640 px - a bat flying off, the witch - is still seen at the sides of the screen, as far as
the screen goes. (Everything in `look.cpp` is drawn through wrappers that move it into the wider picture.)

## The ninja scroll (Quagmire 3's own)

An item (`item scroll x y`): picking it up turns Sammy into the ninja for 30 seconds, in a puff of smoke, in Sammy's
brass, rust and red; a bar over his head empties, and he flickers in the last three seconds. He runs faster than
Sammy and springs into a long leap (jump: about 49 px up, up to about 160 px across, steerable); the throw buttons
kick and chop by turns, each blow hitting like a rock (whatever a rock kills, a blow kills, points as for rocks);
Up taunts. He lands on floors, lifts and wall tops, and rides lifts. He can't climb, hang from bars, fly, teleport,
read or pick things up; X under the exit dome leaves the level. He is hurt as Sammy is (health drains
the same, with Sammy's hurt sound); with no health left, the life is lost. When the
time is up he is Sammy again as soon as he stands on a floor. Unlike every other item, the scroll comes back when a
life is lost. His sounds are the enemy ninja's. In the campaign: 037, 039, 090 (a ledge route to an extra life) and 098
(a shortcut over the gap, with points on the way).

## The ninja's sounds (Quagmire 3's own)

The ninja has its own footsteps and calls (`src/ninja_sounds.inc`, from the recording supplied for it), on three voices
of their own so they never cut off Sammy's sounds; each plays up to 4% higher or lower, so a pack doesn't sound like
one. A soft step as it crouches, a call as it leaps, a thud as it lands, a call with its taunt, a footstep as each
stride lands while it shuffles in, and a call with each kick or chop. Struck, it makes Sammy's own foe-hit sound.

## Lock sounds, mines and the top aim (Quagmire 3's own)

Three recorded sounds (src/lock_sounds.inc, 24 kHz, played like the ninja's): 485, a jingle, when a code lock's code goes in right
or a target gate opens (Sammy played 431 for the code), 486 when Sammy picks up a key, 487 when a key opens its wall
(Params::lockFx). Every mine kills (Params::mineKills; Sammy's small mine halved his health). The aim stops at band 2,
straight up: Sammy's band 1, past it, leaned forward again, so the stick's top was a little off vertical.

## Feel fixes (Quagmire 3's own)

- A jump tap while Sammy brakes, turns round or sets off on a roll is kept and done as soon as he can (Params::jumpHold:
  6 ticks of braking; through the turn and the roll's start). Sammy dropped it, and a roll took it only if the key was
  still down. From standing idle it is as Sammy.
- Flying with the rotor, unused trapdoor slots no longer stop him (Params::trapFix): Sammy kept them at x 0, invisible
  walls at x -12 and 26 at the height of every platform (on the wide screen, the stop just left of the old 4:3 edge).
- No bonus flyer (Params::noFlyer): Sammy's flew across now and then with a low chime (444); ours was never drawn.
- Bats drain half as fast again (Params::batHurt 2: 45 a second; Sammy's 30), zombies 15 a second (was 7.5).
- The angel's cry is at half, her singing at 1.6.
- The exit blur starts as Sammy is all but gone (his beam's 41st step of 50) and ends as he goes through: no pause.

## The enemy gate, the code's draw, the ninja's X (Quagmire 3's own)

- An enemy gate (`wall ... enemies`; editor: Shift+X on a wall goes plain, locked, target gate, enemy gate; it wears a
  little skull) opens when every enemy that can be put down for good is gone: somersaulters, wizards, bats, lancers,
  red demons, turrets, shadows, ninjas, the gold ninja, red twins, blue hunters and key thieves. Others (spikes, crushers, the white
  twin, zombies, the angel...) don't count. In the campaign: 039, before the exit.
- The code lock's code is drawn really at random each time a level starts (Params::lockRandom), keeping the level's
  code length and kinds. Sammy drew it from his own random numbers, which start the same way each level, so each
  level's code never changed (019's was always the same pair).
- As the ninja, X on his feet turns him back into Sammy (at the exit, X still leaves by it).

## Characters (Quagmire 3's own)

The Switch menu's **Character** goes round Sammy 2026 (Quagmire 3's colours, the default), Sammy Original (Sammy's own
colours) and Hum-Bot (the first Quagmire's grey robot: its sheet, tools/art/humbot_robot.png, is laid out frame for
frame as Sammy's, so it plays the same). It changes his frames, his raised arm and the lives counter's icon; it is kept
with the other settings. The twins and the blue hunter look as they always have.

## The sniper rifle and the scope (Quagmire 3's own)

Two items (`item sniper x y`, `item scope x y`; in the editor's Items palette), each kept until Sammy goes through to the
next level (losing a life keeps them), each shown on the status bar beside the keys:
- **Sniper rifle**: his rocks fly straight, half as fast again, until they meet something or leave the play area; a red
  laser sight shows the line, to the first pillar, solid floor or enemy in its way.
- **Scope**: a dotted red line shows the path his next rock would take (its arc, with shot power), to the first thing
  in its way; its dots march out from his hand along it, again and again. With both, the sniper's laser (bright pulses
  run out along it).
- With the sniper, a long gun-metal barrel shows on his arm while it is up, and his rocks leave from its muzzle, so the
  laser runs on from the barrel. The right stick (the pointer on the Mac) aims at any angle all the way round, and Sammy
  turns to face it; without it, the stick's left/right still sets shot power, which the scope's arc follows.
- The laser and the scope line show only while his arm is up to throw: not while rolling, and not with no rocks left.

## 10 rocks (Quagmire 3's own)

`item ammo10 x y`: 10 rocks to throw, as ammo 5 gives 5 (Quagmire 3 carries 10 at most, so it's a full load), and drawn as ammo 5's pile of rocks. In
the editor's Items palette as "ammo 10". Level 5 (Firearms Training) has it, and the scope.

## Order Levels (the Mac editor)

**Cmd O** (or the panel's **Order levels**) shows every level numbered 1-899 as a picture, five to a row: a row is a
block of 5, which share a background and platform look. Drag a level to a new place (near the top or bottom edge, it
scrolls; the wheel scrolls too); the others close up. **Save order** (Cmd S) first copies the whole Levels folder to
`Levels backup <date time>` beside it, then renumbers the files to the new order (1, 2, 3...). With **Moved levels
take their new block's look** ticked, a level moved into another block takes the look most of that block's levels
have. **Cancel** (Esc) changes nothing. The training levels (900 up) aren't in it.

## Game Over (the Switch and the Deck)

When the last life goes, the screen darkens in one steady fade, at an even rate, all the way to black in about three
seconds; GAME OVER fades up over it and goes just before the black. Then the title comes in gently (1 s). The sound
and the timing are as before. Sammy's own Game Over (the editor's play) is unchanged.

## The blue hunter's sounds

A blue hunter is heard doing everything (its throws, rolls, jumps, landings) at 60% of Sammy's volume, on two voices of
its own, so it never cuts off Sammy's sounds (kSndHunter). The red twin is still silent but for its death: it moves
as your mirror image, so its sounds would only double yours.

## The landing clunk

As in the first Quagmire, you hear the clunk whenever you land coming down faster than 6 px a tick: dropping from a
raised floor to a lower one, a jump that lands lower than it left, a long fall. A jump that lands where it left is
silent. It doesn't hurt you: falls hurt exactly as in Sammy, and a landing that hurts plays the clunk at full volume, as
before; one that doesn't plays it a touch quieter (80%). Sammy's own build is unchanged (Params::landClunk, off there).

## Catching a bar

Your arm goes up three times as fast to catch a bar ([action] in the air): ready to catch after 2 ticks, not 5. On the
first bar of Jungle Gym, a roll-jump now catches if you press [action] up to 21 frames (0.35 s) after the jump, where
it was 15 (0.25 s). Sammy's own build is unchanged (Params::armStep).

## Struck down on a bar

Out of health while hanging from a bar (a beam, a shot), you let go, fall, and fall apart where you land, instead of
dying hanging there. Ducked on the bar when it happens, you let go at once. Sammy's own build is unchanged
(Params::barFall).

## The acid after a life lost

When the acid takes a life, it sinks smoothly back down to where it started while you beam back in (40 ticks, 1.3 s;
beaming in takes 1.4 s), instead of vanishing at once; then it waits its delay and rises again as before.

## Firing while ducked

Ducked, the fire button throws a rock straight ahead from your gun, low down, as a throw aimed level would go,
whatever your aim is set to; as often as you can throw standing. Sammy's own build is unchanged (Params::duckFire).

## The arm at the start (the Switch and the Deck)

While Sammy beams in, at a level's start or after a life is lost, his arm is held forward and a little up (aim 8), as
the right stick's aim is, so it isn't seen lowering from Sammy's own start (straight up).

## Steam Deck

The Steam Deck build is the Switch's game for Linux: `-DQ3_DECK`, built on Linux against SDL2 (the Deck provides it),
e.g. `g++ -O2 -std=c++17 -DQ3_DECK src/app.cpp src/gfx.cpp src/look.cpp src/world.cpp src/sammy.cpp src/enemies.cpp
src/selftest.cpp src/sound.cpp src/original.cpp -o quagmire3 -lSDL2 -static-libstdc++ -static-libgcc` (it needs glibc
2.38 or newer). It runs full screen (`Q3_WINDOWED=1` for a window), with the Switch's title, menus and campaign. The
controls are read every frame as a game controller and turned into the Switch's buttons by their letters: A, B, X, Y
the same; L1 / R1 / L2 / R2 for L / R / ZL / ZR; Menu for +, View for -; the sticks and their clicks the same. On
screen the Switch's button names become the Deck's (R2, Menu, View...; `D()` in app.cpp), and the menu says DECK.
The Deck's 16:10 screen: the 16:9 picture fills its height and loses a little of its sides (the level is all there);
the level box comes in from the cut edge. Saves go in Documents/Quagmire 3. It must be started from Steam ("Add a
Non-Steam Game"), so that Steam Input gives the game the Deck's controls (and Steam's SDL). HOW-TO-INSTALL.txt in
the Deck zip has the steps.

## Training (Quagmire 3's own)

Levels numbered **900 and up** in the levels folder are the training levels: `tools/make_campaign.py` puts them in a
list of their own (`kTraining`), so they're never part of the campaign or its Level Select. On the Switch, the title
screen's - menu has **Training**: a page listing the lessons reached so far (kept in `training.txt`; all of them once
reached), any of which starts training from there. In training, lives never run out (health still drops, so you learn
what hurts), going back a level by the start teleporter is off, the level box says "Training N", and finishing the
last lesson goes back to the title. No rewards: it's purely help. On the Mac, they're ordinary files in the Levels
folder, made and tested in the editor as usual.

**Message signs** (sign types 4 and 5; in the editor, a selected sign's **9 / 0** goes through the colours and then
these two; they show as a little speech box, "i" or "!"):
- **4, intro message:** unseen in the game. It opens by itself once Sammy has beamed in and stands (can move).
- **5, message at a spot:** unseen. It opens when Sammy's middle comes within 14 px across of it, from its floor up
  90 px (the box drawn round it in the editor).
- Each opens once per visit to the level (losing a life doesn't bring it back; coming to the level again does; on the
  Mac, each play-test is a new visit). The game waits while it's up. For 1.5 s no press closes it (a bar fills
  under the words), then any button does. It sits high on the screen, clear of the play.
- Words in square brackets become each control as that machine has it: [move] [left] [right] [up] [down] [jump]
  [throw] [aim] [power] [action] [rotor] [sniperaim] [pause] [menu].
- They work in any level, so the main game can use them too. Sammy has no such signs (the "As in Sammy?" panel says so).

The 15 lessons (900-914): Portal to Portal, Jumping, Ladders, Mind the Drop, Picking Things Up, Lifts, Bars, Throwing,
Shot Power (with the scope), Meanies, Lock and Key, The Code Lock, The Rotor, Traps, Teleporters. Just the basics:
the later surprises are left for the game. All flat floors; where a miss could happen there's a safe floor below and a ladder back up. Each
was played through in the real game (the search, or the scripted presses).

## Music (Quagmire 3's own)

The title theme plays on the title screen and its menus. It plays through from its beginning; 2.4 s before its end
the beginning comes in again over the end's tail (an equal-power crossfade, timed so the opening swell arrives where
the next phrase would), so it loops without a seam. Starting a game, or leaving the title any other way, fades it out
over 4 s; coming back to the title starts it again from the top. Sound Off silences it with everything else.

Tracks are 48 kHz stereo, packed by `tools/music/encode.c` (an adaptive predictor with 4-bit corrections, about a
quarter of the 16-bit size, 60 dB or more above the packing's own noise) into `src/music_<name>.inc`; see
`tools/music/README.txt`.

## The level box

As in Sammy (CODE 2 $3E5A), while a level is played its number and name are in a box at the top left:
"Level N  name", black, baseline at (9, 17), in a white box from (4, 4) to 13 px past the text, lined in black, with
an outer line in the set's colour (Sammy's: QuickDraw red, yellow on backgrounds 3 and 5, green on 4; Quagmire 3's
own backgrounds get red unless red would not show up on them). It is part of the scenery, so sprites pass over it.
Sammy draws it in Chicago 12; the program's own bold font stands in for it. On the Switch, whose picture is wider
than the level, the box sits in the screen's own top left corner (14, 10) instead, over the background at the side.

## Ladders

Ladders work exactly as in Sammy (translated from the original and checked tick by tick against recordings of it:
getting on from below and from the top, climbing both ways, stopping, carrying on, getting off at either end, and
letting go part way with A or D, which drops him). A ladder joins a floor above to the floor below; Sammy has to be
standing in front of it (his box touching it) for W to put him on it, and at its top for S. He climbs 16 px every
13 ticks. In the editor the Ladder tool (D) puts one between the floor you click on and the next floor down; move it
sideways with Select, delete it with Erase.

## Lifts

Lifts work exactly as in Sammy (translated from the original and checked tick by tick against recordings of it, on
eight of the original levels: riding them, rolling and jumping on and off, landing on them, being carried across and up
and down, flying into them with the rotor, and the enemies that react to them). A lift is a bar 31 px wide (or 62 when
wide) that moves to and fro, across or up and down, at 1-4 px a tick, turning round at its two limits. Sammy rolls
onto one from a floor level with it, or lands on one; standing on it, he rides it. As in Sammy, getting off means
dropping: a floor at the same height as a lift can't be rolled onto from it, so put floors you get off onto a little
lower (or jump). Up to 5 lifts in a level, as in Sammy.

In the editor the Lift tool (I) places one going across; select it and press X to make it go up and down, Z for the
wide one, 9 / 0 for its speed (the lowest speed turns it round), - / = for how far it goes (shown by the dashed
line). Move it with Select or the arrow keys; delete it with Erase.

## Walls, bars, trapdoors, signs and the code lock

All of these work exactly as in Sammy (translated from the original and checked tick by tick against recordings of
it on original levels that have them).

- **Walls (W):** upright posts, 8 px wide. Sammy can't roll or fly through one (he is pushed out sideways), lands on
  its top and can roll off it, and bumps his head on its bottom with the rotor. A *pillar* breaks rocks; a *rail*
  lets them through (**X** switches). Click where the top goes: it reaches down to the floor below; **- / =** change
  its height. Up to 8 in a level (Sammy's last two wall slots are the sides of the screen).
- **Bars (A):** rails to hang from. Jumping or falling, **Q** puts Sammy's arm up; if it reaches a bar he grabs it
  and hangs. Hanging, **A / D** move him along it, **Space** lets go. **- / =** change its length. Up to 6.
  Quagmire 3: once he has caught a bar he holds on for a second (he can't let go, jump off or roll off its end), and
  after that he lets go only on a fresh press, so a key still held from the catch doesn't drop him (Params::barHold;
  Sammy's own is 0: holding Q after the catch let go at once).
- **Trapdoors (J):** click on a floor to put one in it (up to 3 a floor; click again to take it away). It drops open
  when anything rolls onto it, and stays open.
  (Quagmire 3) **Shift-click** a trapdoor to let it *show*: a darker, worn patch of floor with two rivets (green in
  the editor; hidden ones are orange). It works the same, it can just be seen. Sammy's are always hidden.
  The game's rule: **a trapdoor that is a way down shows; one that is a trick stays hidden.** Debut (1) and All the Way
  Down (6) teach them (both show; Debut's are the way to its exit), and three early climbs use one to make you
  think: Up We Go (4) and Step Lively (10) have one to jump on the way to the exit (a fall costs most of your health,
  and in 10 drops you by the dog), Climbing Frame (15) one in front of the full health. They can be seen, so a fall is
  the player's own fault: as in the old games, the player is trusted to learn.
  (Falls hurt in Sammy: more than about 90 px takes health, about 80% of it for 180 px.) From Under Prescher (24) the tricks start: hidden,
  so by then the player has learnt to be wary. Later, the ones that are part of the route show, so it can be planned:
  Red Twin's (43, a drop onto the lift), Cat & Mouse's (57, the quick ways down from the hunter) and Mansion's two
  upstairs (95, short cuts through its floors). The greedy and the careless still fall: Who Let The Dogs Out (25),
  Pest Control (53), Respite (65), and Mansion's by the invincibility ("dont be greedy") stay hidden.
- **Solid floors:** select a floor and press **X**: rocks break on it instead of passing through (drawn in the tile
  set's other colour).
- **Signs (Q):** Sammy's little info terminals. Click above a floor, then type the message (a | starts a new line).
  In play, **Q** next to it shows the message and the game waits for a key, as in Sammy. Selected: **R** edits the
  message, **9 / 0** the colour. Up to 5.
- **The code lock (C):** a row of 2-5 coloured buttons over a floor (one lock a level, as in Sammy). Each time the
  level starts it makes up a code (as Sammy does, with the game's own random numbers); standing at a button, **Q**
  presses it. The right presses in the right order open it: a lift appears, or a wall goes away (**X** picks which).
  A wrong code just starts it again. Selected: **9 / 0** buttons, **- / =** code length.


## Finishing a level: the exit teleporter

As in Sammy, a level is finished by getting from the start to the exit teleporter: stand under its dome and press
**Q**. Sammy reaches up to it, beams away (both animations are the original's), and the next level file in the
folder starts, keeping score, lives, health, gas and rocks. Sammy arrives under the start dome. Teleporters inside a
level come in numbered pairs and work the same way (Q under one, and he appears under the other). Unlike Sammy, which
loaded the level again around him, only Sammy moves: lifts, enemies, trapdoors and the lock carry on smoothly, and Sammy's "All right!" voice is left out
altogether (inside a level and at the exit). One change from Sammy: losing a life always puts him back under the level's start
teleporter, not under the teleporter he last came in by, so a teleporter can be used as a trap. Older level files with a "goal" floor still open: the middle of that floor becomes the
exit.

While playing, the game fills the window (Cmd+F for full screen); Esc goes back to the editor.

## Enemies, health, score and lives

All of Sammy's enemy types can be placed (Enemies tool, **N**: pick one in the picture palette, click to place it;
on a floor it stands on the floor, a bat hangs under the floor above where you click). **X** turns it round,
**9 / 0** and **- / =** change its two settings (the panel says what they do for that enemy).

Each enemy runs Sammy's own routine for its type, translated line by line from the original game's code
(`src/enemies.cpp`), 30 times a second as in Sammy, with Sammy's own records, frames and numbers. They were checked
against recordings of the original game, tick by tick: spikes, red bird, hopper, somersaulter, dog, knight, wizard
and gas thief match exactly; the others match until the moment the original rolls a random number (bats choosing
a direction, a launcher deciding to fire), which no two runs share.

| Enemy | Does | Settings |
| --- | --- | --- |
| Red bird | walks to and fro; a rock stuns it for 142 frames (100 points) | walk length |
| Bat | hangs under a floor, wakes and flutters towards Sammy; a rock knocks it down (1,500) | |
| Spikes | spring up on a timer; deadly | timer start, spring at |
| Hopper | jumps at Sammy when he is on its floor; each rock hit makes it hurt less | damage, jump |
| Gun turret | aims at Sammy in 7 directions and fires; destroyed after its hits | hits |
| Cannon | fires cannonballs that bounce along floors; deadly | delay |
| Icicle | shakes, then falls (3 sizes, up to 90 damage) | shake speed |
| Wizard | flies across and back, turns away from rocks thrown at it; deadly to touch | hits, speed |
| Gas thief | flies at Sammy when he has gas and steals it, takes it to its nest; hit it and it comes back to kill | |
| Spear man | walks its floor and throws itself like a spear when Sammy is level with it | |
| Shadow | dashes along its floor; drops an item when destroyed | hits, item |
| Dog | patrols, charges when Sammy is on its floor (10 a bite); hitting it costs 500 points | speed |
| Somersaulter | flips along its floor | flips each way |
| Launcher | fires balls that home in; every hit knocks off one of its blocks | blocks right, blocks left |
| Mine | explodes when touched or hit | 1 = small (halves health) |
| Pad creature | rises from its pad and homes in on Sammy, bouncing off floors | top speed |
| Lancer | thrusts its lance to the left; sinks away after its hits | hits |
| Snake | slithers along and trips Sammy up | colour |
| Knight | patrols, looks round, throws axes (boomerangs after it is hit) | |
| Bomber | flies over and drops bombs that explode on floors | |
| Red demon | appears near Sammy and throws homing fire | hits, fire speed |
| Nest flyers | little flyers come out of a nest | range, nest picture |
| Electric beam | a beam between two posts switches on and off; deadly; it knocks down bats | beam length, posts |
| Crusher | from the first Quagmire: hangs under a floor and hums, then drives down to the floor below and back up; deadly to touch, rocks pass through it | hums before striking |

Health is 131 and Sammy has 3 lives to spare, as in Sammy (the game ends when he loses one with none left); each
enemy does its own damage as in Sammy (the red bird 2 every second frame, spikes and beams kill outright). At 0 health
he dies as soon as he is standing: he falls apart, a life is lost, and he appears at the start again with 10 rocks
(gas is kept). Falling off the bottom drains his health 7 a tick until he dies. The enemies carry on throughout.
Points as in Sammy, shown on the status bar; extra lives at 10,000 and 20,000 points.
Items, as in Sammy, are picked up with **Q**: stand still over one (it has to be right under his middle) and he
bends down for it. Items that enemies drop do what they do in Sammy (health, rocks, a life, points, fuel...).

The boost item has no Sammy picture, so it uses Sammy's potion bottle for now.

**Sloping floors (Quagmire 3):** Sammy's floors are all flat, and on flat floors everything is exactly as in Sammy.
On a floor with a real slope anywhere in it, a cannonball bounces off the floor itself at the angle it hits it
(losing a little each bounce, rolling on downhill when it's too slow to bounce), and a spear man walks the whole
floor end to end, up and down the slope, with his feet on it. Enemies can be placed standing on a slope.

## The red twin (Quagmire 3's own enemy)

A second robot, Sammy in red, picked from the enemy palette (the red robot) and placed standing on a floor. It has no settings. It is
not in Sammy, so the "As in Sammy?" panel lists it. It runs on Sammy's own movement, with your keys mirrored:
left and right are swapped, while up, down, jumping, throwing and the aim are the same (it faces the other way,
so its rocks go the mirrored way). Differences from Sammy:

- it rolls exactly as fast as Sammy, but stands up from a duck all at once (in one tick; Sammy takes 6), which
  is the clue to beating it;
- its rocks fly a quarter faster and kill you in one hit;
- the two robots can't pass through each other, and touching it costs 2 health a tick;
- your rocks only stun it for 1.5 seconds; if it falls off the level it beams back in where it was placed;
- only an electric beam (zapper) gets rid of it, and it can't be zapped while beaming in. When you lose a life
  it beams back in at its start, even if it was zapped, so the puzzle has to be solved in one life.

It does what your **Q** does, where he stands: he picks up an item (it's used up on him: a poison potion or the
deadly bottle kills him, anything else simply does nothing and is gone) and presses a code lock button (if you
both press at once, yours counts). His rocks hit enemies as yours do, the points going to you, and set off mines.
He can't use teleporters, the exit or signs, and the other enemies ignore him.

## The blue hunter (Quagmire 3's own enemy)

A second robot, Sammy in blue (the blue robot in the enemy palette), placed standing on a floor. It isn't in Sammy,
so the "As in Sammy?" panel lists it. It runs on Sammy's own body and movement, driven by a brain that hunts you:

- **Coming in:** it doesn't beam in. Sammy's dying plays backwards (it pulls itself together), then it waits about
  3 seconds before it starts. This happens at the level's start, after you lose a life, and after it falls off.
- **Hunting:** it always knows where you are and takes the quickest way it can manage: rolling, rolling off edges,
  running jumps, ladders and lifts (walking or jumping on and off, waiting for the lift). Every move it can make
  is worked out when the level starts by trying it with Sammy's real movement, so it never tries a jump that
  can't work. **It never uses teleporters**: teleporting is how you get away. With no way to you, it stands and
  shrugs until one opens (a lift coming back, say).
- **Throwing:** when a rock from where it stands would hit you, it stops, aims and throws. One hit kills you.
  Its rocks hit other enemies as yours do (the points go to you), and kill the red twin in one hit; it shoots
  the red twin when that is in its way.
- **Touching it** kills you at once, with a zap; it flashes yellow.
- **Stopping it:** your rocks and the red twin's stun it for 1.5 seconds. Mines kill it (it walks straight into
  them). Zappers: it ducks a high beam and jumps a low one when the emitter lights up, so a zapper gets it only
  if it's stunned under the beam, or too slow. Killed, it's gone until you lose a life.
- While you're invincible, neither its rocks nor touching it can hurt you.
- **Settings** (9 / 0 and - / = with it selected): **hesitation** (tenths of a second it pauses before each throw,
  and before it reacts to a zapper's warning; 0, the default, is a perfect hunter) and **aim wobble** (0-10: how
  far off its aim can be; 0, the default, is dead on). In tests against a robot rolling to and fro, a perfect
  hunter hits with about 80% of its rocks, at wobble 10 about 30%.
- Not in this version: the rotor, and hanging from bars.

## The key thief (Quagmire 3's own enemy)

A hunched figure in a hat, a long black coat and a striped top (the key thief in the enemy palette), placed standing
on a floor. It isn't in Sammy, so the "As in Sammy?" panel lists it. Under the art it has Sammy's own body and
movement (so any way he goes, you can follow), on the blue hunter's map of the level, but it runs the other way:

- **Without a key** he stands about, watching you. When he notices a key within his range (a key lying in the level,
  one a thief dropped, or the one you're carrying) he goes straight for it. Touching you, he takes one of your keys
  (it does you no harm). If you come close with nothing for him, he keeps out of your way.
- **With a key** he runs from you, with the key bobbing over his hat: he works out how soon you could reach every
  place, and heads, by places he gets to first, for the one you'd take longest to reach. He rolls, jumps, drops off
  edges and climbs ladders, but never uses lifts or teleporters, so a lift can be your shortcut. Far from you he
  stops and taunts (turning to and fro); cornered, he stands facing you. He holds one key at a time.
- **Dodging:** about one rock in three, if he's standing on a floor and a jump or a duck gets him clear (tried out
  with his real movement against the rock's real flight), he dodges it. On a ladder, in the air or cornered against
  a wall, he can't.
- **Stopping him:** each rock that hits him knocks him back a moment (he flickers, and can't be hit again for a
  second); the last hit (2, unless set) downs him: he sinks and fades, and his key falls to the floor under him (over
  a gap, to the floor below; over nothing at all, back where he started). Downed, he's gone for good, and he counts
  for an enemy gate.
- **When you lose a life** he stays where he is, with any key he has.
- Enemies don't hurt him, and a red twin won't pick up a key he dropped.
- **Settings** (9 / 0 and - / = with it selected): **notices keys within** (tens of pixels; 0, the default, is 160 px,
  on his own floor or near it) and **hits to down him** (0, the default, is 2).
- His pictures: three walking poses taken from a short film of the figure (his shuffle steps on as he moves), the wide
  stride in the air, and on a ladder he turns to and fro as he climbs. In the campaign: 068 Stop, Thief! and 079 Den of
  Thieves.

## Rising acid (Quagmire 3's own)

A level can have rising acid: in the editor, **Acid: off/on** in the level panel turns it on. Two dashed green lines
show where it starts (its surface when the level begins, with the pool drawn below) and where it stops; drag them
up and down. With the acid selected, **9 / 0** sets how many seconds it waits before rising and **- / =** how fast it
rises (pixels a second; Shift for 5 at a time). Delete turns it off.

In play it's bubbling green with a rippling top. In it, Sammy is eaten away fast: full health to
none in about 3 s (it hisses as it does; when he's back, it drains away with a gurgle). While he's invincible it can't touch him; once that wears off it eats him
away as usual. It kills the red twin and the blue hunter at once (not the white twin). When Sammy loses a life it
sinks back to where it started while he beams in, and waits again. Sammy doesn't have it, so the "As in Sammy?" panel lists it. In the level file:

```
acid 470 100 3 8        (where its surface starts, where it stops, seconds before it rises, pixels a second)
```

## The white twin (Quagmire 3's own enemy)

A pale, faintly flickering Sammy (the white robot in the enemy palette), placed standing on a floor. He isn't in
Sammy, so the "As in Sammy?" panel lists him. He is a question gate:

- He stands where he's placed, always turned towards you, and bars the way: you can't roll or jump through him,
  or shove him along, but touching him is harmless. Rocks pass straight through him, and nothing else hurts him (zappers, mines,
  the blue hunter). The other robots pass through him.
- **Talking to him:** stand next to him, facing him, and press **Q** (as you would at a sign, but Sammy keeps facing him). The game pauses and
  his question comes up in a sign's box, with 2 to 4 answers. Up / down (or the mouse) picks one, Enter, Space or
  Q (or a click) answers. On the Switch: the d-pad picks, A answers. Once he's asked, you must answer.
- **Right answer:** he dies on the spot (Sammy's falling apart) and is gone for the rest of that go at the level:
  he doesn't come back when you lose a life, only when the level starts again (a new game, or coming back to it).
- **Wrong answer:** he raises his arm and shoots you from point blank, one hit kills (your keys do nothing until
  the shot lands). He's still there when you beam back in, to ask again. While you're invincible the shot does
  nothing.
- **In the editor:** placing him opens his question for typing: the question, then answer 1, 2, 3 and 4 (Enter
  goes on to the next; an empty answer after the second ends it). With him selected, **R** types them again and
  **9 / 0** picks which answer is right (shown ticked in the panel). Several in a level each ask their own.

## Items

The **Items** tool (U) places Sammy's own items, picked from pictures in the panel (or - / =; - / = also changes a
selected item). They sit on a floor; Sammy ducks over one to pick it up. As in Sammy, the good potions all look alike
and so do the bad ones, so the player can't tell which is which:

- good potions: health +60, full health, an extra life, 5000 points
- bad potions: health -45, deadly (health 0), score halved, score to 0
- ammo +5, ammo +3 (20 rocks at most), fuel can (450 gas), invincibility

Sammy has room for 12 items in a level. They are checked against the original side by side.

An enemy that walks a set distance (the red bird's walk length, the somersaulter's flips each way: Sammy's enemies
don't know where floors end, his levels set these to fit) gets the length of its floor when it is placed or moved, and
can't be set longer. The yellow line under a selected enemy shows how far it goes (red: past the end of its floor).
Opening an older level shortens any walk that went past a floor's end, and puts down items that floated just above
a floor. Enemies and items moved with the mouse land on the floor under them, and a floor moved carries what stands
on it.

## Play-test controls (Sammy's own Mac defaults)

| Key / mouse | Does |
| --- | --- |
| A / D | roll left / right (arrow keys also work) |
| Space | jump |
| S | duck; climb down a ladder (standing at its top, or on it) |
| W | climb up a ladder (standing in front of it, or on it); up with the rotor |
| Q | use a teleporter, read a sign, press a lock button, pick up an item; jumping: arm up to catch a bar; otherwise rotor on/off (needs gas) |
| Pointer height | aim, as in Sammy: 17 steps, level in the middle of the screen, higher aims up |
| Click | throw a rock (while standing with his arm up) |
| R / Esc | restart / back to editing |

As in Sammy, standing still with rocks he raises his arm and it follows the pointer; any move key first lowers the
arm (one tick), so tap-jumping from a standstill needs the key held a moment, just like the original.
Rocks work exactly as in Sammy (checked against the original): Sammy carries 10 (the blue dots), each throw uses
one, and up to 5 can be in the air. The rock starts by his hand (where depends on the aim) and moves every tick,
across and up or down by Sammy's table for the aim, falling 1 pixel faster every 5 moves (rounded). So a level throw
arcs down like a cannonball, and a throw straight up slows and falls back - and a rock coming back down on Sammy
kills him, as in the original. Rocks fly through floors and vanish off the screen.

A game controller also works: stick or D-pad to move, A/B jump, X/Y rotor, right stick up/down aims and left/right sets shot power, shoulder buttons fire.
The Switch's layout is under Nintendo Switch below.

## Movement

Sammy's own code is translated from the original game, in the original's order each tick (mouse button, keys let go,
keys held, the death check, Sammy's state machine, the enemies, the rotor, rocks, the aim): his box, his pictures and
how each picture moves the box, 30 ticks a second (2 Mac ticks), and all his states that Quagmire 3 levels can reach
(appearing, standing, setting off, rolling, stopping, turning, jumping, falling, landing, ducking, aiming, throwing,
picking up, ladders, lifts, walls, bars, trapdoors, signs, the code lock, teleporters, the rotor, the shrug, dying). The status bar's own limits are kept too (health
0-131 and gas 0-655, checked each tick after the keys, and extra lives counted there). The enemies use the Mac's own
random numbers, as in the original.

It has been checked tick by tick against the original game in two ways:

1. Recordings of the original (scripted runs and random-key runs on many levels: 243 recordings, about 186,000
   ticks), comparing Sammy's box, picture, state, facing, rotor, jumps, falls, every rock, lift, wall, bar, trapdoor
   and lock, and every enemy.
2. Side by side, with nothing put right along the way: a Quagmire 3 level file is built inside the original game by
   the original's own level-building routines, then both games play it with the same keys and are compared every
   tick: Sammy (box, picture, state, aim, health, gas, rocks, score, lives), every enemy (every field of its record),
   the lifts, walls, items, the lock and even the random-number generator. This covers what the recordings couldn't:
   enemies hitting Sammy, losing a life, teleporters that start the level over, signs, the hidden warp. It has been
   run on all 99 of Sammy's levels (rebuilt as Quagmire 3 files) and the sample levels Sammy can have, with random keys:
   about 1,570 runs and a million ticks in all. Every difference it found has been fixed; the last full pass (212 runs,
   139,000 ticks) matched the original exactly, sounds included. (One known leftover: after the original's own bug of
   pressing down at a ladder while beaming away, the start teleporter's beam sound repeats in the original.)

Fixed along the way: a rock breaking up still counts for the wizard (it keeps dodging it); a teleporter that starts
the level over leaves each enemy's picture as it was and empties the slot of one killed for good (as the original
does), and keeps a buffered jump; a level with seven enemies numbers them 1 to 7 (a wizard in the first slot always
turns round, as in Sammy); the hidden once-a-game warp (three rocks thrown straight up or down, in the air at once,
at different places); a buffered jump while hanging from a bar makes him stop rolling along it, as in Sammy; the down
key at a ladder while beaming away changes which teleporter he uses, as in Sammy; the key or click that closes a
sign's message isn't seen by the game until it is let go; and the sounds that were missing (rolling, hurt, the
teleporter beam, game over, picking things up).

The editor's panel says, under **As in Sammy?**, whether everything in the level exists in Sammy. If not, it lists
what doesn't (sloping floors, boost items, more than 8 floors, 5 teleporters, 5 lifts, 8 walls, 6 bars, 5 signs,
7 enemies or 12 items, an item or enemy not standing on a floor, jump grace switched on, and so on). Only a
level with nothing listed can be guaranteed to play exactly as it would in Sammy.

Jump grace (a jump still counting a few frames after rolling off an edge) is a Quagmire 3 extra and is **off** by
default, so jumps are exactly Sammy's; `jump_grace` in the movement settings file turns it on (older settings files
are updated to 0).

Floors are platforms as in Sammy: he lands on them from above, passes up through them, and stops at an end and
drops off it.

Quagmire 3 adds, on top:
- Sloping and curved floors: his wheel follows the surface, at Sammy's own speed (4 px a tick). A rise steeper than
  he can climb stops him. (The original has only flat floors: the editor lists a slope under "As in Sammy?".)
- Fuel can: +450 gas (tank 655). **Q** starts the rotor (hold it a moment), **W** climbs, **S** sinks, A/D fly
  across; it folds when the gas runs out.
- Jump grace (off unless switched on in the settings file): a jump pressed up to 3 frames after going over an edge
  still counts.
- (Teleporters: see "Finishing a level" above.)

**Momentum is off.** Movement is the original's everywhere: he never speeds up or slows down. The momentum system
from the Physics Lab is still there, switched off: `momentum 1` in `Documents/Quagmire 3/physics.txt` turns it back
on (then downhill builds speed up to 4x, uphill is slower, a fast roll flies off a floor's end, a jump at speed goes
further, landing on a downhill turns the fall into speed, and the **Boost item** tool (B) appears: top speed for
6 s).

## Editor keys

| Key | Does |
| --- | --- |
| V F S O D I W A J Q C U T N E | tools: select, floor, start, exit, ladder, lift, wall, bar, trapdoor, sign, code lock, fuel, teleporters, enemies, erase (B: boost, with momentum on) |
| P / Shift P | play from Sammy's start / from the mouse pointer |
| Esc | stop playing, or cancel what you are doing |
| Enter, double-click, right-click | finish the floor being drawn |
| M | smooth the selected floor into a curve |
| Arrows (Shift) | nudge the selection 1 px (10 px) |
| Delete | remove the selection |
| G | snap to a 10 px grid on/off |
| L | show the last test's path on/off |
| Cmd Z / Shift Cmd Z | undo / redo |
| Cmd S, Cmd N | save, new level |
| [ and ] | previous / next level |
| R | rename the level |
| K / Shift K | next / previous background (1-10 Sammy's, 11-67 Quagmire 3's own) |
| N | enemies (picture palette) |
| X | turn the selected enemy round |
| 9 / 0, - / = | the selected thing's settings (enemy, lift, wall, bar, sign, lock: the panel says which) |
| X | turn an enemy round; lift across / up and down; wall pillar / rail; floor solid or not; what the lock opens |
| Z | the selected lift: wide / narrow |
| Y | platform style (Sammy's 5 tile sets) |

Drawing floors: click for corners, drag for curves (or click a few corners and press M).
Double-click a floor with the select tool to add a bend point, then drag it.

## The ninja (enemy 26, Quagmire 3's own)

A late-game enemy (drawn by the artist at game size, 20 x 40, its frames in `src/quagmire_art.inc`). It waits in its fighting stance on
its floor. When Sammy is on that floor it crouches and leaps at him in a high arc (up to 240 px), lands low, rises
with its palm out as a taunt, then shuffles in and kicks or chops by turns: each blow that lands takes half of
Sammy's health (66). Touching it does nothing. One rock kills it (it crumples and flickers away). Its first setting
is a wait before it leaps (0.1 s), so a pack comes by turns; ninjas don't land on or walk through each other.
First met in Knight Watch (82, one), then Shadowplay (84, two), Turret Run (87, two), Launch Pad (90, three) and
The Long Way Up (98, three). A quick player can drop a pack of three without being hit (tested).

## How the game is meant to feel

- **Fair because it shows you, not because it's easy.** A new thing is shown once, plainly (a sign that names the
  button, a trapdoor that shows); after that the player is trusted to have learnt it, and mistakes cost what they
  cost: falls hurt, the acid doesn't wait, a hidden trapdoor is a trick.
- **Signs are rare and terse.** They name a button the first time it is needed, or drop a hint ("study their
  movement", "dont be greedy", "greed kills"); they don't explain what the player can find out.
- **Resources are tight.** Health and lives are few and mostly off the way through, so taking them is a choice
  (sometimes a trap); from the middle of the game on there is no free health on the route.

## Signs and buttons

A sign's words can name buttons as `[rotor]`, `[action]` and `[up]`: they are shown as this machine's (on the Mac Q,
Q and W; on the Switch L3, X and Up, since the Switch gives the rotor its own button). Write "|" for a new line.

## Level files

Levels are saved in `Documents/Quagmire 3/Levels`, one text file per level, sorted by the number at the start of the
file name. The game's own levels are inside the program; this folder is for the editor. The format is plain text:

```
quagmire3-level 1
name The Drop
background 1
start 52 90
floor 30,100 90,100 100,100.9 ...
exit 595 262                     (the exit teleporter: where Sammy stands under its dome)
floor 540,262 620,262
item boost 140 318
item fuel 200 398
pad 1 170 410                    (a teleporter pair: Q under one takes Sammy to the other)
pad 1 470 410
ladder 550 100 350               (left edge x, the floor it hangs from, the floor it reaches; 18 px wide)
tiles 2                          (platform style 1-5; a floor line can end with: solid, trap=X for a trapdoor at X, trap=X:seen for one that shows)
wall 545 260 370 pillar          (x, top, bottom, pillar or rail)
bar 225 445 245                  (left, right, height)
sign 70 370 2 Hello!|Second line (x, the floor it is over, colour 1-3, the message)
lock 150 370 2 2 1,2 wall 1      (x, floor, code length, kinds, button colours, what it opens: lift N, wall N or none)
lift 130 370 across narrow 1 100 360   (top-left at the start, across or updown, narrow or wide, speed, its limits:
                                        across, it turns when its left edge reaches the first or its right the second;
                                        up and down, when its top reaches the first or its bottom the second)
enemy 3 500 323 left 1 45        (Sammy's type number, top-left of its box, facing, its two settings)
enemy 32 300 256 left 2 0 q:Who goes there?|A friend|A foe   (a white twin: then q: his question|answers;
                                        the first setting is the right answer's number)
```

The level area is Sammy's 640 x 480 screen.

## Building

- Mac app: GitHub Actions workflow **Build Quagmire 3 for Mac** (`.github/workflows/quagmire3-mac.yml`), run by hand.
  It builds, makes `Quagmire 3.app` with SDL2 inside, and uploads `Quagmire 3.dmg` as the
  artifact **Quagmire3-Mac**.
- By hand on a Mac or Linux machine with SDL2: `make`, then `./quagmire3`.

## Self-test

`quagmire3 --selftest <levels folder>` (a development check, run before each release with its own test levels, which
aren't part of the project) plays test levels with scripted buttons and checks:
the rolling hop (56 px long, 19 px high, as recorded in the original), The Drop's 6-frame jump window and the hard
version's 2-frame window, the boost gap, speed on hills, the teleporter maze (including its trap teleporter), using the exit, the rotor, rocks (three throws compared step by step with the original), the 10-rock limit, ducking, the red bird (walk, damage, stun), spikes, losing a life, and a long play-test of every enemy type.

## Nintendo Switch

`switch/` builds `Quagmire3.nro` (homebrew) from the same game code. On GitHub, the workflow "Build Quagmire 3 for
Switch" (`.github/workflows/switch.yml`, a copy is `switch/github-workflow-switch.yml`) builds it: Actions -> Build
Quagmire 3 for Switch -> Run workflow, then download the `Quagmire3-Switch` artifact and copy `switch/Quagmire3/` to
the SD card's `switch` folder. Start it from the Homebrew Menu.

On the Switch ("Quagmire 3 NX") it works like the Sammy port: the same buttons, + to pause, - for the same light-grey
menu (Resume, Level Select, Sound, Picture Smooth/Sharp, Scanlines Off/Light/Strong, Controls; "version"
in its corner), screen changes through black, a Game Over card, and 1920x1080 docked / 1280x720 handheld. Levels are
shown 16:9 with their background continued at the sides, as the Sammy port does.

**Start-up.** As the first Quagmire does (CODE 2 $1DCC), it opens on its "CelluSoft Presents" card on black with its
trumpet fanfare (PICT 183 and snd 425, built in as `src/intro_art.inc` by `tools/make_intro.py`): 50 ticks fading in,
200 held, 50 fading out; any button skips ahead to the fade.

**The title screen** is gently animated (`src/title_anim.h`, its layers in `src/title_anim.inc`, made by
`tools/title_anim`): the clouds drift, the small stars twinkle and a few drift across, the bright stars shimmer, the
planet turns behind its ring, a soft glint crosses QUAGMIRE, the horizon breathes, mist creeps along it, now and then
a faint ripple spreads from the figure, and Press Start pulses. It is all put together on the graphics chip each
frame, so it costs the Switch next to nothing.

**Background motion** (Switch; menu: Background motion On/Off): while a level is played the background breathes
slowly in brightness (once in 7 s) and faint mist drifts and waves over it (`Look::bgMotion`, the mist layers in
`src/bg_mist.inc`). Only the background moves: everything in front is drawn after it, still. The strength follows
how bright each background is (mist 0.16-0.55, breathing 5-10%), so it reads about the same on pale and dark ones.
`tools/bg_motion_mockup.py` made the try-out videos.

**The game.** It then shows the title screen ("Sammy Awakes"). **+** (or A) starts a new game: the game's own 101
levels (the `campaign` folder, numbered 001-101, inside the .nro) in order, keeping lives and score from level to level.
As in the Quagmire and Sammy ports, every 5th level (1, 6, 11 ... 96) is a checkpoint: the furthest level reached is
kept in `sdmc:/switch/Quagmire3/progress.txt` (a plain number), and **- > Level Select** on the title screen starts
a new game at any checkpoint reached ("Level 1 (new game)", "Level 6" ...; it opens on the furthest one). Game Over
goes back to the title screen; after the last level comes THE END, with the score. In a game, - has Resume, Sound, Picture,
Scanlines, Controls and Return to Title (no Restart Level: it gave every life back). R doesn't
restart a campaign level on the Mac either (it still does when trying a level from the editor).

The Switch plays the game's own levels only (no list of other levels: trying levels is the Mac's job). Settings are
kept in `sdmc:/switch/Quagmire3/switch-settings.txt`.

Controls (as the Sammy port): d-pad or left stick move (down = duck), Up or Y climb ladders (and up with the rotor), A or B
jump, X Sammy's "Q" for everything but the rotor (teleporters, signs, lock buttons, picking up, catching bars),
L3 (press the left stick) the rotor on its own (out / away), right stick up/down aim (stays where you leave it), ZR / R /
ZL / L throw (hold to keep throwing, as in Sammy), right stick left/right shot power, + pause, - menu.
Shot power works as in the Quagmire and Sammy ports: the right stick pushed the way Sammy faces makes a rock go up
to 35% faster (further), pushed away up to 35% slower (shorter), from 0.3 to 0.8 of the way over; it counts at the
moment the rock leaves his hand and springs back when let go. With the stick left alone, rocks fly exactly as in
Sammy. (A controller on the Mac does the same.) Not carried over: Pixel-smooth, which would need every frame copied
back from the graphics chip.
(`Q3_SWITCHUI=1` shows all of this on a computer, for testing.)

## Files

- `src/sammy.cpp` Sammy's movement, translated from the original, plus the Quagmire 3 additions
- `src/world.*` levels, the level file format, items, pads, rocks
- `src/app.cpp` the editor, play-test, files and controls
- `src/gfx.*` drawing (lines, shapes, text); `src/font_atlas.inc` is Liberation Sans (SIL Open Font License)
- `src/selftest.cpp` the self-test
- `src/sound.cpp` Sammy's sounds (two voices, as in Sammy), and the first Quagmire's fanfare (`src/intro_art.inc`)
  and the Start sound (`src/start_sound.inc`: Sammy's teleporter beam slowed to 75% in a soft stereo reverb, the lows
  and around 1 kHz filtered, quiet), played when a game starts from the title screen or Level Select
  and the menu's click (`src/ui_click.inc`: the pad creature's click, higher and lighter): on opening the menu and
  moving in it, and a slightly lower one on choosing; Return to Title from a game plays Sammy's poison sting (409) instead.
  Game over plays the first Quagmire's witch laugh, with the lightest delay and reverb (`src/gameover_sound.inc`), in place of Sammy's 452
- `src/original.cpp` a level as calls to Sammy's own level-building routines (used for the side-by-side checks), and
  the list of things in a level that Sammy can't have (the editor's "As in Sammy?")
- `mac/` app icon, Info.plist and the script that makes the app
