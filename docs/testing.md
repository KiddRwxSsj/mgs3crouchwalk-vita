# Testing

## Host tests

Run `make test` with Python 3, Make and a C11 compiler. The tests use
synthetic archive data and simulated stick values. They also check that wrong,
encrypted and cut short archives are reported. No game files are required.

## Gameplay checks

Use a separate Vita3K profile with a save in Dremuchij South. Start each
comparison from the same save. First run without the plugin to confirm
that pushing the stick from a crouch normally triggers crawling.

| Check | Expected result |
| --- | --- |
| Hold Cross for 1.5 seconds, release for one second, then move | Snake stays prone and crawls |
| Tap Cross from prone and move | Snake walks crouched |
| Hold L while moving, then release L | A slow, quiet gait changes to a faster gait with alternating steps |
| Release the stick for several seconds | Snake remains crouched |
| Change direction on a slope | Snake turns without entering the prone action |
| Tap Cross from crouch and run | Standing movement remains available |

The EU 1.00 build passed the movement sequence in Vita3K+ 755 with keyboard
input. Captured audio and contact flags confirmed footstep events during
normal crouch walking and none during the quiet cycle. The L test used
the same stick magnitude for both gaits.

Partial stick input has automated threshold tests only. Physical hardware,
enemy reactions, steep terrain and wall transitions need further testing.
