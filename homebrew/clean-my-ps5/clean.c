#include "clean.h"

bool clean_target_plausible(int target_c)
{
    return target_c >= CLEAN_TARGET_MIN_C && target_c <= CLEAN_TARGET_MAX_C;
}

int clean_clamp_target(int wanted_c, int original_c)
{
    if (wanted_c < CLEAN_TARGET_MIN_C)
        wanted_c = CLEAN_TARGET_MIN_C;
    if (clean_target_plausible(original_c) && wanted_c > original_c)
        wanted_c = original_c;
    return wanted_c;
}

clean_action_t clean_decide(int elapsed_s, int cpu_c, bool temp_ok,
                            int temp_fail_streak, bool halfway_notified)
{
    if (temp_ok && cpu_c > CLEAN_TEMP_LIMIT_C)
        return CLEAN_ABORT_TEMP;
    if (!temp_ok && temp_fail_streak >= CLEAN_TEMP_FAIL_LIMIT)
        return CLEAN_ABORT_SENSOR;
    if (elapsed_s >= CLEAN_BLAST_SECONDS)
        return CLEAN_DONE;
    if (elapsed_s >= CLEAN_BLAST_SECONDS / 2 && !halfway_notified)
        return CLEAN_NOTIFY_HALFWAY;
    return CLEAN_CONTINUE;
}
