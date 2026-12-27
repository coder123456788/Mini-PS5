/* Mini PS5 homebrew payload: shows a one-line status notification.
 *
 * Original code for this project, built against the public
 * ps5-payload-dev SDK. Read-only: it queries the hardware model
 * name and CPU temperature and displays them. It writes no files,
 * changes no settings and installs nothing.
 *
 * Built and verified off-console only. Not yet run on a retail
 * console; see README.md in this directory.
 */

#include <stddef.h>
#include <string.h>

#include "report.h"
#include "../starter/src/arena.h"
#include "../starter/src/diag.h"

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);
int sceKernelGetHwModelName(char *);
int sceKernelGetCpuTemperature(int *);

int main(void)
{
    /* Cycle 3: payload-side use of the framework arena + diag ring.
     * Caller-owned static storage, no malloc: arena holds the model
     * copy, diag records each query outcome for diagnostics. */
    static unsigned char arena_buf[512];
    static diag_entry_t diag_storage[16];
    arena_t arena;
    diag_t diag;
    char model[64];
    char *model_copy;
    char message[128];
    int cpu_temp_c = -1;
    int rc;
    notify_request_t req;

    arena_init(&arena, arena_buf, sizeof arena_buf);
    diag_init(&diag, diag_storage, 16);

    memset(model, 0, sizeof model);
    rc = sceKernelGetHwModelName(model);
    diag_push(&diag, rc == 0 ? DIAG_INFO : DIAG_WARN, rc, 0,
              "hw model query");
    if (rc != 0)
        model[0] = '\0';
    model_copy = arena_strdup(&arena, model);
    if (model_copy == NULL)
        model_copy = model;
    rc = sceKernelGetCpuTemperature(&cpu_temp_c);
    diag_push(&diag, rc == 0 ? DIAG_INFO : DIAG_WARN, rc, cpu_temp_c,
              "cpu temp query");
    if (rc != 0)
        cpu_temp_c = -1;

    if (mini_ps5_format_report(message, sizeof message,
                               model_copy, cpu_temp_c) < 0)
        return 1;

    memset(&req, 0, sizeof req);
    strncpy(req.message, message, sizeof req.message - 1);
    return sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
}
