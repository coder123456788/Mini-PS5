/* Mini PS5 Store backend core: portable C11, no privileged operations.
 * Everything the native Store interface needs that can be built in
 * userland: catalog model, download queue, install dispatch through
 * documented local APIs, and a mockable interface for the one
 * privileged dependency (etaHEN-style app-jailbreak daemon), which
 * this code does NOT implement. */
#ifndef STORE_BACKEND_H
#define STORE_BACKEND_H
#include <stddef.h>

#define SB_MAX_ITEMS 64
#define SB_MAX_QUEUE 32
#define SB_ID_LEN 64
#define SB_NAME_LEN 96
#define SB_URL_LEN 256
#define SB_SHA_LEN 65

typedef enum { SB_OK=0, SB_ERR_ARG, SB_ERR_FULL, SB_ERR_NOT_FOUND,
               SB_ERR_STATE, SB_ERR_PRIVILEGED_UNAVAILABLE, SB_ERR_TRANSPORT,
               SB_ERR_HTTP, SB_ERR_CHECKSUM } sb_status;

typedef struct { char id[SB_ID_LEN]; char name[SB_NAME_LEN];
                 char version[32]; char url[SB_URL_LEN]; char filename[96];
                 char sha256[SB_SHA_LEN]; } sb_item;
typedef struct { sb_item items[SB_MAX_ITEMS]; size_t count; } sb_catalog;

int sb_catalog_parse(sb_catalog *cat, const char *json);
const sb_item *sb_catalog_find(const sb_catalog *cat, const char *id);

typedef enum { SB_Q_QUEUED, SB_Q_DOWNLOADING, SB_Q_VERIFYING,
               SB_Q_INSTALLING, SB_Q_DONE, SB_Q_FAILED } sb_qstate;
typedef struct { char id[SB_ID_LEN]; sb_qstate state; int progress;
                 int attempts; unsigned long long bytes;
                 char error[96]; } sb_job;
typedef struct { sb_job jobs[SB_MAX_QUEUE]; size_t count; } sb_queue;

sb_status sb_queue_add(sb_queue *q, const sb_catalog *cat, const char *id);
sb_status sb_queue_advance(sb_queue *q, const char *id, sb_qstate to,
                           int progress, const char *error);
/* FAILED -> QUEUED for another run, capped at SB_MAX_ATTEMPTS runs. */
#define SB_MAX_ATTEMPTS 3
sb_status sb_queue_retry(sb_queue *q, const char *id);
const sb_job *sb_queue_find(const sb_queue *q, const char *id);

/* Install dispatch via documented local APIs (Payload Manager
 * 127.0.0.1:8084, PKG Manager fork 127.0.0.1:8844). Core builds
 * the request; transport is injected by callers. */
typedef struct { char method[8]; char host[32]; int port;
                 char path[SB_URL_LEN]; } sb_request;
sb_status sb_build_launch_request(const char *id, sb_request *out);
/* PKG Manager fork API (verified in fork source): POST /api/install
 * with JSON body {"path":"<local .pkg path>"} on 127.0.0.1:8844.
 * It takes a local path, not a URL, so the queue downloads first. */
sb_status sb_build_pkg_install_request(const char *local_pkg_path,
                                       sb_request *out);
int sb_build_pkg_install_body(const char *local_pkg_path,
                              char *buf, size_t cap);

/* SHA-256 (portable, no privilege): streaming + hex helpers. */
typedef struct { unsigned int h[8]; unsigned long long len;
                 unsigned char buf[64]; size_t buflen; } sb_sha256;
void sb_sha256_init(sb_sha256 *c);
void sb_sha256_update(sb_sha256 *c, const unsigned char *data, size_t len);
void sb_sha256_final_hex(sb_sha256 *c, char out[SB_SHA_LEN]);
int sb_sha256_hex_of(const unsigned char *data, size_t len,
                     char out[SB_SHA_LEN]);

/* Injected transport: real socket HTTP in the payload, mock in tests.
 * download streams body bytes to sink; post sends body (may be "")
 * and captures a bounded response. Both report the HTTP status. */
typedef int (*sb_sink)(void *ctx, const unsigned char *data, size_t len);
typedef struct {
    /* detail (may be NULL): transport writes a short stage/code
     * string on failure, e.g. "send=0x80431064", surfaced in the
     * job error as download_transport_error:<detail>. */
    sb_status (*download)(void *ctx, const char *url, sb_sink sink,
                          void *sink_ctx, long *http_status,
                          char *detail, size_t detail_cap);
    sb_status (*post)(void *ctx, const sb_request *req, const char *body,
                      char *resp, size_t resp_cap, long *http_status);
    void *ctx;
} sb_transport;

/* Drive one QUEUED job: download -> SHA-256 verify against catalog
 * checksum -> install dispatch (.pkg: PKG Manager fork :8844 with
 * local_path; .elf: Payload Manager :8084 launch by id). Bytes also
 * go to the caller's sink (file on console, memory in tests).
 * Any failure lands in SB_Q_FAILED with a stable error string and
 * can be re-queued with sb_queue_retry. */
sb_status sb_run_job(sb_queue *q, const sb_catalog *cat, const char *id,
                     const sb_transport *transport, sb_sink sink,
                     void *sink_ctx, const char *local_path);

/* Privileged dependency interface. A real etaHEN-equivalent daemon
 * would implement this; here only a mock exists, so native Store
 * integration can be developed/tested with it absent/present/failing. */
typedef enum { SB_DAEMON_ABSENT, SB_DAEMON_READY, SB_DAEMON_ERROR } sb_daemon_state;
typedef struct {
    sb_daemon_state (*state)(void *ctx);
    sb_status (*request_access)(void *ctx, const char *title_id);
    void *ctx;
} sb_daemon_iface;

typedef struct { sb_daemon_state state; } sb_mock_daemon;
sb_daemon_iface sb_mock_daemon_iface(sb_mock_daemon *mock);

/* Detect-only probe for a real app-jailbreak daemon (etaHEN /
 * nexHEN / Lapy / Sonic Loader family). Documented interfaces:
 * HijackerCommand IPC listener on 127.0.0.1:9028 and the
 * /download0/etahen_jailbreak file-drop watcher. The probe only
 * checks whether the IPC port accepts a connection (connect +
 * close, no command bytes sent) or the drop path exists; it
 * never requests unsandboxing and request_access always returns
 * SB_ERR_PRIVILEGED_UNAVAILABLE. Callbacks are injected: payload
 * supplies real socket/stat, tests supply fakes. */
#define SB_DAEMON_IPC_PORT 9028
#define SB_DAEMON_DROP_PATH "/download0/etahen_jailbreak"
typedef struct {
    int (*port_open)(void *ctx, int port);   /* 1 open, 0 closed, <0 error */
    int (*path_exists)(void *ctx, const char *path);
    void *ctx;
    int last_port_open;                      /* -1 unknown, 0/1 result */
    int last_drop_exists;
} sb_daemon_probe;
sb_daemon_iface sb_probe_daemon_iface(sb_daemon_probe *probe);

typedef struct { int catalog_items; int queued; int daemon_ready;
                 int native_store_usable; } sb_health;
void sb_health_report(const sb_catalog *cat, const sb_queue *q,
                      const sb_daemon_iface *daemon, sb_health *out);
int sb_render_status_json(const sb_catalog *cat, const sb_queue *q,
                          const sb_daemon_iface *daemon,
                          char *buf, size_t cap);
/* Phone-friendly install test page (GET /): one big Install button
 * per catalog item, POSTing /api/v2/install?id=<id>. This is a test
 * harness for the backend, NOT the native Store interface; the page
 * says so and shows daemon/native-store health honestly. */
int sb_render_index_html(const sb_catalog *cat, const sb_queue *q,
                         const sb_daemon_iface *daemon,
                         char *buf, size_t cap);
#endif
