#include "clean.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    assert(clean_target_plausible(91));
    assert(clean_target_plausible(30));
    assert(!clean_target_plausible(29));
    assert(!clean_target_plausible(92));
    assert(!clean_target_plausible(0));
    /* blast target never above original, never below documented min */
    assert(clean_clamp_target(30, 91) == 30);
    assert(clean_clamp_target(30, 30) == 30);
    assert(clean_clamp_target(20, 91) == 30);
    assert(clean_clamp_target(85, 70) == 70);
    /* timing */
    assert(clean_decide(0, 60, true, 0, false) == CLEAN_CONTINUE);
    assert(clean_decide(28, 60, true, 0, false) == CLEAN_CONTINUE);
    assert(clean_decide(30, 60, true, 0, false) == CLEAN_NOTIFY_HALFWAY);
    assert(clean_decide(32, 60, true, 0, true) == CLEAN_CONTINUE);
    assert(clean_decide(60, 60, true, 0, true) == CLEAN_DONE);
    assert(clean_decide(120, 60, true, 0, true) == CLEAN_DONE);
    /* safety aborts beat timing */
    assert(clean_decide(10, 96, true, 0, false) == CLEAN_ABORT_TEMP);
    assert(clean_decide(60, 96, true, 0, true) == CLEAN_ABORT_TEMP);
    assert(clean_decide(10, 95, true, 0, false) == CLEAN_CONTINUE);
    assert(clean_decide(10, -1, false, 2, false) == CLEAN_CONTINUE);
    assert(clean_decide(10, -1, false, 3, false) == CLEAN_ABORT_SENSOR);
    puts("clean-my-ps5 tests passed");
    return 0;
}
