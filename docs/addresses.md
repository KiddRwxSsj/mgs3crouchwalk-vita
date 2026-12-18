# Located addresses (PCSB00118, EU 1.00)

MGS3.self loads as module "main" with segment 0 at 0x81000000 (size 0x99CD44)
and segment 1 at 0x8199D000. All function addresses below are Thumb entry
points checked against a runtime dump of segment 0.

## Player actions (plWork+0x30 holds address | 1)

    0x810C6F8A  standing / walking
    0x810C7E70  crouch idle (entered by Cross from standing)
    0x810C89F8  transition to prone (slot 9)
    0x810C8E04  prone idle (sets PL_F_GROUND)
    0x810C941A  crawling
    0x810C8BB6  transition out of prone (slot 10)
    0x810C9C72  prone turn

## Helpers

    0x810EFDEC  slot (0-14) to packed motion ID lookup
    0x810AFAEC  set status flags, variadic, -1 terminated
    0x810AF58C  status bit test (table 0x822F5130 + 0x1C)
    0x810AF5AC  any-of status check, variadic, -1 terminated
    0x810B1814  crawl gate (work, mode): crawl is 0 for mode -1, 3 for mode 1
    0x810B3290  motion layer end, called before action switches
    0x810EF72C  Snake initialisation (not re-verified)
    0x814DFBD8  Mtar lookup by name hash
    0x814D8720  archive mount (app0 / ux0:data fallback, not re-verified)

## Struct offsets

    plWork+0x30  action (function pointer)
    plWork+0x34  packed motion, low half
    plWork+0x36  packed motion, high half
    plWork+0x3c  flags (0x10 prone request in crouch idle)
    plWork+0x40  action frame counter, reset on switch
    plWork+0x38  playback rate (float)
    plWork+0x60  threshold for entering prone from crouch
    plWork+0x62  Cross hold counter (signed)
    work+0x2520  processed stick magnitude
    work+0x2528  held buttons
    work+0x2522  stick direction
    work+0x13a   facing direction

## Motion IDs

Packed slot values hold two motion IDs (low and high 16 bits; 0x4000 and
0x0400 are flags). A motion ID n selects MTAR entry n-1.

    slot 9   0x440D000F  lower to prone
    slot 11  0x440A000C  prone idle
    ID 200   0x000000C8  appended SquatMove (MTAR entry 199)
    ID 201   0x000000C9  quiet crouch walk (MTAR entry 200)

## Mount points

    /bp       mgs3_misc_eu.psp2arc
    /archive  mgs3_eu.psp2arc
    /cw       ux0:data/mgs3cw.psp2arc (this mod)
