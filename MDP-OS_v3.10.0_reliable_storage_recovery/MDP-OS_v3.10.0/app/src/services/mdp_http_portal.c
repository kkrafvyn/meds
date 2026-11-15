#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_device_wifi_config.h"
#include "mdp/mdp_http_portal.h"
#include "mdp/mdp_inventory.h"
#include "mdp/mdp_offline.h"
#include "mdp/mdp_wifi.h"
#include "mdp/mdp_wifi_ap.h"

#if defined(CONFIG_MDP_HTTP_PORTAL) && defined(CONFIG_NET_SOCKETS)

#include <zephyr/logging/log.h>
#include <zephyr/net/socket.h>
#include <zephyr/sys/reboot.h>

LOG_MODULE_REGISTER(mdp_http_portal, CONFIG_LOG_DEFAULT_LEVEL);

#define MDP_HTTP_PORT 80
#define MDP_HTTP_STACK_SIZE 4096
#define MDP_HTTP_BUF 2048

static K_THREAD_STACK_DEFINE(http_stack, MDP_HTTP_STACK_SIZE);
static struct k_thread http_thread;
static volatile bool http_running;
static k_tid_t http_tid;

static const char HTML_PAGE[] =
    "<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport "
    "content=\"width=device-width,initial-scale=1\"><title>MDP Setup</title>"
    "<style>body{font-family:system-ui,sans-serif;margin:1rem;max-width:40rem}"
    "input,button,select{font:inherit;margin:.25rem 0;width:100%;box-sizing:border-box}"
    "button{padding:.5rem}.row{margin:.75rem 0}#status{white-space:pre-wrap}</style>"
    "</head><body><h1 id=title>Wi-Fi setup</h1>"
    "<p id=banner></p>"
    "<div class=row><button onclick=scan()>Scan</button></div>"
    "<div class=row><label>SSID<br><input id=ssid list=ssidlist>"
    "<datalist id=ssidlist></datalist></label></div>"
    "<div class=row><label>Password<br><input id=pass type=password></label></div>"
    "<div class=row><label><input id=open type=checkbox> Open network</label></div>"
    "<div class=row><button onclick=save()>Save</button></div>"
    "<pre id=status></pre>"
    "<h2>Connected</h2><pre id=devices></pre>"
    "<script>"
    "async function j(u,o){const r=await fetch(u,o);return r.json()}"
    "async function refresh(){try{const c=await j('/api/config');"
    "document.getElementById('ssid').value=c.ssid||'';"
    "document.getElementById('banner').textContent=c.first_boot?"
    "'First boot: configure Wi-Fi':'Configure Wi-Fi';"
    "const s=await j('/api/status');document.getElementById('status').textContent="
    "JSON.stringify(s,null,2);"
    "const d=await j('/api/devices');document.getElementById('devices').textContent="
    "JSON.stringify(d,null,2)}catch(e){document.getElementById('status').textContent=e}}"
    "async function scan(){const d=await j('/api/wifi/scan');const dl=document.getElementById('ssidlist');"
    "dl.innerHTML='';(d.networks||[]).forEach(n=>{const o=document.createElement('option');"
    "o.value=n.ssid;dl.appendChild(o)});"
    "document.getElementById('status').textContent=JSON.stringify(d,null,2)}"
    "async function save(){const body={ssid:document.getElementById('ssid').value,"
    "password:document.getElementById('pass').value,"
    "open_network:document.getElementById('open').checked};"
    "const r=await j('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},"
    "body:JSON.stringify(body)});"
    "document.getElementById('status').textContent=JSON.stringify(r,null,2);"
    "if(r.ok&&r.restart){setTimeout(()=>location.reload(),3000)}}"
    "refresh();setInterval(refresh,5000);"
    "</script></body></html>";

static void send_all(int fd, const char *data, size_t len)
{
    while (len > 0U) {
        ssize_t n = zsock_send(fd, data, len, 0);
        if (n <= 0) {
            return;
        }
        data += n;
        len -= (size_t)n;
    }
}

static void send_response(int fd, int code, const char *ctype, const char *body)
{
    char hdr[192];
    size_t body_len = (body != NULL) ? strlen(body) : 0U;
    const char *reason = (code == 200) ? "OK" : ((code == 302) ? "Found" : "Error");

    (void)snprintf(hdr, sizeof(hdr),
                   "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %u\r\n"
                   "Connection: close\r\nAccess-Control-Allow-Origin: *\r\n\r\n",
                   code, reason, ctype, (unsigned int)body_len);
    send_all(fd, hdr, strlen(hdr));
    if (body_len > 0U) {
        send_all(fd, body, body_len);
    }
}

static void send_redirect(int fd, const char *loc)
{
    char hdr[160];
    (void)snprintf(hdr, sizeof(hdr),
                   "HTTP/1.1 302 Found\r\nLocation: %s\r\nContent-Length: 0\r\n"
                   "Connection: close\r\n\r\n",
                   loc);
    send_all(fd, hdr, strlen(hdr));
}

static bool json_get_string(const char *json, const char *key, char *out, size_t cap)
{
    char pattern[48];
    const char *p;
    size_t i = 0U;

    if (json == NULL || key == NULL || out == NULL || cap == 0U) {
        return false;
    }
    out[0] = '\0';
    (void)snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    p = strstr(json, pattern);
    if (p == NULL) {
        return false;
    }
    p = strchr(p + strlen(pattern), ':');
    if (p == NULL) {
        return false;
    }
    p++;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != '"') {
        return false;
    }
    p++;
    while (*p != '\0' && *p != '"' && i + 1U < cap) {
        if (*p == '\\' && p[1] != '\0') {
            p++;
        }
        out[i++] = *p++;
    }
    out[i] = '\0';
    return true;
}

static bool json_get_bool(const char *json, const char *key, bool *out)
{
    char pattern[48];
    const char *p;

    if (json == NULL || key == NULL || out == NULL) {
        return false;
    }
    (void)snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    p = strstr(json, pattern);
    if (p == NULL) {
        return false;
    }
    p = strchr(p + strlen(pattern), ':');
    if (p == NULL) {
        return false;
    }
    p++;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (strncmp(p, "true", 4) == 0) {
        *out = true;
        return true;
    }
    if (strncmp(p, "false", 5) == 0) {
        *out = false;
        return true;
    }
    return false;
}

static void handle_get_config(int fd)
{
    struct mdp_device_wifi_public pub;
    char body[512];

    if (mdp_device_wifi_config_get_public(&pub) != 0) {
        send_response(fd, 500, "application/json",
                      "{\"ok\":false,\"error\":\"config\"}");
        return;
    }
    (void)snprintf(body, sizeof(body),
                   "{\"ok\":true,\"ssid\":\"%s\",\"wifi_password_set\":%s,"
                   "\"open_network\":%s,\"first_boot\":%s,"
                   "\"ward_url\":\"%s\",\"fallback_url\":\"%s\",\"sta_ipv4\":\"%s\"}",
                   pub.ssid,
                   pub.wifi_password_set ? "true" : "false",
                   pub.open_network ? "true" : "false",
                   pub.first_boot ? "true" : "false",
                   pub.ward_url, pub.fallback_url, pub.sta_ipv4);
    send_response(fd, 200, "application/json", body);
}

static void handle_post_config(int fd, const char *body)
{
    char ssid[MDP_WIFI_SSID_MAX + 1U];
    char password[MDP_WIFI_PSK_MAX + 1U];
    bool open_network = false;
    enum mdp_device_wifi_apply_result result;
    char sta_ip[16];
    char resp[384];
    int rc;

    ssid[0] = '\0';
    password[0] = '\0';
    (void)json_get_string(body, "ssid", ssid, sizeof(ssid));
    (void)json_get_string(body, "password", password, sizeof(password));
    (void)json_get_bool(body, "open_network", &open_network);

    rc = mdp_device_wifi_config_apply(ssid, password, open_network, true, &result,
                                      sta_ip, sizeof(sta_ip));
    memset(password, 0, sizeof(password));
    if (rc == 0 && result == MDP_DEVICE_WIFI_APPLY_OK) {
        (void)snprintf(resp, sizeof(resp),
                       "{\"ok\":true,\"result\":\"ok\",\"sta_ipv4\":\"%s\",\"restart\":true}",
                       sta_ip);
        send_response(fd, 200, "application/json", resp);
        k_sleep(K_MSEC(500));
        sys_reboot(SYS_REBOOT_COLD);
        return;
    }
    (void)snprintf(resp, sizeof(resp),
                   "{\"ok\":false,\"result\":%d,\"error\":%d,\"restart\":false}",
                   (int)result, rc);
    send_response(fd, 200, "application/json", resp);
}

static void handle_wifi_scan(int fd)
{
    /* Zephyr scan plumbing varies by driver; return empty list when unavailable. */
    send_response(fd, 200, "application/json",
                  "{\"ok\":true,\"networks\":[]}");
}

static void handle_devices(int fd)
{
    char body[1536];
    size_t off = 0U;
    size_t n;

    (void)mdp_inventory_rescan();
    n = mdp_inventory_count();
    off += (size_t)snprintf(body + off, sizeof(body) - off, "{\"ok\":true,\"devices\":[");
    for (size_t i = 0U; i < n && off + 96U < sizeof(body); ++i) {
        struct mdp_inventory_entry e;
        if (mdp_inventory_get(i, &e) != 0) {
            continue;
        }
        if (i > 0U) {
            body[off++] = ',';
        }
        off += (size_t)snprintf(
            body + off, sizeof(body) - off,
            "{\"kind\":\"%s\",\"id\":\"%s\",\"name\":\"%s\",\"state\":\"%s\","
            "\"detail\":\"%s\",\"level\":%d,\"required\":%s}",
            mdp_inventory_kind_name(e.kind), e.id, e.name,
            mdp_inventory_state_name(e.state), e.detail, (int)e.level,
            e.required ? "true" : "false");
    }
    if (off < sizeof(body) - 3U) {
        off += (size_t)snprintf(body + off, sizeof(body) - off, "]}");
    }
    send_response(fd, 200, "application/json", body);
}

static void handle_gpio(int fd)
{
    char body[1536];
    size_t off = 0U;
    size_t n;

    (void)mdp_inventory_rescan();
    n = mdp_inventory_gpio_count();
    off += (size_t)snprintf(body + off, sizeof(body) - off, "{\"ok\":true,\"gpio\":[");
    for (size_t i = 0U; i < n && off + 80U < sizeof(body); ++i) {
        struct mdp_gpio_inventory_entry g;
        if (mdp_inventory_gpio_get(i, &g) != 0) {
            continue;
        }
        if (i > 0U) {
            body[off++] = ',';
        }
        off += (size_t)snprintf(
            body + off, sizeof(body) - off,
            "{\"pin\":%u,\"name\":\"%s\",\"role\":\"%s\",\"level\":%d,"
            "\"reserved\":%s,\"conflict\":%s,\"last_change_ms\":%u}",
            (unsigned int)g.pin_number, g.name, g.role, (int)g.level,
            g.reserved ? "true" : "false", g.conflict ? "true" : "false",
            (unsigned int)g.last_change_ms);
    }
    if (off < sizeof(body) - 3U) {
        off += (size_t)snprintf(body + off, sizeof(body) - off, "]}");
    }
    send_response(fd, 200, "application/json", body);
}

static void handle_live(int fd)
{
    struct mdp_live_snapshot snap;
    char body[320];

    if (mdp_offline_live_get(&snap) != 0) {
        send_response(fd, 200, "application/json",
                      "{\"ok\":true,\"valid\":false}");
        return;
    }
    (void)snprintf(body, sizeof(body),
                   "{\"ok\":true,\"valid\":%s,\"hr_bpm\":%d,\"spo2_pct\":%d,"
                   "\"temp_c_x100\":%d,\"resp_rpm\":%d,\"alarm_flags\":%u,"
                   "\"uptime_s\":%u,\"captured_uptime_s\":%u}",
                   snap.valid ? "true" : "false", (int)snap.hr_bpm,
                   (int)snap.spo2_pct, (int)snap.temp_c_x100, (int)snap.resp_rpm,
                   (unsigned int)snap.alarm_flags, (unsigned int)snap.uptime_s,
                   (unsigned int)snap.captured_uptime_s);
    send_response(fd, 200, "application/json", body);
}

static void handle_status(int fd)
{
    struct mdp_offline_status st;
    char body[640];

    (void)mdp_offline_update();
    if (mdp_offline_status_get(&st) != 0) {
        send_response(fd, 500, "application/json", "{\"ok\":false}");
        return;
    }
    (void)snprintf(
        body, sizeof(body),
        "{\"ok\":true,\"mode\":\"%s\",\"banner\":\"%s\",\"ap_active\":%s,"
        "\"ap_ssid\":\"%s\",\"sta_connected\":%s,\"sta_ssid\":\"%s\","
        "\"sta_ipv4\":\"%s\",\"ward_reachable\":%s,\"sync_pending\":%u,"
        "\"sync_capacity\":%u,\"sync_nearly_full\":%s,\"writes_allowed\":%s,"
        "\"live_cached\":%s,\"live_age_s\":%u}",
        mdp_connectivity_mode_name(st.mode), st.banner,
        st.ap_active ? "true" : "false", st.ap_ssid,
        st.sta_connected ? "true" : "false", st.sta_ssid, st.sta_ipv4,
        st.ward_reachable ? "true" : "false", (unsigned int)st.sync_pending,
        (unsigned int)st.sync_capacity, st.sync_nearly_full ? "true" : "false",
        st.writes_allowed ? "true" : "false", st.live_cached ? "true" : "false",
        (unsigned int)st.live_age_s);
    send_response(fd, 200, "application/json", body);
}

static bool is_captive_probe(const char *path)
{
    return (strcmp(path, "/generate_204") == 0) ||
           (strcmp(path, "/gen_204") == 0) ||
           (strcmp(path, "/hotspot-detect.html") == 0) ||
           (strcmp(path, "/library/test/success.html") == 0) ||
           (strcmp(path, "/ncsi.txt") == 0) ||
           (strcmp(path, "/connecttest.txt") == 0);
}

static void handle_client(int fd)
{
    char buf[MDP_HTTP_BUF];
    ssize_t n;
    char method[8];
    char path[96];
    char *body;
    char *line_end;

    n = zsock_recv(fd, buf, sizeof(buf) - 1U, 0);
    if (n <= 0) {
        return;
    }
    buf[n] = '\0';
    method[0] = '\0';
    path[0] = '\0';
    if (sscanf(buf, "%7s %95s", method, path) != 2) {
        send_response(fd, 400, "text/plain", "bad request");
        return;
    }

    body = strstr(buf, "\r\n\r\n");
    if (body != NULL) {
        body += 4;
    } else {
        body = "";
    }
    line_end = strchr(path, '?');
    if (line_end != NULL) {
        *line_end = '\0';
    }

    if (strcmp(method, "GET") == 0) {
        if (is_captive_probe(path) || strcmp(path, "/") == 0) {
            if (is_captive_probe(path)) {
                send_redirect(fd, "http://192.168.4.1/");
                return;
            }
            send_response(fd, 200, "text/html; charset=utf-8", HTML_PAGE);
            return;
        }
        if (strcmp(path, "/api/config") == 0) {
            handle_get_config(fd);
            return;
        }
        if (strcmp(path, "/api/wifi/scan") == 0) {
            handle_wifi_scan(fd);
            return;
        }
        if (strcmp(path, "/api/devices") == 0) {
            handle_devices(fd);
            return;
        }
        if (strcmp(path, "/api/gpio") == 0) {
            handle_gpio(fd);
            return;
        }
        if (strcmp(path, "/api/live") == 0) {
            handle_live(fd);
            return;
        }
        if (strcmp(path, "/api/status") == 0) {
            handle_status(fd);
            return;
        }
        send_response(fd, 404, "application/json", "{\"ok\":false,\"error\":\"not_found\"}");
        return;
    }

    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/config") == 0) {
        handle_post_config(fd, body);
        return;
    }

    send_response(fd, 404, "application/json", "{\"ok\":false,\"error\":\"not_found\"}");
}

static void http_thread_fn(void *a, void *b, void *c)
{
    int sock;
    struct sockaddr_in addr;

    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    sock = zsock_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0) {
        LOG_ERR("HTTP socket failed");
        http_running = false;
        return;
    }
    {
        int yes = 1;
        (void)zsock_setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(MDP_HTTP_PORT);
    if (zsock_bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        LOG_ERR("HTTP bind failed");
        zsock_close(sock);
        http_running = false;
        return;
    }
    if (zsock_listen(sock, 2) < 0) {
        LOG_ERR("HTTP listen failed");
        zsock_close(sock);
        http_running = false;
        return;
    }
    LOG_INF("HTTP portal listening on :%d", MDP_HTTP_PORT);

    while (http_running) {
        struct sockaddr_in client;
        socklen_t client_len = sizeof(client);
        int cfd = zsock_accept(sock, (struct sockaddr *)&client, &client_len);
        if (cfd < 0) {
            k_sleep(K_MSEC(50));
            continue;
        }
        handle_client(cfd);
        zsock_close(cfd);
    }
    zsock_close(sock);
}

int mdp_http_portal_start(void)
{
    if (http_running) {
        return 0;
    }
    http_running = true;
    http_tid = k_thread_create(&http_thread, http_stack, K_THREAD_STACK_SIZEOF(http_stack),
                               http_thread_fn, NULL, NULL, NULL, 8, 0, K_NO_WAIT);
    k_thread_name_set(http_tid, "mdp_http");
    return 0;
}

int mdp_http_portal_stop(void)
{
    http_running = false;
    return 0;
}

bool mdp_http_portal_is_running(void)
{
    return http_running;
}

#else /* stubs */

int mdp_http_portal_start(void) { return -ENOTSUP; }
int mdp_http_portal_stop(void) { return -ENOTSUP; }
bool mdp_http_portal_is_running(void) { return false; }

#endif
