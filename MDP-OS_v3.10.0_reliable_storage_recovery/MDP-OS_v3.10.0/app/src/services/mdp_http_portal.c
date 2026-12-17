#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_device_wifi_config.h"
#include "mdp/mdp_http_portal.h"
#include "mdp/mdp_inventory.h"
#include "mdp/mdp_offline.h"
#include "mdp/mdp_portal_codec.h"
#include "mdp/mdp_product_runtime.h"
#include "mdp/mdp_setup.h"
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
static volatile bool http_alive;
static int active_client = -1;
/* One server thread owns these bounded buffers. No per-request heap allocation.
 */
static char request_buffer[MDP_HTTP_BUF];
static char response_buffer[4096];
static struct mdp_wifi_scan_entry scan_entries[MDP_WIFI_SCAN_MAX];

static const char HTML_PAGE[] =
    "<!DOCTYPE html><html lang=en><head><meta charset=utf-8><meta "
    "name=viewport "
    "content=\"width=device-width,initial-scale=1,viewport-fit=cover\"><meta "
    "name=apple-mobi"
    "le-web-app-capable content=yes><meta name=theme-color "
    "content=#F2F2F7><title>MDP</"
    "title><style>:root{--bg:#F2F2F7;--card:#fff;--label:#000;--secondary:#"
    "8E8E93;-"
    "-sep:rgba(60,60,67,.12);--tint:#007AFF;--fill:#E5E5EA;--radius:12px;--"
    "safe:env(safe-area-inset-top,0px)}*{box-sizing:border-box;-webkit-tap-"
    "highlight-color:tran"
    "sparent}html,body{margin:0;min-height:100%;background:var(--bg);color:var("
    "--label);font:400 17px/1.35 -apple-system,BlinkMacSystemFont,\"SF Pro "
    "Text\",\"SF Pro Dis"
    "play\",\"Helvetica "
    "Neue\",Helvetica,Arial,sans-serif;-webkit-font-smoothing:antialiased}."
    "wrap{max-width:428px;margin:0 auto;padding:calc(12px + var(--safe)) 16px 4"
    "0px}.brand{font-size:13px;font-weight:600;letter-spacing:.02em;color:var(-"
    "-tint);margin:8px 0 "
    "4px}h1{font-size:34px;font-weight:700;letter-spacing:-.02em;margin"
    ":0 0 "
    "8px;line-height:1.1}.sub{color:var(--secondary);font-size:15px;margin:0 0 "
    "22px;line-height:1.4}.section{color:var(--secondary);font-size:13px;font-"
    "weight:4"
    "00;text-transform:uppercase;letter-spacing:.02em;margin:22px 8px "
    "8px}.group{background:var(--card);border-radius:var(--radius);overflow:"
    "hidden;margin-bottom:8px"
    "}.row{display:flex;align-items:center;min-height:44px;padding:10px "
    "16px;gap:12px;position:relative}.row+.row::before{content:\"\";position:"
    "absolute;left:16px;righ"
    "t:0;top:0;height:1px;background:var(--sep)}.row.stack{flex-direction:"
    "column;align-items:stretch;gap:6px;padding:12px 16px}.lbl{flex:0 0 "
    "auto;min-width:88px;colo"
    "r:var(--label);font-size:17px}.val{flex:1;border:0;outline:0;background:"
    "transparent;font:inherit;color:var(--label);text-align:right;min-width:0;"
    "padding:0}.val:"
    ":placeholder{color:var(--secondary)}.val.left{text-align:left}.toggle{"
    "appearance:none;width:51px;height:31px;border-radius:16px;background:var(-"
    "-fill);position:"
    "relative;flex:0 0 auto;margin:0;transition:background .2s "
    "ease}.toggle:checked{background:var(--tint)}.toggle::after{content:\"\";"
    "position:absolute;top:2px;left:2"
    "px;width:27px;height:27px;border-radius:50%;background:#fff;box-shadow:0 "
    "1px 3px rgba(0,0,0,.18);transition:transform .2s "
    "ease}.toggle:checked::after{transform:"
    "translateX(20px)}.foot{display:flex;gap:10px;margin-top:20px}.btn{flex:1;"
    "border:0;border-radius:12px;min-height:50px;font:600 17px/1 "
    "inherit;padding:14px 16px}."
    "btn.primary{background:var(--tint);color:#fff}.btn.primary:active{opacity:"
    ".85}.btn.plain{background:transparent;color:var(--tint);font-weight:400}."
    "btn:disabled{"
    "opacity:.4}.nets{margin:0;padding:0;list-style:none}.nets "
    "li{display:flex;align-items:center;justify-content:space-between;min-"
    "height:44px;padding:10px 16px;cur"
    "sor:pointer;position:relative}.nets "
    "li+li::before{content:\"\";position:absolute;left:16px;right:0;top:0;"
    "height:1px;background:var(--sep)}.nets li:active{backgrou"
    "nd:rgba(0,0,0,.04)}.nets "
    ".meta{color:var(--secondary);font-size:15px;margin-left:12px}.status{"
    "margin:18px 8px 0;color:var(--secondary);font-size:13px;line-heigh"
    "t:1.45}.status "
    "b{color:var(--label);font-weight:600}.devices{margin:0;padding:0;list-"
    "style:none}.devices li{padding:12px 16px;position:relative}.devices "
    "li+li::"
    "before{content:\"\";position:absolute;left:16px;right:0;top:0;height:1px;"
    "background:var(--sep)}.devices .name{font-size:17px}.devices "
    ".detail{color:var(--secondar"
    "y);font-size:13px;margin-top:2px}.empty{padding:14px "
    "16px;color:var(--secondary);font-size:15px}</style></head><body><div "
    "class=wrap><div class=brand>MDP</div><"
    "h1>MDP setup</h1><p class=sub id=banner>Choose a network for this "
    "device.</p><div class=section>Local setup authorization</div><div "
    "class=group><div class=row><"
    "input class=val id=setupToken type=password placeholder=\"Code from local "
    "device or service console\"></div></div><div class=section>Device "
    "function</div><div cla"
    "ss=group><div class=row><select class=val id=product aria-label=\"Device "
    "function\"></select></div></div><div class=foot><button class=\"btn "
    "plain\" onclick=\"loadPr"
    "oducts()\">Load devices</button><button class=\"btn plain\" "
    "onclick=\"productAction(false)\">Check requirements</button><button "
    "class=\"btn primary\" onclick=\"productA"
    "ction(true)\">Apply</button></div><p class=status id=productResult>Enter "
    "the local setup code, then load the device list. Incomplete "
    "configurations remain blocke"
    "d.</p><div class=section>Network (optional)</div><div class=group><div "
    "class=\"row stack\"><span class=lbl>Name</span><input class=\"val left\" "
    "id=ssid list=ssidlis"
    "t placeholder=\"Network name\" autocomplete=off "
    "autocapitalize=none><datalist id=ssidlist></datalist></div><div "
    "class=\"row stack\"><span class=lbl>Password</span><"
    "input class=\"val left\" id=pass type=password placeholder=\"Optional\" "
    "autocomplete=current-password></div><div class=row><span class=lbl>Open "
    "network</span><span "
    "style=\"flex:1\"></span><input class=toggle id=open type=checkbox "
    "aria-label=\"Open network\"></div></div><div class=foot><button "
    "class=\"btn plain\" id=scanBtn type="
    "button onclick=scan()>Scan</button><button class=\"btn primary\" "
    "id=saveBtn type=button onclick=save()>Join</button></div><div "
    "id=netsBlock style=display:none><di"
    "v class=section>Nearby</div><div class=group><ul class=nets "
    "id=nets></ul></div></div><div class=section>Status</div><p class=status "
    "id=status>Checking...</p><di"
    "v class=section>Connected</div><div class=group><ul class=devices "
    "id=devices><li class=empty>Looking for "
    "devices...</li></ul></div></div><script>async function "
    "j(u,o){o=o||{};o.headers=Object.assign({},o.headers||{},{Authorization:'"
    "Bearer '+document.getElementById('setupToken').value});const r=await "
    "fetch(u,o);if(!r.ok"
    ")throw new Error('Setup authorization or request failed: "
    "'+r.status);return r.json()}function esc(t){return "
    "String(t).replace(/[&<>\"']/g,function(c){return({'&'"
    ":'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;',\"'\":'&#39;'})[c]})}"
    "function modeLabel(s){const m=(s&&s.mode)||'';return "
    "m==='online'?'Online':m==='local'?'Local onl"
    "y':m==='cached'?'Cached':(m||'Unknown')}async function "
    "refresh(){try{const c=await "
    "j('/api/"
    "config');if(!document.activeElement||(document.activeElement.id!=='ss"
    "id'&&document.activeElement.id!=='pass')){document.getElementById('ssid')."
    "value=c.ssid||''}document.getElementById('banner').textContent=c.first_"
    "boot?'Set up Wi"
    "-Fi to finish getting started.':'This device can stay on SoftAP while "
    "joining a network.';const s=await j('/api/status');const "
    "pending=(s&&s.sync_pending!=null)"
    "?s.sync_pending:0;document.getElementById('status').innerHTML='<b>'+"
    "modeLabel(s)+'</b> &middot; sync pending '+pending;const d=await "
    "j('/api/devices');const lis"
    "t=document.getElementById('devices');const "
    "items=(d&&d.devices)||[];if(!items.length){list.innerHTML='<li "
    "class=empty>No devices yet</li>';return}list.innerHTML"
    "=items.slice(0,12).map(function(e){return '<li><div "
    "class=name>'+esc(e.name||e.id||'Device')+'</div><div "
    "class=detail>'+esc(e.state||'')+(e.detail?(' &middot; '"
    "+esc(e.detail)):'')+'</div></"
    "li>'}).join('')}catch(e){document.getElementById('status').textContent="
    "String(e)}}async function scan(){const btn=document.getEleme"
    "ntById('scanBtn');btn.disabled=true;btn.textContent='Scanning...';try{"
    "const d=await j('/api/wifi/scan');const nets=(d.networks||[]);const "
    "dl=document.getElement"
    "ById('ssidlist');dl.innerHTML='';const "
    "ul=document.getElementById('nets');const "
    "block=document.getElementById('netsBlock');block.style.display='block';if("
    "!nets."
    "length){ul.innerHTML='<li class=empty>No networks "
    "found</li>'}else{ul.innerHTML=nets.map(function(n,i){return '<li "
    "data-i=\"'+i+'\"><span>'+esc(n.ssid||'')+'</spa"
    "n><span class=meta>'+(n.rssi!=null?(n.rssi+' "
    "dBm'):'')+'</span></li>'}).join('');ul.onclick=function(ev){let "
    "el=ev.target;while(el&&el!==ul&&!el.dataset.i){el=e"
    "l.parentElement}if(!el||!el.dataset.i)return;const "
    "n=nets[+el.dataset.i];if(!n)return;pick(n.ssid||'')};nets.forEach("
    "function(n){const o=document.createElement("
    "'option');o.value=n.ssid;dl.appendChild(o)})}}catch(e){document."
    "getElementById('status').textContent=String(e)}btn.disabled=false;btn."
    "textContent='Scan'}functio"
    "n "
    "pick(ssid){document.getElementById('ssid').value=ssid;document."
    "getElementById('pass').focus()}async function save(){const "
    "btn=document.getElementById('saveBtn"
    "');btn.disabled=true;btn.textContent='Joining...';const "
    "body={ssid:document.getElementById('ssid').value,password:document."
    "getElementById('pass').value,open_net"
    "work:document.getElementById('open').checked};try{const r=await "
    "j('/api/config',{method:'POST',headers:{'Content-Type':'application/"
    "json'},body:JSON.stringify(b"
    "ody)});document.getElementById('status').innerHTML=r.ok?'<b>Joined</b> "
    "&middot; settings saved; device stays running':('<b>Could not join</b> "
    "&middot; '+(r.error!=null?('error '"
    "+r.error):'try "
    "again'));if(r.ok&&r.restart){setTimeout(function(){location.reload()},"
    "3000)}}catch(e){document.getElementById('status').textContent=String(e)}"
    "btn"
    ".disabled=false;btn.textContent='Join'}refresh();setInterval(refresh,5000)"
    ";async function loadProducts(){try{const "
    "list=document.getElementById('product');list."
    "replaceChildren();for(let p=0;p<10;p++){const page=await "
    "j('/api/products/'+p);for(const d of page.products){const "
    "o=document.createElement('option');o.value=d."
    "id;o.textContent=d.id+' — '+d.name+(d.blocks?' (requirements "
    "pending)':'');list.appendChild(o)}}document.getElementById('productResult'"
    ").textContent='Select a d"
    "evice and check its "
    "requirements.'}catch(e){document.getElementById('productResult')."
    "textContent=e.message}}\nasync function productAction(apply){try{const "
    "id=do"
    "cument.getElementById('product').value;if(!id)throw new Error('Load and "
    "select a device first.');const r=await "
    "j('/api/product/'+(apply?'activate':'preview'),{m"
    "ethod:'POST',headers:{'Content-Type':'application/"
    "json'},body:JSON.stringify({product_id:id})});document.getElementById('"
    "productResult').textContent=r.ok?(apply"
    "?'Engineering configuration applied.':'Requirements satisfied for "
    "engineering setup.'):(r.reasons&&r.reasons.length?r.reasons.join('; "
    "'):'Configuration remains "
    "blocked. Error "
    "'+r.error)}catch(e){document.getElementById('productResult').textContent="
    "e.message}}\n</script></body></html>";

static void send_all(int fd, const char *data, size_t len) {
  while (len) {
    ssize_t n = zsock_send(fd, data, len, 0);
    if (n <= 0)
      return;
    data += n;
    len -= (size_t)n;
  }
}
static void send_response(int fd, int code, const char *type,
                          const char *body) {
  char header[256];
  size_t length = body ? strlen(body) : 0;
  int n = snprintf(header, sizeof(header),
                   "HTTP/1.1 %d Result\r\nContent-Type: %s\r\nContent-Length: "
                   "%u\r\nConnection: close\r\nCache-Control: "
                   "no-store\r\nX-Content-Type-Options: nosniff\r\n\r\n",
                   code, type, (unsigned)length);
  if (n < 0 || (size_t)n >= sizeof(header))
    return;
  send_all(fd, header, (size_t)n);
  if (length)
    send_all(fd, body, length);
}
static void reply_json(int fd, struct mdp_json_writer *w) {
  if (w->error)
    send_response(fd, 500, "application/json",
                  "{\"ok\":false,\"error\":\"response_capacity\"}");
  else
    send_response(fd, 200, "application/json", w->data);
}
static struct mdp_json_writer writer(void) {
  response_buffer[0] = '\0';
  struct mdp_json_writer w = {response_buffer, sizeof(response_buffer), 0, 0};
  return w;
}
static void field(struct mdp_json_writer *w, const char *name,
                  const char *value) {
  mdp_json_string(w, name);
  mdp_json_put(w, ":");
  mdp_json_string(w, value);
}
static void number(struct mdp_json_writer *w, const char *name, int64_t value) {
  char n[32];
  snprintf(n, sizeof(n), "%lld", (long long)value);
  mdp_json_string(w, name);
  mdp_json_put(w, ":");
  mdp_json_put(w, n);
}
static void boolean(struct mdp_json_writer *w, const char *name, bool value) {
  mdp_json_string(w, name);
  mdp_json_put(w, value ? ":true" : ":false");
}
static void get_config(int fd) {
  struct mdp_device_wifi_public p;
  if (mdp_device_wifi_config_get_public(&p)) {
    send_response(fd, 503, "application/json",
                  "{\"ok\":false,\"error\":\"configuration_unavailable\"}");
    return;
  }
  struct mdp_json_writer w = writer();
  mdp_json_put(&w, "{\"ok\":true,");
  field(&w, "ssid", p.ssid);
  mdp_json_put(&w, ",");
  boolean(&w, "wifi_password_set", p.wifi_password_set);
  mdp_json_put(&w, ",");
  boolean(&w, "open_network", p.open_network);
  mdp_json_put(&w, ",");
  boolean(&w, "first_boot", p.first_boot);
  mdp_json_put(&w, ",");
  field(&w, "ward_url", p.ward_url);
  mdp_json_put(&w, ",");
  field(&w, "fallback_url", p.fallback_url);
  mdp_json_put(&w, ",");
  field(&w, "sta_ipv4", p.sta_ipv4);
  mdp_json_put(&w, "}");
  reply_json(fd, &w);
}
static void post_config(int fd, const struct mdp_portal_request *request) {
  struct mdp_portal_wifi_form form;
  if (mdp_portal_wifi_decode(request->body, request->body_length, &form)) {
    send_response(fd, 400, "application/json",
                  "{\"ok\":false,\"error\":\"invalid_configuration\"}");
    return;
  }
  enum mdp_device_wifi_apply_result result;
  char ip[16] = {0};
  int rc =
      mdp_device_wifi_config_apply(form.ssid, form.password, form.open_network,
                                   true, &result, ip, sizeof(ip));
  volatile unsigned char *wipe = (volatile unsigned char *)&form;
  for (size_t i = 0; i < sizeof(form); i++)
    wipe[i] = 0;
  struct mdp_json_writer w = writer();
  mdp_json_put(&w, "{");
  boolean(&w, "ok", rc == 0);
  mdp_json_put(&w, ",");
  number(&w, "error", rc);
  mdp_json_put(&w, ",");
  number(&w, "result", result);
  mdp_json_put(&w, ",");
  field(&w, "sta_ipv4", ip);
  mdp_json_put(&w, ",\"restart\":false}");
  reply_json(fd, &w);
  /* Wi-Fi configuration never reboots an active monitor. */
}
static void wifi_scan(int fd) {
  size_t count = 0;
  int rc = mdp_wifi_scan(scan_entries, MDP_WIFI_SCAN_MAX, &count, 5000);
  struct mdp_json_writer w = writer();
  mdp_json_put(&w, "{");
  boolean(&w, "ok", rc == 0);
  mdp_json_put(&w, ",");
  number(&w, "error", rc);
  mdp_json_put(&w, ",\"networks\":[");
  for (size_t i = 0; i < count && i < MDP_WIFI_SCAN_MAX; i++) {
    if (i)
      mdp_json_put(&w, ",");
    mdp_json_put(&w, "{");
    field(&w, "ssid", scan_entries[i].ssid);
    mdp_json_put(&w, ",");
    number(&w, "rssi", scan_entries[i].rssi_dbm);
    mdp_json_put(&w, ",");
    number(&w, "channel", scan_entries[i].channel);
    mdp_json_put(&w, ",");
    number(&w, "security", scan_entries[i].security_type);
    mdp_json_put(&w, "}");
  }
  mdp_json_put(&w, "]}");
  reply_json(fd, &w);
}
static void devices(int fd, bool gpio) {
  (void)mdp_inventory_rescan();
  struct mdp_json_writer w = writer();
  mdp_json_put(&w,
               gpio ? "{\"ok\":true,\"gpio\":[" : "{\"ok\":true,\"devices\":[");
  size_t count = gpio ? mdp_inventory_gpio_count() : mdp_inventory_count();
  bool comma = false;
  for (size_t i = 0; i < count; i++) {
    struct mdp_inventory_entry entry;
    struct mdp_gpio_inventory_entry pin;
    if (gpio ? mdp_inventory_gpio_get(i, &pin) != 0
             : mdp_inventory_get(i, &entry) != 0)
      continue;
    if (comma)
      mdp_json_put(&w, ",");
    comma = true;
    mdp_json_put(&w, "{");
    if (gpio) {
      number(&w, "pin", pin.pin_number);
      mdp_json_put(&w, ",");
      field(&w, "role", pin.role);
      mdp_json_put(&w, ",");
      number(&w, "level", pin.level);
      mdp_json_put(&w, ",");
      boolean(&w, "reserved", pin.reserved);
    } else {
      field(&w, "kind", mdp_inventory_kind_name(entry.kind));
      mdp_json_put(&w, ",");
      field(&w, "id", entry.id);
      mdp_json_put(&w, ",");
      field(&w, "name", entry.name);
      mdp_json_put(&w, ",");
      field(&w, "state", mdp_inventory_state_name(entry.state));
      mdp_json_put(&w, ",");
      field(&w, "detail", entry.detail);
      mdp_json_put(&w, ",");
      number(&w, "level", entry.level);
      mdp_json_put(&w, ",");
      boolean(&w, "required", entry.required);
    }
    mdp_json_put(&w, "}");
  }
  mdp_json_put(&w, "]}");
  reply_json(fd, &w);
}
static void live_status(int fd, bool status_only) {
  struct mdp_offline_status status;
  struct mdp_json_writer w = writer();
  if (mdp_offline_status_get(&status)) {
    send_response(fd, 503, "application/json", "{\"ok\":false}");
    return;
  }
  mdp_json_put(&w, "{\"ok\":true,");
  field(&w, "mode", mdp_connectivity_mode_name(status.mode));
  mdp_json_put(&w, ",");
  field(&w, "banner", status.banner);
  mdp_json_put(&w, ",");
  number(&w, "sync_pending", status.sync_pending);
  mdp_json_put(&w, ",");
  number(&w, "live_age_s", status.live_age_s);
  mdp_json_put(&w, ",");
  boolean(&w, "live_cached", status.live_cached);
  if (!status_only) {
    struct mdp_live_snapshot live;
    int rc = mdp_offline_live_get(&live);
    mdp_json_put(&w, ",");
    boolean(&w, "valid", rc == 0 && live.valid);
    if (rc == 0 && live.valid) {
      mdp_json_put(&w, ",");
      number(&w, "hr_bpm", live.hr_bpm);
      mdp_json_put(&w, ",");
      number(&w, "spo2_pct", live.spo2_pct);
      mdp_json_put(&w, ",");
      number(&w, "temp_c_x100", live.temp_c_x100);
      mdp_json_put(&w, ",");
      number(&w, "resp_rpm", live.resp_rpm);
    }
  }
  mdp_json_put(&w, "}");
  reply_json(fd, &w);
}
static void reasons(struct mdp_json_writer *w, uint32_t blocks) {
  static const struct {
    uint32_t flag;
    const char *reason;
  } names[] = {
      {MDP_PRODUCT_BLOCK_SPECIFICATIONS, "Product requirements are incomplete"},
      {MDP_PRODUCT_BLOCK_BOARD, "Exact board revision does not match"},
      {MDP_PRODUCT_BLOCK_MISSING, "Required modules are missing"},
      {MDP_PRODUCT_BLOCK_DATA_CONTRACT,
       "Driver, units, channels, timing or quality do not match"},
      {MDP_PRODUCT_BLOCK_CALIBRATION, "Calibration is missing or invalid"},
      {MDP_PRODUCT_BLOCK_RESOURCES, "Resource budget is not verified"},
      {MDP_PRODUCT_BLOCK_PROTECTION,
       "Required independent protection is unavailable"},
      {MDP_PRODUCT_BLOCK_HEALTH,
       "Required alarm/watchdog hardware is unavailable"},
      {MDP_PRODUCT_BLOCK_RELEASE_EVIDENCE,
       "Production evidence is unavailable"},
      {MDP_PRODUCT_BLOCK_PIPELINE,
       "Product acquisition/control pipeline is unavailable"}};
  mdp_json_put(w, "[");
  bool comma = false;
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    if (blocks & names[i].flag) {
      if (comma)
        mdp_json_put(w, ",");
      mdp_json_string(w, names[i].reason);
      comma = true;
    }
  mdp_json_put(w, "]");
}
static void product_list(int fd, unsigned page) {
  const size_t page_size = 8, total = mdp_product_manifest_count(),
               first = (size_t)page * page_size;
  if (first >= total) {
    send_response(fd, 404, "application/json", "{\"ok\":false}");
    return;
  }
  struct mdp_json_writer w = writer();
  mdp_json_put(&w, "{\"ok\":true,");
  number(&w, "total", total);
  mdp_json_put(&w, ",\"products\":[");
  for (size_t i = first; i < total && i < first + page_size; i++) {
    const struct mdp_product_manifest *m = mdp_product_manifest_at(i);
    struct mdp_product_resolution result = {0};
    (void)mdp_product_preview(m->id, &result);
    if (i != first)
      mdp_json_put(&w, ",");
    mdp_json_put(&w, "{");
    field(&w, "id", m->id);
    mdp_json_put(&w, ",");
    field(&w, "name", m->name);
    mdp_json_put(&w, ",");
    number(&w, "blocks", result.blocks);
    mdp_json_put(&w, "}");
  }
  mdp_json_put(&w, "]}");
  reply_json(fd, &w);
}
static void product_request(int fd, const struct mdp_portal_request *request,
                            bool activate) {
  char id[32];
  if (mdp_portal_product_decode(request->body, request->body_length, id)) {
    send_response(fd, 400, "application/json",
                  "{\"ok\":false,\"error\":\"invalid_product_request\"}");
    return;
  }
  struct mdp_product_resolution result = {0};
  int rc = mdp_product_preview(id, &result);
  if (activate && rc == 0)
    rc = mdp_product_activate(
        id, true); /* Caller already checked the bounded local authorization. */
  struct mdp_json_writer w = writer();
  mdp_json_put(&w, "{");
  boolean(&w, "ok", rc == 0);
  mdp_json_put(&w, ",");
  field(&w, "product_id", id);
  mdp_json_put(&w, ",");
  number(&w, "error", rc);
  mdp_json_put(&w, ",");
  boolean(&w, "engineering_ready", mdp_product_engineering_ready());
  mdp_json_put(&w, ",\"reasons\":");
  reasons(&w, result.blocks);
  mdp_json_put(&w, "}");
  reply_json(fd, &w);
}
static void handle_client(int fd) {
  size_t used = 0, expected = 0;
  int rc;
  struct mdp_portal_request request;
  do {
    if (used + 1 >= sizeof(request_buffer)) {
      send_response(fd, 413, "text/plain", "Request too large");
      return;
    }
    ssize_t n = zsock_recv(fd, request_buffer + used,
                           sizeof(request_buffer) - 1 - used, 0);
    if (n <= 0)
      return;
    used += (size_t)n;
    request_buffer[used] = '\0';
    rc = mdp_portal_frame_size(request_buffer, used, sizeof(request_buffer),
                               &expected);
    if (rc && rc != -EAGAIN) {
      send_response(fd, 400, "text/plain", "Unsupported or invalid request");
      return;
    }
  } while (rc == -EAGAIN || used < expected);
  if (mdp_portal_request_decode(request_buffer, used, &request)) {
    send_response(fd, 400, "text/plain", "Invalid request");
    return;
  }
  if (!mdp_setup_active()) {
    send_response(fd, 403, "text/plain", "Local setup session closed");
    return;
  }
  if (!strcmp(request.method, "GET") &&
      (!strcmp(request.path, "/") || !strcmp(request.path, "/generate_204") ||
       !strcmp(request.path, "/hotspot-detect.html"))) {
    send_response(fd, 200, "text/html; charset=utf-8", HTML_PAGE);
    return;
  }
  if (!mdp_setup_authorize(request.bearer)) {
    send_response(fd, 401, "application/json",
                  "{\"ok\":false,\"error\":\"local_authorization_required\"}");
    return;
  }
  if (!strcmp(request.method, "POST") &&
      !strcmp(request.path, "/api/product/preview")) {
    product_request(fd, &request, false);
    return;
  }
  if (!strcmp(request.method, "POST") &&
      !strcmp(request.path, "/api/product/activate")) {
    product_request(fd, &request, true);
    return;
  }
  if (!strcmp(request.method, "POST") && !strcmp(request.path, "/api/config")) {
    post_config(fd, &request);
    return;
  }
  if (!strcmp(request.method, "GET")) {
    if (!strcmp(request.path, "/api/products")) {
      product_list(fd, 0);
      return;
    }
    if (!strncmp(request.path, "/api/products/", 14) &&
        request.path[14] >= '0' && request.path[14] <= '9' &&
        request.path[15] == '\0') {
      product_list(fd, (unsigned)(request.path[14] - '0'));
      return;
    }

    if (!strcmp(request.path, "/api/config")) {
      get_config(fd);
      return;
    }
    if (!strcmp(request.path, "/api/wifi/scan")) {
      wifi_scan(fd);
      return;
    }
    if (!strcmp(request.path, "/api/devices")) {
      devices(fd, false);
      return;
    }
    if (!strcmp(request.path, "/api/gpio")) {
      devices(fd, true);
      return;
    }
    if (!strcmp(request.path, "/api/status")) {
      live_status(fd, true);
      return;
    }
    if (!strcmp(request.path, "/api/live")) {
      live_status(fd, false);
      return;
    }
  }
  send_response(fd, 404, "application/json",
                "{\"ok\":false,\"error\":\"not_found\"}");
}
static void http_thread_fn(void *a, void *b, void *c) {
  ARG_UNUSED(a);
  ARG_UNUSED(b);
  ARG_UNUSED(c);
  int sock = zsock_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock < 0)
    goto done;
  struct sockaddr_in address = {0};
  address.sin_family = AF_INET;
  address.sin_port = htons(MDP_HTTP_PORT);
  if (zsock_inet_pton(AF_INET, MDP_WIFI_AP_IP, &address.sin_addr) != 1)
    goto close_socket;
  int yes = 1;
  (void)zsock_setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
  if (zsock_bind(sock, (struct sockaddr *)&address, sizeof(address)) < 0 ||
      zsock_listen(sock, 2) < 0)
    goto close_socket;
  while (http_running && mdp_setup_active()) {
    struct zsock_pollfd pollfd = {.fd = sock, .events = ZSOCK_POLLIN};
    if (zsock_poll(&pollfd, 1, 100) <= 0)
      continue;
    int client = zsock_accept(sock, NULL, NULL);
    if (client < 0)
      continue;
    active_client = client;
    struct timeval timeout = {.tv_sec = 3, .tv_usec = 0};
    (void)zsock_setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout,
                           sizeof(timeout));
    (void)zsock_setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout,
                           sizeof(timeout));
    handle_client(client);
    zsock_close(client);
    active_client = -1;
  }
close_socket:
  zsock_close(sock);
done:
  http_running = false;
  http_alive = false;
}
int mdp_http_portal_start(void) {
  if (!mdp_setup_active())
    return -EACCES;
  if (http_alive)
    return http_running ? 0 : -EBUSY;
  http_running = true;
  http_alive = true;
  http_tid = k_thread_create(&http_thread, http_stack,
                             K_THREAD_STACK_SIZEOF(http_stack), http_thread_fn,
                             NULL, NULL, NULL, 8, 0, K_NO_WAIT);
  k_thread_name_set(http_tid, "mdp_http");
  return 0;
}
int mdp_http_portal_stop(void) {
  http_running = false;
  if (active_client >= 0)
    (void)zsock_shutdown(active_client, ZSOCK_SHUT_RDWR);
  return 0;
}
bool mdp_http_portal_is_running(void) { return http_running; }
#else
int mdp_http_portal_start(void) { return -ENOTSUP; }
int mdp_http_portal_stop(void) { return -ENOTSUP; }
bool mdp_http_portal_is_running(void) { return false; }
#endif
