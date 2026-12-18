# Located addresses (PCSB00118, EU)

Base address 0x81000000, code segment at file offset 0x1000.

    0x810C8E04  ActionSquatStill
    0x810C89F8  transition into crouch
    0x810C941A  crawling
    0x810C6F8A  standing / walking
    0x810EFDEC  PlayerSetMotion
    0x810AF58C  PlayerStatusCheck
    0x810AF5AC  PlayerStatusSet (4 arguments)
    0x810EF72C  Snake initialisation
    0x814D8720  archive mount (app0 / ux0:data fallback)
    0x814DFBEA  Mtar magic check

## Struct offsets

    plWork+0x30  action (function pointer)
    plWork+0x34  motion (low 16 bits)
    plWork+0x36  motion (high 16 bits)
    plWork+0x3c  flag
    work+0x98    pointer to Snake's mtar

## Motion-IDs

    0   Stand
    3   StandMoveSlow
    4   StandMoveStalk
    9   Ground
    11  crouch idle
    12  crawling
    13  crouch with stick input
    199 SquatMove (appended, from 3DS index 206)

## Mount points

    /bp       mgs3_misc_eu.psp2arc, bootloader
    /archive  mgs3_eu.psp2arc
