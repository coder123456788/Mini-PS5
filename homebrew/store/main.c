/* Mini PS5 Store payload: homebrew store for firmware 14.40.
 * On startup it also installs its home-screen tile (Media tab,
 * deeplink to http://127.0.0.1:8845/); pkg-source/ holds the same
 * tile as an installable .pkg source tree.
 *
 * Why not fork the LightningMods Store app (NPXS39041)? It is GPL-3.0
 * open source, but as a sandboxed PS5 app it needs etaHEN's
 * app-jailbreak daemon to unsandbox itself; etaHEN has no 14.40
 * build, so the app stops at "etaHEN did not give the Store access".
 * A payload process is already privileged, so this store runs as a
 * payload instead: it serves the browse/install UI over HTTP and
 * proxies install-state, update and launch to Payload Manager's
 * local API (127.0.0.1:8084, API level 1). First-time installs go
 * through Payload Manager's GET tab, which is the only route that
 * can install a payload that is not installed yet.
 *
 * Legal homebrew only: the catalog lists Mini PS5 payloads.
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/stat.h>
#include <ps5/kernel.h>
#include "icon0.h"

#define STORE_PORT 8845
#define PLDMGR_PORT 8084

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

static void notify(const char *msg)
{
    notify_request_t req;
    memset(&req, 0, sizeof req);
    snprintf(req.message, sizeof req.message, "%s", msg);
    sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
}

static const char CATALOG_JSON[] =
    "{\"name\":\"Mini PS5 Store\",\"payloads\":["
    "{\"id\":\"mini-ps5-diagnostics\",\"name\":\"Mini PS5 Diagnostics\","
    "\"version\":\"v0.1.0\",\"category\":\"Diagnostics\","
    "\"description\":\"Model name + CPU temperature notification. "
    "Console-verified on Slim 14.40.\"},"
    "{\"id\":\"pkg-manager-mini\",\"name\":\"PKG Manager (Mini PS5 fork)\","
    "\"version\":\"v1.5.1-mini1\",\"category\":\"Tools\","
    "\"description\":\"Install .pkg homebrew from USB or internet. "
    "Same UI as upstream, hardened startup for 14.40.\"},"
    "{\"id\":\"mini-ps5-store\",\"name\":\"Mini PS5 Store\","
    "\"version\":\"v0.1.0\",\"category\":\"Tools\","
    "\"description\":\"This store. Browse, launch and update Mini PS5 "
    "payloads without etaHEN.\"}]}";

static const char INDEX_HTML[] =
    "<!doctype html><html><head><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Mini PS5 Store</title><style>"
    "body{background:#0b1020;color:#e8ecf8;font-family:system-ui,sans-serif;"
    "margin:0;padding:24px}h1{font-size:28px}.grid{display:grid;"
    "grid-template-columns:repeat(auto-fill,minmax(260px,1fr));gap:16px}"
    ".card{background:#151c33;border:1px solid #26325c;border-radius:14px;"
    "padding:18px}.cat{color:#7ea2ff;font-size:12px;text-transform:uppercase}"
    "button{background:#2f6bff;color:#fff;border:0;border-radius:8px;"
    "padding:9px 16px;margin:8px 8px 0 0;cursor:pointer}"
    "button.alt{background:#26325c}.state{color:#9fb0d8;font-size:13px}"
    "</style></head><body><h1>Mini PS5 Store</h1>"
    "<p class=state>Homebrew for PS5 Slim 14.40. No etaHEN needed. "
    "First install: Payload Manager &rarr; GET &rarr; Mini PS5 Payloads.</p>"
    "<div class=grid id=grid></div><script>"
    "async function load(){const c=await(await fetch('/api/catalog')).json();"
    "for(const p of c.payloads){const d=document.createElement('div');"
    "d.className='card';d.innerHTML='<div class=cat>'+p.category+'</div>"
    "<h3>'+p.name+'</h3><p>'+p.description+'</p>"
    "<p class=state id=s-'+p.id+'>checking...</p>"
    "<button onclick=\"act(\\'launch\\',\\''+p.id+'\\')\">Launch</button>"
    "<button class=alt onclick=\"act(\\'update\\',\\''+p.id+'\\')\">Update</button>';"
    "grid.appendChild(d);"
    "const s=await(await fetch('/api/status?id='+p.id)).json();"
    "document.getElementById('s-'+p.id).textContent=s.installed?"
    "'Installed '+(s.slots&&s.slots[0]?s.slots[0].installed_version:''):"
    "'Not installed - get it in Payload Manager GET tab';}}"
    "async function act(a,id){const r=await(await fetch('/api/'+a+'?id='+id,"
    "{method:'POST'})).json();alert(r.ok?a+' ok':(r.message||r.error||'failed'));"
    "load();}load();</script></body></html>";

/* Proxy one request to Payload Manager's API; returns malloc'd body. */
static char *pldmgr(const char *method, const char *path)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return NULL;
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(PLDMGR_PORT);
    a.sin_addr.s_addr = htonl(0x7f000001);
    if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) { close(s); return NULL; }
    char req[1024];
    int n = snprintf(req, sizeof req,
        "%s %s HTTP/1.1\r\nHost: 127.0.0.1\r\nX-PLDMGR-Request: 1\r\n"
        "Content-Length: 0\r\nConnection: close\r\n\r\n", method, path);
    if (write(s, req, n) != n) { close(s); return NULL; }
    size_t cap = 16384, len = 0;
    char *buf = malloc(cap);
    if (!buf) { close(s); return NULL; }
    ssize_t r;
    while ((r = read(s, buf + len, cap - len - 1)) > 0) {
        len += (size_t)r;
        if (len + 1 >= cap) break;
    }
    close(s);
    buf[len] = '\0';
    char *body = strstr(buf, "\r\n\r\n");
    if (!body) { free(buf); return NULL; }
    char *out = strdup(body + 4);
    free(buf);
    return out;
}


/* Home-screen tile: same deeplink shortcut mechanism Payload Manager
 * and PKG Manager use. Writes /user/app/MPST00001/sce_sys/{param.json,
 * icon0.png} and registers the title; the tile (Media tab) opens the
 * store UI at http://127.0.0.1:8845/ in the console browser. This is
 * what the .pkg in pkg-source/ installs too; doing it from the payload
 * means the tile appears even without installing the package. No
 * etaHEN involved: a payload process may write /user/app and call
 * sceAppInstUtil directly. */
static const char TILE_PARAM_JSON[] =
    "{\n"
    "    \"titleId\": \"MPST00001\",\n"
    "    \"applicationCategoryType\": 65536,\n"
    "    \"deeplinkUri\": \"http://127.0.0.1:8845/\",\n"
    "    \"localizedParameters\": {\n"
    "        \"defaultLanguage\": \"en-US\",\n"
    "        \"en-US\": { \"titleName\": \"Mini PS5 Store\" }\n"
    "    }\n"
    "}\n";

int sceAppInstUtilInitialize(void);
int sceAppInstUtilTerminate(void);
int sceAppInstUtilAppInstallAll(void *);

static int write_file(const char *path, const void *data, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    int ok = fwrite(data, 1, len, f) == len;
    return fclose(f) == 0 && ok ? 0 : -1;
}

static void install_tile(void)
{
    mkdir("/user/app/MPST00001", 0755);
    mkdir("/user/app/MPST00001/sce_sys", 0755);
    if (write_file("/user/app/MPST00001/sce_sys/param.json",
                   TILE_PARAM_JSON, sizeof(TILE_PARAM_JSON) - 1) != 0 ||
        write_file("/user/app/MPST00001/sce_sys/icon0.png",
                   STORE_ICON_PNG, STORE_ICON_PNG_LEN) != 0) {
        notify("Mini PS5 Store: tile files failed");
        return;
    }
    if (sceAppInstUtilInitialize() != 0) {
        notify("Mini PS5 Store: tile register init failed");
        return;
    }
    int (*install_title_dir)(const char *, const char *, void *) = NULL;
    uint32_t handle = 0;
    if (!kernel_dynlib_handle(-1, "libSceAppInstUtil.sprx", &handle))
        install_title_dir = (void *)kernel_dynlib_resolve(-1, handle,
                                                           "Wudg3Xe3heE");
    int rc = install_title_dir
        ? install_title_dir("MPST00001", "/user/app/", NULL)
        : sceAppInstUtilAppInstallAll(NULL);
    sceAppInstUtilTerminate();
    notify(rc == 0 ? "Mini PS5 Store tile ready (Media tab)"
                   : "Mini PS5 Store: tile register failed");
}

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

static int valid_id(const char *id)
{
    if (!id || !*id) return 0;
    for (const char *p = id; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '-'))
            return 0;
    return 1;
}

int main(void)
{
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { notify("Mini PS5 Store: socket failed"); return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(STORE_PORT);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(srv, (struct sockaddr *)&a, sizeof a) < 0 || listen(srv, 8) < 0) {
        notify("Mini PS5 Store: port 8845 unavailable (already running?)");
        return 1;
    }
    install_tile();
    notify("Mini PS5 Store ready on port 8845");
    for (;;) {
        int c = accept(srv, NULL, NULL);
        if (c < 0) continue;
        char req[4096] = {0};
        ssize_t r = read(c, req, sizeof req - 1);
        if (r <= 0) { close(c); continue; }
        char method[8] = {0}, path[512] = {0};
        sscanf(req, "%7s %511s", method, path);
        char *q = strchr(path, '?');
        char id[128] = {0};
        if (q) {
            *q = '\0';
            const char *p = strstr(q + 1, "id=");
            if (p) snprintf(id, sizeof id, "%s", p + 3);
            char *amp = strchr(id, '&');
            if (amp) *amp = '\0';
        }
        if (strcmp(path, "/") == 0) {
            send_resp(c, "text/html", INDEX_HTML);
        } else if (strcmp(path, "/api/catalog") == 0) {
            send_resp(c, "application/json", CATALOG_JSON);
        } else if (valid_id(id) &&
                   (strcmp(path, "/api/status") == 0 ||
                    strcmp(path, "/api/launch") == 0 ||
                    strcmp(path, "/api/update") == 0)) {
            char up[256];
            snprintf(up, sizeof up, "/api/v1/%s?id=%s", path + 5, id);
            char *body = pldmgr(strcmp(path, "/api/status") == 0 ? "GET" : "POST", up);
            send_resp(c, "application/json",
                      body ? body :
                      "{\"ok\":false,\"error\":\"pldmgr_unreachable\","
                      "\"message\":\"Payload Manager API not reachable\"}");
            free(body);
        } else {
            send_resp(c, "application/json",
                      "{\"ok\":false,\"error\":\"not_found\"}");
        }
        close(c);
    }
    return 0;
}
