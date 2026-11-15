# MDP-P01 A1 ESP32-S3 — hardware work in progress

2026-11-09. Replaces the controller choice in Pico A0; A0 is preserved separately.
Open MDP-P01.kicad_pro with the project-local libraries beside it.

Controller: provisional Espressif ESP32-S3-DevKitC-1 N8R8, official two 22-contact header layout. U1 contact numbers 1..22 correspond to J1-1..J1-22; 23..44 correspond to J3-1..J3-22, both top-to-bottom. Custom socket pattern uses 2.54mm pitch and 22.86mm row separation. Confirm the exact purchased board against the official dimension drawing; clones can differ. No carrier copper or enclosure should be released before mechanical checking. Antenna clearance/keepout is not finalized.

Pin allocation: GPIO1 SDA, 2 SCL; GPIO4 ECG ADC, 5 AUX ADC; GPIO6/7 lead-off; GPIO8 ECG shutdown; GPIO9 motion interrupt; GPIO14 PPG interrupt; GPIO15 watchdog; GPIO16 buzzer; GPIO21 visual indicator. SPI uses 11 MOSI, 12 SCK, 13 MISO, 10 SD CS, 39 TFT CS, 40 TFT DC, 41 TFT reset. UART expansion uses 17/18. GPIO39..41 require remapping from JTAG to the display. USB19/20, boot straps, UART0 43/44, octal-memory35..37 and onboard-LED38/48 are not assigned to the carrier peripherals.

Power comes through DevKit USB only. 3V3 is its onboard regulator output; aggregate external load allocation remains a provisional 150mA requiring a measured peak-load budget including Wi-Fi, SD and display. TPS3828 open-drain reset goes to EN; USB serial auto-reset interaction and startup watchdog timing need review. ADC input range and attenuation must be established for ESP32-S3: do not assume a 3.3V full-scale ADC measurement. Filter is provisional. Simulator only, no patient connection or isolation.

The schematic retains external sensor-module connectors and functional box symbols. Named bare sensor ICs are not mounted. Generic header pin orders are project-defined. Board is a placement and partial local-routing draft; main buses, power/ground, input protection, sensor-specific circuitry, and antenna keepout remain incomplete. No firmware changes are part of this revision.

References: https://documentation.espressif.com/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html and https://dl.espressif.com/dl/DXF_ESP32-S3-DevKitC-1_V1_20210312CB.pdf . Other preliminary component sources are retained in the A0 docs; Pico-specific statements there are superseded by this note.

Files target KiCad9-era syntax; actual parser/rule checks use installed KiCad10. KiCad9 runtime compatibility, electrical operation, clinical safety and fabrication readiness are not established.
