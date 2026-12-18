#include <assert.h>
#include "pace.h"

int main(void)
{
    assert(next_gait(IDLE, 0, 1) == IDLE);
    assert(next_gait(IDLE, 39, 0) == IDLE);
    assert(next_gait(IDLE, 70, 0) == STALK);
    assert(next_gait(STALK, 145, 0) == STALK);
    assert(next_gait(STALK, 158, 0) == WALK);
    assert(next_gait(WALK, 145, 0) == WALK);
    assert(next_gait(WALK, 128, 0) == STALK);
    assert(next_gait(WALK, 255, 1) == STALK);
    assert(next_gait(STALK, 255, 0) == WALK);
    assert(next_gait(STALK, 23, 1) == IDLE);
    return 0;
}
