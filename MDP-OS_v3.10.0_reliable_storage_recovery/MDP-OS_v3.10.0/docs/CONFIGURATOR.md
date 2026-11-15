# MDP-OS Device Configurator

## What it is

`tools/configurator/index.html` is a dependency-free browser configurator for development and engineering use. It provides:

- Product profile setup (board target, product family, firmware label and UI mode).
- GPIO & pin multiplexing planner for the ESP32-S3 capability baseline, including hardware alternate-function assignments, GPIO-I2C/1-Wire, experimental bit-banged options, reserved-pin warnings, external electrical requirements and conflict detection.
- Sensor inventory editing (model, interface, controller, I2C address, sample rate, required/optional flag and instance label).
- Local profile checks for duplicate I2C addresses, duplicate labels, malformed addresses, unsupported bus selections and communication dependencies.
- Communication profile selection for Wi-Fi, Ethernet, BLE, Bluetooth Mesh, Thread, Matter, Zigbee, cellular, LoRaWAN, USB, serial, RS-485/Modbus, CAN, NFC, UWB, sub-GHz and satellite; plus MQTT, CoAP/OSCORE, LwM2M and HTTPS application protocols.
- Download of a JSON build profile and a Devicetree I2C overlay template.
- Read-only USB/UART serial connection for sensor scan results from the optional MDP shell integration.
- Comparison of configured sensor expectations against detected chip identity, bus and address. A missing configured required sensor or a sensor found at a different known address is surfaced as an error; an absent optional sensor is informational.
- Import/export of diagnostic JSON reports, including the configured-sensor comparison results.

The GUI does not silently write unreviewed GPIO or pinctrl changes to firmware. It exports a proposed configuration for code review and rebuild. The generated overlay is a template and its `compatible`, controller label, bus address, pinctrl, interrupt and power supply properties must be checked against the exact upstream Zephyr binding, board revision and sensor breakout.

## Run on Windows

1. Install/use a Chromium browser with Web Serial support (for example Chrome or Edge).
2. Open PowerShell in the repository's `tools/configurator` folder.
3. Run:

   ```powershell
   py -m http.server 8000
   ```

4. Open `http://localhost:8000`.
5. For live diagnostics, connect the controller using its USB/UART console, select the serial device in the GUI and connect at 115200 baud.

Opening the page through localhost is preferred because Web Serial requires a secure context. If the browser does not support Web Serial, the GUI can still edit profiles and import diagnostic JSON files.

## Build firmware with the serial diagnostics command

The shell is optional. From the MDP-OS application folder in an initialized Zephyr 4.5.0 workspace, use the board's supported serial console:

```powershell
west build -p always -b esp32s3_devkitc/esp32s3/procpu . -- -DMDP_PROFILE=reference -DEXTRA_CONF_FILE=prj_configurator.conf
```

The `prj_configurator.conf` fragment enables the Zephyr serial shell and the MDP diagnostic command. Boards with USB CDC ACM need their own USB device/console Kconfig and Devicetree overlay; the UART console fragment is not a universal USB configuration.

After flashing a build that includes the shell, enter:

```text
mdp sensor scan
```

The firmware emits one `MDP_JSON:`-prefixed JSON line for the scan header, one line per probe, and a final scan-end line. The configurator parses these lines. The protocol is read-only in this release; profile edits are exported for a controlled rebuild and flash.

## Serial diagnostic record

Example record shape:

```json
{"type":"sensor","sensor_id":1,"name":"MAX30102","state":"present_ready","bus":"I2C_0","address":"0x57","identity":"0x15","driver_configured":true,"error":0}
```

State values:

- `present_ready`: identity register matched and a matching MDP driver instance at the same bus/address is ready.
- `present_driver_fault`: chip identity matched, but the driver is not ready or its initialization failed.
- `present_unconfigured`: a known sensor answered, but a matching MDP driver instance at that bus/address is not configured in the current firmware build.
- `not_responding`: the controller reported no device at the probed address.
- `identity_mismatch`: a device answered, but its identity register did not match the expected sensor.
- `bus_unavailable`: controller is not ready or the transfer failed for another bus-level reason.

The serial protocol is diagnostic-only. It does not expose patient identifiers, medical records, vital signs or waveforms.

The current firmware identity-probe provider is limited to `i2c0` and six sensor families (MAX30102, BME280, LIS2DH, LSM6DSL, ADXL345 and HTS221). The GUI therefore labels other bus controllers and sensor families as requiring manual verification; it must not falsely mark unsupported hardware as detected. The raw probe table may show optional addresses as `not responding`; these are not faults unless a configured required sensor expects that model/address. Required sensor checks are evaluated in the GUI against the currently selected local profile.

## What is not yet implemented

- Direct application of profile edits to a running target.
- A native signed desktop installer or a production-grade cross-platform desktop shell.
- Live discovery over SPI, ADC, I2S/PDM, UART sensor protocols, GPIO interrupt-only devices or 1-Wire.
- Board-specific GPIO/pinctrl templates for every target in the 74-entry matrix.
- Full multi-instance sensor management for multiple devices of the same model family.
- Board-specific pin capability manifests and pinctrl generation for the other board families; v1.7.0 has only an ESP32-S3 SoC-level pin provider.
- Dynamic application of the pin plan to a running target; the manager validates/reserves claims and the GUI exports a build-time proposal.
- Persistent configuration storage, schema migration and rollback on target.

These remain explicit implementation items. The current release is an engineering configurator prototype, not a certified medical-device configuration tool.
