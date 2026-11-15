# UPGRADE 0.7.0 — SoftAP Wi‑Fi setup + offline mode (bench checklist)

## SoftAP / portal

1. Flash ESP32-S3 DevKitC with MDP-OS (profile `reference` or `p01_sepsis`).
2. Join open hotspot `{product_id}-XXXXXX` (e.g. `MDP-P01-AABBCC` or `reference` profile product id).
3. Open `http://192.168.4.1` (captive portal may redirect).
4. First boot: Wi‑Fi fields only. Scan / enter SSID / password or open network → Save.
5. Trial join keeps SoftAP up ~30s. Success commits NVS, returns STA IP, restarts.
6. Failure keeps previous NVS; retry without reboot.
7. After success: SoftAP remains (AP+STA). Rejoin hotspot for recovery at `192.168.4.1`.

## APIs (browser + app)

| Method | Path | Notes |
|--------|------|-------|
| GET | `/api/config` | SSID + `wifi_password_set` only (no password) |
| POST | `/api/config` | Trial join + commit |
| GET | `/api/wifi/scan` | Nearby networks |
| GET | `/api/devices` | Sensors, GPIO summary, SoftAP clients |
| GET | `/api/gpio` | Per-pin role/level/reserved |
| GET | `/api/live` | Vitals snapshot |
| GET | `/api/status` | online / local / cached + `sync_pending` |

## Offline bench (open)

1. Start monitoring session with ward Wi‑Fi associated.
2. Disconnect router mid-session.
3. Confirm vitals/alarms continue on device + SoftAP dashboard (`mode=local`).
4. Confirm `sync_pending` increases while ward unreachable.
5. Reconnect router / restore ward URL reachability.
6. Confirm `sync_pending` drains (`mdp_offline_try_drain_sync` / outbox dequeue).

## Auto-detect bench

1. Plug/unplug allow-listed I2C sensor → `/api/devices` state changes.
2. Phone joins SoftAP → client entry appears.
3. `/api/gpio` lists pinmux roles; reserved/strap pins not driven.
