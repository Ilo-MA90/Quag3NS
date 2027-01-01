// Quagmire 3: the game's own levels, inside the program (the Switch plays them in order), and the training levels (900 up).
// Made from the campaign folder by tools/make_campaign.py; each is a level file, as the editor saves it.
struct CampaignLevel { const char* name; const char* text; };
static const CampaignLevel kCampaign[] = {
  {"001", R"Q3L(quagmire3-level 1
name Debut
background 48
tiles 5
start 52 60
exit 581 265
floor 22,262 132,262
floor 316,264 606,264
lift 209 263 across narrow 1 149 300
enemy 8 395 261 right 10 25
enemy 8 493 261 right 10 25
)Q3L"},
  {"002", R"Q3L(quagmire3-level 1
name Merry-go-round
background 48
tiles 5
start 65 108
exit 580 117
floor 34,243 184,243
floor 471,243 601,243
item life 534 236
wheel 331 246 80 4 20 narrow 0
)Q3L"},
  {"003", R"Q3L(quagmire3-level 1
name Meanies
background 48
tiles 5
start 60 360
exit 576 362
floor 40,360 150,360
floor 195,360 463,360
floor 510,359 600,359
item ammo5 130 357
enemy 3 429 333 left 3 32
enemy 7 400 366 right 1 1
)Q3L"},
  {"004", R"Q3L(quagmire3-level 1
name Once Bitten
background 48
tiles 5
start 60 370
exit 590 150
floor 20,370 240,370
floor 180,260 470,260
floor 350,150 620,150 trap=510:seen trap=391:seen
item life 370 143
ladder 200 260 370
ladder 440 150 260
enemy 1 252 250 right 1 27
enemy 7 425 156 right 1 1
enemy 7 184 266 right 1 1
)Q3L"},
  {"005", R"Q3L(quagmire3-level 1
name Firearms Training
background 48
tiles 5
start 299 307
exit 137 277
floor 112,319 312,319
item ammo10 233 312
item scope 268 312
wall 213 285 319 pillar targets
enemy 34 454 322 right 0 0
enemy 34 453 261 right 0 0
enemy 34 415 291 right 0 0
enemy 34 83 285 right 0 0
)Q3L"},
  {"006", R"Q3L(quagmire3-level 1
name Lock & Key
background 47
start 55 279
exit 569 378
floor 26.7,225.3 176.7,225.3
floor 347,100 557,100
floor 20,330 300,330
floor 330,380 630,380
floor 415,244 635,244
item key 526 93.5
item ammo5 106.7 222.3
item fullhealth 350 373
ladder 131 225.3 330
lift 591 163.3 updown narrow 1 103 229
lift 377 308 updown narrow 1 248 374
wall 604 250 380 pillar
wall 524 250 380 pillar locked
wheel 265.3 163.3 80 4 30 narrow 0
enemy 1 466 370 left 1 19
enemy 3 361 73 right 1 23
enemy 7 53.7 231.3 right 1 1
enemy 8 228 327 right 10 25
)Q3L"},
  {"007", R"Q3L(quagmire3-level 1
name Motion Sickness
background 47
tiles 1
start 58 219
exit 595 140
floor 21,243 121,243
floor 562,140 621,140
item points 107 236
wheel 235 246 80 4 30 narrow 0
wheel 425 159 80 4 30 narrow 0
enemy 7 591 146 right 1 1
)Q3L"},
  {"008", R"Q3L(quagmire3-level 1
name Under Fire
background 47
tiles 1
start 47 221
exit 576 295
floor 15,227 295,227
floor 285,332 605,332 trap=291
floor 490,80 590,80
item fullhealth 70 220
wall 15 127 227 pillar
enemy 2 515 57 left 1 50
enemy 8 238 224 right 10 25
)Q3L"},
  {"009", R"Q3L(quagmire3-level 1
name Rock and Roll
background 47
start 60 360
exit 60 140
floor 20,360 620,360
floor 30,250 520,250
floor 20,140 240,140
floor 530,90 590,90
item ammo5 420 357
ladder 480 250 360
ladder 150 140 250
enemy 3 250 333 left 1 16
enemy 3 300 223 right 1 14
enemy 1 180 130 right 1 7
enemy 2 530 67 left 1 50
enemy 2 45 227 right 1 50
)Q3L"},
  {"010", R"Q3L(quagmire3-level 1
name Step Lively
background 47
tiles 1
start 60 370
exit 190 200
floor 20,370 90,370
floor 125,370 270,370
floor 310,370 420,370
floor 560,370 625,370
floor 148,200 398,200 trap=280:seen
item life 614 363
item points 595 363
item ammo5 577 367
ladder 370 200 370
lift 424 370 across narrow 1 412 568
enemy 22 230 355 left 1 2
enemy 7 328 206 right 1 1
enemy 3 198 173 right 1 8
)Q3L"},
  {"011", R"Q3L(quagmire3-level 1
name Jungle Gym
background 50
tiles 3
start 50 300
exit 595 310
floor 20,310 230,310
floor 550,310 620,310
bar 148 558 255
sign 99 310 1 Press [action] to hang from a bar
enemy 7 557 316 right 1 1
enemy 7 577 316 right 1 1
)Q3L"},
  {"012", R"Q3L(quagmire3-level 1
name Perfect Timing
background 50
tiles 3
start 35.5 56
exit 576.5 235
floor 23,104 123,104
floor 543,236 608,236
floor 30,162 150,162
item fullhealth 598 229
ladder 65 104 162
lift 407 235 across wide 1 347 529
bar 116 376 104
)Q3L"},
  {"013", R"Q3L(quagmire3-level 1
name Minefield
background 50
tiles 3
start 58 250
exit 581 226
floor 22,259 622,259
item scope 76 252
item ammo5 94 256
enemy 9 152 254 right 1 0
enemy 9 261 254 right 1 0
enemy 9 366 254 right 1 0
enemy 9 469 254 right 1 0
enemy 7 529 265 right 1 1
)Q3L"},
  {"014", R"Q3L(quagmire3-level 1
name Old Guard
background 50
tiles 3
start 314 371
exit 330 133
floor 294,375 374,375
floor 216,89 416,89
floor 326,273 416,273
floor 215,190 355,190
item life 370 368
ladder 341 273 375
ladder 391 89 273
ladder 225 89 190
enemy 14 287 147 right 10 5
)Q3L"},
  {"015", R"Q3L(quagmire3-level 1
name New Guard
background 50
tiles 3
start 60 380
exit 590 110
floor 20,380 620,380
floor 120,290 520,290
floor 20,200 400,200 trap=90:seen
floor 486,110 620,110
item ammo5 600 377
item fullhealth 58 193
ladder 480 290 380
ladder 140 200 290
lift 414 200 updown wide -1 110 206
enemy 9 400 285 right 1 0
enemy 26 558 340 left 0 0
enemy 26 200 250 right 0 0
enemy 26 540 70 left 0 0
enemy 26 360 160 left 0 0
)Q3L"},
  {"016", R"Q3L(quagmire3-level 1
name Postman's Run
background 43
tiles 4
start 40 320
exit 572 329
floor 20,350 600,350
floor 69,231 129,231
item fullhealth 590 343
enemy 22 481 335 right 1 2
enemy 10 91 237 right 3 0
enemy 4 248.7 303 right 105 1
enemy 22 448 335 right 1 2
)Q3L"},
  {"017", R"Q3L(quagmire3-level 1
name Beam Me Up
background 43
tiles 4
start 60 360
exit 590 140
floor 20,360 200,360
floor 460,140 625,140 trap=541:seen
pad 1 160 360
pad 1 506 136
enemy 7 471 146 right 1 1
enemy 7 545 146 right 1 1
enemy 8 98 357 right 10 25
enemy 7 167 366 right 1 1
enemy 7 37 366 right 1 1
enemy 7 597 146 right 1 1
)Q3L"},
  {"018", R"Q3L(quagmire3-level 1
name Portal Maze
background 43
tiles 4
start 40 375
exit 383 101
floor 20,380 200,380
floor 440,376 620,376
floor 235,233 415,233
floor 230,100 410,100 trap=311
pad 1 170 382
pad 1 471 377
pad 2 590 376
pad 2 263 192
pad 3 385 203
pad 3 263 86
pad 5 324 217
pad 5 325 344
enemy 7 362 239 right 1 1
enemy 7 277 106 right 1 1
enemy 1 487 366 right 1 16
)Q3L"},
  {"019", R"Q3L(quagmire3-level 1
name Combination Lock
background 43
tiles 4
start 60 370
exit 520 370
floor 20,370 400,370
floor 450,370 620,370
floor 20,200 620,200
item ammo5 300 367
pad 1 350 370
pad 1 100 200
ladder 580 200 370
wall 470 100 200 pillar
wall 425 280 370 pillar
lock 170 200 2 2 1,2 wall 1
enemy 3 200 343 left 1 8
enemy 7 300 206 right 1 1
enemy 1 540 360 left 1 13
)Q3L"},
  {"020", R"Q3L(quagmire3-level 1
name Breach
background 43
tiles 4
start 60 380
exit 180 80
floor 20,380 620,380
floor 20,270 400,270
floor 240,160 620,160
floor 20,80 200,80
item ammo5 300 157
item sniper 91 373.5
item ammo10 120 373.5
pad 1 580 160
pad 1 60 80
pad 2 121 80
pad 2 520 380
ladder 380 270 380
ladder 260 160 270
enemy 1 100 260 right 1 20
enemy 7 450 166 right 1 1
enemy 3 200 353 right 1 10
enemy 13 350 148 right 2 2
enemy 13 479 148 right 2 2
)Q3L"},
  {"021", R"Q3L(quagmire3-level 1
name Walkers
background 58
start 60 380
exit 60 90
floor 20,380 620,380
floor 120,280 400,280
floor 239,170 619,170 trap=551 trap=451:seen
floor 20,90 200,90
floor 140,170 200,170
item scope 88 373
item ammo5 300 377
item life 600 163
ladder 380 280 380
ladder 260 170 280
ladder 150 90 170
enemy 7 200 286 right 1 1
enemy 7 480 176 right 1 1
enemy 7 499 176 right 1 1
enemy 6 480 371 right 40 1
enemy 27 170 360 right 0 0
enemy 27 100 70 right 0 0
enemy 27 570 360 right 0 0
enemy 7 57 96 right 1 1
enemy 7 77 96 right 1 1
enemy 27 210 260 right 0 0
)Q3L"},
  {"022", R"Q3L(quagmire3-level 1
name The High Ground
background 58
start 73 77
exit 575 349
floor 43,110 113,110 543,380 613,380
enemy 30 565 336 left 0 0
)Q3L"},
  {"023", R"Q3L(quagmire3-level 1
name 9 3/4
background 58
start 40 340
exit 595 120
floor 560,120 630,120
floor 20,380 110,380 180,300 280,300 350,230 450,230 510,180 620,180
floor 430,300 610,300
floor 387,118 447,118
pad 1 570 300
pad 1 417 113
lift 485 121 across narrow 1 455 546
sign 596 180 1 jump clip through angled floors
enemy 8 218 297 right 10 25
enemy 8 388 227 right 10 25
enemy 8 548 177 right 10 25
enemy 7 577 126 right 1 1
enemy 7 387 236 right 1 1
)Q3L"},
  {"024", R"Q3L(quagmire3-level 1
name Under Prescher
background 58
start 73.5 52
exit 587.5 380
floor 555,380 620,380
floor 0,400 640,400 trap=621 trap=601 trap=11
floor 39.5,90.5 99.5,90.5 139.5,110.5 189.5,110.5 199.5,100.5 239.5,100.5 279.5,130.5 329.5,130.5 339.5,120.5 359.5,120.5 409.5,190.5 459.5,190.5 479.5,170.5 509.5,170.5
floor 40,170 90,220 200,220 250,160 350,160 410,100 480,100 520,70 620,70
floor 47.5,293.5 107.5,293.5 177.5,193.5 277.5,193.5 337.5,223.5 427.5,223.5 507.5,283.5 537.5,283.5
floor 40,360 180,360 200,330 260,330 310,280 410,280 470,220 530,220 550,200 600,200
floor 109,327.5 139,327.5 199,297.5 279,297.5 339,337.5 539,337.5 569,297.5 629,297.5
ladder 554.5 380 400
ladder 40.5 360 400
enemy 12 355.5 368 left 3 3
)Q3L"},
  {"025", R"Q3L(quagmire3-level 1
name Who Let The Dogs Out?
background 58
start 51 375
exit 326 32
floor 23,377 623,377
floor 237,146 417,146 trap=351 trap=281
floor 90,320 140,320
item life 250 139
item invincible 615 370.5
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
tiles 9
start 60 380
exit 590 140
floor 20,380 300,380
floor 420,140 620,140
floor 20,230 110,230
item fuel 150 375.5
item fuel 190 375.5
item points 70 223
sign 95 380 1 Your rotor! [rotor] brings it out and puts it away. Hold [up] to fly. It runs on gas.
enemy 1 446 130 right 1 21
)Q3L"},
  {"027", R"Q3L(quagmire3-level 1
name Stepping Stones
background 57
tiles 9
start 60 200
exit 590 230
floor 20,200 180,200
floor 230,210 330,210
floor 380,220 470,220 trap=411
floor 520,230 620,230
floor 20,300 620,300
item ammo5 156.7 197
ladder 40 200 300
enemy 7 280 216 right 1 1
enemy 3 105 273 right 1 63
enemy 26 575.3 260 left 0 0
enemy 27 190 280 right 0 0
)Q3L"},
  {"028", R"Q3L(quagmire3-level 1
name Heavenly Bodies
background 57
tiles 9
start 60 390
exit 109 61
floor 20,390 180,390
floor 286,243 386,243
floor 486,139 586,139
floor 40,140 160,140
floor 43,44 163,44
item scope 88 383
item fuel 140 385.5
item ammo5 526 136
item key 560 132.5
item fuel 330 238.5
wall 60 50 140 pillar
wall 140 50 140 pillar locked
enemy 7 526 145 right 1 1
enemy 28 318 100 right 0 0
)Q3L"},
  {"029", R"Q3L(quagmire3-level 1
name Crag Hopping
background 57
tiles 9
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
item fullhealth 90 95
pad 1 81 315.7
pad 1 527 61.7
)Q3L"},
  {"030", R"Q3L(quagmire3-level 1
name Red Twin
background 57
tiles 9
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
sign 91 374 1 study their movement
lock 359 370 1 2 1,2 lift 3
enemy 30 592 325 left 0 0
enemy 7 327 252 right 1 1
enemy 9 321 365 right 2 0
)Q3L"},
  {"031", R"Q3L(quagmire3-level 1
name Learned to walk...
background 54
tiles 13
start 40 370
exit 584.5 85
floor 20,380 530,380
floor 550,129 615,129
floor 550,40 620,40
item scope 68 373
item fuel 510 375.5
item fuel 470 375.5
item fuel 490 375.5
item fuel 450 375.5
wall 606 40 129 pillar
wall 556 40 129 pillar targets
enemy 7 556 135 right 1 1
enemy 7 566 135 right 1 1
enemy 7 586 135 right 1 1
enemy 7 596 135 right 1 1
enemy 7 576 135 right 1 1
enemy 7 606 135 right 1 1
enemy 5 304 176 right 2 5
enemy 34 53 50 right 0 0
enemy 34 553 214 right 0 0
enemy 34 193 130 right 0 0
enemy 34 163 320 right 0 0
enemy 34 453 49 right 0 0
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
item ammo5 100 197
item fullhealth 440 193
ladder 60 200 380
lift 482 200 updown wide -1 100 206
bar 190 410 154
sign 140 200 1 [action] under the bar to hang
enemy 3 420 353 left 1 8
enemy 27 450 180 left 0 0
enemy 26 160 160 left 0 0
)Q3L"},
  {"033", R"Q3L(quagmire3-level 1
name Open The Hanger
background 54
tiles 13
start 40 249
exit 596.3 106
floor 24,374 84,374
floor 567.3,111.3 627.3,111.3
floor 566.3,25.3 626.3,25.3
floor 279.3,253.3 359.3,253.3
item fuel 54 369.5
item fuel 74 369.5
wall 571 30.7 110.7 pillar
wall 616.7 22.7 112.7 pillar
lock 308.3 255 1 2 1,2 wall 1
enemy 5 28.3 215.3 right 2 5
enemy 7 286.3 259.3 right 1 1
enemy 7 306.3 259.3 right 1 1
enemy 7 604.3 117.3 right 1 1
)Q3L"},
  {"034", R"Q3L(quagmire3-level 1
name Rising Damp
background 54
tiles 13
acid 470 200 4 11
start 57 380
exit 590 120
floor 21,380 621,380
floor 300,300 620,300 trap=441:seen
floor 30,210 400,210
floor 240,120 620,120
item points 40 203
ladder 560 300 380
ladder 320 210 300
ladder 260 120 210
enemy 7 420 126 right 1 1
enemy 28 88 53 right 0 0
enemy 7 177 216 right 1 1
enemy 26 480 80 left 0 0
)Q3L"},
  {"035", R"Q3L(quagmire3-level 1
name Focus
background 54
tiles 13
start 60 390
exit 160 110
floor 20,390 140,390
floor 500,390 620,390
floor 480,250 620,250
floor 20,250 140,250
floor 20,110 200,110
item ammo5 560 387
ladder 580 250 390
ladder 40 110 250
lift 149 390 across narrow 3 149 485
lift 420 250 across narrow -3 152 468
enemy 7 540 256 right 1 1
enemy 15 126 78 left 6 -6
enemy 3 520 223 left 1 6
)Q3L"},
  {"036", R"Q3L(quagmire3-level 1
name Combat Training
background 51
tiles 2
start 60 305
exit 569 55.3
floor 20,301 620,301
floor 544.7,92 614.7,92
item scroll 95 294.5
ladder 594 92 301
wall 566 100 301 pillar enemies
enemy 33 524 261 left 0 0
)Q3L"},
  {"037", R"Q3L(quagmire3-level 1
name Cannon Fodder
background 51
tiles 2
start 60 370
exit 584 250
floor 20,370 620,370
floor 380,250 620,250
item ammo5 200 367
ladder 442 250 370
enemy 2 560 347 left 1 60
enemy 27 496 230 left 0 0
enemy 11 399 218 left 1 1
enemy 7 485 256 right 1 1
)Q3L"},
  {"038", R"Q3L(quagmire3-level 1
name Mobility Plus
background 51
tiles 2
start 60 370
exit 608 100
floor 20,370 110,370
floor 155,327 235,327
floor 570.3,215 630.3,215
floor 437,259 517,259
floor 286,287 366,287
item scroll 90 363.5
wall 573 120 215 rail enemies
enemy 26 208 287 left 0 0
enemy 26 339 247 left 0 0
enemy 26 490 219 left 0 0
)Q3L"},
  {"039", R"Q3L(quagmire3-level 1
name Juggling
background 51
tiles 2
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
  {"040", R"Q3L(quagmire3-level 1
name Cornered
background 51
tiles 2
acid 470 120 2 20
start 38 380
exit 600 300
floor 20,380 625,380
floor 65,296 185,296
floor 500,300 625,300
floor 65,240 135,240
floor 66,190 136,190
floor 66,140 136,140
item invincible 127 133.5
ladder 157 296 380
ladder 512 300 380
ladder 67 240 296
ladder 114 190 240
ladder 69 140 190
enemy 7 125 302 right 1 1
enemy 2 565 357 left 1 50
enemy 2 505 277 left 1 40
enemy 2 421 357 left 1 30
enemy 2 351 357 left 1 20
enemy 2 276 357 left 1 -10
enemy 2 205 357 left 1 -20
)Q3L"},
  {"041", R"Q3L(quagmire3-level 1
name Haunted Circus
background 23
tiles 13
start 40 266
exit 598.5 111
floor 22,297 52,297
floor 580,120 615,120
lift 475 122 across narrow 2 425 556
wheel 179 301 80 4 20 narrow 0
wheel 309 153 80 4 40 narrow 0
enemy 28 528 22 right 0 0
)Q3L"},
  {"042", R"Q3L(quagmire3-level 1
name You again...
background 23
tiles 13
start 76 102
exit 570 90
floor 40,106 590,106 600,106
floor 54,190 584,190
ladder 104 106 190
ladder 522 106 190
enemy 30 562 62 left 20 125
enemy 4 171.2 143 right 295 1
)Q3L"},
  {"043", R"Q3L(quagmire3-level 1
name Crossfire
background 23
tiles 13
start 300 370
exit 460 170
floor 20,370 620,370
floor 384,170 500,170
item ammo5 450 367
lift 320 370 updown wide -1 170 376
enemy 2 20 347 right 1 50
enemy 2 570 347 left 1 75
enemy 11 150 338 right 1 1
)Q3L"},
  {"044", R"Q3L(quagmire3-level 1
name Debug Warehouse
background 23
tiles 13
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
  {"045", R"Q3L(quagmire3-level 1
name Pest Control
background 23
tiles 13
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
  {"046", R"Q3L(quagmire3-level 1
name Tricky Jumps
background 41
tiles 11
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
)Q3L"},
  {"047", R"Q3L(quagmire3-level 1
name 47
background 41
tiles 11
start 116.3 266.3
exit 60 202
floor 26,263 146,263
floor 330,370 590,370
floor 502,157.3 552,157.3
item sniper 134.7 256.8
item ammo5 100 260
wall 84.6 126.7 269.7 pillar enemies
enemy 5 65.3 81 right 2 5
enemy 7 509 163.3 right 1 1
enemy 7 539 163.3 right 1 1
enemy 1 501.7 147 right 1 5
enemy 26 560 330 left 0 0
)Q3L"},
  {"048", R"Q3L(quagmire3-level 1
name Snakes & Ladders
background 41
tiles 11
start 56 353
exit 574.7 135.3
floor 20,380 620,380
floor 20,260 110,260
floor 32.7,133.3 112.7,133.3 trap=221 trap=311 trap=381
floor 556,136.7 596,136.7
floor 530,260 610,260
floor 206.7,260 276.7,260
floor 370,260 440,260
item deadly 600 253
ladder 560 260 380
ladder 38 133.3 260
bar 85.3 545.3 79.3
bar 89.3 559.3 200.7
enemy 8 150 377 right 10 25
enemy 8 230 377 right 25 25
enemy 8 310 377 right 40 25
enemy 8 390 377 right 55 25
enemy 8 470 377 right 70 25
enemy 4 95.4 86 left 430 2
enemy 18 330 374 right 1 1
enemy 18 470 374 right 1 1
)Q3L"},
  {"049", R"Q3L(quagmire3-level 1
name Lancer Hall
background 41
tiles 11
start 60 380
exit 600 140
floor 20,380 620,380
floor 20,260 620,260 trap=300:seen
floor 20,140 620,140
item ammo5 150 377
item ammo5 500 257
ladder 600 260 380
ladder 30 140 260
enemy 14 300 337 left 5 5
enemy 14 400 217 left 5 5
enemy 14 200 217 left 5 5
enemy 5 300 40 right 3 5
enemy 19 300 102 left 1 1
)Q3L"},
  {"050", R"Q3L(quagmire3-level 1
name Traverse
background 41
tiles 11
start 54 115
exit 576 269
floor 27,115 77,115
floor 398,369 598,369 trap=421:seen
bar 90 320 62
bar 254 464 318
enemy 4 149 67 left 80 2
enemy 18 260 49 right 1 1
enemy 7 497 375 right 1 1
enemy 5 604 193 left 2 5
enemy 18 290 304 right 1 1
)Q3L"},
  {"051", R"Q3L(quagmire3-level 1
name To Shelter!
background 29
tiles 7
start 51 363
exit 597 359
floor 20,364 620,364
item key 312 357.5
wall 556 280 364 rail locked
wall 566 280 364 rail targets
wall 546 280 364 rail enemies
enemy 24 0 30 right 1 0
enemy 24 440 146 right 1 0
enemy 24 200 237 right 1 0
enemy 24 110 148 right 1 0
enemy 24 540 73 right 1 0
enemy 24 520 233 right 1 0
enemy 24 300 146 left 1 0
enemy 24 340 180 right 1 0
enemy 34 128 297 right 0 0
enemy 1 431 354 right 1 10
)Q3L"},
  {"052", R"Q3L(quagmire3-level 1
name You're It
background 29
tiles 7
start 48 374
exit 576 115
floor 20,370 620,370
floor 19,281 259,281
floor 202,105 342,105
floor 307,234 617,234
item points 99 274
ladder 226 281 370
ladder 311 105 234
ladder 531 234 370
wheel 138 189 80 4 30 narrow 0
enemy 31 590 326 left 0 0
enemy 7 149 287 right 1 1
)Q3L"},
  {"053", R"Q3L(quagmire3-level 1
name Cat & Mouse
background 29
tiles 7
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
name Tactical Sneaking Mission
background 29
tiles 7
start 65 370
exit 60 240
floor 20,370 620,370
floor 20,240 500,240
item ammo5 45 367
item ammo5 400 367
item sniper 30 363.5
ladder 480 240 370
wall 300 250 330 pillar
wall 560 120 230 pillar
enemy 20 280 280 left 1 0
enemy 20 540 160 left 1 0
enemy 26 240 200 right 0 0
enemy 26 140 200 right 6 0
)Q3L"},
  {"055", R"Q3L(quagmire3-level 1
name The Sun Mask
background 29
tiles 7
start 51 370
exit 588 357
floor 20,370 620,370
floor 24,219 614,219
floor 30,30 610,30
floor 25,120 615,120
wall 190 221 371 pillar
wall 317 39 119 pillar targets
wall 435 228 368 pillar enemies
lock 347 121 2 2 1,2 wall 1
enemy 30 573 76 left 0 0
enemy 4 389 73 right 145 3
enemy 34 207 235 right 0 0
enemy 34 410 236 right 0 0
enemy 34 306 236 right 0 0
enemy 1 113 110 right 5 17
)Q3L"},
  {"056", R"Q3L(quagmire3-level 1
name Hot Pursuit
background 23
tiles 8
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
background 23
tiles 8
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
name Slice of Life
background 23
tiles 8
start 86 368
exit 380 120
floor 20,370 620,370
floor 20,240 180,240
floor 460,240 620,240
floor 240,120 400,120
item ammo5 117 367
pad 1 560 370
pad 1 54 242
pad 2 154 241
pad 2 486 240
pad 3 599 240
pad 3 260 120
enemy 13 87 228 right 2 2
enemy 13 527 228 right 2 2
)Q3L"},
  {"059", R"Q3L(quagmire3-level 1
name Two Way Street
background 23
tiles 8
start 40 370
exit 230 130
floor 20,370 200,370
floor 240,360 260,360
floor 300,350 320,350
floor 360,360 380,360
floor 420,370 620,370
floor 300,250 620,250
floor 240,245 260,245
floor 180,240 200,240
floor 120,235 140,235
floor 20,230 80,230
floor 20,130 260,130
item ammo5 600 367
ladder 560 250 370
ladder 30 130 230
enemy 1 120 360 right 1 9
enemy 22 400 235 left 1 2
enemy 22 200 115 right 1 2
enemy 21 160 0 right 1 4
)Q3L"},
  {"060", R"Q3L(quagmire3-level 1
name Firing Range
background 23
tiles 8
start 120 380
exit 36 380
floor 20,380 215,380
item ammo5 175 377
wall 60 -40 380 pillar targets
wall 207 336 380 rail
enemy 34 198 160 right 0 0
enemy 34 370 320 right 0 0
enemy 34 430 380 right 0 0
)Q3L"},
  {"061", R"Q3L(quagmire3-level 1
name Acid Test
background 34
tiles 10
acid 470 100 2 13
start 50 390
exit 420 120
floor 20,390 620,390
floor 300,300 420,300
floor 465,300 620,300
floor 20,210 340,210
floor 20,120 450,120
floor 396,210 456,210
ladder 600 300 390
ladder 320 210 300
ladder 40 120 210
item invincible 430 203
enemy 8 470 297 right 10 25
enemy 8 400 297 right 40 25
enemy 7 200 216 right 1 1
enemy 9 300 385 right 2 0
enemy 21 240 0 right 1 4
)Q3L"},
  {"062", R"Q3L(quagmire3-level 1
name Double Trouble
background 34
tiles 10
start 120 370
exit 100 130
floor 20,370 620,370
floor 20,250 620,250
floor 20,130 200,130
ladder 600 250 370
ladder 40 130 250
enemy 30 192 326 left 0 0
enemy 30 392 206 left 0 0
enemy 4 255 323 right 70 3
enemy 4 295 203 right 70 3
enemy 21 480 0 right 1 4
enemy 8 520 367 right 10 25
enemy 8 160 247 right 40 25
)Q3L"},
  {"063", R"Q3L(quagmire3-level 1
name Respite
background 34
tiles 10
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
background 34
tiles 10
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
tiles 10
acid 470 130 3 8
start 60 390
exit 170 100
floor 20,390 140,390
floor 190,376 250,376
floor 300,362 390,362
floor 440,348 620,348
ladder 600 230 348
floor 380,230 620,230
floor 280,216 330,216
floor 180,202 230,202
floor 60,188 130,188
ladder 80 100 188
floor 40,100 200,100
enemy 32 368 318 left 2 0 q:Which way does a red twin go when you go right?|Right, with you|Left, the mirror way|Nowhere
enemy 32 120 56 left 2 0 q:What stops a blue hunter for good?|Your rocks|A mine|A ladder
enemy 8 540 345 right 10 25
enemy 21 480 0 right 1 4
enemy 9 450 225 right 2 0
enemy 21 300 0 right 1 5
)Q3L"},
  {"066", R"Q3L(quagmire3-level 1
name Greedy Twin
background 64
tiles 12
start 80 370
exit 520 250
floor 20,370 620,370
floor 460,250 620,250
ladder 590 250 370
enemy 30 560 326 left 0 0
item poison 420 363
item life 480 363
item points 300 363
enemy 8 220 367 right 10 25
)Q3L"},
  {"067", R"Q3L(quagmire3-level 1
name Haunted Lifts
background 64
tiles 12
start 60 390
exit 590 60
floor 20,390 120,390
floor 180,270 260,270
floor 320,150 400,150
floor 460,60 620,60
lift 150 390 updown narrow -1 270 396
lift 290 270 updown narrow -1 150 276
lift 430 150 updown narrow -1 60 156
enemy 28 560 300 left 0 0
item ammo5 230 267
enemy 21 160 0 right 1 4
enemy 21 440 0 right 1 5
enemy 8 230 267 right 10 25
enemy 8 370 147 right 40 25
)Q3L"},
  {"068", R"Q3L(quagmire3-level 1
name Stop, Thief!
background 64
tiles 12
start 60 160
exit 600 380
floor 20,380 620,380
floor 20,270 260,270
floor 380,270 620,270
floor 20,160 620,160
ladder 40 270 380
ladder 500 270 380
ladder 220 160 270
ladder 420 160 270
wall 560 290 380 pillar locked
lift 305 270 updown narrow 2 140 276
item key 470 263
item ammo5 330 373
enemy 35 540 226 left 0 0
enemy 3 150 353 right 1 6
enemy 8 300 157 right 10 25
enemy 21 130 0 right 1 4
enemy 8 440 377 right 30 25
enemy 7 580 276 right 1 1
)Q3L"},
  {"069", R"Q3L(quagmire3-level 1
name Who Goes There?
background 64
tiles 12
start 50 380
exit 430 130
floor 20,380 620,380
floor 200,260 620,260
floor 400,130 620,130
ladder 220 260 380
ladder 600 130 260
wall 320 140 208 pillar
enemy 20 310 200 left 5 0
enemy 22 500 245 left 1 2
enemy 32 520 86 left 3 0 q:How do you get past a white twin?|Push past him|Jump over him|Answer him right
item ammo5 120 377
enemy 8 120 377 right 10 25
enemy 21 420 0 right 1 4
enemy 21 520 0 right 1 3
)Q3L"},
  {"070", R"Q3L(quagmire3-level 1
name Hall of Mirrors
background 64
tiles 12
start 40 370
exit 600 370
floor 20,370 620,370
enemy 30 572 326 left 0 0
enemy 4 110 323 right 70 3
enemy 4 250 323 right 70 3
enemy 4 420 323 right 70 3
enemy 21 330 0 right 1 4
enemy 9 200 365 right 2 0
)Q3L"},
  {"071", R"Q3L(quagmire3-level 1
name Mindi Zone
background 13
tiles 9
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
name Running on Empty
background 13
tiles 9
start 50 380
exit 590 300
floor 20,380 140,380
floor 470,300 620,300
item fuel 120 373
wall 300 320 470 pillar
enemy 17 296 313 right 1 1
enemy 7 520 306 right 1 1
)Q3L"},
  {"073", R"Q3L(quagmire3-level 1
name Unlikely Allies
background 13
tiles 9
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
tiles 9
start 40 370
exit 600 370
floor 20,370 620,370 trap=250:seen trap=450:seen
floor 90,300 560,300
enemy 10 110 306 right 2 0
enemy 10 160 306 right 4 0
enemy 10 210 306 right 3 0
enemy 10 260 306 right 5 0
enemy 10 310 306 right 2 0
enemy 10 360 306 right 3 0
enemy 10 410 306 right 4 0
enemy 10 460 306 right 2 0
enemy 10 510 306 right 5 0
enemy 1 330 360 right 1 20
)Q3L"},
  {"075", R"Q3L(quagmire3-level 1
name Split Tower
background 13
tiles 9
start 50 380
exit 590 80
floor 20,380 620,380
floor 20,280 280,280
floor 330,280 620,280
floor 20,180 200,180
floor 400,180 620,180
floor 20,80 300,80
floor 350,80 620,80
lift 203 180 across narrow 2 201 399
ladder 600 280 380
ladder 40 180 280
ladder 600 80 180
enemy 7 450 286 right 1 1
enemy 8 300 377 right 10 25
enemy 21 250 0 right 1 4
enemy 21 450 0 right 1 3
item ammo5 100 173
enemy 10 110 186 right 3 0
enemy 10 170 186 right 2 0
)Q3L"},
  {"076", R"Q3L(quagmire3-level 1
name Foundry
background 66
tiles 17
start 50 370
exit 600 370
floor 20,370 120,370
floor 330,370 390,370
floor 580,370 620,370
floor 300,280 420,280
lift 123 370 across narrow 2 121 329
lift 393 370 across narrow 2 391 579
enemy 10 340 286 right 3 0
enemy 10 380 286 right 5 0
enemy 8 360 367 right 10 25
enemy 21 220 0 right 1 3
enemy 21 480 0 right 1 4
enemy 7 360 286 right 1 1
enemy 24 0 20 right 1 0
)Q3L"},
  {"077", R"Q3L(quagmire3-level 1
name Seance
background 66
tiles 17
start 40 370
exit 50 175
floor 20,370 200,370
floor 240,355 330,355
floor 370,340 460,340
floor 500,325 620,325
ladder 585 205 325
floor 380,205 620,205
floor 250,190 340,190
floor 20,175 210,175
enemy 27 160 350 right 6 0
enemy 27 420 320 right 6 0
enemy 28 300 100 left 0 0
item fullhealth 540 318
enemy 8 400 337 right 10 25
enemy 21 300 0 right 1 4
enemy 21 150 0 right 1 3
enemy 27 470 185 right 6 0
enemy 7 290 196 right 1 1
)Q3L"},
  {"078", R"Q3L(quagmire3-level 1
name Snake Pit
background 66
tiles 17
start 60 320
exit 600 320
floor 20,320 160,320
floor 300,320 340,320
floor 480,320 620,320
floor 20,390 620,390
ladder 40 320 390
ladder 600 320 390
bar 140 320 262
bar 320 500 262
enemy 18 230 256 right 1 1
enemy 8 548 317 right 10 25
enemy 3 570 293 left 1 4
enemy 21 230 0 right 1 4
)Q3L"},
  {"079", R"Q3L(quagmire3-level 1
name Den of Thieves
background 34
tiles 9
start 60 130
exit 600 370
floor 20,130 620,130
floor 20,250 620,250
floor 20,370 620,370
ladder 40 130 250
ladder 580 130 250
ladder 100 250 370
ladder 520 250 370
wall 330 40 130 pillar locked
wall 320 160 250 pillar locked
wall 300 280 370 pillar locked
wall 560 280 370 pillar enemies
item key 200 123
item key 420 123
item key 160 363
item ammo5 60 363
item ammo5 600 243
enemy 35 520 86 left 0 0
enemy 35 220 206 left 0 0
enemy 3 180 223 right 1 6
enemy 8 230 367 right 20 25
enemy 21 450 0 right 1 4
enemy 7 430 256 right 1 1
)Q3L"},
  {"080", R"Q3L(quagmire3-level 1
name Hopscotch
background 66
tiles 17
start 60 370
exit 600 370
floor 20,370 120,370
floor 170,370 230,370
floor 280,370 340,370
floor 390,370 450,370
floor 500,370 560,370
floor 590,370 620,370
enemy 15 200 338 left 16 -6
enemy 15 310 338 left 16 -7
enemy 15 420 338 left 16 -6
enemy 15 530 338 left 16 -8
floor 400,354 440,354
item life 420 347
enemy 24 0 30 right 1 0
enemy 21 310 0 right 1 4
enemy 21 530 0 right 1 3
)Q3L"},
  {"081", R"Q3L(quagmire3-level 1
name Demon's Due
background 12
tiles 9
start 60 370
exit 600 370
floor 20,370 160,370
floor 205,356 260,356
floor 305,342 360,342
floor 405,356 460,356
floor 500,370 620,370
floor 20,250 140,250
floor 500,250 620,250
floor 250,250 400,250
ladder 40 250 370
ladder 600 250 370
lift 145 250 across narrow 2 141 249
lift 402 250 across narrow 2 401 499
wall 560 270 370 pillar enemies
enemy 16 320 100 right 1 10
enemy 23 560 340 left 2 4
enemy 8 330 339 right 10 25
enemy 21 230 0 right 1 4
enemy 21 430 0 right 1 3
item ammo5 320 243
enemy 23 320 220 right 2 4
)Q3L"},
  {"082", R"Q3L(quagmire3-level 1
name Shadowplay
background 12
tiles 9
start 40 370
exit 600 370
floor 20,370 140,370
floor 180,370 290,370
floor 350,370 460,370
lift 292 370 across narrow 2 291 349
floor 500,370 620,370
floor 20,250 140,250
floor 180,250 300,250
floor 345,250 460,250
floor 500,250 620,250
ladder 40 250 370
ladder 600 250 370
wall 560 270 370 pillar targets
enemy 34 320 150 right 0 0
enemy 34 320 305 right 0 0
enemy 34 545 190 right 0 0
enemy 23 300 340 left 2 4
enemy 23 300 220 right 2 4
enemy 8 420 367 right 10 25
enemy 4 220 203 right 60 3
enemy 21 390 0 right 1 4
enemy 24 0 20 right 1 0
)Q3L"},
  {"083", R"Q3L(quagmire3-level 1
name Castle Keep
background 12
tiles 9
start 60 380
exit 600 380
floor 20,380 620,380
floor 20,280 520,280 trap=260:seen
floor 20,180 620,180 trap=300:seen
floor 20,80 300,80
ladder 500 280 380
ladder 120 180 280
ladder 40 80 180
wall 540 290 380 pillar locked
item key 280 73
enemy 22 300 365 left 1 2
enemy 14 200 37 left 2 5
enemy 3 450 153 left 1 8
enemy 8 380 277 right 10 25
enemy 21 160 0 right 1 4
enemy 21 420 0 right 1 3
enemy 4 420 333 right 60 3
)Q3L"},
  {"084", R"Q3L(quagmire3-level 1
name Icicle Alley
background 12
tiles 9
start 50 370
exit 595 330
floor 20,370 100,370
floor 140,360 160,360
floor 200,360 220,360
floor 260,350 280,350
floor 320,350 340,350
floor 380,340 400,340
floor 440,340 460,340
floor 500,330 520,330
floor 560,330 620,330
wall 540 230 330 pillar targets
enemy 34 300 230 right 0 0
enemy 34 470 210 right 0 0
enemy 21 150 0 right 1 3
enemy 21 210 0 right 1 4
enemy 21 270 0 right 1 5
enemy 21 330 0 right 1 3
enemy 21 390 0 right 1 4
enemy 21 450 0 right 1 5
item ammo3 80 367
enemy 24 0 20 right 1 0
)Q3L"},
  {"085", R"Q3L(quagmire3-level 1
name Copycat Code
background 12
tiles 9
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
name Mined
background 21
tiles 19
start 50 370
exit 50 144
floor 20,370 100,370
floor 150,356 215,356
floor 262,342 318,342
floor 366,328 430,328
floor 478,314 530,314
floor 420,200 620,200
floor 330,186 380,186
floor 230,172 282,172
floor 130,158 185,158
floor 20,144 90,144
lift 540 314 updown narrow -1 200 320
enemy 9 196 351 right 2 0
enemy 9 412 323 right 2 0
enemy 9 470 195 right 2 0
enemy 9 545 195 right 2 0
enemy 9 170 153 right 2 0
enemy 8 500 311 right 10 25
enemy 24 0 30 right 1 0
enemy 21 255 0 right 1 3
enemy 21 355 0 right 1 4
)Q3L"},
  {"087", R"Q3L(quagmire3-level 1
name Bombs Away
background 21
tiles 19
start 50 380
exit 70 138
floor 20,380 110,380
floor 150,366 205,366
floor 245,352 298,352
floor 338,338 390,338
floor 430,324 482,324
floor 390,180 488,180
lift 300 166 across narrow 1 241 389
floor 190,152 240,152
floor 30,138 140,138
lift 486 324 updown narrow -2 180 330
wall 135 60 138 pillar targets
enemy 34 330 260 right 0 0
enemy 34 570 130 right 0 0
enemy 34 250 70 right 0 0
enemy 24 0 20 right 1 0
enemy 8 362 335 right 10 25
enemy 7 455 330 right 1 1
enemy 21 315 0 right 1 3
enemy 21 215 0 right 1 5
enemy 8 420 177 right 40 25
enemy 4 40 91 right 60 3
enemy 7 250 158 right 1 1
)Q3L"},
  {"088", R"Q3L(quagmire3-level 1
name Dodge This!
background 21
tiles 19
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
  {"089", R"Q3L(quagmire3-level 1
name Friendly Fire
background 21
tiles 19
start 60 370
exit 540 250
floor 20,370 620,370
floor 20,250 200,250
floor 460,250 620,250
floor 250,300 400,300
ladder 40 250 370
ladder 600 250 370
enemy 30 560 326 left 0 0
enemy 31 100 206 right 30 4
enemy 24 0 20 right 1 0
enemy 7 330 306 right 1 1
)Q3L"},
  {"090", R"Q3L(quagmire3-level 1
name Launch Pad
background 21
tiles 19
start 50 380
exit 60 216
floor 20,380 120,380
floor 165,366 215,366
floor 260,352 310,352
floor 480,352 620,352
floor 540,230 620,230
floor 280,230 372,230
lift 400 230 across narrow 1 373 539
floor 170,223 230,223
floor 20,216 120,216
lift 330 352 across narrow 1 311 479
ladder 600 230 352
wall 265 150 230 pillar enemies
enemy 26 540 312 left 10 0
enemy 26 330 190 left 30 0
enemy 7 580 236 right 1 1
enemy 8 520 349 right 10 25
enemy 24 0 20 right 1 0
)Q3L"},
  {"091", R"Q3L(quagmire3-level 1
name Everything Must Go
background 25
tiles 9
start 50 380
exit 600 136
floor 20,380 620,380
lift 150 380 updown narrow -2 236 386
lift 470 380 updown narrow -2 236 386
floor 182,260 250,260
floor 300,260 360,260
floor 410,260 468,260
floor 100,150 230,150
ladder 215 150 260
floor 450,150 545,150
lift 233 150 across narrow 2 231 449
floor 565,136 620,136
wall 575 36 136 pillar enemies
enemy 26 430 220 left 10 0
enemy 26 320 220 left 30 0
enemy 7 330 266 right 1 1
enemy 8 250 377 right 10 25
enemy 21 330 0 right 1 4
enemy 21 440 0 right 1 5
item ammo5 120 143
)Q3L"},
  {"092", R"Q3L(quagmire3-level 1
name Drink Me
background 25
tiles 9
start 290 245
exit 604 459
floor 269,255 389,255
floor 570,480 640,480
floor 250,480 630,480
item life 604 473
pad 1 370 255
pad 1 -28 10
sign 326 255 1 for the eagle eyed
)Q3L"},
  {"093", R"Q3L(quagmire3-level 1
name Hall of Fame
background 25
tiles 9
start 40 380
exit 50 80
floor 20,380 620,380
floor 20,280 290,280
floor 340,280 460,280
floor 505,280 620,280
floor 20,180 200,180
floor 360,180 620,180
floor 20,80 620,80
lift 230 180 across narrow 2 201 359
ladder 600 280 380
ladder 40 180 280
ladder 600 80 180
enemy 8 200 377 right 10 25
enemy 8 400 377 right 40 25
enemy 4 290 333 right 60 3
enemy 10 200 186 right 3 0
enemy 10 320 186 right 2 0
enemy 10 430 186 right 4 0
enemy 10 560 186 right 2 0
enemy 21 420 0 right 1 3
enemy 21 520 0 right 1 4
enemy 21 160 0 right 1 5
enemy 9 330 75 right 2 0
enemy 9 230 75 right 2 0
enemy 31 -18 336 right 40 4
)Q3L"},
  {"094", R"Q3L(quagmire3-level 1
name Golden Fist
background 25
tiles 9
start 50 380
exit 600 380
floor 20,380 620,380
floor 80,362 140,362
floor 170,345 230,345
floor 252,328 300,328
floor 380,328 430,328
floor 460,345 520,345
lift 305 328 across narrow 1 301 379
wall 565 280 380 pillar enemies
item ammo5 110 355
item ammo5 490 338
item ammo5 330 373
enemy 33 420 340 left 0 0
enemy 8 200 377 right 10 25
enemy 8 440 377 right 40 25
enemy 4 300 333 right 60 3
enemy 21 200 0 right 1 4
enemy 21 405 0 right 1 5
)Q3L"},
  {"095", R"Q3L(quagmire3-level 1
name Mansion
background 25
tiles 9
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
tiles 13
acid 470 80 2 14
start 60 390
exit 220 60
floor 20,390 180,390
floor 246,300 400,300
floor 466,210 620,210
floor 300,120 560,120
floor 200,60 400,60
lift 182 390 updown wide -1 300 396
lift 402 300 updown wide -1 210 306
ladder 480 120 210
ladder 380 60 120
enemy 8 330 297 right 10 25
enemy 4 520 163 right 60 3
enemy 9 420 115 right 2 0
enemy 21 430 0 right 1 4
enemy 21 260 0 right 1 3
)Q3L"},
  {"097", R"Q3L(quagmire3-level 1
name Last Light
background 27
tiles 13
start 40 120
exit 60 380
floor 20,120 250,120
floor 200,200 300,200
floor 345,200 450,200
floor 400,280 480,280
floor 525,280 620,280
floor 20,380 620,380
enemy 4 290 153 right 70 3
enemy 4 470 233 right 70 3
enemy 4 400 333 right 70 3
enemy 4 180 333 right 70 3
enemy 31 -18 76 right 20 4
enemy 8 380 197 right 10 25
enemy 8 560 277 right 40 25
enemy 21 320 0 right 1 4
enemy 21 500 0 right 1 3
enemy 9 300 375 right 2 0
enemy 9 120 375 right 2 0
)Q3L"},
  {"098", R"Q3L(quagmire3-level 1
name The Long Way Up
background 27
tiles 13
acid 470 70 4 12
start 60 390
exit 540 50
floor 20,390 620,390
floor 340,300 450,300
floor 495,300 620,300
floor 20,210 300,210
floor 60,120 260,120
floor 305,120 420,120
floor 465,120 620,120
floor 480,50 620,50
ladder 600 300 390
lift 320 300 updown narrow -2 192 306
ladder 80 120 210
ladder 600 50 120
enemy 22 300 375 left 1 2
enemy 10 150 126 right 3 0
enemy 10 220 126 right 2 0
enemy 21 300 0 right 1 3
enemy 21 420 0 right 1 4
enemy 7 500 126 right 1 1
enemy 26 560 10 left 10 0
enemy 8 420 297 right 10 25
enemy 4 520 253 right 60 3
)Q3L"},
  {"099", R"Q3L(quagmire3-level 1
name The Twins' Last Stand
background 27
tiles 13
start 60 376
exit 230 140
floor 30,376 610,376
floor 30,260 250,260
floor 295,260 610,260
floor 180,140 300,140
floor 345,140 460,140
ladder 580 260 376
ladder 440 140 260
enemy 30 560 332 left 0 0
enemy 4 300 329 right 140 3
enemy 31 40 216 right 30 6
enemy 4 300 213 right 140 3
enemy 9 480 255 right 1 0
enemy 32 372 96 left 2 0 q:What beats the red twin?|A rock|A zapper|A mine
enemy 21 270 0 right 1 4
enemy 21 400 0 right 1 3
enemy 8 520 257 right 10 25
enemy 8 150 373 right 40 25
enemy 24 0 20 right 1 0
)Q3L"},
  {"100", R"Q3L(quagmire3-level 1
name The Collapse
background 27
acid 470 100 3 12
tiles 13
start 100 390
exit 605 70
floor 20,390 620,390
floor 300,310 620,310 trap=440:seen
floor 20,230 360,230 trap=180:seen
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
enemy 21 200 0 right 1 4
enemy 21 470 0 right 1 5
enemy 7 200 236 right 1 1
enemy 10 345 236 right 2 0
enemy 8 300 387 right 10 25
enemy 4 300 103 right 60 3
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
static const CampaignLevel kTraining[] = {
  {"900", R"Q3L(quagmire3-level 1
name Portal to Portal
background 48
tiles 5
start 160 300
exit 480 300
floor 110,300 530,300
sign 184 300 4 Welcome to training!|Your goal is to reach the exit.|Roll with [move]. Stop under the exit and press [action] to beam out.
)Q3L"},
  {"901", R"Q3L(quagmire3-level 1
name Jumping
background 48
tiles 5
start 70 300
exit 570 300
floor 30,300 200,300
floor 240,300 380,300
floor 430,300 610,300
floor 20,370 620,370
ladder 48 300 370
sign 94 300 4 Roll and press [jump] to leap forward. Standing still, you jump straight up.|Practise your jumping in this safe environment!
)Q3L"},
  {"902", R"Q3L(quagmire3-level 1
name Ladders
background 48
tiles 5
start 100 370
exit 520 250
floor 60,370 580,370
floor 260,250 580,250
ladder 300 250 370
sign 124 370 4 Hold [up] to climb a ladder, and [down] to climb down.|Let go part way and you'll drop.
)Q3L"},
  {"903", R"Q3L(quagmire3-level 1
name Mind the Drop
background 48
tiles 5
start 70 200
exit 570 370
floor 30,200 250,200
floor 30,370 610,370
ladder 60 200 370
sign 94 200 4 The red bar on the status bar is your health.|Falls can hurt, especially from great heights, so be careful!
)Q3L"},
  {"904", R"Q3L(quagmire3-level 1
name Picking Things Up
background 48
tiles 5
start 60 300
exit 580 300
floor 20,300 620,300
item fullhealth 160 293
item health 300 293
item poison 360 293
item ammo5 470 297
sign 84 300 4 To pick something up, stand still right over it and press [action].|Not all bottles are healthy!
sign 430 300 5 Rocks are your ammo. The dots on the status bar show how many you have (10 at most).
)Q3L"},
  {"905", R"Q3L(quagmire3-level 1
name Lifts
background 47
start 180 300
exit 520 232
floor 150,300 250,300
floor 364,302 440,302
floor 472,232 560,232
floor 140,370 570,370
ladder 160 300 370
lift 300 301 across narrow 1 254 360
lift 456 280 updown narrow 1 231 330
sign 204 300 4 Roll, jump or drop onto a lift, then stand still and it'll carry you.
)Q3L"},
  {"906", R"Q3L(quagmire3-level 1
name Bars
background 47
start 70 300
exit 570 300
floor 30,300 200,300
floor 440,300 610,300
floor 20,370 620,370
ladder 48 300 370
bar 120 520 245
sign 94 300 4 Jump, then press [action] in the air to grab the bar.|[move] moves you along it, and [jump] lets go.
)Q3L"},
  {"907", R"Q3L(quagmire3-level 1
name Throwing
background 47
start 70 300
exit 590 300
floor 30,300 610,300
wall 545 200 300 pillar targets
sign 94 300 4 [throw] fires a rock, and [aim] aims it higher or lower.|Hit all three targets to open the gate.
enemy 34 155 193 right 0 0
enemy 34 263 276 right 0 0
enemy 34 125 270 right 0 0
)Q3L"},
  {"908", R"Q3L(quagmire3-level 1
name Shot Power
background 47
start 60 370
exit 600 370
floor 20,370 620,370
item scope 60 363
wall 575 270 370 pillar targets
sign 84 370 4 Pick up the scope with [action]: its red dots show where your rock will go.|Push [power] forward to throw further, or back to throw shorter. Hit all three targets!
enemy 34 154 344 right 0 0
enemy 34 253 346 right 0 0
enemy 34 388 346 right 0 0
)Q3L"},
  {"909", R"Q3L(quagmire3-level 1
name Meanies
background 47
start 60 300
exit 590 300
floor 20,300 620,300
floor 380,170 520,170
sign 84 300 4 Touching most creatures hurts. Some can be destroyed; others only stunned.|A rock stuns this red bird for a few seconds. Hit it, then roll past!
sign 350 300 5 One rock destroys a bat. Get too close and it'll swoop at you and drain your health.
enemy 3 230 273 left 1 10
enemy 7 460 176 right 1 1
)Q3L"},
  {"910", R"Q3L(quagmire3-level 1
name Lock and Key
background 50
tiles 3
start 60 300
exit 590 300
floor 20,300 620,300
item key 220 293
wall 460 190 300 pillar locked
sign 84 300 4 Pick up the key with [action], then roll into the locked wall to open it.|Each key opens one wall.
)Q3L"},
  {"911", R"Q3L(quagmire3-level 1
name The Code Lock
background 50
tiles 3
start 60 300
exit 590 300
floor 20,300 620,300
wall 470 190 300 pillar
sign 84 300 4 Press the buttons with [action] in the right order to open the wall.|The code changes every time, so experiment!
lock 250 300 2 2 1,2 wall 1
)Q3L"},
  {"912", R"Q3L(quagmire3-level 1
name The Rotor
background 50
tiles 3
start 60 300
exit 570 160
floor 20,300 260,300
floor 470,160 620,160
floor 20,370 620,370
item fuel 170 295
ladder 40 300 370
sign 84 300 4 Your rotor runs on fuel: grab the can first.|[rotor] puts it out, [up] and [down] fly you, and [rotor] again puts it away.
)Q3L"},
  {"913", R"Q3L(quagmire3-level 1
name Traps
background 50
tiles 3
start 60 250
exit 590 250
floor 20,250 620,250 trap=180:seen
floor 20,370 620,370
ladder 40 250 370
sign 84 250 4 Watch out for trapdoors! They drop open when you roll onto them, so jump over.|Some are hidden, so keep your eyes peeled.
sign 290 250 5 Spikes spring up on a timer and are deadly. Wait for them to drop, then go!
sign 430 250 5 Mines explode when touched. Destroy this one with a rock from a safe distance.
enemy 8 350 247 right 10 25
enemy 9 530 245 right 1 0
)Q3L"},
  {"914", R"Q3L(quagmire3-level 1
name Teleporters
background 50
tiles 3
start 60 300
exit 580 140
floor 20,300 260,300
floor 420,140 620,140
pad 1 200 300
pad 1 470 140
sign 84 300 4 Teleporters come in pairs. Stand under one and press [action] to beam across.
)Q3L"},
};
static const int kTrainingCount = 15;
