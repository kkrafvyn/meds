# MDP-OS v2.4.0 — communications and core code increment

This is an implementation increment over v2.3.0. It adds reusable Zephyr-backed code where the upstream API is available and adds explicit product measurement-role contracts. It does not claim all vendor communication stacks or hardware targets are complete.

## Implemented in source

- Optional Zephyr NVS backend for persistent runtime configuration, CRC-protected local records and a persistent outbound telemetry queue.
- Persistent outbox registration API with at-least-once replay, sequence ordering and idempotency-key preservation.
- Cooperative connectivity supervisor with bounded exponential retry, jitter and one queued publish per step.
- Zephyr CAN 2.0 adapter for a selected CAN controller (standard frames, maximum 8-byte payload).
- Zephyr RS-485 transmit adapter using UART polling and a GPIO driver-enable line. It is transmit-only; receive framing and isolation remain board/product work.
- Static int8 dense-network TinyML inference backend with dimension, scale and activation checks.
- Zephyr watchdog binding and software-safety-gated watchdog feed function.
- GPIO-backed audible/visual alarm output adapter.
- MCUboot test-upgrade and image-confirmation wrapper.
- Optional PSA persistent AES-256-GCM key import/destroy API.
- Product-neutral sensor measurement roles and calibration-valid requirements for six product profiles.

## Important constraints

- NVS is optional and requires a board-specific fixed partition labelled `storage_partition`; no board flash layout is assumed.
- Persistent outbox replay is at-least-once, not exactly-once. The receiving service must deduplicate by idempotency key. NVS records are not encrypted by this backend; no PHI or secrets should be queued until at-rest encryption is configured and verified.
- The built-in AI backend supports a small compiled-in dense int8 network only. It is not a TFLite Micro, ONNX or vendor NPU runtime and has no calibrated confidence head.
- The MCUboot wrapper does not create a bootloader, signing key, anti-rollback counter or OTA transport. The build fragment and signing helper require exact board flash geometry and externally managed private keys.
- PSA key storage is only as protected as the target PSA implementation and its secure storage configuration.
- GPIO alarm outputs and an SoC watchdog are not proof of an independent safety controller or independently powered alarm subsystem.
- Product profiles now require functional measurement roles and calibration status, but exact sensor BOMs, calibration coefficients, traceability and board wiring remain product decisions.
- Matter, Zigbee, Thread, BLE GATT, cellular modem, LoRaWAN, Ethernet PHY and vendor Wi-Fi radio integrations still need their respective stacks, drivers and target integration.

## Verification

No Zephyr build, unit/integration test, firmware signing, flashing, physical hardware test, fault-injection campaign, clinical validation or regulatory assessment was performed for this release. The archive has been packaged for source review only.
