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

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);
int sceKernelGetHwModelName(char *);
int sceKernelGetCpuTemperature(int *);

int main(void)
{
    char model[64];
    char message[128];
    int cpu_temp_c = -1;
    notify_request_t req;

    memset(model, 0, sizeof model);
    if (sceKernelGetHwModelName(model) != 0)
        model[0] = '\0';
    if (sceKernelGetCpuTemperature(&cpu_temp_c) != 0)
        cpu_temp_c = -1;

    if (mini_ps5_format_report(message, sizeof message,
                               model, cpu_temp_c) < 0)
        return 1;

    memset(&req, 0, sizeof req);
    strncpy(req.message, message, sizeof req.message - 1);
    return sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
}
