# P09 CAP01 A0 - capnograph OEM host adapter

2026-11-18. New editable host-side schematic/PCB draft for the P09 capnograph. Adult ward use is a provisional P09 planning assumption; only P01's adult-ward target was explicitly agreed. This adapter is not a complete capnograph or an independently validated gas analyzer.

Block diagram:MB01 ESP32-S3 -> IF-MEAS UART -> MAX3232EIDR -> custom PH10 harness -> Medlab EG01200 OEM board -> manufacturer-approved sample line, filter/water management, absorber and airway adapter. PWR01 regulated5V branch -> PH3 J3 -> SMD fuse -> OEM electronics and pump/valve. GPIO42/MODULE_OFF ->100ohm ->2N7002 open-drain -> OEM RESET. The module, interface card, display, alarm and power cards remain replaceable with power removed.

Preliminary OEM selection:EG01200 board08000-00-02-00; evaluation kit08000-00-02-99. Its own optics, pump, flow sensing and gas path remain on the supplied assembly. Public manual1.55 is legacy documentation and must be confirmed against the exact current module/accessories. The web page and manual differ in dimensions; do not freeze enclosure geometry from the brief.

J1 GH5 follows IF-MEAS v0.1:1GND,2+3V3,3MEAS_TX,4MEAS_RX,5MODULE_OFF. In this P09 profile pin5 means RESET_ASSERT; it is not module power-off. Firmware must be retargeted before driving it. Default100k gate pulldown releases the reset NMOS. There is no adapter pullup to an assumed reset voltage; OEM pullup, reset levels and pulse timing require confirmation. No firmware change or driver is included.

J2 PH10 is a custom cable header, NOT the physical OEM mate. Its pins map to OEM JP100 as follows:1->1GND,2->2GND,3->4TX_RS232,4->6RX_RS232,5->12RESET_N,6->13VPOW,7->14VPOW,8->15VCC,9->16VCC,10NC. OEM TTL/unused contacts are unconnected. Verify pin1 view, exact OEM connector and continuity before connection. J3 PH3 regulated5V input is1GND,2+5V,3GND; never connect raw battery/PMM power. A custom branch harness can draw5V from PWR01 J2 contacts5/6 and grounds1/2; it is not a direct plug between the differently numbered headers.

The manual specifies5V electronics within5%, approximately90mA in normal operation and180mA during purge, with less than1W startup/purge demand. Interface data is9600baud8N1 with RS232 available. These source figures are preliminary load-planning inputs, not measured performance of our adapter. Plan a5V0.30A branch and3V3 0.02A adapter budget, plus measured inrush margin. This P09-specific budget supersedes the earlier0.20A5V planning figure for this configuration; recalculate the complete monitor load and battery runtime.

Require4.75..5.25V at OEM power pins over startup, purge, cable and all system loads. Starting allocation:upstream5V rail no lower than4.90V, combined fuse/cable/contact drop no more than0.15V at load. Fuse candidate is0.5A SMD with resistance no more than0.25ohm; exact MPN, time-current curve and inrush I2t remain unresolved. Fuse protection does not clamp overvoltage or ensure module accuracy.10u nominal buffer capacitance needs effective-capacitance and transient review. Shared logic/pump5V supply is proposed; confirm OEM jumpers, including ground link J102, and pump-noise behavior.

MAX3232EIDR uses3V3 logic and four100n pump/reservoir capacitors plus local bypass. Only one RS232 channel is used; unused inputs are grounded and outputs left NC. Its pin mapping follows the selected TI SOIC16 package. Signals at J2 are bipolar RS232, not ESP GPIO. This host card implements neither a patient-safety barrier nor a patient electrode connection.

Open work:OEM and probe/accessory revision confirmation, supply tolerance/drop and purge transients, exact fuse/capacitor/connector MPNs, complete protection/ESD/isolation/EMC analysis, Kelvin/return-layout review, reset behavior, sampling-line occlusion/water management, calibration method/interval and reference gas, waveform and clinical alarm behavior. Do not use generic gas tubing or an assumed filter as a qualified patient accessory. No firmware compatibility, system safety, clinical performance, fabrication release or patient readiness is claimed. KiCad9-format target is checked with installed KiCad10; KiCad9 runtime untested.

Sources:https://www.medlab-gmbh.de/english/modules/capnography/eg01200/index.html ; https://www.medlab-gmbh.de/english/downloads/eg01200_1.55.pdf ; https://www.ti.com/lit/ds/symlink/max3232e.pdf . Official KiCad library geometry is vendored; see THIRD_PARTY.md.


```mermaid
flowchart LR
 MB[MB01 ESP32-S3 main] -->|3V3 UART| RS[MAX3232 RS232 interface]
 RS <-->|Custom PH10 cable| OEM[EG01200 OEM gas bench]
 OEM --> GAS[OEM sample line / filter / airway adapter]
 PWR[PWR01 regulated5V branch] --> F[PH3 input and SMD fuse]
 F -->|5V electronics and pump| OEM
 MB -->|GPIO42 reset assertion| Q[2N7002 open-drain]
 Q -->|RESET_N| OEM
```
