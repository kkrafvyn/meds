# Sensor auto-detection and connection diagnostics

## Detection model

MDP-OS uses a staged approach rather than blindly probing every address on every bus:

1. The board/product Devicetree describes the sensors and physical controller resources that are allowed in that build.
2. At boot, the Zephyr device model initializes the configured drivers. MDP checks each registered device's readiness and initialization result.
3. A board may register a limited set of read-only identity probes. The current reference implementation registers allow-listed probes on enabled `mdp_i2c0` and `mdp_i2c1` aliases for MAX30102, BME280, LIS2DH, LSM6DSL, ADXL345 and HTS221, including their documented alternate I2C addresses. When `mdp_i2c0` is absent, an enabled `i2c0` node remains the primary-bus compatibility fallback.
4. The discovery service reads only the selected chip identity register at each registered address. It does not scan the full I2C address range or send arbitrary writes.
5. A positive identity match is compared with the configured driver's bus name and address. A driver for the same sensor model on a different address is not treated as the detected instance.
6. The result is exposed to the MDP serial shell as machine-readable JSON for the Device Configurator.

The code intentionally separates sensor identification from driver activation. Zephyr sensor drivers are generally created from Devicetree at build time; discovering an unconfigured chip does not dynamically create its driver object. Add the corresponding driver Kconfig and Devicetree node, rebuild and flash before expecting normal measurements.

## Error interpretation

| Reported state | Meaning | Recommended first checks |
|---|---|---|
| `present_ready` | Chip identity matched; matching MDP driver instance is ready | Continue to functional channel checks and calibration workflow |
| `present_unconfigured` | Chip answered, but there is no matching configured driver at this bus/address | Add/verify compatible node, driver Kconfig, bus and address; rebuild |
| `present_driver_fault` | Chip identity matched, but driver initialization failed or device is not ready | Inspect driver logs, reset/power sequencing, clocks and overlay properties |
| `not_responding` | Controller reported no device at the probed address | Check sensor power, SDA/SCL, pull-ups, ground, address strap and cable orientation |
| `identity_mismatch` | A response was read but did not match the expected chip identity | Check the selected model, address, bus conflict and actual module marking |
| `bus_unavailable` | Controller was not ready or a bus transfer failed | Check controller status, pinctrl, clock configuration, bus shorts and board-level routing |

These findings identify observed faults and likely causes. They cannot always determine the precise wiring defect. For example, a no-response result can be caused by missing power, incorrect address, swapped SDA/SCL, an unpowered controller, poor soldering or a damaged sensor. More precise electrical diagnosis requires board-specific GPIO line checks, oscilloscope/logic-analyzer measurements or a dedicated fixture.

## Current coverage and limitations

- Current automatic chip-ID probing is I2C-only. The primary bus uses an enabled `mdp_i2c0` alias, or falls back to an enabled `i2c0` node when that alias is absent. A second bus is probed only when the board/product Devicetree explicitly exposes the enabled `mdp_i2c1` alias. These aliases must map to verified physical controllers; no generic controller enumeration is performed.
- The current probe list covers six families. It does not yet auto-identify every sensor in the 24-family sensor catalogue.
- SPI discovery must be tied to declared chip-select pins and safe model-specific ID reads; SPI has no universal device enumeration.
- ADC sensors such as ECG front ends cannot be identified by a generic chip ID. Their presence must be checked with known excitation/input conditions and electrical bounds.
- I2S/PDM microphones, UART modules, CAN sensors and 1-Wire devices require protocol-specific discovery providers.
- I3C dynamic address assignment requires a dedicated I3C discovery provider.
- Two same-family sensors need unique instance identifiers in the MDP sensor manager before both can be independently configured and read. The existing family-ID-only access API remains a limitation.
- Hot-plug detection and periodic disconnect/reconnect monitoring are not yet complete.

## Safety rules

- Do not perform unrestricted bus scans on a live medical-device board.
- Do not probe power pins, unknown buses or undocumented addresses.
- Do not enable a driver based only on a matching I2C ID; require build-time configuration and a functional test.
- Do not interpret raw sensor values as medically valid measurements.
- A sensor-disconnect alarm must be independent of AI and remote connectivity.
