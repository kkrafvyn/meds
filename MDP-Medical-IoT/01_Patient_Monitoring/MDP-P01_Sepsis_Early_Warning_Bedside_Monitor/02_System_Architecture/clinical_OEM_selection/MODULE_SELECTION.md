# Adult hospital-ward measurement architecture selection

2026-11-09. Applies to MDP-P01 and MDP-P02. User has specified adults in a hospital ward and delegated module selection.

## Preferred engineering baseline

Select the **Medlab MP01000**, OEM order **05000-00-00-00**, with its compatible **impedance-respiration option**, and start evaluation with kit **05000-00-00-99**. Exact respiration ordering configuration requires manufacturer confirmation. This is a preferred design selection, not procurement or a determination of clinical superiority. Manufacturer evidence and current hardware availability still need confirmation.

The manufacturer describes ECG, SpO2, NIBP and two temperature channels, optional impedance respiration, onboard patient isolation, a 6–15V supply and serial/CAN host choices. Public power figures distinguish idle from NIBP measurement. Use those only for initial architecture; determine transient/inrush demand and final limits from current integration documentation. Source: https://www.medlab-gmbh.de/english/modules/multiparameter-monitoring/mp01000/index.html .

Why selected: a single documented measurement platform reduces the number of independent physiological front ends, module interfaces and accessory systems to integrate. The existing ESP32-S3 can remain the provisional host for UI, storage and connectivity. This does not demonstrate that ESP32-S3 resources, the complete alarm system or the sepsis function satisfy final requirements. The module's manufacturer claims do not transfer automatically to our assembled device.

The evaluation-kit accessory baseline is its supplied five-lead ECG cable/adapter, P-200 SpO2 probe, medium-adult cuff/hose and YSI401-compatible temperature probe. These are evaluation accessories, not an approved final adult-ward set. Confirm probe IFUs, current part numbers, continuous-wear/site suitability and the full adult cuff-size range before freezing the BOM. Do not substitute a generic optical sensor or an unmatched cuff/hose.

Temperature is still a clinical site decision: an invasive general-purpose probe should not be chosen simply because it is included in a kit. Use the kit probe for simulator/reference evaluation until an appropriate ward protocol and compatible clinical probe are selected. Skin temperature can be an additional trend; it is not automatically interchangeable with the body-temperature input of a sepsis algorithm.

## Next schematic and PCB revision requirements

- Replace the clinical measurement path based on MAX30102/AD8232/MLX90614/ADXL355 with a host-to-OEM measurement architecture. Keep those existing bench paths only in archived simulator/research revisions.
- Existing P01 A3 and P02 A0 headers are **not MP01000 mating connectors**. No OEM pinout or direct wiring has been released. Do not attach the module to their 3.3V headers.
- Provide a separately budgeted protected module supply; do not power the module or NIBP pump from the DevKit 3.3V regulator. The supply architecture must include total host/display demand, module transients and backup/power-loss behavior.
- Select the host interface only after the actual module hardware revision and electrical levels are established. RS232 cannot be directly connected to ESP GPIO. TTL naming alone does not establish 3.3V compatibility. CAN needs its own transceiver and bus design if chosen.
- Keep patient probes on the module's approved patient interfaces. Review the entire assembled insulation/leakage arrangement, including USB, power, enclosure and simultaneous external connections. No assumption is made that all surfaces or host connections become safe merely because the module has patient isolation.
- Obtain module dimensional drawings, mounting requirements, patient adapter geometry and connector definitions before laying out the clinical carrier. The current 100x85mm research carrier outline is not a finished module-mounting design.
- Define module communication loss, stale data, probe-off, NIBP abort/timeout, low supply and alarm responsibility before wiring reset/control signals. Firmware work remains paused; no driver support is claimed.

## Modular alternatives retained

Medlab EG05000 plus respiration option is the fallback ECG/respiration route. The manufacturer lists isolation, lead-off detection, defibrillation protection and a serial interface; the evaluation kit is 00740-00-01-99. Source: https://www.medlab-gmbh.de/english/modules/ekgmodules/eg05000/index.html .

Nonin OEM III is the preferred separate SpO2 fallback with genuine, documented compatible sensors. Its manufacturer describes serial integration and motion/low-perfusion performance. The public OEM III accessory specification lists 8000SM and 8000J; current compatibility and exact ordering must be reconfirmed. Sources: https://www.nonin.com/products/oem3/ and https://www.nonin.com/wp-content/uploads/2018/09/OEM-III-Module-Specifications.pdf .

Medlab EG00700 is the fallback isolated temperature module with documented YSI400 probe support; evaluation kit 00760-00-01-99. Source: https://www.medlab-gmbh.de/english/modules/temperaturemonitoring/eg0700/index.html .

SunTech Advantage A+ is retained as the separate NIBP fallback, with its manufacturer-specified cuffs, hose, pressure protections and current integration package. Its vendor brochure, rather than reseller data, is the reference: https://www.suntechmed.com/support/document-library?catid=32&id=240&m=0&task=download.send . Supply/interface options must not be guessed from an unrelated module revision.

Masimo MSX-2040D is an additional licensed SpO2 alternative; choosing it would require its actual OEM integration and sensor-accessory package. Source: https://www.masimo.com/company/solutions/ . No superiority comparison, pricing, delivery promise or commercial agreement has been established among these alternatives.

## Evidence and decisions still open

Obtain the current technical manual, protocol, connector and electrical drawings; safety/EMC reports and integration conditions; supported accessory list/IFUs; manufacturer support and availability confirmation; evaluation hardware; and the final clinical use and measurement specification. Public product descriptions are insufficient to release a clinical schematic or claim patient readiness. No vendor has been contacted and no hardware has been purchased.
