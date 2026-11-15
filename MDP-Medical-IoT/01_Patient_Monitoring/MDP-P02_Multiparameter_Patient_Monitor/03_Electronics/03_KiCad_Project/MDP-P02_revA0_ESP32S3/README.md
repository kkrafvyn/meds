# MDP-P02 multiparameter monitor — A0 ESP32-S3 motherboard draft

2026-11-09. Started separately from P01 at user request. This uses the shared ESP32-S3 bench-carrier starting circuit, with an added dedicated three-contact NIBP serial interface and a separate ECG OEM serial port. It is not a finished multiparameter monitor or a patient connection design.

29 components, 31 nets. J12: 1 GND, 2 NIBP_TX (controller GPIO42), 3 NIBP_RX (controller GPIO47). Externally powered simulator or documented 3.3V logic adapter only. No NIBP pump, valve, cuff pressure control, patient isolation or OEM module is implemented. Do not connect an unknown TTL/RS232/RS485 module. Exact protocol, levels, isolation, connector and power budget depend on the selected module. GPIO42 is multiplexed with JTAG and needs review before integration.

J8 provides the separate candidate ECG OEM serial link on GPIO17/18. The legacy analog ECG port is simulator-only; select one acquisition architecture after the module decision, rather than fitting both indiscriminately. PPG/temperature/respiratory interfaces remain external provisional modules. A MAX30102 header is not a qualified SpO2 measurement system.

Shared ESP pin mapping follows P01 except for the dedicated NIBP serial signals. Existing module/system limitations still apply: USB common ground, no isolation barrier, provisional power, no ground plane/antenna keepout, generic unkeyed headers, unspecified sensor modules. Symbols are initial functional boxes. Initial PCB is placement plus a few local routes; main routing is incomplete. No firmware changes are made.

Next hardware decisions: approved ECG/SpO2/temperature/NIBP OEM modules; patient population and essential performance; power/reset/communications for each module; isolation partition and external port scenarios; alarm architecture; display/enclosure; hardware validation plan. Do not infer that module claims transfer to the assembled system.

Target file syntax KiCad9; actual checks run in KiCad10. No patient safety, design verification, clinical suitability or fabrication readiness is claimed.
