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
    const sb_job *ex = sb_queue_find(q, id);
    if (ex && ex->state != SB_Q_DONE && ex->state != SB_Q_FAILED)
        return SB_ERR_STATE;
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
sb_status sb_build_pkg_install_request(const char *pkg_url, sb_request *out) {
    if (!pkg_url || !out || !*pkg_url) return SB_ERR_ARG;
    memset(out, 0, sizeof *out);
    copy(out->method, sizeof out->method, "POST");
    copy(out->host, sizeof out->host, "127.0.0.1"); out->port = 8844;
    snprintf(out->path, sizeof out->path, "/api/install?url=%s", pkg_url);
    return SB_OK;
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
            "\"state\":\"%s\",\"progress\":%d}",
            i ? "," : "", cat->items[i].id, cat->items[i].name,
            cat->items[i].version, j ? qname(j->state) : "available",
            j ? j->progress : 0);
        if (n < 0 || (size_t)n >= cap - off) return -1;
        off += (size_t)n;
    }
    n = snprintf(buf + off, cap - off, "]}");
    if (n < 0 || (size_t)n >= cap - off) return -1;
    return (int)(off + (size_t)n);
}
