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
item ammo5 233 316
wall 213 285 319 pillar targets
enemy 34 454 322 right 0 0
enemy 34 453 261 right 0 0
enemy 34 415 291 right 0 0
enemy 34 83 285 right 0 0
)Q3L"},
  {"006", R"Q3L(quagmire3-level 1
name Lock & Key
background 47
tiles 1
start 55 279
exit 569 378
floor 20,100 170,100
floor 347,100 557,100
floor 20,330 300,330
floor 330,380 630,380
floor 415,244 635,244
item key 526 93.5
item ammo5 100 97
item fullhealth 350 373
ladder 131 100 330
lift 244 100 across narrow 1 184 335
lift 575 164 updown narrow 1 104 230
lift 377 308 updown narrow 1 248 374
wall 604 250 380 pillar
wall 524 250 380 pillar locked
enemy 1 466 370 left 1 19
enemy 3 361 73 right 1 23
enemy 7 47 106 right 1 1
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
tiles 1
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
item ammo5 86 307
bar 148 558 255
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
sign 96 104 1 ...press action to hang...
)Q3L"},
  {"013", R"Q3L(quagmire3-level 1
name Minefield
background 50
tiles 3
start 58 250
exit 581 226
floor 22,259 622,259 trap=311
item ammo5 94 256
item deadly 613 252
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
enemy 4 248 303 right 105 1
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
tiles 1
start 60 380
exit 60 90
floor 20,380 620,380
floor 120,280 400,280
floor 239,170 619,170 trap=551 trap=451:seen
floor 20,90 200,90
floor 140,170 200,170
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
name 9 3/4
background 58
tiles 1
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
  {"023", R"Q3L(quagmire3-level 1
name Drink Me
background 58
tiles 1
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
  {"024", R"Q3L(quagmire3-level 1
name Under Prescher
background 58
tiles 1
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
background 58
tiles 1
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
name Instinct
background 57
tiles 9
start 60 380
exit 580 400
floor 20,400 330,400
floor 380,400 620,400
enemy 1 371 390 right 1 30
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
exit 599 242
floor 24,374 84,374
floor 570,260 630,260
floor 567,172 627,172
floor 280,78 360,78
item fuel 54 369.5
item fuel 74 369.5
wall 569 180 260 pillar
wall 620 174 264 pillar
lock 307 79 1 2 1,2 wall 1
enemy 5 33 124 right 2 5
enemy 7 287 84 right 1 1
enemy 7 307 84 right 1 1
enemy 7 607 266 right 1 1
enemy 5 584 33 left 2 5
)Q3L"},
  {"034", R"Q3L(quagmire3-level 1
name Rising Damp
background 54
tiles 13
acid 470 200 4 8
start 60 390
exit 590 120
floor 20,390 620,390
floor 300,300 620,300 trap=441
floor 20,210 400,210
floor 240,120 620,120
item points 150 203
ladder 560 300 390
ladder 320 210 300
ladder 260 120 210
enemy 7 420 126 right 1 1
enemy 28 88 53 right 0 0
enemy 7 177 216 right 1 1
enemy 26 480 80 left 0 0
)Q3L"},
  {"035", R"Q3L(quagmire3-level 1
name The High Ground
background 54
tiles 13
start 73 77
exit 575 349
floor 43,110 113,110 543,380 613,380
enemy 30 565 336 left 0 0
)Q3L"},
  {"036", R"Q3L(quagmire3-level 1
name Focus
background 51
tiles 2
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
  {"037", R"Q3L(quagmire3-level 1
name Combat Training
background 51
tiles 2
start 60 305
exit 575 50
floor 20,301 620,301
floor 540,88 610,88
item scroll 95 294.5
ladder 594 88 301
enemy 33 556 261 left 0 0
)Q3L"},
  {"038", R"Q3L(quagmire3-level 1
name Cannon Fodder
background 51
tiles 2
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
name Mobility Plus
background 51
tiles 2
start 60 370
exit 600 100
wall 575 120 215 pillar enemies
floor 20,370 110,370
floor 155,327 235,327
floor 581,215 621,215
floor 437,259 517,259
floor 283,287 363,287
item scroll 90 363.5
enemy 26 190 287 left 0 0
enemy 26 320 247 left 0 0
enemy 26 490 219 left 0 0
)Q3L"},
  {"040", R"Q3L(quagmire3-level 1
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
  {"041", R"Q3L(quagmire3-level 1
name Hill Battery
background 20
tiles 13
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
name Haunted Circus
background 20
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
  {"043", R"Q3L(quagmire3-level 1
name You again...
background 20
tiles 13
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
tiles 13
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
background 20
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
background 19
tiles 11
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
background 19
tiles 11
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
tiles 11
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
name Tricky Jumps
background 19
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
  {"051", R"Q3L(quagmire3-level 1
name Dodge This!
background 29
tiles 7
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
name Mined
background 29
tiles 7
start 45 370
exit 50 130
floor 20,370 90,370
floor 120,370 170,370
floor 200,360 250,360
floor 280,360 330,360
floor 360,350 410,350
floor 440,350 490,350
floor 555,320 620,320
floor 515,335 535,335
ladder 575 200 320
floor 560,200 620,200
floor 500,190 520,190
floor 440,180 460,180
floor 380,170 400,170
floor 320,160 340,160
floor 260,150 280,150
floor 200,140 220,140
floor 20,130 150,130
enemy 9 120 365 right 2 0
enemy 9 280 355 right 2 0
enemy 9 440 345 right 2 0
enemy 8 445 177 right 10 25
enemy 8 265 147 right 40 25
enemy 8 325 157 right 25 25
enemy 12 590 288 left 3 3
item ammo5 570 317
)Q3L"},
  {"055", R"Q3L(quagmire3-level 1
name Lock Step
background 29
tiles 7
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
name Doors
background 23
tiles 8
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
enemy 13 100 228 right 2 2
enemy 13 540 228 right 2 2
item ammo5 500 367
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
ladder 560 250 370
floor 300,250 620,250
floor 240,245 260,245
floor 180,240 200,240
floor 120,235 140,235
floor 20,230 80,230
ladder 30 130 230
floor 20,130 260,130
enemy 1 120 360 right 1 20
enemy 22 400 235 left 1 2
enemy 22 200 115 right 1 2
enemy 21 160 0 right 1 4
item ammo5 600 367
)Q3L"},
  {"060", R"Q3L(quagmire3-level 1
name Firing Range
background 23
tiles 8
start 120 380
exit 36 380
floor 20,380 215,380
wall 60 -40 380 pillar targets
wall 207 336 380 rail
item ammo5 175 377
enemy 34 198 160 right 0 0
enemy 34 370 320 right 0 0
enemy 34 430 380 right 0 0
)Q3L"},
  {"061", R"Q3L(quagmire3-level 1
name Acid Test
background 34
tiles 10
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
enemy 27 450 280 right 0 0
)Q3L"},
  {"062", R"Q3L(quagmire3-level 1
name Double Trouble
background 34
tiles 10
start 40 370
exit 40 140
floor 20,370 120,370
floor 160,370 260,370
floor 300,355 320,355
floor 350,340 370,340
floor 400,325 420,325
floor 450,310 470,310
floor 500,300 620,300
ladder 590 180 300
floor 380,180 620,180
floor 330,170 350,170
floor 270,160 290,160
floor 210,150 230,150
floor 20,140 170,140
enemy 14 230 327 right 5 5
enemy 19 560 262 left 1 1
enemy 19 450 142 left 1 1
enemy 14 110 97 right 5 5
item ammo5 140 367
item ammo5 610 297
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
background 64
tiles 12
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
background 64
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
)Q3L"},
  {"068", R"Q3L(quagmire3-level 1
name Skeleton Key
background 64
tiles 12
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
background 64
tiles 12
start 40 370
exit 600 120
floor 20,370 140,370
floor 180,360 200,360
floor 240,350 260,350
floor 300,340 320,340
floor 360,330 380,330
floor 420,330 620,330
enemy 20 500 236 left 5 0
ladder 590 230 330
floor 400,230 620,230
floor 340,220 360,220
floor 280,210 300,210
floor 220,200 240,200
floor 100,190 180,190
ladder 110 130 190
floor 100,130 260,130
floor 300,120 620,120
enemy 32 420 76 left 2 0 q:What beats the red twin?|A rock|A zapper|A mine
wall 280 10 60 pillar
enemy 20 260 30 left 5 0
enemy 21 330 0 right 1 4
item ammo5 600 327
)Q3L"},
  {"070", R"Q3L(quagmire3-level 1
name Hall of Mirrors
background 64
tiles 12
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
name Hum Along
background 13
tiles 9
start 50 370
exit 50 230
floor 20,370 100,370
floor 140,360 160,360
floor 200,360 220,360
floor 260,350 280,350
floor 320,350 340,350
floor 380,340 400,340
floor 440,340 460,340
floor 500,330 520,330
floor 560,330 620,330
floor 120,240 620,240
ladder 595 240 330
floor 20,230 80,230
enemy 10 210 246 right 3 0
enemy 10 330 246 right 4 0
enemy 10 450 246 right 2 0
enemy 27 400 220 left 0 0
enemy 3 300 213 left 1 6
item points 270 347
item ammo5 610 327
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
tiles 9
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
enemy 22 450 245 left 1 2
)Q3L"},
  {"076", R"Q3L(quagmire3-level 1
name Foundry
background 66
tiles 17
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
background 66
tiles 17
start 40 370
exit 600 90
floor 20,370 100,370
floor 140,360 160,360
floor 200,350 220,350
floor 260,340 280,340
floor 320,330 340,330
floor 380,320 400,320
floor 440,310 460,310
floor 500,300 620,300
ladder 590 200 300
floor 520,200 620,200
floor 460,190 480,190
floor 400,180 420,180
floor 340,170 360,170
floor 280,160 300,160
floor 160,150 240,150
ladder 170 90 150
floor 160,90 260,90
floor 300,90 340,90
floor 380,90 420,90
floor 460,90 620,90
enemy 28 320 230 right 0 0
enemy 5 0 250 right 2 5
enemy 6 210 365 right 40 1
enemy 6 560 295 right 30 1
item ammo5 600 297
item fullhealth 200 147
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
tiles 17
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
background 12
tiles 9
start 40 370
exit 600 130
floor 20,370 240,370
floor 280,360 300,360
floor 340,350 360,350
floor 400,350 620,350
wall 470 250 300 pillar
enemy 20 450 270 left 5 0
ladder 590 250 350
floor 300,250 620,250
floor 240,240 260,240
floor 180,230 200,230
floor 20,220 140,220
ladder 30 130 220
floor 20,130 300,130
floor 340,130 620,130
enemy 23 450 220 left 2 5
enemy 23 450 100 left 2 7
enemy 8 320 127 right 20 25
item ammo5 600 347
)Q3L"},
  {"082", R"Q3L(quagmire3-level 1
name Shadowplay
background 12
tiles 9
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
background 12
tiles 9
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
enemy 2 30 157 right 1 90
wall 450 -40 80 pillar locked
item key 605 273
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
enemy 28 590 130 left 0 0
item ammo3 80 367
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
name Turret Run
background 21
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
)Q3L"},
  {"087", R"Q3L(quagmire3-level 1
name Bombs Away
background 21
tiles 19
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
background 21
tiles 19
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
enemy 24 0 30 right 1 0
enemy 1 400 190 right 1 20
item fuel 150 385.5
item ammo5 200 387
item points 100 283
)Q3L"},
  {"089", R"Q3L(quagmire3-level 1
name Friendly Fire
background 21
tiles 19
start 40 370
exit 590 100
floor 20,370 110,370
floor 150,360 170,360
floor 210,350 230,350
floor 270,340 290,340
floor 330,340 350,340
floor 390,330 410,330
floor 450,320 620,320
enemy 11 600 288 left 1 1
ladder 470 210 320
floor 460,210 620,210
floor 400,200 420,200
floor 340,190 360,190
floor 280,180 300,180
floor 220,170 240,170
floor 120,160 180,160
floor 110,110 300,110
floor 340,100 620,100
ladder 130 110 160
enemy 16 584 18 right 2 10
item ammo5 600 207
)Q3L"},
  {"090", R"Q3L(quagmire3-level 1
name Launch Pad
background 21
tiles 19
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
tiles 9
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
name Big Wheel
background 25
tiles 9
start 50 300
exit 592 170
floor 20,300 110,300
floor 545,170 620,170
floor 445,160 480,160
wheel 215 250 85 3 40 narrow 0
wheel 410 235 85 3 -50 narrow 180
item points 462 157
enemy 3 320 120 right 1 8
)Q3L"},
  {"093", R"Q3L(quagmire3-level 1
name Hall of Fame
background 25
tiles 9
start 40 370
exit 600 80
floor 20,370 120,370
floor 160,365 180,365
floor 220,355 240,355
floor 280,345 300,345
floor 340,345 460,345
floor 500,335 520,335
floor 560,325 620,325
enemy 15 400 313 left 6 -6
ladder 595 225 325
floor 480,225 620,225
floor 420,215 440,215
floor 360,205 380,205
floor 300,205 320,205
floor 240,195 260,195
floor 20,185 200,185
enemy 12 100 153 right 3 3
ladder 30 90 185
floor 20,90 180,90
floor 220,85 240,85
floor 280,80 300,80
floor 340,80 620,80
enemy 5 0 140 right 2 5
enemy 16 584 18 right 2 10
item ammo5 440 342
item ammo5 600 222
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
acid 470 80 3 13
tiles 13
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
enemy 16 584 18 right 2 10
enemy 1 350 290 left 1 20
)Q3L"},
  {"097", R"Q3L(quagmire3-level 1
name Last Light
background 27
tiles 13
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
enemy 13 250 198 right 2 2
)Q3L"},
  {"099", R"Q3L(quagmire3-level 1
name The Twins' Last Stand
background 27
tiles 13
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
tiles 13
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
static const CampaignLevel kTraining[] = {
  {"900", R"Q3L(quagmire3-level 1
name Portal to Portal
background 48
tiles 5
start 160 300
exit 480 300
floor 110,300 530,300
sign 184 300 4 Welcome to training!|Every level works the same way: you beam in at one teleporter, and you leave by the exit teleporter.|Roll with [move]. Stop under the exit's dome and press [action] to beam out.
)Q3L"},
  {"901", R"Q3L(quagmire3-level 1
name Stopping and Turning
background 48
tiles 5
start 70 300
exit 330 300
floor 30,300 610,300
sign 94 300 4 Sammy rolls up to speed, and he needs a moment to stop and a moment to turn round.|Let go of [move] a little before the exit to stop under it. Rolled past? Turn back and try again.
)Q3L"},
  {"902", R"Q3L(quagmire3-level 1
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
sign 94 300 4 Press [jump] to jump. Rolling first carries you further.|Two gaps to cross. Miss one and you land safely below: climb the ladder with [up] to try again.
)Q3L"},
  {"903", R"Q3L(quagmire3-level 1
name Ladders
background 48
tiles 5
start 70 370
exit 560 130
floor 30,370 300,370
floor 200,250 440,250
floor 380,130 610,130
ladder 270 250 370
ladder 410 130 250
sign 94 370 4 Ladders: stand in front of one and hold [up] to climb, or [down] at the top to climb down.|Let go part way and you drop.
)Q3L"},
  {"904", R"Q3L(quagmire3-level 1
name Mind the Drop
background 48
tiles 5
start 70 200
exit 570 370
floor 30,200 250,200
floor 30,370 610,370
ladder 60 200 370
sign 94 200 4 The red bar on the status bar is Sammy's health.|Long falls hurt: more than about twice his height takes health, and a very long fall takes most of it.|The ladder is the safe way down.
)Q3L"},
  {"905", R"Q3L(quagmire3-level 1
name Picking Things Up
background 48
tiles 5
start 60 300
exit 580 300
floor 20,300 620,300
item fullhealth 160 293
item health 300 293
item poison 360 293
item ammo5 450 297
item fuel 520 295
sign 84 300 4 Things to pick up: stand still right over one and press [action] to bend down for it.|Good bottles all look alike, and so do bad ones. These first two are good: they give health back.
sign 332 300 5 Careful: this bottle is the bad kind, and drinking it takes health. Roll past it.
)Q3L"},
  {"906", R"Q3L(quagmire3-level 1
name Lifts
background 47
start 70 300
exit 590 180
floor 30,300 180,300
floor 420,302 520,302
floor 552,182 620,182
floor 20,370 620,370
ladder 48 300 370
lift 300 301 across narrow 1 184 416
lift 536 260 updown narrow 1 181 330
sign 94 300 4 Lifts: roll onto one from a floor level with it, or drop onto it as it passes below you. Stand still and it carries you.|To get off, roll off onto a floor that's a little lower.
)Q3L"},
  {"907", R"Q3L(quagmire3-level 1
name Bars
background 47
start 70 300
exit 570 300
floor 30,300 200,300
floor 440,300 610,300
floor 20,370 620,370
ladder 48 300 370
bar 120 520 245
sign 94 300 4 Bars: jump, and while you're in the air press [action] to put Sammy's arm up. He catches the bar and hangs.|Hanging, [move] moves you along it. [jump] lets go.
)Q3L"},
  {"908", R"Q3L(quagmire3-level 1
name Throwing
background 47
start 70 300
exit 590 300
floor 30,300 610,300
wall 545 200 300 pillar targets
sign 94 300 4 [throw] throws a rock and [aim] aims it higher or lower. The dots on the status bar are your rocks.|Hit all three targets to open the gate.
enemy 34 155 193 right 0 0
enemy 34 263 276 right 0 0
enemy 34 125 270 right 0 0
)Q3L"},
  {"909", R"Q3L(quagmire3-level 1
name Shot Power
background 47
start 60 370
exit 600 370
floor 20,370 620,370
wall 575 270 370 pillar targets
sign 84 370 4 Shot power: hold [power] the way you face as you throw to throw further, or the other way to throw shorter.|Aim a little up with [aim], then light all three targets: one short, one normal, one long.
enemy 34 154 344 right 0 0
enemy 34 253 346 right 0 0
enemy 34 388 346 right 0 0
)Q3L"},
  {"910", R"Q3L(quagmire3-level 1
name Meanies
background 47
start 60 300
exit 590 300
floor 20,300 620,300
sign 84 300 4 Touching most creatures hurts. A rock stuns this red bird for a few seconds: hit it, then roll past.
sign 410 300 5 Spikes spring up on a timer, and touching them is deadly. Wait for them to drop, then go.
enemy 3 260 273 left 1 12
enemy 8 470 297 right 10 25
)Q3L"},
  {"911", R"Q3L(quagmire3-level 1
name Lock and Key
background 50
tiles 3
start 60 300
exit 590 300
floor 20,300 620,300
item key 220 293
wall 460 190 300 pillar locked
sign 84 300 4 A key opens a locked wall. Pick it up with [action]; it shows on the status bar.|Then roll into the locked wall to open it. Each key opens one wall.
)Q3L"},
  {"912", R"Q3L(quagmire3-level 1
name The Code Lock
background 50
tiles 3
start 60 300
exit 590 300
floor 20,300 620,300
wall 470 190 300 pillar
sign 84 300 4 A code lock: press its buttons in the right order to open the wall. Stand under a button and press [action].|The code changes every time. This one is two presses long, so there are only four codes to try. A wrong code just starts it again.
lock 250 300 2 2 1,2 wall 1
)Q3L"},
  {"913", R"Q3L(quagmire3-level 1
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
sign 84 300 4 Sammy has a rotor in his hat, and it runs on fuel: the green bar. Pick up the fuel can first.|[rotor] puts the rotor out. Hold [up] to fly up and [down] to come down, and steer with [move]. Settle on the ledge, then press [rotor] to put it away.
)Q3L"},
  {"914", R"Q3L(quagmire3-level 1
name Trapdoors
background 50
tiles 3
start 60 250
exit 580 250
floor 20,250 620,250 trap=300:seen
floor 20,370 620,370
ladder 40 250 370
sign 84 250 4 This worn patch with two rivets is a trapdoor: it drops open when anything rolls onto it, and stays open.|Jump over it. Some trapdoors are hidden, so watch for floors that look too easy...
)Q3L"},
  {"915", R"Q3L(quagmire3-level 1
name Carousels
background 50
tiles 3
start 65 243
exit 580 243
floor 34,243 184,243
floor 471,243 601,243
floor 20,370 620,370
ladder 48 243 370
wheel 331 246 80 4 20 narrow 0
sign 89 243 4 A carousel's platforms go round and round. Jump onto one, ride it over the top, and jump off on the far side.
)Q3L"},
  {"916", R"Q3L(quagmire3-level 1
name Teleporters
background 50
tiles 3
start 60 300
exit 580 140
floor 20,300 260,300
floor 420,140 620,140
pad 1 200 300
pad 1 470 140
sign 84 300 4 Teleporters inside a level come in pairs. Stand under one's dome and press [action] to beam to its partner.
)Q3L"},
  {"917", R"Q3L(quagmire3-level 1
name Bats and Mines
background 43
tiles 4
start 60 300
exit 590 300
floor 20,300 620,300
floor 180,170 420,170
sign 84 300 4 Bats hang still until you come near, then flutter at you and drain your health while they touch you. One rock knocks a bat down.
sign 400 300 5 Mines explode when they're touched. Hit this one with a rock from a safe distance.
enemy 7 330 176 right 1 1
enemy 9 470 295 right 1 0
)Q3L"},
  {"918", R"Q3L(quagmire3-level 1
name Clear the Way
background 43
tiles 4
start 60 300
exit 590 300
floor 20,300 620,300
floor 160,170 300,170
floor 360,170 500,170
wall 545 190 300 pillar enemies
sign 84 300 4 A gate with a skull opens only when every enemy that can be beaten is gone.|Knock down both bats and the somersaulter, and the way is clear.
enemy 7 230 176 right 1 1
enemy 7 430 176 right 1 1
enemy 1 330 290 right 1 12
)Q3L"},
  {"919", R"Q3L(quagmire3-level 1
name The Ninja Scroll
background 43
tiles 4
start 60 300
exit 570 300
floor 20,300 220,300
floor 340,300 620,300
floor 20,370 620,370
item scroll 130 293
ladder 40 300 370
sign 84 300 4 The scroll turns Sammy into the ninja for 30 seconds. He runs faster, [jump] springs into a long leap, and [throw] kicks and chops.|Press [action] while standing to turn back early.
enemy 3 470 273 left 1 8
)Q3L"},
  {"920", R"Q3L(quagmire3-level 1
name The Scope
background 58
start 60 300
exit 600 300
floor 20,300 620,300
item scope 120 293
wall 575 160 300 pillar targets
sign 84 300 4 The scope shows the path your next rock will take, as red dots, until you leave the level.|Pick it up, then use [aim] and [power] until the dots reach each target.
enemy 34 184 164 right 0 0
enemy 34 373 243 right 0 0
enemy 34 217 279 right 0 0
)Q3L"},
  {"921", R"Q3L(quagmire3-level 1
name The Sniper
background 58
start 380 260
exit 605 370
floor 150,260 400,260
floor 20,370 625,370
item sniper 300 253
wall 580 290 370 pillar targets
sign 404 260 4 The sniper rifle fires rocks dead straight, until you leave the level. Aim it any way you like with [sniperaim]: a laser shows the line.|Light all four targets, then drop down to the exit.
enemy 34 90 120 right 0 0
enemy 34 600 40 right 0 0
enemy 34 545 330 right 0 0
enemy 34 30 236 right 0 0
)Q3L"},
  {"922", R"Q3L(quagmire3-level 1
name Questions
background 58
start 60 300
exit 580 300
floor 20,300 620,300
sign 84 300 4 This pale robot bars the way with a question. Stand next to him, facing him, and press [action] to hear it.|Answer right and he's gone. Answer wrong and he shoots!
enemy 32 330 256 left 1 0 q:What does the red bar on the status bar show?|Health|Fuel|Rocks
)Q3L"},
  {"923", R"Q3L(quagmire3-level 1
name Rising Acid
background 58
acid 470 160 5 6
start 60 370
exit 560 130
floor 20,370 620,370
floor 20,250 400,250
floor 300,130 620,130
ladder 100 250 370
ladder 370 130 250
sign 84 370 4 Rising acid kills at a touch. It waits a few seconds, then starts to climb.|Get up high, fast: the exit is at the top.
)Q3L"},
  {"924", R"Q3L(quagmire3-level 1
name The Red Twin
background 57
tiles 9
start 100 300
exit 590 300
floor 20,300 620,300
wall 30 200 300 pillar
wall 628 200 300 pillar
sign 124 300 4 The red twin moves as your mirror image: roll left and he rolls right. His rocks kill in one hit, and touching him hurts.|Only an electric beam gets rid of him. Roll left until he's between the beam's posts, stop, and wait for it to come on. Then pass it while it's off.
enemy 30 430 256 left 0 0
enemy 4 470 253 right 69 1
)Q3L"},
  {"925", R"Q3L(quagmire3-level 1
name The Blue Hunter
background 57
tiles 9
start 60 300
exit 590 300
floor 20,300 620,300
floor 300,180 620,180
pad 1 200 300
pad 1 330 180
sign 84 300 4 The blue hunter always knows where you are, and one of his rocks kills.|A rock of yours stuns him for a moment. Teleporters are your way to get away: he can't use them.
enemy 31 560 136 left 15 8
)Q3L"},
  {"926", R"Q3L(quagmire3-level 1
name Graduation
background 57
tiles 9
start 60 370
exit 590 130
floor 20,370 250,370
floor 290,370 620,370
floor 360,250 620,250
floor 20,252 180,252
floor 20,130 260,130
floor 440,130 620,130
item ammo5 540 247
item key 110 245
ladder 600 250 370
ladder 40 130 252
lift 270 251 across narrow 1 184 356
wall 380 170 250 pillar targets
wall 520 40 130 pillar locked
bar 200 500 75
sign 84 370 4 Graduation: one last level that uses a bit of everything you've learnt.|You're ready for the real thing. Good luck!
enemy 34 480 180 right 0 0
)Q3L"},
};
static const int kTrainingCount = 27;
