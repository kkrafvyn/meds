# MDP-OS v3.14.0 — Wi-Fi credential provisioning and board security hooks

## Implemented

- Board security evidence provider with explicit hooks (defaults fail closed; never inferred from Kconfig).
- Wi-Fi credential seal/open/wipe helpers and provisioning state machine over the crypto/PSA facade.
- BLE bonding/privacy policy gates for maintenance GATT publish.
- Ethernet link carrier/IP readiness supervisor stub.
- Health POST/BIT plus security/safety readiness flags.
- Startup wiring: board evidence registration, identity load, OTA reconcile, power-recovery checklist, safe-state on security/storage faults.

## Verification

- Host suite extended with `connectivity_security_ext`.
- No Zephyr target build, RF association, fuse programming, or production credential vault validation is claimed.

## Limitations

- Seal/open requires a PSA-backed persistent key on target; host builds report `-ENOTSUP`.
- Board hooks must be filled by product/board bring-up before production policy can pass.
- Ethernet and BLE privacy modules are policy/state scaffolding, not full stack qualification.
