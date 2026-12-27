// Quagmire 3: the game's own 100 levels, inside the program (the Switch plays them in order).
// Made from the campaign folder by tools/make_campaign.py; each is a level file, as the editor saves it.
struct CampaignLevel { const char* name; const char* text; };
static const CampaignLevel kCampaign[] = {
  {"001", R"Q3L(quagmire3-level 1
name Debut
background 48
tiles 5
start 52 60
exit 550 320
floor 22,262 132,262
floor 316,264 576,264 trap=521:seen trap=561:seen trap=541:seen
floor 518,371 578,371
item fullhealth 570 364
lift 206 263 across narrow 1 146 297
sign 96 262 1 a ripped fragment of a note "T.S. I've tried to find you..."
sign 96 262 1 Hello!
enemy 1 334 254 right 1 20
)Q3L"},
  {"002", R"Q3L(quagmire3-level 1
name Stock Up
background 48
tiles 5
start 60 360
exit 590 360
floor 20,360 620,360
item ammo5 170 357
item points 260 353
enemy 1 380 350 left 1 20
item health 470 353
sign 110 360 1 Rocks, points, health: stop on one and press [action] to pick it up.
)Q3L"},
  {"003", R"Q3L(quagmire3-level 1
name Mind the Gaps
background 48
start 60 360
exit 612 372
floor 20,360 150,360
floor 192,360 290,360
floor 334,360 420,360
floor 466,372 560,372
floor 600,372 630,372
floor 300,250 440,250
enemy 7 370 256 right 1 1
item ammo5 240 357
item points 370 353
sign 95 360 1 Gaps? Jump them!
enemy 7 420 256 right 1 1
)Q3L"},
  {"004", R"Q3L(quagmire3-level 1
name Up We Go
background 48
start 60 370
exit 590 150
floor 20,370 620,370
floor 180,260 470,260
floor 380,150 620,150 trap=510:seen
ladder 200 260 370
ladder 440 150 260
enemy 1 280 250 right 1 20
item ammo5 600 367
enemy 7 455 156 right 1 1
enemy 7 300 266 right 1 1
)Q3L"},
  {"005", R"Q3L(quagmire3-level 1
name Postman's Run
background 48
tiles 5
start 40 320
exit 572 329
floor 20,350 600,350
item fullhealth 590 343
enemy 4 233 303 right 150 3
enemy 22 481 335 right 1 2
)Q3L"},
  {"006", R"Q3L(quagmire3-level 1
name All the Way Down
background 47
start 60 100
exit 590 380
floor 20,100 170,100
floor 210,170 330,170
floor 360,240 620,240 trap=560:seen
floor 20,330 300,330
floor 330,380 630,380
wall 626 250 380 pillar
enemy 3 40 303 right 1 12
item points 260 163
item ammo5 600 237
enemy 7 450 246 right 1 1
enemy 1 450 370 left 1 20
)Q3L"},
  {"007", R"Q3L(quagmire3-level 1
name Lift Off
background 47
start 60 350
exit 600 140
floor 20,350 180,350
floor 380,350 500,350
floor 566,140 625,140
floor 240,230 330,230
enemy 7 285 236 right 1 1
enemy 7 595 146 right 1 1
lift 190 350 across narrow 1 172 390
lift 502 350 updown wide -1 140 356
item ammo5 440 347
item points 120 343
enemy 3 420 323 left 1 8
)Q3L"},
  {"008", R"Q3L(quagmire3-level 1
name Back Against the Wall
background 50
tiles 3
start 47 221
exit 580 400
floor 15,227 295,227
floor 288,396 608,396
item fullhealth 70 220
wall 15 127 227 pillar
enemy 2 235 204 left 1 50
)Q3L"},
  {"009", R"Q3L(quagmire3-level 1
name Rock and Roll
background 47
start 60 360
exit 60 140
floor 20,360 620,360
floor 120,250 520,250
floor 20,140 240,140
ladder 480 250 360
ladder 150 140 250
enemy 3 250 333 left 1 16
enemy 3 300 223 right 1 14
item ammo5 420 357
enemy 1 180 130 right 1 20
enemy 6 330 351 right 40 2
)Q3L"},
  {"010", R"Q3L(quagmire3-level 1
name Step Lively
background 47
start 60 370
exit 190 200
floor 20,370 140,370
floor 175,370 300,370
floor 320,370 420,370
floor 560,370 625,370
floor 150,200 400,200 trap=280:seen
lift 424 370 across narrow 1 412 568
ladder 370 200 370
enemy 22 230 355 left 1 2
item ammo5 600 367
item points 260 193
enemy 7 330 206 right 1 1
enemy 3 200 173 right 1 8
)Q3L"},
  {"011", R"Q3L(quagmire3-level 1
name Jungle Gym
background 47
start 35.5 56
exit 587.5 380
floor 23,104 123,104
floor 555,380 620,380
floor 30,160 170,160
item fullhealth 610 373
ladder 65 104 160
lift 404 234 across wide 1 344 526
bar 116 376 104
sign 96 104 1 ...press action to hang...
enemy 9 101 155 right 2 0
)Q3L"},
  {"012", R"Q3L(quagmire3-level 1
name Hang On
background 50
tiles 3
start 50 300
exit 595 310
floor 20,310 250,310
floor 420,310 620,310
item ammo5 80 307
bar 224 444 264
enemy 16 584 18 right 2 10
)Q3L"},
  {"013", R"Q3L(quagmire3-level 1
name Minefield
background 51
start 60 370
exit 70 130
floor 20,370 620,370
floor 300,240 620,240
floor 20,130 250,130
floor 250,130 360,130
ladder 560 240 370
ladder 320 130 240
enemy 9 150 365 right 1 0
enemy 9 250 365 right 1 0
enemy 9 350 365 right 1 0
enemy 9 450 365 right 1 0
item ammo5 100 367
item ammo5 600 367
enemy 7 450 246 right 1 1
item fullhealth 420 233
enemy 3 420 213 left 1 10
)Q3L"},
  {"014", R"Q3L(quagmire3-level 1
name Old Guard
background 58
tiles 5
start 314 371
exit 330 133
floor 294,375 374,375
floor 216,89 416,89
floor 326,273 416,273
floor 215,190 355,190
item ammo5 260 86
item ammo5 370 270
item life 360 82
item life 370 368
ladder 341 273 375
ladder 391 89 273
ladder 225 89 190
enemy 14 294 147 left 30 5
)Q3L"},
  {"015", R"Q3L(quagmire3-level 1
name Climbing Frame
background 51
start 60 380
exit 590 110
floor 20,380 620,380
floor 120,290 520,290
floor 20,200 400,200 trap=90:seen
floor 466,110 620,110
ladder 480 290 380
ladder 140 200 290
lift 402 200 updown wide -1 110 206
enemy 12 250 258 right 3 3
item ammo5 600 377
item fullhealth 60 193
enemy 3 300 353 right 1 10
enemy 7 300 296 right 1 1
enemy 9 400 285 right 1 0
)Q3L"},
  {"016", R"Q3L(quagmire3-level 1
name Be Ready
background 50
tiles 3
start 50 360
exit 595 370
floor 20,370 620,370
wall 518 261 371 pillar
lock 297 369 2 2 1,2 wall 1
enemy 13 540 358 right 2 2
)Q3L"},
  {"017", R"Q3L(quagmire3-level 1
name Beam Me Up
background 50
start 60 360
exit 590 140
floor 20,360 200,360
floor 260,250 400,250
floor 460,140 625,140 trap=560:seen
enemy 7 330 256 right 1 1
enemy 7 545 146 right 1 1
pad 1 160 360
pad 1 300 250
pad 2 370 250
pad 2 500 140
item points 330 243
sign 95 360 1 Stand on a pad, press action
enemy 3 330 223 right 1 6
)Q3L"},
  {"018", R"Q3L(quagmire3-level 1
name Pad Maze
background 48
tiles 5
start 40 375
exit 383 101
floor 20,380 200,380
floor 440,376 620,376
floor 20,250 200,250
floor 440,250 620,250
floor 230,100 410,100
pad 1 170 382
pad 1 471 377
pad 2 590 376
pad 2 50 250
pad 3 170 250
pad 3 470 250
pad 4 590 250
pad 4 260 100
pad 5 110 250
pad 5 320 330
enemy 7 497 256 right 1 1
enemy 7 277 106 right 1 1
enemy 1 541 366 right 1 9
)Q3L"},
  {"019", R"Q3L(quagmire3-level 1
name Combination
background 50
start 60 370
exit 520 370
floor 20,370 400,370
floor 450,370 620,370
floor 20,200 620,200
wall 470 100 200 pillar
wall 425 280 370 pillar
pad 1 350 370
pad 1 100 200
lock 170 200 2 2 1,2 wall 1
ladder 580 200 370
enemy 3 200 343 left 1 8
item ammo5 300 367
enemy 7 300 206 right 1 1
enemy 1 540 360 left 1 20
)Q3L"},
  {"020", R"Q3L(quagmire3-level 1
name Switchback
background 50
start 60 380
exit 180 80
floor 20,380 620,380
floor 20,270 400,270
floor 240,160 620,160
floor 20,80 200,80
ladder 380 270 380
ladder 260 160 270
pad 1 580 160
pad 1 60 80
pad 2 110 80
pad 2 520 380
enemy 1 100 260 right 1 20
enemy 7 450 166 right 1 1
item ammo5 300 157
item life 100 73
enemy 3 200 353 right 1 10
enemy 13 420 148 right 2 2
)Q3L"},
  {"021", R"Q3L(quagmire3-level 1
name Flutter
background 58
start 60 380
exit 60 90
floor 20,380 620,380
floor 120,280 400,280
floor 240,170 620,170
floor 20,90 200,90
floor 140,170 240,170
ladder 380 280 380
ladder 260 170 280
ladder 150 90 170
enemy 7 200 286 right 1 1
enemy 7 330 176 right 1 1
enemy 7 500 176 right 1 1
item ammo5 300 377
enemy 6 480 371 right 40 1
enemy 3 300 253 left 1 10
)Q3L"},
  {"022", R"Q3L(quagmire3-level 1
name 9 3/4
background 47
start 40 340
exit 595 120
floor 560,120 630,120
floor 20,380 110,380 180,300 280,300 350,230 450,230 510,180 620,180
floor 430,300 610,300
floor 20,119 80,119
pad 1 570 300
pad 1 50 119
lift 305 119 across narrow 1 85 556
enemy 8 218 297 right 10 25
enemy 8 388 227 right 10 25
enemy 8 548 177 right 10 25
enemy 7 577 126 right 1 1
enemy 7 387 236 right 1 1
)Q3L"},
  {"023", R"Q3L(quagmire3-level 1
name Instinct
background 58
tiles 5
start 60 380
exit 580 400
floor 20,400 330,400
floor 380,400 620,400
enemy 1 371 390 right 1 30
)Q3L"},
  {"024", R"Q3L(quagmire3-level 1
name Under Prescher
background 47
start 73.5 52
exit 587.5 380
floor 555,380 620,380
floor 0,400 640,400 trap=621 trap=601 trap=11
floor 39.5,90.5 99.5,90.5 139.5,110.5 189.5,110.5 199.5,100.5 239.5,100.5 279.5,130.5 329.5,130.5 339.5,120.5 359.5,120.5 409.5,190.5 459.5,190.5 479.5,170.5 609.5,170.5
floor 40,170 90,220 200,220 250,160 350,160 410,100 480,100 520,70 610,70
floor 47.5,293.5 107.5,293.5 177.5,193.5 277.5,193.5 337.5,223.5 427.5,223.5 507.5,283.5 617.5,283.5
floor 40,360 180,360 200,330 260,330 310,280 410,280 470,220 530,220 550,200 600,200
floor 39,327.5 139,327.5 199,297.5 279,297.5 339,337.5 539,337.5 569,297.5 619,297.5
ladder 554.5 380 400
ladder 40.5 360 400
enemy 12 355.5 368 left 3 3
)Q3L"},
  {"025", R"Q3L(quagmire3-level 1
name Who Let The Dogs Out?
background 47
tiles 4
start 51 375
exit 326 32
floor 23,377 623,377
floor 237,146 417,146 trap=351 trap=281
floor 90,320 140,320
item life 250 139
item fullhealth 130 313
ladder 384 146 377
ladder 105 320 377
enemy 22 515 362 left 1 2
enemy 22 481 362 left 1 2
enemy 22 447 362 left 1 2
enemy 22 415 362 left 1 2
enemy 22 547 362 left 1 2
enemy 22 577 362 left 1 2
)Q3L"},
  {"026", R"Q3L(quagmire3-level 1
name First Flight
background 57
start 60 380
exit 590 140
floor 20,380 300,380
floor 420,140 620,140
floor 20,230 110,230
item fuel 150 375.5
item fuel 190 375.5
item points 70 223
sign 95 380 1 Your rotor! [rotor] brings it out and puts it away. Hold [up] to fly. It runs on gas.
)Q3L"},
  {"027", R"Q3L(quagmire3-level 1
name Drink Me
background 51
tiles 2
start 290 245
exit 604 459
floor 269,255 389,255
floor 570,480 640,480
floor 470,480 630,480
item life 604 473
pad 1 370 255
pad 1 -28 10
sign 326 255 1 for the eagle eyed
)Q3L"},
  {"028", R"Q3L(quagmire3-level 1
name Fuel Stop
background 57
tiles 19
start 60 390
exit 120 60
floor 20,390 180,390
floor 260,300 360,300
floor 440,210 540,210
floor 300,110 400,110
floor 40,60 160,60
item fuel 140 385.5
item fuel 320 295.5
item fuel 500 205.5
item ammo5 340 107
enemy 7 470 216 right 1 1
enemy 7 340 116 right 1 1
wall 620 40 110 pillar
enemy 17 616 33 right 1 1
)Q3L"},
  {"029", R"Q3L(quagmire3-level 1
name Crag Hopping
background 51
tiles 2
start 66 76
exit 587.5 380
floor 29,102 99,102
floor 555,380 620,380
floor 200,240 206,243 222,240
floor 50,360 62,369 78,371 84,369 90,370
floor 330,340 336,339 342,341 347,345 351,340
floor 500,60 504,65 510,67 516,67 522,65 528,62 532,57 530,60
floor 480,300 490,310 502,304 500,300
item fullhealth 503 57
item fullhealth 610 373
item fullhealth 210 235
pad 1 81 315.7
pad 1 527 61.7
)Q3L"},
  {"030", R"Q3L(quagmire3-level 1
name Red Twin
background 51
tiles 2
start 61 360
exit 600 369
floor 30,370 110,370
floor 549,369 619,369
floor 270,370 390,370
floor 307,246 627,246 trap=461:seen
floor 579,285 619,285
ladder 591 246 285
lift 456 371 across narrow -1 396 547
lift 174 372 across narrow 1 114 265
lift 268 299 updown narrow 1 239 365
sign 286 370 1 study their movement
lock 359 370 1 2 1,2 lift 3
enemy 30 592 325 left 0 0
enemy 7 327 252 right 1 1
enemy 9 321 365 right 2 0
)Q3L"},
  {"031", R"Q3L(quagmire3-level 1
name Learned to walk...
background 48
tiles 5
start 40 370
exit 584.5 85
floor 20,380 530,380
floor 551,102 616,102
item fuel 510 375.5
item fuel 470 375.5
item fuel 490 375.5
item fuel 450 375.5
enemy 7 557 108 right 1 1
enemy 7 567 108 right 1 1
enemy 7 587 108 right 1 1
enemy 7 597 108 right 1 1
enemy 7 577 108 right 1 1
enemy 7 607 108 right 1 1
enemy 5 304 176 right 2 5
)Q3L"},
  {"032", R"Q3L(quagmire3-level 1
name Sky Bridge
background 54
tiles 13
start 300 380
exit 600 100
floor 20,380 620,380
floor 20,200 200,200
floor 380,200 480,200
floor 546,100 625,100
ladder 60 200 380
bar 190 410 154
lift 482 200 updown wide -1 100 206
item ammo5 100 197
item fullhealth 440 193
enemy 3 420 353 left 1 8
sign 140 200 1 [action] under the bar to hang
enemy 27 450 180 left 0 0
enemy 18 350 148 right 1 1
)Q3L"},
  {"033", R"Q3L(quagmire3-level 1
name Open The Hanger
background 51
tiles 2
start 40 249
exit 599 242
floor 24,374 84,374
floor 570,260 630,260
floor 567,172 627,172
floor 280,78 360,78
item fuel 54 369.5
item fuel 74 369.5
wall 569 180 260 pillar
wall 620 174 264 pillar
lock 284 77 1 5 1,2,3,4,5 wall 1
enemy 5 33 124 right 2 5
enemy 7 287 84 right 1 1
enemy 7 307 84 right 1 1
enemy 7 607 266 right 1 1
enemy 5 584 33 left 2 5
)Q3L"},
  {"034", R"Q3L(quagmire3-level 1
name Rising Damp
background 54
acid 470 200 4 8
tiles 10
start 60 390
exit 590 120
floor 20,390 620,390
floor 300,300 620,300
floor 20,210 400,210
floor 240,120 620,120
ladder 560 300 390
ladder 320 210 300
ladder 260 120 210
item points 150 203
enemy 7 420 126 right 1 1
enemy 1 450 290 left 1 20
enemy 16 584 18 right 2 10
)Q3L"},
  {"035", R"Q3L(quagmire3-level 1
name The High Ground
background 50
tiles 3
start 73 77
exit 575 349
floor 43,110 113,110 543,380 613,380
enemy 30 565 336 left 0 0
)Q3L"},
  {"036", R"Q3L(quagmire3-level 1
name Lift Shaft
background 54
tiles 19
start 60 390
exit 160 110
floor 20,390 140,390
floor 500,390 620,390
floor 480,250 620,250
floor 20,250 140,250
floor 20,110 200,110
lift 142 390 across narrow 1 132 508
lift 420 250 across narrow -1 132 488
ladder 580 250 390
ladder 40 110 250
item ammo5 560 387
enemy 7 540 256 right 1 1
enemy 15 590 358 left 6 -6
enemy 3 520 223 left 1 6
)Q3L"},
  {"037", R"Q3L(quagmire3-level 1
name Spire
background 54
tiles 13
start 60 390
exit 320 70
floor 20,390 620,390
floor 260,270 380,270
floor 480,170 600,170
floor 260,70 380,70
item fuel 120 385.5
item fuel 300 265.5
item ammo5 540 167
enemy 5 40 140 right 2 4
enemy 7 530 176 right 1 1
enemy 3 330 363 left 1 10
wall 620 40 110 pillar
enemy 17 616 33 right 1 1
)Q3L"},
  {"038", R"Q3L(quagmire3-level 1
name Cannon Fodder
background 20
tiles 6
start 60 370
exit 600 250
floor 20,370 620,370
floor 440,250 620,250
ladder 460 250 370
enemy 2 560 347 left 1 60
item ammo5 200 367
enemy 27 560 230 left 0 0
enemy 11 600 218 left 1 1
enemy 7 520 256 right 1 1
)Q3L"},
  {"039", R"Q3L(quagmire3-level 1
name Mirror, Mirror
background 35
tiles 18
start 60 370
exit 600 100
floor 20,370 620,370
floor 20,210 620,210
floor 520,100 620,100
ladder 560 210 370
ladder 580 100 210
enemy 30 560 166 left 0 0
enemy 4 240 163 right 120 3
enemy 7 300 216 right 1 1
)Q3L"},
  {"040", R"Q3L(quagmire3-level 1
name Juggling
background 50
tiles 3
start 59 75
exit 58 357
floor 30,86 600,106
floor 30,150 600,160
floor 40,260 260,270
floor 260,270 590,260
floor 211,350 331,340
floor 33,388 143,388
floor 337,360 367,330
floor 468,321 508,321
floor 140,481 220,481
ladder 501 102.8 158.4
ladder 81 151.1 262.3
ladder 290 268.8 342.7
wall 444 144 201 pillar
enemy 2 539 82 left 1 50
enemy 2 545 238 left 1 50
enemy 2 453 298 left 1 50
enemy 9 211 345 right 2 0
enemy 2 25 127 right 1 50
)Q3L"},
  {"041", R"Q3L(quagmire3-level 1
name Hill Battery
background 20
tiles 7
start 60 380
exit 600 300
floor 20,380 525,380
floor 200,300 320,300
floor 500,300 625,300
ladder 212 300 380
ladder 512 300 380
enemy 2 250 277 right 1 70
enemy 2 0 357 right 1 90
item ammo5 430 377
item points 600 293
item points 215 293
enemy 27 600 280 left 0 0
enemy 7 260 306 right 1 1
)Q3L"},
  {"042", R"Q3L(quagmire3-level 1
name Tricky Jumps
background 51
tiles 2
start 40 370
exit 598.5 111
floor 20,380 50,380
floor 580,120 615,120
floor 90,370 110,370
floor 150,360 170,360
floor 210,350 230,350
floor 270,340 290,340
floor 334,330 354,330
floor 400,320 420,320
floor 460,310 480,310
floor 520,300 540,300
floor 580,290 610,290
floor 520,280 540,280
floor 460,270 480,270
floor 400,260 420,260
floor 335,252 355,252
floor 272,243 292,243
floor 210,240 230,240
floor 150,230 170,230
floor 90,220 110,220
floor 20,210 60,210
floor 90,200 110,200
floor 150,190 170,190
floor 210,180 230,180
floor 270,170 290,170
floor 330,160 350,160
floor 400,150 420,150
floor 460,140 480,140
floor 520,130 540,130
enemy 7 37 216 right 1 1
enemy 7 407 156 right 1 1
enemy 7 217 356 right 1 1
enemy 9 271 335 right 2 0
)Q3L"},
  {"043", R"Q3L(quagmire3-level 1
name You again...
background 58
tiles 5
start 76 102
exit 570 90
floor 40,106 590,106 600,106
floor 54,190 584,190
ladder 104 106 190
ladder 522 106 190
enemy 30 562 62 left 20 125
enemy 4 166.5 143 right 295 3
)Q3L"},
  {"044", R"Q3L(quagmire3-level 1
name Crossfire
background 20
tiles 14
start 300 370
exit 460 170
floor 20,370 620,370
floor 384,170 500,170
lift 320 370 updown wide -1 170 376
enemy 2 20 347 right 1 50
enemy 2 570 347 left 1 75
item ammo5 450 367
enemy 11 150 338 right 1 1
enemy 21 200 0 right 1 4
)Q3L"},
  {"045", R"Q3L(quagmire3-level 1
name Debug Warehouse
background 47
start 64 81
exit 605.5 331.2
floor 557,357.2 622,357.2
floor 45,123 125,123
floor 290,120 370,120
floor 40,250 120,250
floor 202,362 292,362
floor 538,120 618,120
floor 380,383 460,383
floor 290,250 360,250
floor 22,365 152,365
pad 1 59 248
pad 1 561 120
pad 2 226 363
pad 2 441 384.2
pad 3 40 369
pad 3 349 120
pad 4 404 383
pad 4 100 123
pad 5 268 362
pad 5 309 120
pad 6 570 357.2
pad 6 342 250
pad 7 89 365
pad 7 308 250
pad 8 138 365
pad 8 598 121
pad 9 99 250
pad 9 497 14
lift 126 183 updown narrow -1 123 249
lift 185 122 across narrow -1 125 276
enemy 14 63 322 right 5 5
enemy 7 597 126 right 1 1
enemy 7 297 126 right 1 1
enemy 7 107 256 right 1 1
enemy 7 557 363 right 1 1
)Q3L"},
  {"046", R"Q3L(quagmire3-level 1
name Spike Pit
background 19
tiles 11
start 60 380
exit 400 140
floor 20,380 620,380
floor 20,260 600,260
floor 120,140 620,140
ladder 560 260 380
ladder 140 140 260
enemy 8 150 377 right 10 25
enemy 8 230 377 right 25 25
enemy 8 310 377 right 40 25
enemy 8 390 377 right 55 25
enemy 8 470 377 right 70 25
enemy 8 220 257 right 30 25
enemy 8 320 257 right 45 25
enemy 8 420 257 right 60 25
enemy 14 600 97 left 5 5
item ammo5 600 377
item ammo5 200 137
enemy 23 250 110 right 2 5
)Q3L"},
  {"047", R"Q3L(quagmire3-level 1
name Reflection
background 35
tiles 18
start 60 370
exit 600 250
floor 20,370 620,370
floor 480,250 620,250
ladder 500 250 370
enemy 30 400 326 left 0 0
enemy 4 300 323 right 80 3
item ammo5 150 367
)Q3L"},
  {"048", R"Q3L(quagmire3-level 1
name Pest Control
background 48
tiles 5
start 52 90
exit 580 98
floor 558,98 628,98
floor 30,100 140,100 560,370 630,370 trap=321
item ammo5 110 97
ladder 604 98 370
enemy 7 567 104 right 1 1
enemy 7 587 104 right 1 1
enemy 7 577 376 right 1 1
enemy 7 127 106 right 1 1
enemy 7 187 136 right 1 1
enemy 7 227 161 right 1 1
enemy 7 387 267 right 1 1
enemy 7 447 308 right 1 1
enemy 7 517 349 right 1 1
enemy 7 607 376 right 1 1
enemy 7 577 104 right 1 1
enemy 7 597 104 right 1 1
enemy 7 587 376 right 1 1
enemy 7 597 376 right 1 1
)Q3L"},
  {"049", R"Q3L(quagmire3-level 1
name Lancer Hall
background 19
tiles 16
start 60 380
exit 600 140
floor 20,380 620,380
floor 20,260 620,260 trap=300:seen
floor 20,140 620,140
ladder 600 260 380
ladder 30 140 260
enemy 14 300 337 left 5 5
enemy 14 400 217 left 5 5
enemy 14 200 217 left 5 5
enemy 5 300 40 right 3 5
item ammo5 150 377
item ammo5 500 257
enemy 19 300 102 left 1 1
)Q3L"},
  {"050", R"Q3L(quagmire3-level 1
name Not So Fast
background 58
tiles 5
start 57 370
exit 580 80
floor 41,382 121,382
floor 540,80 610,80
floor 140,380 600,380
pad 1 100 380
pad 1 540 380
ladder 561 80 380
enemy 30 574 36 left 0 0
)Q3L"},
  {"051", R"Q3L(quagmire3-level 1
name Dodge This!
background 58
tiles 5
start 51 292
exit 590 81.5
floor 32,363 72,363
floor 570,90 610,90
floor 490,260 530,210
floor 40,80 90,80
floor 180,220 260,220
floor 410,160 460,160
floor 220,40 270,40
floor 300,320 340,270
floor 300,110 330,150
floor 570,330 610,180
floor 106,347 146,347
floor 190,380 250,380
floor 180,330 210,330
floor 280,380 340,380 380,350
floor 410,330 460,330
floor 100,40 160,60
floor 220,110 270,110
ladder 441 160 330
ladder 191 220 330
ladder 221 40 110
lift 351 157 across narrow -1 331 402
lift 406 43 across narrow 1 286 557
lift 534 148 updown narrow 1 88 214
enemy 2 557 67 left 1 56
enemy 2 35 57 right 1 74
enemy 2 215 17 right 1 4
enemy 2 175 197 right 1 65
enemy 2 416 137 left 1 11
)Q3L"},
  {"052", R"Q3L(quagmire3-level 1
name Footsteps
background 29
tiles 7
start 300 370
exit 60 230
floor 20,370 620,370
floor 20,230 260,230
ladder 220 230 370
enemy 31 590 326 left 15 10
item points 100 223
enemy 7 150 236 right 1 1
)Q3L"},
  {"053", R"Q3L(quagmire3-level 1
name Cat & Mouse
background 57
tiles 5
start 62 103
exit 570 370
floor 460,400 620,400
floor 27,123 617,123
floor 35,370 605,370
floor 36,280 606,280 trap=561:seen
floor 31,200 611,200 trap=61:seen trap=591:seen
ladder 61 280 370
ladder 571 123 200
ladder 322 200 280
enemy 31 562 326 left 0 0
)Q3L"},
  {"054", R"Q3L(quagmire3-level 1
name Mined
background 29
tiles 6
start 560 370
exit 600 130
floor 20,370 620,370
floor 20,250 620,250
floor 440,130 620,130
ladder 40 250 370
ladder 460 130 250
enemy 9 180 245 right 2 0
enemy 9 300 245 right 2 0
enemy 9 420 245 right 2 0
enemy 31 560 206 left 8 6
item ammo5 300 367
enemy 7 500 256 right 1 1
)Q3L"},
  {"055", R"Q3L(quagmire3-level 1
name Lock Step
background 23
tiles 15
start 160 370
exit 500 370
floor 20,370 620,370
floor 20,220 620,220
wall 320 220 370 pillar
lock 420 220 2 2 1,2 wall 1
ladder 40 220 370
ladder 580 220 370
enemy 30 450 176 left 0 0
enemy 4 200 173 right 100 3
item ammo5 100 367
sign 95 220 1 Your press counts first
)Q3L"},
  {"056", R"Q3L(quagmire3-level 1
name Hot Pursuit
background 57
tiles 5
start 60 380
exit 584 376
floor 555,379 615,379
floor 460,400 620,400
floor -46,380 364,380
floor 30,80 610,80
floor 580,290 600,290
ladder 131 80 380
ladder 580 80 290
lift 445 380 across narrow 1 365 556
enemy 31 -18 336 right 0 0
)Q3L"},
  {"057", R"Q3L(quagmire3-level 1
name So long sucker
background 57
tiles 5
start 67 94
exit 600 382
floor -45,109 625,109
floor 251,199 331,199
floor 170,336 250,336
floor 338,265 418,265
floor 535,382 625,382
pad 1 227 340
pad 1 364 266
pad 2 560 382
pad 2 275 199
ladder 181 109 336
ladder 304 109 199
ladder 392 109 265
enemy 31 -14 65 right 0 0
)Q3L"},
  {"058", R"Q3L(quagmire3-level 1
name Doors
background 31
start 300 370
exit 380 120
floor 20,370 620,370
floor 20,240 180,240
floor 460,240 620,240
floor 240,120 400,120
pad 1 560 370
pad 1 100 240
pad 2 150 240
pad 2 520 240
pad 3 580 240
pad 3 260 120
enemy 31 40 326 right 6 5
item ammo5 500 367
enemy 7 320 126 right 1 1
)Q3L"},
  {"059", R"Q3L(quagmire3-level 1
name Two Way Street
background 23
tiles 8
start 560 370
exit 40 130
floor 20,370 620,370
floor 20,250 620,250
floor 20,130 250,130
ladder 300 250 370
ladder 60 130 250
enemy 30 560 206 right 0 0
enemy 4 140 323 right 100 3
enemy 4 380 203 right 100 3
item ammo5 450 367
item fullhealth 200 123
enemy 21 450 0 right 1 4
)Q3L"},
  {"060", R"Q3L(quagmire3-level 1
name Firing Range
background 31
tiles 7
start 120 380
exit 36 380
floor 20,380 215,380
wall 60 -40 380 pillar targets
wall 207 336 380 rail
item ammo5 175 377
sign 95 380 1 Light all three targets
enemy 34 198 160 right 0 0
enemy 34 370 320 right 0 0
enemy 34 430 380 right 0 0
)Q3L"},
  {"061", R"Q3L(quagmire3-level 1
name Acid Test
background 31
acid 470 190 5 11
start 60 390
exit 590 120
floor 20,390 620,390
floor 300,300 620,300
floor 20,210 360,210
floor 240,120 620,120
ladder 560 300 390
ladder 320 210 300
ladder 260 120 210
enemy 31 20 346 right 12 8
item ammo5 200 387
item fullhealth 100 203
enemy 7 450 306 right 1 1
)Q3L"},
  {"062", R"Q3L(quagmire3-level 1
name Double Trouble
background 31
tiles 11
start 300 370
exit 600 120
floor 20,370 620,370
floor 20,240 620,240
floor 440,120 620,120
ladder 40 240 370
ladder 460 120 240
enemy 30 560 196 left 0 0
enemy 31 600 326 left 10 6
enemy 4 250 193 right 120 3
item ammo5 100 367
)Q3L"},
  {"063", R"Q3L(quagmire3-level 1
name Respite
background 57
tiles 5
start 220 243
exit 463 231
floor 201,241 481,241 trap=321
floor 460,400 620,400
floor 412,156 482,156
item fullhealth 256 234
item life 267 234
item ammo5 282 238
item ammo5 296 238
wall 423 160 241 pillar
lock 362 241 3 3 1,2,3 wall 1
)Q3L"},
  {"064", R"Q3L(quagmire3-level 1
name Gatekeeper
background 54
tiles 2
start 225 376
exit 418 71
floor 20,400 300,400
floor 389,101 449,101
floor 202,378 332,378
lift 343 233 updown narrow 1 93 379
enemy 32 306 334 left 1 0 q:Who goes there?|A friend|A foe
enemy 7 437 107 right 1 1
)Q3L"},
  {"065", R"Q3L(quagmire3-level 1
name The Riddler
background 34
tiles 9
start 60 370
exit 600 120
floor 20,370 620,370
floor 20,240 620,240
floor 380,120 620,120
ladder 580 240 370
ladder 400 120 240
enemy 32 300 326 left 2 0 q:Which way does the red twin move?|The same way as you|Backwards|Upside down
enemy 32 520 76 left 3 0 q:What stops the blue hunter?|Rocks|Teleporters|Zappers and mines
enemy 7 200 246 right 1 1
item ammo5 120 367
enemy 3 200 213 right 1 8
)Q3L"},
  {"066", R"Q3L(quagmire3-level 1
name Greedy Twin
background 23
tiles 9
start 60 370
exit 600 250
floor 20,370 620,370
floor 380,250 620,250
ladder 400 250 370
enemy 30 320 326 left 0 0
item poison 230 363
item points 100 363
item ammo5 150 367
enemy 8 450 367 right 10 25
)Q3L"},
  {"067", R"Q3L(quagmire3-level 1
name Haunted Lifts
background 34
tiles 12
start 60 380
exit 600 170
floor 20,380 180,380
floor 246,280 400,280
floor 466,170 620,170
lift 182 380 updown wide -1 280 386
lift 402 280 updown wide -1 170 286
enemy 32 500 126 left 1 0 q:Where does the exit take you?|The next level|Back to the start|Nowhere
enemy 3 320 253 left 1 6
item ammo5 100 377
enemy 28 560 260 left 0 0
item ammo5 330 277
sign 130 380 1 Rocks drive her off. Nothing kills her.
)Q3L"},
  {"068", R"Q3L(quagmire3-level 1
name Skeleton Key
background 42
tiles 10
start 60 380
exit 600 380
floor 20,380 620,380
floor 240,260 520,260
floor 60,150 300,150
ladder 260 260 380
ladder 280 150 260
wall 540 -40 380 pillar locked
item key 100 143
item ammo5 480 377
enemy 3 400 233 right 1 8
enemy 7 380 266 right 1 1
enemy 27 180 130 right 0 0
)Q3L"},
  {"069", R"Q3L(quagmire3-level 1
name Who Goes There?
background 42
tiles 12
start 300 370
exit 600 240
floor 20,370 620,370
floor 380,240 620,240
ladder 400 240 370
enemy 32 480 196 left 2 0 q:What beats the red twin?|A rock|A zapper|A mine
enemy 31 20 326 right 8 6
item ammo5 200 367
enemy 21 250 0 right 1 4
)Q3L"},
  {"070", R"Q3L(quagmire3-level 1
name Hall of Mirrors
background 23
tiles 18
start 320 370
exit 360 110
floor 20,370 620,370
floor 20,240 620,240
floor 260,110 380,110
ladder 40 240 370
ladder 580 240 370
ladder 300 110 240
enemy 30 100 326 right 0 0
enemy 30 520 196 left 0 0
enemy 4 180 323 right 90 3
enemy 4 400 193 right 90 3
)Q3L"},
  {"071", R"Q3L(quagmire3-level 1
name Mindi Zone
background 35
tiles 4
start 83 76
exit 571 258
floor 20,400 300,400
floor 460,400 620,400
floor 62,128 362,128
floor 510,380 504,379 600,380
enemy 10 139 0 right 3 0
enemy 10 172 0 right 4 0
enemy 10 202 1 right 5 0
enemy 10 232 2 right 6 0
enemy 10 262 1 right 7 0
enemy 10 292 1 right 8 0
enemy 10 322 1 right 9 0
)Q3L"},
  {"072", R"Q3L(quagmire3-level 1
name Hum Along
background 13
tiles 15
start 60 370
exit 600 370
floor 20,370 620,370
floor 200,250 440,250
enemy 10 300 256 right 3 0
item points 320 363
enemy 27 420 350 left 0 0
enemy 3 520 343 left 1 6
)Q3L"},
  {"073", R"Q3L(quagmire3-level 1
name Unlikely Allies
background 54
tiles 2
start 71 343
exit 575 368
floor 30,376 610,376
floor 31,285 611,285
floor 31,201 611,201
floor 31,124 611,124
floor 30,60 610,60
ladder 61 124 201
ladder 567 201 285
ladder 571 60 124
wall 107 290 376 pillar
wall 32 290 376 pillar
lock 52 290 2 3 1,2,3 wall 1
enemy 30 62 16 right 0 0
enemy 4 123 154 left 410 2
enemy 4 124 238 right 410 -4
enemy 4 122 77 right 410 1
)Q3L"},
  {"074", R"Q3L(quagmire3-level 1
name Piston Row
background 13
tiles 6
start 60 370
exit 600 370
floor 20,370 620,370
floor 100,280 540,280
enemy 10 140 286 right 2 0
enemy 10 210 286 right 3 0
enemy 10 280 286 right 4 0
enemy 10 350 286 right 2 0
enemy 10 420 286 right 3 0
enemy 10 490 286 right 4 0
item ammo5 560 367
item points 320 363
enemy 1 300 360 right 1 20
)Q3L"},
  {"075", R"Q3L(quagmire3-level 1
name Crush Hour
background 13
tiles 19
start 60 380
exit 60 150
floor 20,380 200,380
floor 266,260 620,260
floor 20,150 620,150
floor 20,60 300,60
lift 202 380 updown wide -1 260 386
ladder 580 150 260
enemy 10 330 156 right 2 0
enemy 10 400 156 right 3 0
enemy 10 470 156 right 4 0
enemy 10 120 66 right 4 0
item ammo5 560 257
enemy 11 200 118 right 1 1
enemy 7 450 266 right 1 1
)Q3L"},
  {"076", R"Q3L(quagmire3-level 1
name Foundry
background 13
tiles 14
start 600 370
exit 60 150
floor 20,370 620,370
floor 120,260 620,260
floor 20,150 400,150
ladder 140 260 370
ladder 380 150 260
enemy 10 250 266 right 3 0
enemy 10 350 266 right 4 0
enemy 10 450 266 right 5 0
enemy 2 560 237 left 1 70
enemy 10 200 156 right 2 0
item ammo5 500 367
enemy 3 300 343 right 1 10
)Q3L"},
  {"077", R"Q3L(quagmire3-level 1
name Seance
background 34
tiles 12
start 300 370
exit 600 240
floor 20,370 620,370
floor 20,240 620,240
ladder 40 240 370
enemy 32 520 196 left 1 0 q:How many wheels has Sammy?|One|Two|Four
enemy 30 300 196 right 0 0
enemy 4 150 193 right 120 3
item ammo5 500 367
enemy 28 60 120 right 0 0
)Q3L"},
  {"078", R"Q3L(quagmire3-level 1
name Snake Pit
background 66
tiles 17
start 60 320
exit 600 320
floor 20,320 200,320
floor 300,320 340,320
floor 440,320 620,320
bar 176 324 274
bar 316 464 274
enemy 18 380 268 right 1 1
item ammo5 100 317
item ammo5 320 317
enemy 18 230 268 right 1 2
enemy 3 520 293 left 1 6
enemy 6 500 311 right 30 1
)Q3L"},
  {"079", R"Q3L(quagmire3-level 1
name Knight Watch
background 66
tiles 16
start 60 370
exit 600 120
floor 20,370 620,370
floor 20,240 620,240 trap=520:seen
floor 400,120 620,120
ladder 600 240 370
ladder 420 120 240
enemy 19 300 332 left 1 1
enemy 19 200 202 right 1 1
item ammo5 150 367
item ammo5 500 237
enemy 26 470 200 right 0 0
enemy 12 520 88 left 3 3
)Q3L"},
  {"080", R"Q3L(quagmire3-level 1
name Hopscotch
background 66
tiles 17
start 60 370
exit 600 370
floor 20,370 140,370
floor 186,370 300,370
floor 346,370 460,370
floor 506,370 620,370
enemy 15 220 338 left 6 -6
enemy 15 380 338 left 6 -6
enemy 15 540 338 left 6 -6
item ammo5 100 367
item ammo5 260 367
enemy 24 0 30 right 1 0
enemy 6 260 361 right 30 3
wheel 483 290 86 3 25 narrow 90
floor 566,236 620,236
item life 595 233
)Q3L"},
  {"081", R"Q3L(quagmire3-level 1
name Bodyguard
background 42
tiles 16
start 400 370
exit 60 240
floor 20,370 620,370
floor 20,240 300,240
ladder 260 240 370
enemy 30 200 326 left 0 0
enemy 31 600 326 left 10 7
enemy 4 450 323 right 100 3
item ammo5 300 367
)Q3L"},
  {"082", R"Q3L(quagmire3-level 1
name Shadowplay
background 66
tiles 11
start 60 370
exit 220 110
floor 20,370 620,370
floor 20,240 620,240
floor 20,110 250,110
ladder 600 240 370
ladder 40 110 240
enemy 23 300 340 left 2 7
enemy 23 300 210 right 2 5
item ammo5 150 367
item ammo5 450 237
enemy 26 410 330 left 8 0
enemy 26 250 200 right 0 0
enemy 7 450 246 right 1 1
)Q3L"},
  {"083", R"Q3L(quagmire3-level 1
name Castle Keep
background 66
tiles 7
start 600 380
exit 500 80
floor 20,380 620,380
floor 100,280 620,280
floor 20,180 520,180 trap=300:seen
floor 100,80 620,80
ladder 120 280 380
ladder 500 180 280
ladder 120 80 180
enemy 19 400 342 left 1 1
enemy 14 560 237 left 5 5
enemy 19 300 142 right 1 1
enemy 14 580 37 left 5 5
item ammo5 300 377
item ammo5 300 177
enemy 7 300 186 right 1 1
wall 450 -40 80 pillar locked
item key 605 273
)Q3L"},
  {"084", R"Q3L(quagmire3-level 1
name Icicle Alley
background 41
tiles 8
start 60 370
exit 600 370
floor 20,370 620,370
enemy 21 140 0 right 1 3
enemy 21 220 0 right 1 4
enemy 21 300 0 right 1 5
enemy 21 380 0 right 1 3
enemy 21 460 0 right 1 4
enemy 21 540 0 right 1 5
enemy 28 590 130 left 0 0
item ammo3 300 367
enemy 1 350 360 left 1 20
)Q3L"},
  {"085", R"Q3L(quagmire3-level 1
name Copycat Code
background 42
tiles 15
start 300 370
exit 580 370
floor 20,370 620,370
floor 20,240 620,240
wall 500 240 370 pillar
ladder 40 240 370
lock 240 240 3 3 1,2,3 wall 1
enemy 30 400 196 left 0 0
enemy 4 100 193 right 100 3
item ammo5 200 367
enemy 21 350 0 right 1 4
)Q3L"},
  {"086", R"Q3L(quagmire3-level 1
name Turret Run
background 41
tiles 19
start 60 370
exit 60 240
floor 20,370 620,370
floor 20,240 500,240
wall 300 250 330 pillar
wall 560 120 230 pillar
ladder 480 240 370
enemy 20 280 280 left 5 0
enemy 20 540 160 left 5 0
item ammo5 150 367
item ammo5 400 367
enemy 26 240 200 right 0 0
enemy 26 140 200 right 6 0
enemy 7 200 246 right 1 1
)Q3L"},
  {"087", R"Q3L(quagmire3-level 1
name Bombs Away
background 41
tiles 6
start 60 370
exit 480 250
floor 20,370 620,370
floor 140,250 500,250
ladder 160 250 370
enemy 24 0 30 right 1 0
enemy 8 300 367 right 20 25
enemy 8 420 367 right 40 25
item ammo5 600 367
enemy 7 400 256 right 1 1
enemy 21 560 0 right 1 4
wall 450 -40 250 pillar targets
enemy 34 140 100 right 0 0
enemy 34 410 80 right 0 0
)Q3L"},
  {"088", R"Q3L(quagmire3-level 1
name Gas Leak
background 41
tiles 10
start 60 390
exit 600 110
floor 20,390 620,390
floor 20,290 360,290
floor 240,200 560,200
floor 440,110 620,110
ladder 340 290 390
ladder 260 200 290
ladder 460 110 200
wall 620 40 110 pillar
enemy 17 616 33 right 1 1
enemy 7 300 206 right 1 1
enemy 1 400 190 right 1 20
item fuel 150 385.5
item ammo5 200 387
item points 100 283
)Q3L"},
  {"089", R"Q3L(quagmire3-level 1
name Friendly Fire
background 42
tiles 11
start 60 240
exit 60 370
floor 20,370 620,370
floor 20,240 620,240
ladder 600 240 370
enemy 30 300 326 left 0 0
enemy 31 600 196 left 8 6
enemy 9 450 365 right 2 0
item ammo5 150 237
)Q3L"},
  {"090", R"Q3L(quagmire3-level 1
name Launch Pad
background 41
tiles 15
start 60 370
exit 450 250
floor 20,370 620,370
floor 300,250 620,250
floor 180,205 250,205
floor 70,160 140,160
ladder 320 250 370
enemy 11 560 338 left 3 3
enemy 11 580 218 left 2 2
item ammo5 150 367
item ammo5 250 367
item fullhealth 500 363
item scroll 340 243.5
sign 380 250 1 Ninja scroll: 30 seconds. Throw to strike!
item points 215 198
item life 105 153
enemy 26 470 330 left 4 0
enemy 26 530 330 left 10 0
enemy 26 582 330 left 16 0
enemy 7 400 256 right 1 1
)Q3L"},
  {"091", R"Q3L(quagmire3-level 1
name Everything Must Go
background 25
tiles 16
start 60 380
exit 40 70
floor 20,380 620,380
floor 20,270 500,270
floor 120,160 620,160 trap=570
floor 20,70 200,70
ladder 480 270 380
ladder 140 160 270
ladder 170 70 160
enemy 22 300 365 left 1 2
enemy 9 250 265 right 2 0
enemy 7 350 166 right 1 1
enemy 2 560 137 left 1 80
enemy 10 300 166 right 3 0
item ammo5 150 377
item ammo5 400 267
item fullhealth 600 153
enemy 23 350 240 left 2 5
)Q3L"},
  {"092", R"Q3L(quagmire3-level 1
name Merry-Go-Round
background 27
tiles 6
start 60 300
exit 590 225
floor 20,300 205,300
floor 440,225 620,225
wheel 325 260 90 4 30 wide 0
item points 500 220
)Q3L"},
  {"093", R"Q3L(quagmire3-level 1
name Hall of Fame
background 25
tiles 9
start 300 370
exit 360 120
floor 20,370 620,370
floor 20,240 620,240
floor 260,120 380,120
ladder 40 240 370
ladder 580 240 370
ladder 280 120 240
enemy 30 500 196 left 0 0
enemy 2 20 347 right 1 70
enemy 2 570 347 left 1 95
enemy 4 150 193 right 120 3
item ammo5 300 367
)Q3L"},
  {"094", R"Q3L(quagmire3-level 1
name Golden Fist
background 25
tiles 9
start 60 380
exit 600 380
floor 20,380 620,380
wall 560 -40 380 pillar targets
item ammo5 140 377
enemy 33 420 340 left 0 0
)Q3L"},
  {"095", R"Q3L(quagmire3-level 1
name Mansion
background 57
tiles 5
start 49 366
exit 581 358
floor 20,400 300,400
floor 11,365 631,365 trap=601
floor 88,310 108,310
floor 102,279 542,279
floor 101,197 541,197 trap=401:seen
floor 78,110 558,110 trap=481:seen
floor 78,110 158,50 478,50 558,110
floor 533,300 553,300
item invincible 627 358.5
item fuel 376 192.5
ladder 152 279 365
ladder 284 197 279
ladder 325 110 365
ladder 481 279 365
wall 310 281 367 pillar
wall 94 112 312 pillar
wall 309 119 279 pillar
wall 354 120 365 pillar
wall 539 112 300 pillar
sign 538 365 1 dont be greedy
lock 145 200 1 5 1,2,3,4,5 wall 1
enemy 3 110 252 right 1 52
enemy 9 233 274 right 2 0
enemy 1 106 187 right 1 23
enemy 14 162 7 right 5 5
enemy 8 476 194 right 10 25
enemy 8 398 276 right 10 25
enemy 14 547 64 right 5 5
enemy 8 477 362 right 10 25
enemy 5 627 67 left 2 5
enemy 4 180 318 right 110 0
enemy 4 -11 3 left 650 2
)Q3L"},
  {"096", R"Q3L(quagmire3-level 1
name Overflow
background 27
acid 470 80 3 13
tiles 10
start 60 390
exit 60 60
floor 20,390 180,390
floor 246,300 400,300
floor 466,210 620,210
floor 200,120 520,120
floor 20,60 240,60
lift 182 390 updown wide -1 300 396
lift 402 300 updown wide -1 210 306
ladder 480 120 210
ladder 220 60 120
item ammo5 300 297
item fullhealth 550 203
enemy 27 580 190 left 0 0
enemy 7 300 126 right 1 1
enemy 1 350 290 left 1 20
)Q3L"},
  {"097", R"Q3L(quagmire3-level 1
name Last Light
background 27
tiles 18
start 60 370
exit 600 130
floor 20,370 620,370
floor 20,250 620,250
floor 20,130 620,130
ladder 600 250 370
ladder 20 130 250
enemy 4 250 323 right 150 3
enemy 4 300 203 right 150 3
enemy 31 300 86 left 8 6
enemy 32 480 86 left 3 0 q:How do you leave a level?|Fall off the edge|Lose all your lives|Through the exit
item ammo5 150 367
item ammo5 450 247
enemy 28 600 300 left 0 0
)Q3L"},
  {"098", R"Q3L(quagmire3-level 1
name The Long Way Up
background 27
tiles 13
start 60 390
exit 120 50
floor 20,390 620,390
floor 400,300 620,300
floor 20,210 300,210
floor 440,120 620,120
floor 20,50 160,50
floor 280,120 380,120
floor 330,255 380,255
ladder 420 300 390
pad 1 580 300
pad 1 60 210
ladder 280 120 210
enemy 7 500 126 right 1 1
enemy 1 200 200 right 1 20
item fuel 350 115.5
item fuel 600 115.5
item ammo5 200 387
item scroll 450 293.5
item points 355 248
enemy 26 510 350 left 0 0
enemy 26 582 350 left 8 0
enemy 26 220 170 left 0 0
wall 620 40 110 pillar
enemy 17 616 33 right 1 1
enemy 6 300 381 right 50 3
)Q3L"},
  {"099", R"Q3L(quagmire3-level 1
name The Twins' Last Stand
background 27
tiles 9
start 60 376
exit 430 140
floor 30,376 610,376
floor 30,260 610,260
floor 180,140 460,140
ladder 580 260 376
ladder 200 140 260
enemy 30 560 332 left 0 0
enemy 4 250 329 right 140 3
enemy 31 40 216 right 6 6
enemy 4 300 213 right 200 3
enemy 9 520 255 right 1 0
enemy 32 330 96 left 2 0 q:What beats the red twin?|A rock|A zapper|A mine
item ammo5 450 373
)Q3L"},
  {"100", R"Q3L(quagmire3-level 1
name The Collapse
background 27
acid 470 100 3 13
tiles 14
start 100 390
exit 605 70
floor 20,390 620,390
floor 300,310 620,310
floor 20,230 360,230
floor 20,150 250,150
floor 285,150 400,150
floor 435,150 520,150
floor 586,70 625,70
ladder 560 310 390
ladder 320 230 310
ladder 40 150 230
lift 522 150 updown wide -1 70 156
enemy 31 20 346 right 10 8
item ammo5 600 307
item points 340 143
enemy 21 200 0 right 1 4
enemy 21 470 0 right 1 5
enemy 7 200 236 right 1 1
)Q3L"},
  {"101", R"Q3L(quagmire3-level 1
name Sammy Awakes
background 31
tiles 4
acid 470 66 4 13
start 40 390
exit 45 60
floor 20,390 70,390
floor 124,390 140,390
floor 198,390 214,390
floor 270,390 286,390
floor 344,390 360,390
floor 414,390 430,390
floor 488,390 620,390
floor 560,300 620,300
floor 396,300 426,300
floor 20,300 250,300
floor 70,210 300,210
floor 330,120 560,120
floor 20,60 80,60
ladder 592 300 390
bar 412 548 254
item fuel 411 295.5
bar 232 388 254
)Q3L"},
};
static const int kCampaignCount = 101;
