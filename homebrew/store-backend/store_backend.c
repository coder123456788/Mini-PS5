#include "store_backend.h"
#include <stdio.h>
#include <string.h>

static void copy(char *dst, size_t cap, const char *src) {
    if (!cap) return;
    size_t n = strlen(src); if (n >= cap) n = cap - 1;
    memcpy(dst, src, n); dst[n] = 0;
}
static int field(const char *s, const char *e, const char *key,
                 char *out, size_t cap) {
    char pat[40]; snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = s;
    while (p < e && (p = strstr(p, pat)) && p < e) {
        p += strlen(pat);
        while (p < e && (*p == ' ' || *p == ':' || *p == '\t')) p++;
        if (p < e && *p == '"') {
            const char *v = ++p;
            while (p < e && *p != '"') p++;
            size_t n = (size_t)(p - v); if (n >= cap) n = cap - 1;
            memcpy(out, v, n); out[n] = 0; return 1;
        }
    }
    return 0;
}
int sb_catalog_parse(sb_catalog *cat, const char *json) {
    if (!cat || !json) return -1;
    cat->count = 0;
    const char *p = json;
    while ((p = strchr(p, '{')) && cat->count < SB_MAX_ITEMS) {
        int depth = 0; const char *e = p;
        for (; *e; e++) { if (*e == '{') depth++;
                          else if (*e == '}' && --depth == 0) { e++; break; } }
        sb_item it; memset(&it, 0, sizeof it);
        const char *nested = strchr(p + 1, '{');
        if ((!nested || nested >= e) &&
            field(p, e, "id", it.id, sizeof it.id) &&
            field(p, e, "name", it.name, sizeof it.name)) {
            field(p, e, "version", it.version, sizeof it.version);
            field(p, e, "url", it.url, sizeof it.url);
            field(p, e, "filename", it.filename, sizeof it.filename);
            field(p, e, "checksum", it.sha256, sizeof it.sha256);
            cat->items[cat->count++] = it;
            p = e;
        } else p++;
    }
    return (int)cat->count;
}
const sb_item *sb_catalog_find(const sb_catalog *cat, const char *id) {
    if (!cat || !id) return NULL;
    for (size_t i = 0; i < cat->count; i++)
        if (!strcmp(cat->items[i].id, id)) return &cat->items[i];
    return NULL;
}
const sb_job *sb_queue_find(const sb_queue *q, const char *id) {
    if (!q || !id) return NULL;
    for (size_t i = 0; i < q->count; i++)
        if (!strcmp(q->jobs[i].id, id)) return &q->jobs[i];
    return NULL;
}
sb_status sb_queue_add(sb_queue *q, const sb_catalog *cat, const char *id) {
    if (!q || !cat || !id) return SB_ERR_ARG;
    if (!sb_catalog_find(cat, id)) return SB_ERR_NOT_FOUND;
    for (size_t i = 0; i < q->count; i++)
        if (!strcmp(q->jobs[i].id, id)) {
            if (q->jobs[i].state != SB_Q_DONE &&
                q->jobs[i].state != SB_Q_FAILED) return SB_ERR_STATE;
            memset(&q->jobs[i], 0, sizeof q->jobs[i]);
            copy(q->jobs[i].id, sizeof q->jobs[i].id, id);
            q->jobs[i].state = SB_Q_QUEUED; return SB_OK;
        }
    if (q->count >= SB_MAX_QUEUE) return SB_ERR_FULL;
    sb_job *j = &q->jobs[q->count++];
    memset(j, 0, sizeof *j); copy(j->id, sizeof j->id, id);
    j->state = SB_Q_QUEUED; return SB_OK;
}
sb_status sb_queue_advance(sb_queue *q, const char *id, sb_qstate to,
                           int progress, const char *error) {
    if (!q || !id) return SB_ERR_ARG;
    for (size_t i = 0; i < q->count; i++) if (!strcmp(q->jobs[i].id, id)) {
        sb_job *j = &q->jobs[i];
        if (j->state == SB_Q_DONE || j->state == SB_Q_FAILED)
            return SB_ERR_STATE;
        if (to != SB_Q_FAILED && to < j->state) return SB_ERR_STATE;
        j->state = to;
        j->progress = progress < 0 ? 0 : progress > 100 ? 100 : progress;
        if (error) copy(j->error, sizeof j->error, error);
        return SB_OK;
    }
    return SB_ERR_NOT_FOUND;
}
sb_status sb_build_launch_request(const char *id, sb_request *out) {
    if (!id || !out || !*id) return SB_ERR_ARG;
    memset(out, 0, sizeof *out);
    copy(out->method, sizeof out->method, "POST");
    copy(out->host, sizeof out->host, "127.0.0.1"); out->port = 8084;
    snprintf(out->path, sizeof out->path, "/api/v1/launch?id=%s", id);
    return SB_OK;
}
sb_status sb_build_pkg_install_request(const char *local_pkg_path,
                                       sb_request *out) {
    if (!local_pkg_path || !out || !*local_pkg_path) return SB_ERR_ARG;
    memset(out, 0, sizeof *out);
    copy(out->method, sizeof out->method, "POST");
    copy(out->host, sizeof out->host, "127.0.0.1"); out->port = 8844;
    copy(out->path, sizeof out->path, "/api/install");
    return SB_OK;
}
int sb_build_pkg_install_body(const char *local_pkg_path,
                              char *buf, size_t cap) {
    if (!local_pkg_path || !buf || !cap) return -1;
    /* Path is backend-controlled; still escape quote/backslash. */
    size_t off = 0;
    const char *pre = "{\"path\":\"";
    for (const char *p = pre; *p; p++) {
        if (off + 1 >= cap) return -1;
        buf[off++] = *p;
    }
    for (const char *p = local_pkg_path; *p; p++) {
        if (*p == '"' || *p == '\\') {
            if (off + 1 >= cap) return -1;
            buf[off++] = '\\';
        }
        if (off + 1 >= cap) return -1;
        buf[off++] = *p;
    }
    if (off + 3 > cap) return -1;
    buf[off++] = '"'; buf[off++] = '}'; buf[off] = 0;
    return (int)off;
}
sb_status sb_queue_retry(sb_queue *q, const char *id) {
    if (!q || !id) return SB_ERR_ARG;
    for (size_t i = 0; i < q->count; i++)
        if (!strcmp(q->jobs[i].id, id)) {
            sb_job *j = &q->jobs[i];
            if (j->state != SB_Q_FAILED) return SB_ERR_STATE;
            if (j->attempts >= SB_MAX_ATTEMPTS) return SB_ERR_STATE;
            j->state = SB_Q_QUEUED; j->progress = 0; j->bytes = 0;
            j->error[0] = 0; return SB_OK;
        }
    return SB_ERR_NOT_FOUND;
}
static sb_daemon_state mock_state(void *ctx) {
    return ((sb_mock_daemon *)ctx)->state;
}
static sb_status mock_request(void *ctx, const char *title_id) {
    if (!title_id || !*title_id) return SB_ERR_ARG;
    return ((sb_mock_daemon *)ctx)->state == SB_DAEMON_READY
               ? SB_OK : SB_ERR_PRIVILEGED_UNAVAILABLE;
}
sb_daemon_iface sb_mock_daemon_iface(sb_mock_daemon *mock) {
    sb_daemon_iface i = { mock_state, mock_request, mock };
    return i;
}
static sb_daemon_state probe_state(void *ctx) {
    sb_daemon_probe *p = ctx;
    if (!p || !p->port_open) return SB_DAEMON_ERROR;
    int open = p->port_open(p->ctx, SB_DAEMON_IPC_PORT);
    p->last_port_open = open > 0 ? 1 : 0;
    p->last_drop_exists = p->path_exists
        ? (p->path_exists(p->ctx, SB_DAEMON_DROP_PATH) > 0) : 0;
    if (open > 0) return SB_DAEMON_READY;
    return open == 0 ? SB_DAEMON_ABSENT : SB_DAEMON_ERROR;
}
static sb_status probe_request(void *ctx, const char *title_id) {
    (void)ctx;
    if (!title_id || !*title_id) return SB_ERR_ARG;
    /* Detect-only: the Store app itself asks the daemon; this
     * backend never requests unsandboxing for any title. */
    return SB_ERR_PRIVILEGED_UNAVAILABLE;
}
sb_daemon_iface sb_probe_daemon_iface(sb_daemon_probe *probe) {
    sb_daemon_iface i = { probe_state, probe_request, probe };
    return i;
}
void sb_health_report(const sb_catalog *cat, const sb_queue *q,
                      const sb_daemon_iface *daemon, sb_health *out) {
    memset(out, 0, sizeof *out);
    out->catalog_items = cat ? (int)cat->count : 0;
    if (q) for (size_t i = 0; i < q->count; i++)
        if (q->jobs[i].state != SB_Q_DONE && q->jobs[i].state != SB_Q_FAILED)
            out->queued++;
    out->daemon_ready = daemon && daemon->state(daemon->ctx) == SB_DAEMON_READY;
    out->native_store_usable = out->daemon_ready;
}
static const char *qname(sb_qstate s) {
    static const char *n[] = {"queued","downloading","verifying",
                              "installing","done","failed"};
    return n[s];
}
int sb_render_status_json(const sb_catalog *cat, const sb_queue *q,
                          const sb_daemon_iface *daemon,
                          char *buf, size_t cap) {
    if (!buf || !cap) return -1;
    sb_health h; sb_health_report(cat, q, daemon, &h);
    int n = snprintf(buf, cap,
        "{\"catalog_items\":%d,\"queued\":%d,\"daemon_ready\":%s,"
        "\"native_store_usable\":%s,\"items\":[",
        h.catalog_items, h.queued, h.daemon_ready ? "true" : "false",
        h.native_store_usable ? "true" : "false");
    if (n < 0 || (size_t)n >= cap) return -1;
    size_t off = (size_t)n;
    if (cat) for (size_t i = 0; i < cat->count; i++) {
        const sb_job *j = sb_queue_find(q, cat->items[i].id);
        n = snprintf(buf + off, cap - off,
            "%s{\"id\":\"%s\",\"name\":\"%s\",\"version\":\"%s\","
            "\"state\":\"%s\",\"progress\":%d,\"attempts\":%d,"
            "\"bytes\":%llu,\"error\":\"%s\"}",
            i ? "," : "", cat->items[i].id, cat->items[i].name,
            cat->items[i].version, j ? qname(j->state) : "available",
            j ? j->progress : 0, j ? j->attempts : 0,
            j ? j->bytes : 0ULL, j ? j->error : "");
        if (n < 0 || (size_t)n >= cap - off) return -1;
        off += (size_t)n;
    }
    n = snprintf(buf + off, cap - off, "]}");
    if (n < 0 || (size_t)n >= cap - off) return -1;
    return (int)(off + (size_t)n);
}


/* --- Phone install test page --- */
static int sb_append(char *buf, size_t cap, size_t *off, const char *s) {
    size_t len = strlen(s);
    if (*off + len >= cap) return -1;
    memcpy(buf + *off, s, len); *off += len; buf[*off] = 0;
    return 0;
}
static int sb_append_esc(char *buf, size_t cap, size_t *off, const char *s) {
    for (; *s; s++) {
        const char *e = *s == '&' ? "&amp;" : *s == '<' ? "&lt;" :
                        *s == '>' ? "&gt;" : *s == '"' ? "&quot;" : NULL;
        if (e) { if (sb_append(buf, cap, off, e)) return -1; }
        else {
            if (*off + 1 >= cap) return -1;
            buf[(*off)++] = *s; buf[*off] = 0;
        }
    }
    return 0;
}
int sb_render_index_html(const sb_catalog *cat, const sb_queue *q,
                         const sb_daemon_iface *daemon,
                         char *buf, size_t cap) {
    if (!buf || cap < 2) return -1;
    buf[0] = 0; size_t off = 0;
    sb_health h; sb_health_report(cat, q, daemon, &h);
    char tmp[512];
    if (sb_append(buf, cap, &off,
        "<!doctype html><html><head><meta charset=utf-8>"
        "<meta name=viewport content='width=device-width,initial-scale=1'>"
        "<title>Mini PS5 Store backend</title><style>"
        "body{font-family:sans-serif;background:#111;color:#eee;margin:16px}"
        ".card{background:#222;border-radius:12px;padding:16px;margin:12px 0}"
        "button{width:100%;padding:18px;font-size:20px;border:0;"
        "border-radius:10px;background:#0070d1;color:#fff}"
        "button:disabled{background:#555}.st{color:#9cf;word-break:break-all}"
        "</style></head><body><h1>Mini PS5 Store backend</h1>"))
        return -1;
    snprintf(tmp, sizeof tmp,
        "<p>Install test page. Native Store usable: <b>%s</b> "
        "(daemon %s). This page is not the native Store interface.</p>",
        h.native_store_usable ? "yes" : "no",
        h.daemon_ready ? "ready" : "absent");
    if (sb_append(buf, cap, &off, tmp)) return -1;
    if (cat) for (size_t i = 0; i < cat->count; i++) {
        const sb_item *it = &cat->items[i];
        const sb_job *j = sb_queue_find(q, it->id);
        if (sb_append(buf, cap, &off, "<div class=card><h2>") ||
            sb_append_esc(buf, cap, &off, it->name) ||
            sb_append(buf, cap, &off, "</h2><p>") ||
            sb_append_esc(buf, cap, &off, it->version) ||
            sb_append(buf, cap, &off, " &middot; "))
            return -1;
        snprintf(tmp, sizeof tmp, "%s</p>", j ? qname(j->state) : "available");
        if (sb_append(buf, cap, &off, tmp) ||
            sb_append(buf, cap, &off, "<button onclick=\"install('") ||
            sb_append_esc(buf, cap, &off, it->id) ||
            sb_append(buf, cap, &off,
                "',this)\">Install</button>"
                "<p class=st></p></div>"))
            return -1;
    }
    if (sb_append(buf, cap, &off,
        "<p><a style='color:#9cf' href='/api/v2/status'>status JSON</a></p>"
        "<script>async function install(id,btn){"
        "btn.disabled=true;btn.textContent='Installing...';"
        "let st=btn.nextElementSibling;"
        "try{let r=await fetch('/api/v2/install?id='+"
        "encodeURIComponent(id),{method:'POST'});"
        "st.textContent=await r.text();}"
        "catch(e){st.textContent=''+e;}"
        "btn.disabled=false;btn.textContent='Install';}"
        "</script></body></html>"))
        return -1;
    return (int)off;
}

/* --- SHA-256 (FIPS 180-4), portable implementation --- */
static const unsigned int SB_K[64] = {
 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,
 0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
 0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,
 0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
 0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
 0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
 0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,
 0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
 0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,
 0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
 0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define SB_ROR(x,n) (((x)>>(n))|((x)<<(32-(n))))
static void sb_sha_block(sb_sha256 *c, const unsigned char *p) {
    unsigned int w[64];
    for (int i = 0; i < 16; i++)
        w[i] = ((unsigned)p[i*4]<<24)|((unsigned)p[i*4+1]<<16)|
               ((unsigned)p[i*4+2]<<8)|(unsigned)p[i*4+3];
    for (int i = 16; i < 64; i++) {
        unsigned s0 = SB_ROR(w[i-15],7)^SB_ROR(w[i-15],18)^(w[i-15]>>3);
        unsigned s1 = SB_ROR(w[i-2],17)^SB_ROR(w[i-2],19)^(w[i-2]>>10);
        w[i] = w[i-16]+s0+w[i-7]+s1;
    }
    unsigned a=c->h[0],b=c->h[1],d=c->h[3],e=c->h[4],f=c->h[5],
             g=c->h[6],h=c->h[7],cc=c->h[2];
    for (int i = 0; i < 64; i++) {
        unsigned S1=SB_ROR(e,6)^SB_ROR(e,11)^SB_ROR(e,25);
        unsigned ch=(e&f)^(~e&g);
        unsigned t1=h+S1+ch+SB_K[i]+w[i];
        unsigned S0=SB_ROR(a,2)^SB_ROR(a,13)^SB_ROR(a,22);
        unsigned mj=(a&b)^(a&cc)^(b&cc);
        unsigned t2=S0+mj;
        h=g; g=f; f=e; e=d+t1; d=cc; cc=b; b=a; a=t1+t2;
    }
    c->h[0]+=a;c->h[1]+=b;c->h[2]+=cc;c->h[3]+=d;
    c->h[4]+=e;c->h[5]+=f;c->h[6]+=g;c->h[7]+=h;
}
void sb_sha256_init(sb_sha256 *c) {
    static const unsigned int h0[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,
        0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(c->h, h0, sizeof h0); c->len = 0; c->buflen = 0;
}
void sb_sha256_update(sb_sha256 *c, const unsigned char *data, size_t len) {
    c->len += len;
    while (len) {
        size_t take = 64 - c->buflen; if (take > len) take = len;
        memcpy(c->buf + c->buflen, data, take);
        c->buflen += take; data += take; len -= take;
        if (c->buflen == 64) { sb_sha_block(c, c->buf); c->buflen = 0; }
    }
}
void sb_sha256_final_hex(sb_sha256 *c, char out[SB_SHA_LEN]) {
    unsigned long long bits = c->len * 8;
    unsigned char pad = 0x80;
    sb_sha256_update(c, &pad, 1);
    unsigned char zero = 0;
    while (c->buflen != 56) sb_sha256_update(c, &zero, 1);
    unsigned char lb[8];
    for (int i = 0; i < 8; i++) lb[i] = (unsigned char)(bits >> (56-8*i));
    /* Feed length without touching c->len accounting again. */
    for (int i = 0; i < 8; i++) {
        c->buf[c->buflen++] = lb[i];
        if (c->buflen == 64) { sb_sha_block(c, c->buf); c->buflen = 0; }
    }
    static const char hex[] = "0123456789abcdef";
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            out[i*8+j] = hex[(c->h[i] >> (28-4*j)) & 0xf];
    out[64] = 0;
}
int sb_sha256_hex_of(const unsigned char *data, size_t len,
                     char out[SB_SHA_LEN]) {
    if (!out || (!data && len)) return -1;
    sb_sha256 c; sb_sha256_init(&c);
    if (len) sb_sha256_update(&c, data, len);
    sb_sha256_final_hex(&c, out); return 0;
}

/* --- Queue runner: download -> verify -> install dispatch --- */
typedef struct { sb_sha256 sha; sb_sink sink; void *sink_ctx;
                 unsigned long long bytes; int sink_failed; } run_ctx;
static int run_sink(void *ctx, const unsigned char *data, size_t len) {
    run_ctx *r = ctx;
    sb_sha256_update(&r->sha, data, len);
    r->bytes += len;
    if (r->sink && r->sink(r->sink_ctx, data, len) != 0) {
        r->sink_failed = 1; return -1;
    }
    return 0;
}
static sb_job *job_mut(sb_queue *q, const char *id) {
    for (size_t i = 0; i < q->count; i++)
        if (!strcmp(q->jobs[i].id, id)) return &q->jobs[i];
    return NULL;
}
static sb_status fail(sb_queue *q, const char *id, const char *err,
                      sb_status st) {
    sb_job *j = job_mut(q, id);
    if (j && j->state != SB_Q_DONE) {
        j->state = SB_Q_FAILED; copy(j->error, sizeof j->error, err);
    }
    return st;
}
static int ends_pkg(const char *s) {
    size_t n = strlen(s);
    return n > 4 && !strcmp(s + n - 4, ".pkg");
}
static int hex_eq_ci(const char *a, const char *b) {
    for (int i = 0; i < 64; i++) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'F') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'F') y = (char)(y - 'A' + 'a');
        if (!x || x != y) return 0;
    }
    return a[64] == 0 && b[64] == 0;
}
sb_status sb_run_job(sb_queue *q, const sb_catalog *cat, const char *id,
                     const sb_transport *transport, sb_sink sink,
                     void *sink_ctx, const char *local_path) {
    if (!q || !cat || !id || !transport || !transport->download ||
        !transport->post) return SB_ERR_ARG;
    const sb_item *item = sb_catalog_find(cat, id);
    if (!item) return SB_ERR_NOT_FOUND;
    sb_job *j = job_mut(q, id);
    if (!j) return SB_ERR_NOT_FOUND;
    if (j->state != SB_Q_QUEUED) return SB_ERR_STATE;
    if (!item->url[0]) return fail(q, id, "missing_url", SB_ERR_ARG);
    j->attempts++; j->bytes = 0; j->error[0] = 0;
    if (sb_queue_advance(q, id, SB_Q_DOWNLOADING, 0, NULL) != SB_OK)
        return SB_ERR_STATE;
    run_ctx r; memset(&r, 0, sizeof r);
    sb_sha256_init(&r.sha); r.sink = sink; r.sink_ctx = sink_ctx;
    long status = 0; char detail[64] = {0};
    sb_status st = transport->download(transport->ctx, item->url,
                                       run_sink, &r, &status,
                                       detail, sizeof detail);
    j = job_mut(q, id); if (j) j->bytes = r.bytes;
    if (r.sink_failed) return fail(q, id, "sink_write_failed",
                                   SB_ERR_TRANSPORT);
    if (st != SB_OK) {
        char e[96];
        if (detail[0])
            snprintf(e, sizeof e, "download_transport_error:%s", detail);
        else
            snprintf(e, sizeof e, "download_transport_error");
        return fail(q, id, e, st);
    }
    if (status != 200) {
        char e[96]; snprintf(e, sizeof e, "download_http_%ld", status);
        return fail(q, id, e, SB_ERR_HTTP);
    }
    sb_queue_advance(q, id, SB_Q_VERIFYING, 0, NULL);
    if (strlen(item->sha256) != 64)
        return fail(q, id, "missing_checksum", SB_ERR_CHECKSUM);
    char got[SB_SHA_LEN]; sb_sha256_final_hex(&r.sha, got);
    if (!hex_eq_ci(got, item->sha256))
        return fail(q, id, "checksum_mismatch", SB_ERR_CHECKSUM);
    sb_queue_advance(q, id, SB_Q_INSTALLING, 0, NULL);
    sb_request req; char body[600]; body[0] = 0;
    int is_pkg = ends_pkg(item->filename[0] ? item->filename : item->url);
    if (is_pkg) {
        if (!local_path || !*local_path)
            return fail(q, id, "missing_local_path", SB_ERR_ARG);
        if (sb_build_pkg_install_request(local_path, &req) != SB_OK ||
            sb_build_pkg_install_body(local_path, body, sizeof body) < 0)
            return fail(q, id, "install_request_build_failed", SB_ERR_ARG);
    } else {
        if (sb_build_launch_request(id, &req) != SB_OK)
            return fail(q, id, "install_request_build_failed", SB_ERR_ARG);
    }
    char resp[1024]; resp[0] = 0; status = 0;
    st = transport->post(transport->ctx, &req, body, resp,
                         sizeof resp, &status);
    if (st != SB_OK)
        return fail(q, id, is_pkg ? "pkg_manager_unreachable"
                                  : "payload_manager_unreachable", st);
    if (status != 200) {
        char e[96]; snprintf(e, sizeof e, "install_http_%ld", status);
        return fail(q, id, e, SB_ERR_HTTP);
    }
    if (is_pkg && resp[0] && !strstr(resp, "\"success\":true"))
        return fail(q, id, "pkg_manager_rejected", SB_ERR_HTTP);
    if (!is_pkg && strstr(resp, "\"ok\":false"))
        return fail(q, id, "payload_manager_rejected", SB_ERR_HTTP);
    sb_queue_advance(q, id, SB_Q_DONE, 100, NULL);
    return SB_OK;
}
