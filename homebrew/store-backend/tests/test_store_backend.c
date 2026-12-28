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
    assert(sb_build_pkg_install_request("https://x/y.pkg", &r) == SB_OK);
    assert(r.port == 8844 && strstr(r.path, "/api/install?url="));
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
    char buf[2048];
    int n = sb_render_status_json(&cat, &q, &d, buf, sizeof buf);
    assert(n > 0 && strstr(buf, "\"native_store_usable\":false"));
    assert(strstr(buf, "\"state\":\"done\""));
    assert(sb_render_status_json(&cat, &q, &d, buf, 16) == -1);
    puts("store_backend: all tests passed");
    return 0;
}
