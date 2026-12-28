#include "../store_backend.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char *JSON =
 "{\"name\":\"Mini PS5 Payloads\",\"payloads\":["
 "{\"id\":\"mini-ps5-diagnostics\",\"name\":\"Mini PS5 Diagnostics\","
 "\"version\":\"v0.1.0\",\"url\":\"https://example.invalid/a.elf\","
 "\"checksum\":\"e3616624\"},"
 "{\"id\":\"mini-ps5-store\",\"name\":\"Mini PS5 Store\","
 "\"version\":\"v0.2.0\",\"url\":\"https://example.invalid/b.elf\"}]}";

/* --- mock transport runner tests --- */
typedef struct {
    const char *payload; long dl_status; sb_status dl_err;
    long post_status; sb_status post_err; const char *post_resp;
    char last_url[256]; sb_request last_req; char last_body[600];
    int downloads, posts;
} mock_tx;
static sb_status mock_download(void *ctx, const char *url, sb_sink sink,
                               void *sink_ctx, long *status,
                               char *detail, size_t detail_cap) {
    if (detail && detail_cap) snprintf(detail, detail_cap, "send=0x1234");
    mock_tx *m = ctx; m->downloads++;
    snprintf(m->last_url, sizeof m->last_url, "%s", url);
    *status = m->dl_status;
    if (m->dl_err != SB_OK) return m->dl_err;
    /* two chunks to exercise streaming hash */
    size_t n = strlen(m->payload), half = n / 2;
    if (sink(sink_ctx, (const unsigned char *)m->payload, half)) return SB_ERR_TRANSPORT;
    if (sink(sink_ctx, (const unsigned char *)m->payload + half, n - half)) return SB_ERR_TRANSPORT;
    return SB_OK;
}
static sb_status mock_post(void *ctx, const sb_request *req, const char *b,
                           char *resp, size_t cap, long *status) {
    mock_tx *m = ctx; m->posts++; m->last_req = *req;
    snprintf(m->last_body, sizeof m->last_body, "%s", b ? b : "");
    *status = m->post_status;
    if (m->post_err != SB_OK) return m->post_err;
    snprintf(resp, cap, "%s", m->post_resp ? m->post_resp : "");
    return SB_OK;
}
static int mem_sink(void *ctx, const unsigned char *d, size_t n) {
    char **out = ctx; size_t cur = strlen(*out);
    memcpy(*out + cur, d, n); (*out)[cur + n] = 0; return 0;
}
static const char *RUN_JSON =
 "{\"payloads\":["
 "{\"id\":\"elf-one\",\"name\":\"Elf One\",\"version\":\"v1\","
 "\"filename\":\"elf-one.elf\",\"url\":\"http://example.invalid/elf-one.elf\","
 "\"checksum\":\"34059eb22172c18376f70633d375d34a982094b82099aebf77c05b337fe6a455\"},"
 "{\"id\":\"pkg-one\",\"name\":\"Pkg One\",\"version\":\"v1\","
 "\"filename\":\"pkg-one.pkg\",\"url\":\"http://example.invalid/pkg-one.pkg\","
 "\"checksum\":\"fbb891f35429d2e1bf30e052d0f722cd52464bcf201f59bb83cab80d41c171e8\"},"
 "{\"id\":\"no-sum\",\"name\":\"No Sum\",\"version\":\"v1\","
 "\"filename\":\"no-sum.elf\",\"url\":\"http://example.invalid/no-sum.elf\"}]}";
static void test_runner(void) {
    char hex[SB_SHA_LEN];
    assert(sb_sha256_hex_of((const unsigned char *)"", 0, hex) == 0);
    assert(!strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    assert(sb_sha256_hex_of((const unsigned char *)"abc", 3, hex) == 0);
    assert(!strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    sb_catalog cat; assert(sb_catalog_parse(&cat, RUN_JSON) == 3);
    assert(!strcmp(sb_catalog_find(&cat, "pkg-one")->filename, "pkg-one.pkg"));
    char buf[256]; char *out = buf;
    /* elf happy path -> Payload Manager :8084 launch */
    sb_queue q = {0}; buf[0] = 0;
    mock_tx m = {0}; m.payload = "hello elf"; m.dl_status = 200;
    m.post_status = 200; m.post_resp = "{\"ok\":true}";
    sb_transport tx = { mock_download, mock_post, &m };
    assert(sb_queue_add(&q, &cat, "elf-one") == SB_OK);
    assert(sb_run_job(&q, &cat, "elf-one", &tx, mem_sink, &out,
                      "/data/store/elf-one.elf") == SB_OK);
    const sb_job *j = sb_queue_find(&q, "elf-one");
    assert(j->state == SB_Q_DONE && j->progress == 100 && j->attempts == 1);
    assert(j->bytes == 9 && !strcmp(buf, "hello elf"));
    assert(m.last_req.port == 8084);
    assert(strstr(m.last_req.path, "/api/v1/launch?id=elf-one"));
    assert(sb_queue_retry(&q, "elf-one") == SB_ERR_STATE);
    /* pkg happy path -> PKG Manager fork :8844 {"path":...} */
    buf[0] = 0; m.payload = "fake pkg bytes";
    m.post_resp = "{\"success\":true,\"message\":\"Installation queued\"}";
    assert(sb_queue_add(&q, &cat, "pkg-one") == SB_OK);
    assert(sb_run_job(&q, &cat, "pkg-one", &tx, mem_sink, &out,
                      "/data/store/pkg-one.pkg") == SB_OK);
    assert(sb_queue_find(&q, "pkg-one")->state == SB_Q_DONE);
    assert(m.last_req.port == 8844 && !strcmp(m.last_req.path, "/api/install"));
    assert(!strcmp(m.last_body, "{\"path\":\"/data/store/pkg-one.pkg\"}"));
    /* checksum mismatch -> failed, no dispatch, retry then succeed */
    sb_queue q2 = {0}; buf[0] = 0;
    mock_tx m2 = {0}; m2.payload = "tampered!"; m2.dl_status = 200;
    m2.post_status = 200; m2.post_resp = "{\"ok\":true}";
    sb_transport tx2 = { mock_download, mock_post, &m2 };
    assert(sb_queue_add(&q2, &cat, "elf-one") == SB_OK);
    assert(sb_run_job(&q2, &cat, "elf-one", &tx2, mem_sink, &out,
                      "/data/store/elf-one.elf") == SB_ERR_CHECKSUM);
    j = sb_queue_find(&q2, "elf-one");
    assert(j->state == SB_Q_FAILED && !strcmp(j->error, "checksum_mismatch"));
    assert(m2.posts == 0);
    assert(sb_queue_retry(&q2, "elf-one") == SB_OK);
    m2.payload = "hello elf"; buf[0] = 0;
    assert(sb_run_job(&q2, &cat, "elf-one", &tx2, mem_sink, &out,
                      "/data/store/elf-one.elf") == SB_OK);
    assert(sb_queue_find(&q2, "elf-one")->attempts == 2);
    /* http + transport + dispatch failures, attempt cap */
    sb_queue q3 = {0};
    mock_tx m3 = {0}; m3.payload = "hello elf"; m3.dl_status = 404;
    m3.post_status = 200;
    sb_transport tx3 = { mock_download, mock_post, &m3 };
    assert(sb_queue_add(&q3, &cat, "elf-one") == SB_OK);
    assert(sb_run_job(&q3, &cat, "elf-one", &tx3, NULL, NULL,
                      "/data/x.elf") == SB_ERR_HTTP);
    assert(!strcmp(sb_queue_find(&q3, "elf-one")->error, "download_http_404"));
    assert(sb_queue_retry(&q3, "elf-one") == SB_OK);
    m3.dl_status = 200; m3.dl_err = SB_ERR_TRANSPORT;
    assert(sb_run_job(&q3, &cat, "elf-one", &tx3, NULL, NULL,
                      "/data/x.elf") == SB_ERR_TRANSPORT);
    assert(!strcmp(sb_queue_find(&q3, "elf-one")->error,
                   "download_transport_error:send=0x1234"));
    assert(sb_queue_retry(&q3, "elf-one") == SB_OK);
    m3.dl_err = SB_OK; m3.post_err = SB_ERR_TRANSPORT;
    assert(sb_run_job(&q3, &cat, "elf-one", &tx3, NULL, NULL,
                      "/data/x.elf") == SB_ERR_TRANSPORT);
    assert(!strcmp(sb_queue_find(&q3, "elf-one")->error,
                   "payload_manager_unreachable"));
    assert(sb_queue_find(&q3, "elf-one")->attempts == SB_MAX_ATTEMPTS);
    assert(sb_queue_retry(&q3, "elf-one") == SB_ERR_STATE);
    /* missing checksum never dispatches */
    sb_queue q4 = {0};
    mock_tx m4 = {0}; m4.payload = "hello elf"; m4.dl_status = 200;
    m4.post_status = 200;
    sb_transport tx4 = { mock_download, mock_post, &m4 };
    assert(sb_queue_add(&q4, &cat, "no-sum") == SB_OK);
    assert(sb_run_job(&q4, &cat, "no-sum", &tx4, NULL, NULL,
                      "/data/x.elf") == SB_ERR_CHECKSUM);
    assert(m4.posts == 0);
    /* pkg manager rejection body */
    sb_queue q5 = {0};
    mock_tx m5 = {0}; m5.payload = "fake pkg bytes"; m5.dl_status = 200;
    m5.post_status = 200;
    m5.post_resp = "{\"success\":false,\"error\":\"Package file not found\"}";
    sb_transport tx5 = { mock_download, mock_post, &m5 };
    assert(sb_queue_add(&q5, &cat, "pkg-one") == SB_OK);
    assert(sb_run_job(&q5, &cat, "pkg-one", &tx5, NULL, NULL,
                      "/data/store/pkg-one.pkg") == SB_ERR_HTTP);
    assert(!strcmp(sb_queue_find(&q5, "pkg-one")->error,
                   "pkg_manager_rejected"));
}

int fake_port_result, fake_path_result, fake_port_seen;
int fake_port_open(void *ctx, int port) {
    (void)ctx; fake_port_seen = port; return fake_port_result;
}
int fake_path_exists(void *ctx, const char *path) {
    (void)ctx;
    return fake_path_result && path
        && !strcmp(path, "/download0/etahen_jailbreak");
}
int main(void) {
    sb_catalog cat; assert(sb_catalog_parse(&cat, JSON) == 2);
    assert(sb_catalog_find(&cat, "mini-ps5-store"));
    assert(!sb_catalog_find(&cat, "nope"));
    assert(sb_catalog_parse(&cat, NULL) == -1);
    sb_catalog_parse(&cat, JSON);
    sb_queue q = {0};
    assert(sb_queue_add(&q, &cat, "mini-ps5-store") == SB_OK);
    assert(sb_queue_add(&q, &cat, "mini-ps5-store") == SB_ERR_STATE);
    assert(sb_queue_add(&q, &cat, "ghost") == SB_ERR_NOT_FOUND);
    assert(sb_queue_advance(&q, "mini-ps5-store", SB_Q_DOWNLOADING, 40, NULL) == SB_OK);
    assert(sb_queue_advance(&q, "mini-ps5-store", SB_Q_QUEUED, 0, NULL) == SB_ERR_STATE);
    assert(sb_queue_advance(&q, "mini-ps5-store", SB_Q_DONE, 150, NULL) == SB_OK);
    assert(sb_queue_find(&q, "mini-ps5-store")->progress == 100);
    assert(sb_queue_advance(&q, "mini-ps5-store", SB_Q_FAILED, 0, "x") == SB_ERR_STATE);
    sb_request r;
    assert(sb_build_launch_request("mini-ps5-store", &r) == SB_OK);
    assert(r.port == 8084 && strstr(r.path, "launch?id=mini-ps5-store"));
    assert(sb_build_pkg_install_request("/data/x/y.pkg", &r) == SB_OK);
    assert(r.port == 8844 && !strcmp(r.path, "/api/install"));
    char body[256];
    assert(sb_build_pkg_install_body("/data/x/y.pkg", body, sizeof body) > 0);
    assert(!strcmp(body, "{\"path\":\"/data/x/y.pkg\"}"));
    assert(sb_build_pkg_install_body("/data/a\"b.pkg", body, sizeof body) > 0);
    assert(strstr(body, "a\\\"b.pkg"));
    assert(sb_build_launch_request("", &r) == SB_ERR_ARG);
    sb_mock_daemon mock = { SB_DAEMON_ABSENT };
    sb_daemon_iface d = sb_mock_daemon_iface(&mock);
    assert(d.request_access(d.ctx, "NPXS39041") == SB_ERR_PRIVILEGED_UNAVAILABLE);
    sb_health h; sb_health_report(&cat, &q, &d, &h);
    assert(h.catalog_items == 2 && !h.daemon_ready && !h.native_store_usable);
    mock.state = SB_DAEMON_READY;
    assert(d.request_access(d.ctx, "NPXS39041") == SB_OK);
    sb_health_report(&cat, &q, &d, &h);
    assert(h.daemon_ready && h.native_store_usable);
    mock.state = SB_DAEMON_ERROR;
    assert(d.request_access(d.ctx, "NPXS39041") == SB_ERR_PRIVILEGED_UNAVAILABLE);
    /* Detect-only daemon probe: fake port/path callbacks. */
    {
        extern int fake_port_open(void *, int);
        extern int fake_path_exists(void *, const char *);
        extern int fake_port_result, fake_path_result, fake_port_seen;
        sb_daemon_probe probe = { fake_port_open, fake_path_exists,
                                  NULL, -1, -1 };
        sb_daemon_iface pd = sb_probe_daemon_iface(&probe);
        fake_port_result = 0; fake_path_result = 0;
        assert(pd.state(pd.ctx) == SB_DAEMON_ABSENT);
        assert(fake_port_seen == 9028 && probe.last_port_open == 0);
        fake_port_result = 1;
        assert(pd.state(pd.ctx) == SB_DAEMON_READY);
        assert(probe.last_port_open == 1);
        /* Detect-only: even when ready, never requests access. */
        assert(pd.request_access(pd.ctx, "NPXS39041")
               == SB_ERR_PRIVILEGED_UNAVAILABLE);
        assert(pd.request_access(pd.ctx, "") == SB_ERR_ARG);
        fake_port_result = -1;
        assert(pd.state(pd.ctx) == SB_DAEMON_ERROR);
        sb_health_report(&cat, &q, &pd, &h);
        assert(!h.daemon_ready && !h.native_store_usable);
        fake_port_result = 1;
        sb_health_report(&cat, &q, &pd, &h);
        assert(h.daemon_ready && h.native_store_usable);
    }
    char buf[2048];
    int n = sb_render_status_json(&cat, &q, &d, buf, sizeof buf);
    assert(n > 0 && strstr(buf, "\"native_store_usable\":false"));
    assert(strstr(buf, "\"state\":\"done\""));
    assert(sb_render_status_json(&cat, &q, &d, buf, 16) == -1);
    static char page[8192];
    n = sb_render_index_html(&cat, &q, &d, page, sizeof page);
    assert(n > 0 && strstr(page, "name=viewport"));
    assert(strstr(page, "install('mini-ps5-store',this)"));
    assert(strstr(page, "fetch('/api/v2/install?id='"));
    assert(strstr(page, "method:'POST'"));
    assert(strstr(page, "Native Store usable: <b>no</b>"));
    assert(strstr(page, "not the native Store interface"));
    assert(sb_render_index_html(&cat, &q, &d, page, 64) == -1);
    test_runner();
    puts("store_backend: all tests passed");
    return 0;
}
