/* Mini PS5 Store backend payload (port 8847): catalog/queue/health
 * JSON plus download+install for native Store integration.
 * Download uses SceHttp2 (http/https, API shape from the pinned
 * ps5-payload-dev SDK http2_get sample); bytes stream to a file
 * under /data/mini-ps5-store/ while the core verifies SHA-256,
 * then install dispatch goes to PKG Manager fork :8844 (.pkg) or
 * Payload Manager :8084 (.elf launch). Daemon handling is a
 * detect-only probe of the documented app-jailbreak IPC port
 * 9028 (etaHEN/nexHEN family): connect+close, no command sent,
 * never requests unsandboxing. No credential patching. */
#include "store_backend.h"
#define SB_PORT 8847 /* moved from 8846: hung old instance holds it, processes all named payload.elf */
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
extern void sceKernelSendNotificationRequest(int, void *, size_t, int);
static void notify(const char *m) {
    static struct { char pad[45]; char msg[3075]; } r;
    memset(&r, 0, sizeof r); snprintf(r.msg, sizeof r.msg, "%s", m);
    sceKernelSendNotificationRequest(0, &r, sizeof r, 0);
}
/* Stage log: /data/mini-ps5-store/backend.log (append). Console
 * test 2026-12-28: port 8846 unavailable, no stage info, so every
 * startup stage now notifies + logs with errno. */
static void blog(const char *stage) {
    mkdir("/data/mini-ps5-store", 0755);
    FILE *f = fopen("/data/mini-ps5-store/backend.log", "a");
    if (f) { fprintf(f, "%s errno=%d\n", stage, errno); fclose(f); }
}
static void stage(const char *m) { blog(m); notify(m); }
/* SceHttp2 (SDK sample http2_get declarations). */
int sceNetInit(void);
int sceNetPoolCreate(const char *, int, int);
int sceNetPoolDestroy(int);
int sceSslInit(size_t);
int sceSslTerm(int);
int sceHttp2Init(int, int, size_t, int);
int sceHttp2Term(int);
int sceHttp2CreateTemplate(int, const char *, int, int);
int sceHttp2DeleteTemplate(int);
int sceHttp2CreateRequestWithURL(int, const char *, const char *, uint64_t);
int sceHttp2DeleteRequest(int);
int sceHttp2SendRequest(int, const void *, size_t);
int sceHttp2GetStatusCode(int, int *);
int sceHttp2ReadData(int, void *, size_t);
int sceHttp2SetAutoRedirect(int, int);

static int g_net = -1, g_ssl = -1, g_http = -1;
static void set_detail(char *d, size_t cap, const char *stage, int rc) {
    if (d && cap) snprintf(d, cap, "%s=0x%08x", stage, (unsigned)rc);
    char m[160];
    snprintf(m, sizeof m, "Mini PS5 Store backend download %s=0x%08x errno=%d",
             stage, (unsigned)rc, errno);
    blog(m);
}
static int http2_ensure(char *detail, size_t detail_cap) {
    if (g_http >= 0) return 0;
    int rc = sceNetInit();
    /* Already-initialised is not fatal: pool creation is the test. */
    if (rc) set_detail(detail, detail_cap, "net_init", rc);
    g_net = sceNetPoolCreate("mini_ps5_store_backend", 32 * 1024, 0);
    if (g_net < 0) { set_detail(detail, detail_cap, "net_pool", g_net); return -1; }
    g_ssl = sceSslInit(256 * 1024);
    if (g_ssl < 0) { set_detail(detail, detail_cap, "ssl_init", g_ssl); return -1; }
    g_http = sceHttp2Init(g_net, g_ssl, 256 * 1024, 1);
    if (g_http < 0) { set_detail(detail, detail_cap, "http2_init", g_http); return -1; }
    if (detail && detail_cap) detail[0] = 0;
    return 0;
}
static sb_status tx_download(void *ctx, const char *url, sb_sink sink,
                             void *sink_ctx, long *http_status,
                             char *detail, size_t detail_cap) {
    (void)ctx; *http_status = 0;
    if (detail && detail_cap) detail[0] = 0;
    if (http2_ensure(detail, detail_cap)) return SB_ERR_TRANSPORT;
    int tmpl = sceHttp2CreateTemplate(g_http, "mini-ps5-store-backend/0.2",
                                      3, 1);
    if (tmpl < 0) { set_detail(detail, detail_cap, "template", tmpl); return SB_ERR_TRANSPORT; }
    sceHttp2SetAutoRedirect(tmpl, 1); /* best effort: follow 3xx */
    int req = sceHttp2CreateRequestWithURL(tmpl, "GET", url, 0);
    if (req < 0) {
        set_detail(detail, detail_cap, "request", req);
        sceHttp2DeleteTemplate(tmpl); return SB_ERR_TRANSPORT;
    }
    sb_status st = SB_OK;
    int status = 0, rc;
    if ((rc = sceHttp2SendRequest(req, NULL, 0)) != 0) {
        set_detail(detail, detail_cap, "send", rc); st = SB_ERR_TRANSPORT;
    } else if ((rc = sceHttp2GetStatusCode(req, &status)) != 0) {
        set_detail(detail, detail_cap, "status", rc); st = SB_ERR_TRANSPORT;
    }
    *http_status = status;
    if (st == SB_OK && status == 200) {
        unsigned char buf[16384]; int n = 0;
        while ((n = sceHttp2ReadData(req, buf, sizeof buf)) > 0)
            if (sink(sink_ctx, buf, (size_t)n)) {
                set_detail(detail, detail_cap, "sink", -1);
                st = SB_ERR_TRANSPORT; break;
            }
        if (n < 0 && st == SB_OK) {
            set_detail(detail, detail_cap, "read", n);
            st = SB_ERR_TRANSPORT;
        }
    } else if (st == SB_OK) {
        /* Non-200 (e.g. catalog ELF not uploaded yet -> 404): core
         * reports download_http_<status>; log it here too. */
        char m[160];
        snprintf(m, sizeof m, "Mini PS5 Store backend download http=%d %s",
                 status, url);
        blog(m);
    }
    sceHttp2DeleteRequest(req);
    sceHttp2DeleteTemplate(tmpl);
    return st;
}
/* Local dispatch POST over a plain socket (127.0.0.1 APIs). */
static sb_status tx_post(void *ctx, const sb_request *req, const char *body,
                         char *resp, size_t resp_cap, long *http_status) {
    (void)ctx; *http_status = 0;
    if (resp && resp_cap) resp[0] = 0;
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return SB_ERR_TRANSPORT;
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_len = sizeof a; a.sin_family = AF_INET;
    a.sin_port = htons((unsigned short)req->port);
    a.sin_addr.s_addr = htonl(0x7f000001);
    if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) {
        close(s); return SB_ERR_TRANSPORT;
    }
    char head[1024];
    int n = snprintf(head, sizeof head,
        "%s %s HTTP/1.1\r\nHost: 127.0.0.1\r\n%s"
        "Content-Type: application/json\r\nContent-Length: %zu\r\n"
        "Connection: close\r\n\r\n",
        req->method, req->path,
        req->port == 8084 ? "X-PLDMGR-Request: 1\r\n" : "",
        body ? strlen(body) : 0);
    if (send(s, head, (size_t)n, 0) != n ||
        (body && *body && send(s, body, strlen(body), 0) !=
                              (ssize_t)strlen(body))) {
        close(s); return SB_ERR_TRANSPORT;
    }
    size_t cap = 16384, len = 0;
    char *buf = malloc(cap);
    if (!buf) { close(s); return SB_ERR_TRANSPORT; }
    ssize_t r;
    while (len + 1 < cap && (r = recv(s, buf + len, cap - len - 1, 0)) > 0)
        len += (size_t)r;
    close(s); buf[len] = 0;
    long status = 0;
    if (sscanf(buf, "HTTP/%*s %ld", &status) != 1) {
        free(buf); return SB_ERR_TRANSPORT;
    }
    *http_status = status;
    char *b = strstr(buf, "\r\n\r\n");
    if (b && resp && resp_cap) snprintf(resp, resp_cap, "%s", b + 4);
    free(buf);
    return SB_OK;
}
static int file_sink(void *ctx, const unsigned char *data, size_t len) {
    return fwrite(data, 1, len, (FILE *)ctx) == len ? 0 : -1;
}
static const char *CATALOG_JSON =
 "{\"payloads\":["
 "{\"id\":\"mini-ps5-diagnostics\",\"name\":\"Mini PS5 Diagnostics\","
 "\"version\":\"v0.1.0\",\"filename\":\"mini-ps5-payload.elf\","
 "\"url\":\"https://raw.githubusercontent.com/coder123456788/Mini-PS5/main/payload-repo/mini-ps5-payload.elf\","
 "\"checksum\":\"e36166248d23cc270e6639d8b581ea819ea829088823d60885742718f08fde54\"},"
 "{\"id\":\"pkg-manager-mini\",\"name\":\"PKG Manager (Mini PS5 fork)\","
 "\"version\":\"v1.5.1-mini1\",\"filename\":\"pkg-manager-mini.elf\","
 "\"url\":\"https://raw.githubusercontent.com/coder123456788/Mini-PS5/main/payload-repo/pkg-manager-mini.elf\","
 "\"checksum\":\"240db8524a5b02a18c4b7066dea8e08a47aa021d4669300d1b4005416fb70679\"},"
 "{\"id\":\"mini-ps5-store\",\"name\":\"Mini PS5 Store\","
 "\"version\":\"v0.2.0\",\"filename\":\"mini-ps5-store.elf\","
 "\"url\":\"https://raw.githubusercontent.com/coder123456788/Mini-PS5/main/payload-repo/mini-ps5-store.elf\","
 "\"checksum\":\"b062bcae94a3e04f3be57b351ed01ca9a7c1d5597b8a68c165eb8a494188776c\"}]}";
static int valid_id(const char *id) {
    if (!id || !*id) return 0;
    for (const char *p = id; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') ||
              *p == '-')) return 0;
    return 1;
}
static int safe_filename(const char *f) {
    if (!f || !*f || strstr(f, "..")) return 0;
    for (const char *p = f; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '-' || *p == '_' ||
              *p == '.')) return 0;
    return 1;
}
int sceNetCtlInit(void);
/* Detect-only daemon probe callbacks (see store_backend.h). */
static int probe_port_open(void *ctx, int port) {
    (void)ctx;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct timeval tv = { 1, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    struct sockaddr_in a = {0};
    a.sin_len = sizeof a; a.sin_family = AF_INET;
    a.sin_port = htons((unsigned short)port);
    a.sin_addr.s_addr = htonl(0x7f000001); /* 127.0.0.1 */
    int rc = connect(fd, (struct sockaddr *)&a, sizeof a);
    close(fd); /* no bytes sent: presence check only */
    return rc == 0 ? 1 : 0;
}
static int probe_path_exists(void *ctx, const char *path) {
    (void)ctx; struct stat st; return stat(path, &st) == 0;
}
int main(void) {
    /* Static, not stack: catalog+queue+buffers are ~60KB, which can
     * overflow a payload main-thread stack before bind. */
    static sb_catalog cat; static sb_queue q;
    signal(SIGPIPE, SIG_IGN); /* browser disconnect must not kill us */
    stage("Mini PS5 Store backend: starting");
    sb_catalog_parse(&cat, CATALOG_JSON);
    memset(&q, 0, sizeof q);
    static sb_daemon_probe probe = { probe_port_open,
                                     probe_path_exists, NULL, -1, -1 };
    sb_daemon_iface daemon = sb_probe_daemon_iface(&probe);
    sb_transport tx = { tx_download, tx_post, NULL };
    sceNetCtlInit(); /* best effort, as PKG Manager fork does */
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        char m[128]; snprintf(m, sizeof m,
            "Mini PS5 Store backend: socket failed errno=%d", errno);
        stage(m); return 1;
    }
    int one = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = {0};
    a.sin_len = sizeof a;
    a.sin_family = AF_INET; a.sin_port = htons(SB_PORT);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    int bound = -1;
    for (int i = 0; i < 5 && bound < 0; i++) {
        bound = bind(srv, (struct sockaddr *)&a, sizeof a);
        if (bound < 0) sleep(1); /* previous instance may be exiting */
    }
    if (bound < 0 || listen(srv, 4) < 0) {
        char m[160]; snprintf(m, sizeof m,
            "Mini PS5 Store backend: port %d unavailable errno=%d "
            "(already running?)", SB_PORT, errno);
        stage(m); return 1;
    }
    stage(daemon.state(daemon.ctx) == SB_DAEMON_READY
          ? "Mini PS5 Store backend ready on port 8847 (daemon IPC 9028 detected)"
          : "Mini PS5 Store backend ready on port 8847 (no daemon on 9028)");
    for (;;) {
        int c = accept(srv, NULL, NULL); if (c < 0) continue;
        struct timeval tv = { 5, 0 }; /* idle/preconnect must not hang us */
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        static char req[2048]; memset(req, 0, sizeof req);
        if (recv(c, req, sizeof req - 1, 0) <= 0) { close(c); continue; }
        char method[8] = {0}, path[512] = {0};
        sscanf(req, "%7s %511s", method, path);
        char id[128] = {0};
        char *qq = strchr(path, '?');
        if (qq) {
            *qq = 0;
            const char *p = strstr(qq + 1, "id=");
            if (p) snprintf(id, sizeof id, "%s", p + 3);
            char *amp = strchr(id, '&'); if (amp) *amp = 0;
        }
        static char body[16384]; const char *ctype = "application/json"; int n = -1; int code = 200;
        if (!strcmp(method, "GET") &&
            (!strcmp(path, "/") || !strcmp(path, "/index.html"))) {
            ctype = "text/html; charset=utf-8";
            n = sb_render_index_html(&cat, &q, &daemon, body, sizeof body);
        } else if (!strcmp(method, "GET") && !strcmp(path, "/api/v2/status")) {
            n = sb_render_status_json(&cat, &q, &daemon, body, sizeof body);
        } else if (!strcmp(method, "POST") && valid_id(id) &&
                   (!strcmp(path, "/api/v2/install") ||
                    !strcmp(path, "/api/v2/retry"))) {
            const sb_item *item = sb_catalog_find(&cat, id);
            sb_status st = SB_ERR_NOT_FOUND;
            if (item && safe_filename(item->filename)) {
                if (!strcmp(path, "/api/v2/retry"))
                    st = sb_queue_retry(&q, id);
                else
                    st = sb_queue_add(&q, &cat, id);
                if (st == SB_OK) {
                    mkdir("/data/mini-ps5-store", 0755);
                    char local[256];
                    snprintf(local, sizeof local, "/data/mini-ps5-store/%s",
                             item->filename);
                    FILE *f = fopen(local, "wb");
                    if (!f) st = SB_ERR_TRANSPORT;
                    else {
                        st = sb_run_job(&q, &cat, id, &tx, file_sink, f,
                                        local);
                        fclose(f);
                    }
                }
            }
            const sb_job *j = sb_queue_find(&q, id);
            n = snprintf(body, sizeof body,
                "{\"ok\":%s,\"id\":\"%s\",\"state\":\"%s\","
                "\"attempts\":%d,\"bytes\":%llu,\"error\":\"%s\"}",
                st == SB_OK ? "true" : "false", id,
                j && j->state == SB_Q_DONE ? "done" :
                j && j->state == SB_Q_FAILED ? "failed" : "queued",
                j ? j->attempts : 0, j ? j->bytes : 0ULL,
                j ? j->error : "not_found");
            if (st != SB_OK) code = 502;
        }
        static char out[17408];
        int m = n >= 0
            ? snprintf(out, sizeof out,
                "HTTP/1.1 %d %s\r\nContent-Type: %s\r\n"
                "Content-Length: %d\r\nConnection: close\r\n\r\n%s",
                code, code == 200 ? "OK" : "Bad Gateway", ctype, n, body)
            : snprintf(out, sizeof out,
                "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n"
                "Connection: close\r\n\r\n");
        send(c, out, (size_t)m, 0); close(c);
    }
}
