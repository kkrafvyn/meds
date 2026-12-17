2026-11-19 update:Power connector and return revisions are described in CONNECTOR_AND_RETURN_REVISION_2026-11-19.md. New PH/XH harnesses supersede the former GH4 energy connectors. The revised four power boards and P09 CAP01 now include modeled ground pours; other legacy boards have not received that update. Old no-ground-pour statements below describe the preceding draft. No measured8-hour runtime or system release is claimed.

# Battery-enabled modular platform - engineering draft

2026-11-10. User requirement:8hours backup for the adult hospital-ward bedside monitor. Firmware remains paused. This extension adds BAT01 source selection, EN01 voltage conditioning, BMON01 telemetry, MB01 A1 telemetry connector and PWR01 A2 four-contact energy input. The existing MEA01, UI01 and ALM01 interfaces are retained.

## Replaceable assemblies and power flow

```mermaid
flowchart LR
 AC[External15V adapter candidate] --> P1[RRC-PMM20 charger/power module1]
 AC --> P2[RRC-PMM20 charger/power module2]
 B1[Removable RRC2040-2 pack1] <--> P1
 B2[Removable RRC2040-2 pack2] <--> P2
 P1 --> BAT[BAT01 TPS2121 source selector]
 P2 --> BAT
 BAT -->|Raw PMM voltage| EN[EN01 conditioning buck]
 EN --> MON[BMON01 rail-power shunt]
 MON --> PWR[PWR01 A2 dual rail power card]
 PWR --> MB[MB01 A1 ESP32-S3 main]
 PWR --> OEM[Separate measurement/display/alarm cards]
 MB <-->|IF-BAT v0.1 I2C and source status| MON
 MON <-->|Separated SMBus channels| P1
 MON <-->|Separated SMBus channels| P2
```

Preliminary packs:2x RRC2040-2 latest P/N1005590, DS_RRC2040-2_L, nominal10.8V and at least73.44Wh each. Earlier same-name generations have different charging data; do not substitute a13.05V-charge generation without re-evaluation. Select2x RRC-PMM20 P/N110269 with integrated battery mating connector for charging inside the enclosure. These are purchased replaceable modules; their charging circuits are not recreated on our boards. Their approval claims do not approve the finished monitor. Confirm pack/module revisions and supported configuration together.

External adapter candidate:MEAN WELL GSM160B15-R7B,15V9.6A144W. Do not assume the series name implies160W at15V. Manufacturer15V recommendation for3S PMM charging is followed; budget simultaneous charging plus the running monitor. The high-current adapter split and PMM input harness stay off our GH board connectors and require supplier-approved cable/fusing/current-limit definitions. No mains circuits are drawn on our boards. No items were purchased.

## Eight-hour energy requirement

Nominal combined energy is146.88Wh using the minimum listed pack capacity. Planning factors are0.80 for battery aging,0.90 for usable energy/reserve including early cutoff, and0.80 for total conversion/distribution efficiency. These are assumptions, not measured pack or monitor performance. Estimated delivered energy is84.60Wh. At10W average load, estimated runtime is8.46hours. At12W it is7.05hours, which misses the requirement. The8hour target therefore requires average load no more than10.58W under those factors, or more battery capacity. Freeze a lower operating budget after real screen/radio/OEM measurements; do not advertise8hours based on this estimate.

Acceptance must cover end-of-life capacity, low/high operating temperatures, battery imbalance, maximum specified display brightness, wireless activity, measurement duty cycle including cuff inflation, alarms, conversion losses and cutoff behavior. Confirm the0.90 usable/reserve factor against discharge curves and actual cutoff. With one pack absent/faulted,8hours is not promised. Both packs have their own protected smart-pack electronics; no bare cells or parallel cell strings are connected by our PCB.

## Board functions and assumptions

BAT01 A0 receives two PMM APPLICATION OUTPUTS through separate GH4 custom harnesses. It selects between them with TPS2121RUXR; it does not parallel raw pack terminals. PR1 and CP2 are grounded for voltage-based selection; it is not a guaranteed priority/reserve-pack policy. Datasheet pin map used:1OUT,2IN2,3CP2,4OV2,5OV1,6PR1,7IN1,8OUT,9ST,10ILM,11SS,12GND.160k/10k dividers request roughly18V input overvoltage threshold;56.2k requests roughly2.04A typical current limit. Threshold tolerances and thermal limits need checking.470u25V SMD bulk plus ceramic output capacitors are starting values;100us is a typical switchover assumption, not a guaranteed maximum or proven no-reset result. ST high identifies source1 or invalid-input state; it is not proof of healthy batteries or mains power.

EN01 A0 uses AP63200WU-7 with249k/18k feedback,10uH starting inductor,2x22u output,100n bootstrap and56p feedforward. Nominal regulated target is11.87V. This is a buck, so output drops below that target when battery voltage is lower; it is NOT a12V buck-boost UPS.11.5k/1.62k EN divider gives approximately9.54V enable and8.85V disable using typical thresholds/bias currents. Tolerances, dropout, reboot cycling, regulator stability, hot loops, output overshoot and actual minimum OEM supply voltage must be reviewed and tested. The old PWR01 diode causes additional drop. A shorted regulator can still pass raw voltage; EN01 is not independent fault containment.

BMON01 A0 measures the common downstream power rail with INA219BIDR SOIC8 and a0.05ohm1% provisional1W shunt. At1.5A the nominal shunt drop is75mV and dissipation0.113W. This monitor is not a per-pack coulomb counter. Correct SOIC pin map:1A1,2A0,3SDA,4SCL,5VS,6GND,7IN-,8IN+; it differs from the SOT23 version.10ohm sense resistors and100n differential capacitor are starting values. Final Kelvin routing, filtering accuracy and calibration need review. PCA9540BD separates the two PMM SMBus branches; SOIC pins1SCL,2SDA,3VDD,4SD0,5SC0,6GND,7SD1,8SC1. INA address0x40 and mux address0x70 are assumptions to confirm with the whole bus. Mux power-up disconnects both channels. Pullup loading, bus timing, SMBus arbitration/PEC and power-off/backfeed behavior are open.

MB01 A1 keeps the ESP on the main board, adds J6 IF-BAT and maps ENERGY_SRC1 to GPIO19. Reserved N8R8 memory pins35/36/37 stay unused. The3V3 bypass/bulk capacitors are moved closer to the WROOM supply pad. PWR01 A2 changes only the incoming energy connector and provisional PTC rating; its IF-PWR v0.2 output remains compatible. The load-planning envelope is approximately3V3 up to1A,5V up to0.2A and OEM raw branch up to0.4A, subject to a combined input/startup budget. These are planning limits, not electronically guaranteed independent rail limits. Do not reuse the old0.3A-per-rail budget as proof of adequate capacity.

## Service and release gaps

GH4 energy connectors duplicate power and ground contacts. This does not prove equal current sharing or adequate contact/harness temperature rise. Verify exact housings, crimps, conductor size, cable retention and branch fusing. Exact inductor, capacitor, fuse, shunt and connector MPNs remain preliminary. Proposed wider copper routes still have component/via necks; current, temperature, return-plane and transient review remain required. No ground planes or complete receiving-card overvoltage/reverse-feed protection are claimed.

The public PMM20 sheet does not provide the detailed header pin numbering, GPIO electrical definitions or complete configuration protocol. Obtain its application note and current mechanical/mating data before releasing the harness or connecting hardware. Our connector numbers are project-defined functional interfaces, not claimed PMM pin numbers. Do not guess a cable from the diagrams.

Firmware is unchanged: no new battery gauge display, SMBus polling, low-battery medical alarm, graceful shutdown or runtime estimator is implemented. Automatic charging/source selection is delegated to the selected OEM modules subject to their configuration/conditions; it is not an independently tested system function. Patient-use risk controls, alarms, isolation/leakage, battery/enclosure thermal design, charger EMC and complete system tests remain open. Service only with adapter, BOTH packs and debug power disconnected and residual rails measured discharged. No live hot-swap or patient/fabrication release.

Sources: https://www.rrc-ps.com/fileadmin/Dokumente/Data-Sheets/DS_RRC2040-2.pdf ; https://www.rrc-ps.com/fileadmin/Dokumente/Data-Sheets/DS_RRC-PMM20_D.pdf ; https://www.meanwell.com/Upload/PDF/GSM160B/GSM160B-SPEC.PDF ; https://www.ti.com/lit/ds/symlink/tps2121.pdf ; https://www.diodes.com/datasheet/download/AP63200-AP63201-AP63203-AP63205.pdf ; https://www.ti.com/lit/ds/symlink/ina219.pdf ; https://www.nxp.com/docs/en/data-sheet/PCA9540B.pdf .


BAT01 QFN power fanout uses PCB vias within the large input power land. These are PCB features, not through-hole components; filled/capped via-in-pad fabrication and QFN solder/paste/thermal behavior require assembly-house review. Do not release ordinary open via-in-pad holes for assembly without evaluating solder wicking. Proposed power widths have localized necks and vias; no current/temperature qualification is inferred.

Firmware interface handoff is documented separately; no existing firmware profile is claimed compatible with these hardware revisions. Same-size GH power/logic interfaces are not mechanically coded against every wrong-cable combination. Connector-family/keying and contact-current design are mandatory open items before assembly.
