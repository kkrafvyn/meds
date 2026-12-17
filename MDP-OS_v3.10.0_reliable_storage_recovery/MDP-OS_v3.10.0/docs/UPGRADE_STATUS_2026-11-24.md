# Upgrade implementation status — 2026-11-24

The shared dependency layer is installed and checked: 78 product entries, 43
package definitions, and 13 external repositories pinned to exact commits plus
the pinned Zephyr baseline. Every installed repository matches its lock and has
no tracked modifications. See [library setup](../libraries/README.md).

The reference ESP32-S3 image and the MB01 revA1 + BMON01 revA1 engineering image
both compile and link from this source tree. The latter includes the INA219
driver and proposed 8 MB flash / 8 MB octal PSRAM configuration. This does not
verify the physical board or memory assembly. Neither image was flashed.

All 29 registered host suites pass with LLVM-MinGW and MSVC Release, including
product-contract generation and library-catalogue checks. Host tests use stubs;
they do not establish device behavior. The final incremental target logs contain
no compiler warnings; the earlier full builds also reported unused optional
board helper functions. Compiler stack accounting reports a 624-byte static
frame for the portal thread and a 336-byte frame for its devices handler. This
is not a measured whole-thread stack high-water mark.

Static linker allocation is 356,744 / 399,108 bytes internal DRAM for the
reference image (89.39%) and 367,592 / 399,108 for MB01+BMON01 (92.10%). The
main-board image also allocates external RAM. Resolve internal-memory headroom
and measure runtime stack/heap use before enabling display/UI and further
application features.

This continuation also serializes the remaining power-state writes, rejects
unknown power states, clears stale INA219 capabilities after out-of-range reads,
prevents float-accumulator overflow in fusion, and makes setup-secret retrieval
atomic with its expiry check. The AP retains only its password, clears its local
credential copies, and checks the enable event result before reporting active.
Target builds cover compilation; AP lifecycle and power faults need hardware tests.

The wider upgrade already includes bounded local setup, authenticated portal
writes, sealed-credential persistence interfaces, exact product manifests,
capability/resource checks, and quiescent product-selection transactions.
These remain engineering implementations with open integration work.

## Remaining work

- All 78 product contracts remain draft and operation-blocked. None is marked
  specifications-complete. Finalize numeric acquisition requirements, exact
  modules/probes, units, calibration, resource limits and validated pipelines.
- Implement the selected OEM protocols from authoritative documentation:
  MP01000, NIBScan and EG01200. Library installation does not provide those
  proprietary protocol implementations or establish clinical performance.
- Integrate the exact TFT/touch assembly and product applications within a
  measured memory budget. LVGL source is available but not enabled by installation.
- Provision and test a protected key backend and valid storage partitions before
  durable Wi-Fi setup. Source availability is not key provisioning.
- Finish real authenticated network transports, persistent acknowledged delivery,
  and configured signed-update/recovery integration; unavailable paths currently
  report unsupported rather than pretending success.
- Validate timing-based plausibility and product-specific actuator limits;
  independent protection, watchdog/alarm fault behavior and fault containment
  still require design work and hardware evidence.
- Verify battery telemetry, OEM pack/charger interfaces, charging and the requested
  eight-hour runtime under measured loads. INA219 input readings are not pack SoC.
- Complete remaining schematics/PCB reviews, electrical/thermal/EMC testing and
  product-specific clinical verification. No patient-use, fabrication-readiness
  or clinical-safety approval is asserted by these software checks.

Evidence is saved in the hardware project's
`00_Project_Management/16_day_delivery/upgrade_implementation_2026-11-24` folder:
dependency receipts, host JUnit reports, build logs, configuration files,
artifact hashes and the compiler stack report.
