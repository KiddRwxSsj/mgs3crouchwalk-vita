#ifndef MGS3CW_PACE_H
#define MGS3CW_PACE_H

enum gait { IDLE, STALK, WALK };

static inline enum gait next_gait(enum gait previous, int strength, int shoulder)
{
    /* Separate thresholds prevent oscillation near the boundary. */
    if (strength < (previous == IDLE ? 40 : 24)) return IDLE;
    if (shoulder || strength < (previous == STALK ? 158 : 140)) return STALK;
    return WALK;
}
#endif
