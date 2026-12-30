/* CleanMyPS5 app service: home-screen tile + web UI + 60-second
 * maximum-fan blast to blow dust out, then the original fan
 * temperature threshold is restored.
 *
 * App form: on startup this payload installs its own tile (Media
 * tab, title CLMP00001, deeplink to http://127.0.0.1:8851/) using
 * the same deeplink shortcut mechanism Payload Manager / Mini PS5
 * Store use, then serves the CleanMyPS5 UI on port 8851. Tapping
 * the tile opens the UI in the console browser; the big button
 * starts the blast. Keep this payload running (autoload it) or
 * the tile page will not load. pkg-source/ holds the same tile as
 * an installable .pkg source tree.
 *
 * Why not a native sandboxed shell app like PS5CLEAN/Breeze? Those
 * shells are built with an external native-app boilerplate; that
 * route is pending review here, and a sandboxed app cannot touch
 * /dev/icc_fan itself anyway - it would still start this service
 * ELF via elfldr. The deeplink tile + privileged service is the
 * working equivalent with only Mini PS5 code.
 *
 * Fan threshold API (documented facts, no upstream code copied):
 * /dev/icc_fan, 28-byte buffer, target Celsius in byte 5; GET ioctl
 * 0xC01C8F08, SET ioctl 0xC01C8F07, as documented by
 * phantomptr/ps5upload (payload/include/fan_servo.h) and used by
 * Phynix88/ps5-hass-payload and owendswang/ps5-fan-control
 * (threshold range 30-90 C, fan duty via sceKernelGetCurrentFanDuty).
 * Blast target 30 C, lowest documented in-range value.
 *
 * Safety: if the original target cannot be read back plausibly, the
 * blast does not start. Blast target never above original. Restore
 * on completion, abort and error. One blast at a time. Close other
 * fan-control payloads first. */
#include "clean.h"
#include "icon0.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <ps5/kernel.h>

#define FAN_DEVICE     "/dev/icc_fan"
#define FAN_BUF_LEN    28
#define FAN_TARGET_OFF 5
#define FAN_IOCTL_GET  0xC01C8F08UL
#define FAN_IOCTL_SET  0xC01C8F07UL
#define LOG_DIR        "/data/clean-my-ps5"
#define LOG_PATH       LOG_DIR "/clean.log"
#define UI_PORT        8851
#define TILE_ID        "CLMP00001"

typedef struct { char useless1[45]; char message[3075]; } notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);
int sceKernelGetCpuTemperature(int *out_celsius);
int sceKernelGetCurrentFanDuty(uint16_t *out_duty, void *scratch);
int sceAppInstUtilInitialize(void);
int sceAppInstUtilTerminate(void);
int sceAppInstUtilAppInstallAll(void *);

static void notify(const char *fmt, ...)
{
    notify_request_t req;
    va_list ap;
    memset(&req, 0, sizeof req);
    va_start(ap, fmt);
    vsnprintf(req.message, sizeof req.message, fmt, ap);
    va_end(ap);
    sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
}

static void logline(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    mkdir(LOG_DIR, 0777);
    FILE *f = fopen(LOG_PATH, "a");
    if (!f)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    fprintf(f, "%lld %s\n", (long long)time(NULL), buf);
    fclose(f);
}

static int fan_ioctl(unsigned long req, uint8_t buf[FAN_BUF_LEN])
{
    int fd = open(FAN_DEVICE, O_RDONLY, 0);
    if (fd < 0)
        return -1;
    int rc = ioctl(fd, req, buf);
    int e = errno;
    close(fd);
    errno = e;
    return rc < 0 ? -1 : 0;
}

static int fan_get_target(void)
{
    uint8_t buf[FAN_BUF_LEN] = {0};
    if (fan_ioctl(FAN_IOCTL_GET, buf) != 0)
        return -1;
    return buf[FAN_TARGET_OFF];
}

static bool fan_set_target(int target_c)
{
    uint8_t buf[FAN_BUF_LEN] = {0};
    buf[FAN_TARGET_OFF] = (uint8_t)target_c;
    return fan_ioctl(FAN_IOCTL_SET, buf) == 0;
}

static int fan_duty_percent(void)
{
    uint16_t raw = 0;
    uint8_t scratch[64] = {0};
    if (sceKernelGetCurrentFanDuty(&raw, scratch) != 0)
        return -1;
    int pct = raw / 10;
    return pct > 100 ? 100 : pct;
}

/* Blast state shared with the HTTP thread. */
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static bool g_blasting;
static int g_seconds_left;
static int g_original_c = -1;
static char g_last_result[128] = "not run yet this session";

static void set_state(bool blasting, int left, const char *result)
{
    pthread_mutex_lock(&g_lock);
    g_blasting = blasting;
    g_seconds_left = left;
    if (result)
        snprintf(g_last_result, sizeof g_last_result, "%s", result);
    pthread_mutex_unlock(&g_lock);
}

static void *blast_thread(void *arg)
{
    (void)arg;
    char msg[128];
    int original = fan_get_target();
    if (!clean_target_plausible(original)) {
        logline("abort: original target unreadable/implausible (%d, errno %d)",
                original, errno);
        notify("CleanMyPS5: cannot read fan target, not starting");
        set_state(false, 0, "aborted: fan target unreadable");
        return NULL;
    }
    pthread_mutex_lock(&g_lock);
    g_original_c = original;
    pthread_mutex_unlock(&g_lock);
    int blast = clean_clamp_target(CLEAN_BLAST_TARGET_C, original);
    int cpu = -1;
    bool temp_ok = sceKernelGetCpuTemperature(&cpu) == 0;
    logline("start: original=%dC blast=%dC cpu=%s%dC duty=%d%%",
            original, blast, temp_ok ? "" : "?", temp_ok ? cpu : -1,
            fan_duty_percent());
    if (!fan_set_target(blast)) {
        logline("abort: set blast target failed (errno %d)", errno);
        notify("CleanMyPS5: fan control refused, not starting");
        set_state(false, 0, "aborted: fan control refused");
        return NULL;
    }
    notify("CleanMyPS5: fan blast 60s");
    set_state(true, CLEAN_BLAST_SECONDS, NULL);

    bool halfway = false;
    int fail_streak = 0;
    const char *end_reason = "done";
    for (int elapsed = 0;; elapsed += CLEAN_REAPPLY_SECONDS) {
        sleep(CLEAN_REAPPLY_SECONDS);
        int t = elapsed + CLEAN_REAPPLY_SECONDS;
        cpu = -1;
        temp_ok = sceKernelGetCpuTemperature(&cpu) == 0;
        fail_streak = temp_ok ? 0 : fail_streak + 1;
        clean_action_t act = clean_decide(t, cpu, temp_ok, fail_streak,
                                          halfway);
        logline("t=%ds cpu=%s%dC duty=%d%%", t, temp_ok ? "" : "?", 
                temp_ok ? cpu : -1, fan_duty_percent());
        int left = CLEAN_BLAST_SECONDS - t;
        set_state(true, left < 0 ? 0 : left, NULL);
        if (act == CLEAN_ABORT_TEMP) { end_reason = "abort: cpu too hot"; break; }
        if (act == CLEAN_ABORT_SENSOR) { end_reason = "abort: temp sensor"; break; }
        if (act == CLEAN_DONE)
            break;
        if (act == CLEAN_NOTIFY_HALFWAY) {
            halfway = true;
            notify("CleanMyPS5: 30s left");
        }
        if (!fan_set_target(blast))
            logline("warn: re-apply failed at t=%ds (errno %d)", t, errno);
    }

    bool restored = fan_set_target(original);
    int readback = fan_get_target();
    logline("end: %s restored=%s original=%dC readback=%dC duty=%d%%",
            end_reason, restored ? "yes" : "FAILED", original, readback,
            fan_duty_percent());
    if (restored) {
        notify("CleanMyPS5: done, fan target restored to %dC", original);
        snprintf(msg, sizeof msg, "%s, target restored to %dC",
                 end_reason, original);
    } else {
        notify("CleanMyPS5: WARNING restore failed, target may stay low");
        snprintf(msg, sizeof msg, "%s, RESTORE FAILED (reboot resets)",
                 end_reason);
    }
    set_state(false, 0, msg);
    return NULL;
}

/* Home-screen tile (deeplink shortcut, same mechanism as Mini PS5
 * Store): writes /user/app/CLMP00001/sce_sys/{param.json,icon0.png}
 * and registers the title; tile opens the UI in console browser. */
static const char TILE_PARAM_JSON[] =
    "{\n"
    "    \"titleId\": \"CLMP00001\",\n"
    "    \"applicationCategoryType\": 65536,\n"
    "    \"deeplinkUri\": \"http://127.0.0.1:8851/\",\n"
    "    \"localizedParameters\": {\n"
    "        \"defaultLanguage\": \"en-US\",\n"
    "        \"en-US\": { \"titleName\": \"CleanMyPS5\" }\n"
    "    }\n"
    "}\n";

static int write_file(const char *path, const void *data, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    int ok = fwrite(data, 1, len, f) == len;
    return fclose(f) == 0 && ok ? 0 : -1;
}

static void install_tile(void)
{
    mkdir("/user/app/" TILE_ID, 0755);
    mkdir("/user/app/" TILE_ID "/sce_sys", 0755);
    if (write_file("/user/app/" TILE_ID "/sce_sys/param.json",
                   TILE_PARAM_JSON, sizeof(TILE_PARAM_JSON) - 1) != 0 ||
        write_file("/user/app/" TILE_ID "/sce_sys/icon0.png",
                   CLEAN_ICON_PNG, CLEAN_ICON_PNG_LEN) != 0) {
        logline("warn: tile files failed (errno %d)", errno);
        notify("CleanMyPS5: tile files failed");
        return;
    }
    if (sceAppInstUtilInitialize() != 0) {
        logline("warn: tile register init failed");
        notify("CleanMyPS5: tile register init failed");
        return;
    }
    int (*install_title_dir)(const char *, const char *, void *) = NULL;
    uint32_t handle = 0;
    if (!kernel_dynlib_handle(-1, "libSceAppInstUtil.sprx", &handle))
        install_title_dir = (void *)kernel_dynlib_resolve(-1, handle,
                                                           "Wudg3Xe3heE");
    int rc = install_title_dir
        ? install_title_dir(TILE_ID, "/user/app/", NULL)
        : sceAppInstUtilAppInstallAll(NULL);
    sceAppInstUtilTerminate();
    logline("tile register rc=%d", rc);
    notify(rc == 0 ? "CleanMyPS5 tile ready (Media tab)"
                   : "CleanMyPS5: tile register failed");
}

static const char INDEX_HTML[] =
    "<!doctype html><html><head><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>CleanMyPS5</title><style>"
    "body{background:#0b1020;color:#e8ecf8;font-family:system-ui,sans-serif;"
    "margin:0;padding:32px;text-align:center}h1{font-size:40px}"
    "#count{font-size:96px;font-weight:700;margin:16px 0}"
    "#state{color:#9fb0d8;font-size:18px;min-height:24px}"
    "button{background:#2f6bff;color:#fff;border:0;border-radius:14px;"
    "padding:20px 48px;font-size:26px;cursor:pointer;margin-top:20px}"
    "button:disabled{background:#26325c;color:#9fb0d8}"
    ".warn{color:#ffb86b;font-size:15px;margin-top:24px}"
    "</style></head><body><h1>CleanMyPS5</h1>"
    "<div id=count>--</div><div id=state>checking...</div>"
    "<button id=btn onclick=blast()>BLAST FAN 60s</button>"
    "<p class=warn>Close other fan-control payloads first. "
    "Fan target auto-restores after 60s.</p><script>"
    "async function tick(){try{const s=await(await fetch('/status')).json();"
    "count.textContent=s.blasting?s.seconds_left+'s':'ready';"
    "state.textContent=s.blasting?('blasting - CPU '+s.cpu_c+'C, fan '+"
    "s.duty_pct+'%'):('last: '+s.last_result+' - CPU '+s.cpu_c+'C, fan '+"
    "s.duty_pct+'%');btn.disabled=s.blasting;}catch(e){"
    "state.textContent='service unreachable';}}"
    "async function blast(){btn.disabled=true;"
    "await fetch('/blast',{method:'POST'});tick();}"
    "tick();setInterval(tick,1000);</script></body></html>";

static void send_resp(int c, const char *type, const char *body)
{
    char hdr[256];
    int n = snprintf(hdr, sizeof hdr,
        "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
        "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
        type, strlen(body));
    (void)!write(c, hdr, n);
    (void)!write(c, body, strlen(body));
}

int main(void)
{
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { notify("CleanMyPS5: socket failed"); return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(UI_PORT);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(srv, (struct sockaddr *)&a, sizeof a) < 0 || listen(srv, 8) < 0) {
        notify("CleanMyPS5: port 8851 unavailable (already running?)");
        logline("abort: bind/listen 8851 failed (errno %d)", errno);
        return 1;
    }
    install_tile();
    logline("service ready on port %d", UI_PORT);
    notify("CleanMyPS5 ready - open the tile (Media tab)");
    for (;;) {
        int c = accept(srv, NULL, NULL);
        if (c < 0) continue;
        char req[4096] = {0};
        ssize_t r = read(c, req, sizeof req - 1);
        if (r <= 0) { close(c); continue; }
        char method[8] = {0}, path[512] = {0};
        sscanf(req, "%7s %511s", method, path);
        if (strcmp(path, "/") == 0) {
            send_resp(c, "text/html", INDEX_HTML);
        } else if (strcmp(path, "/status") == 0) {
            int cpu = -1;
            sceKernelGetCpuTemperature(&cpu);
            char body[512];
            pthread_mutex_lock(&g_lock);
            snprintf(body, sizeof body,
                "{\"blasting\":%s,\"seconds_left\":%d,\"cpu_c\":%d,"
                "\"duty_pct\":%d,\"last_result\":\"%s\"}",
                g_blasting ? "true" : "false", g_seconds_left, cpu,
                fan_duty_percent(), g_last_result);
            pthread_mutex_unlock(&g_lock);
            send_resp(c, "application/json", body);
        } else if (strcmp(path, "/blast") == 0 &&
                   strcmp(method, "POST") == 0) {
            pthread_mutex_lock(&g_lock);
            bool busy = g_blasting;
            if (!busy) { g_blasting = true; g_seconds_left = CLEAN_BLAST_SECONDS; }
            pthread_mutex_unlock(&g_lock);
            if (busy) {
                send_resp(c, "application/json",
                          "{\"ok\":false,\"error\":\"already_blasting\"}");
            } else {
                pthread_t th;
                if (pthread_create(&th, NULL, blast_thread, NULL) == 0) {
                    pthread_detach(th);
                    send_resp(c, "application/json", "{\"ok\":true}");
                } else {
                    set_state(false, 0, "aborted: thread create failed");
                    send_resp(c, "application/json",
                              "{\"ok\":false,\"error\":\"thread_failed\"}");
                }
            }
        } else {
            send_resp(c, "application/json",
                      "{\"ok\":false,\"error\":\"not_found\"}");
        }
        close(c);
    }
    return 0;
}
