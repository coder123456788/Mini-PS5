/* Mini PS5 Store backend payload (port 8846): catalog/queue/health
 * JSON for native Store integration. Privileged daemon is only its
 * mock interface (absent): health reports native_store_usable=false
 * until a real daemon exists on 14.40. No credential patching. */
#include "store_backend.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
extern void sceKernelSendNotificationRequest(int, void *, size_t, int);
static void notify(const char *m) {
    struct { char pad[45]; char msg[3075]; } r;
    memset(&r, 0, sizeof r); snprintf(r.msg, sizeof r.msg, "%s", m);
    sceKernelSendNotificationRequest(0, &r, sizeof r, 0);
}
static const char *CATALOG_JSON =
 "{\"payloads\":["
 "{\"id\":\"mini-ps5-diagnostics\",\"name\":\"Mini PS5 Diagnostics\",\"version\":\"v0.1.0\"},"
 "{\"id\":\"pkg-manager-mini\",\"name\":\"PKG Manager (Mini PS5 fork)\",\"version\":\"v1.5.1-mini1\"},"
 "{\"id\":\"mini-ps5-store\",\"name\":\"Mini PS5 Store\",\"version\":\"v0.2.0\"}]}";
int main(void) {
    sb_catalog cat; sb_catalog_parse(&cat, CATALOG_JSON);
    sb_queue q; memset(&q, 0, sizeof q);
    sb_mock_daemon mock = { SB_DAEMON_ABSENT };
    sb_daemon_iface daemon = sb_mock_daemon_iface(&mock);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_port = htons(8846);
    a.sin_addr.s_addr = INADDR_ANY;
    if (srv < 0 || bind(srv, (struct sockaddr *)&a, sizeof a) || listen(srv, 4)) {
        notify("Mini PS5 Store backend: port 8846 unavailable"); return 1;
    }
    notify("Mini PS5 Store backend ready on port 8846 (daemon absent)");
    for (;;) {
        int c = accept(srv, NULL, NULL); if (c < 0) continue;
        char req[1024] = {0}; recv(c, req, sizeof req - 1, 0);
        char body[4096]; int n = -1;
        if (strstr(req, "GET /api/v2/status"))
            n = sb_render_status_json(&cat, &q, &daemon, body, sizeof body);
        char out[4608];
        int m = n >= 0
            ? snprintf(out, sizeof out,
                "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
                "Content-Length: %d\r\nConnection: close\r\n\r\n%s", n, body)
            : snprintf(out, sizeof out,
                "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n"
                "Connection: close\r\n\r\n");
        send(c, out, (size_t)m, 0); close(c);
    }
}
