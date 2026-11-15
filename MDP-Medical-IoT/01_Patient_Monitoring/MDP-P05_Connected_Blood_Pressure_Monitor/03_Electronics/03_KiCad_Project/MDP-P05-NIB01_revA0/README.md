# P05 NIB01 - replaceable NIBScan host interface A0

Editable SMD schematic and PCB engineering draft for P05 connected blood-pressure monitor. This is the host interface only; the separately supplied Medlab NIBScan owns cuff pneumatics, pressure measurement, pump and valves. Preliminary OEM board02050-00-04-00, development kit02050-00-04-99; adult evaluation assumed pending P05-specific intended-use agreement. No purchase made.

Block diagram: MB01 ESP32-S3 -> IF-MEAS UART -> SN74LVC2G125DCTR CMOS buffer -> custom GH10 cable -> NIBScan JP1 -> OEM cuff hose/cuff. PWR01 nominal12V VIN_PROT -> J3 -> JP1 power contacts. MCU MODULE_OFF ->100ohm ->2N7002 -> JP1 ENABLE pulled low for powerdown. Main/display/alarm remain separately replaceable.

J1 uses IF-MEAS v0.1 unchanged. J2 custom GH10 maps pin-for-pin to OEM JP1 numbering:1/2/3VIN,4/5/6GND,7NC(absent OEM key),8ENABLE,9OEM_RX,10OEM_TX. All OEM power and ground contacts MUST be connected; GH10 is not the physical OEM connector. Manufacturer connector pin1 view, exact mating connector and cable current/retention remain to be confirmed. J3:1VIN_PROT,2GND. Do not confuse the CMOS adapter with MEA01 RS232 output.

Source manual2.2 page7 identifies0..3V3 CMOS,5V tolerant,4800baud8N1, ENABLE low disables regulators. Page6 still describes0..5V CMOS, so current hardware interface must be confirmed. SN74LVC2G125 at3V3 accepts inputs up to5.5V and has Ioff; its correct DCT pin mapping is1OE1,2A1,3Y2,4GND,5A2,6Y1,7OE2,8VCC. It is not an RS232 receiver and does not provide galvanic isolation or complete ESD/transient protection. Enabled outputs may have startup activity; validate all power sequences and missing-cable states. Series100ohm values are starting assumptions.

Supply nominal12V bench. OEM manual allows5.5..15V,max400mA; current budget differs from PWR01 preliminary300mA VIN branch and must be revised before power-system signoff. OEM regulator and cuff safety mechanisms are not validated by this host PCB. Exact cuff sizes, hose, module revision, enclosure, calibration procedure, independent abort and alarm requirements remain open. No firmware changes. No patient, electrical, clinical or fabrication readiness is claimed.

Sources: https://medlab-gmbh.de/english/downloads/nibpscan-v2_2.pdf ; https://medlab-gmbh.de/english/modules/nibpmodules/nibscan/index.html ; https://www.ti.com/lit/ds/symlink/sn74lvc2g125.pdf . KiCad9-format target, checks with installed KiCad10; KiCad9 runtime untested.

DCT package generic KiCad9 SOT-23-8 land geometry has0.15mm adjacent copper gaps. U1 pad clearance is explicitly0.15mm; other nets retain0.20mm clearance. Confirm a PCB supplier capable of0.15mm clearance and review the final TI land-pattern/assembly process before release. No violation is excluded from the reports.

Conventional KiCad9 resistor, capacitor, diode/LED, inductor, fuse and NMOS symbol graphics were applied where relevant. Current reports are review/erc.json, drc.json and CURRENT_STATUS.json. See THIRD_PARTY.md for library attribution.
