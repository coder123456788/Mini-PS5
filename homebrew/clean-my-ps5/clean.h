/* CleanMyPS5 pure logic: blast timing/safety decisions.
 * No console calls here so host tests cover the state machine. */
#ifndef CLEAN_MY_PS5_H
#define CLEAN_MY_PS5_H
#include <stdbool.h>

#define CLEAN_BLAST_SECONDS   60
#define CLEAN_REAPPLY_SECONDS 2
#define CLEAN_BLAST_TARGET_C  30  /* lowest documented threshold range */
#define CLEAN_TEMP_LIMIT_C    95  /* abort above this CPU temperature */
#define CLEAN_TEMP_FAIL_LIMIT 3   /* consecutive failed temp reads */
#define CLEAN_TARGET_MIN_C    30
#define CLEAN_TARGET_MAX_C    91  /* factory value seen on 13.60 */

typedef enum {
    CLEAN_CONTINUE,
    CLEAN_NOTIFY_HALFWAY,
    CLEAN_DONE,
    CLEAN_ABORT_TEMP,
    CLEAN_ABORT_SENSOR
} clean_action_t;

/* A read-back original target is only trusted inside this range. */
bool clean_target_plausible(int target_c);
/* Never blast/restore above the original target. */
int clean_clamp_target(int wanted_c, int original_c);
/* Decide at each re-apply tick. halfway_notified prevents repeats. */
clean_action_t clean_decide(int elapsed_s, int cpu_c, bool temp_ok,
                            int temp_fail_streak, bool halfway_notified);
#endif
