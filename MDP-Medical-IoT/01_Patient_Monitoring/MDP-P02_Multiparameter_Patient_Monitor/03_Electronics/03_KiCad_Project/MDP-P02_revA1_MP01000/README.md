# MP01000 host adapter - bench engineering draft

This is a new host adapter for the preferred OEM measurement architecture, not the earlier generic sensor carrier. ESP32-S3 host is USB-powered; the module has a separate nominal 12V supply input. No external rail feeds the DevKit USB or 5V header. GND is shared on the host side. No patient-side module pins, cables or isolation barrier have been recreated on this PCB.

U2 TI MAX3232EIDR translates ESP GPIO17/18 to RS232. J1 is a project harness header: positions follow the MP01000 manual X2 numbering, but this 1x16 connector is NOT the module's physical 2x8 mating footprint. Connect only a correctly documented harness: pins4/6 are module RS232 TX/RX; pins1/2/9/10 host ground; all other contacts left unused. CMOS signals and trigger/ISP are deliberately not used. Current module manual and orientation must be confirmed before cable assembly.

J2 follows the documented X3 power-function order, but connector family/keying is unselected. Module power-down is a pull-low NMOS command on GPIO42, default released; this is not an independent medical alarm or a safety cutoff. PTC and reverse-polarity diode are initial fault controls; no overvoltage, medical mains supply, battery backup or verified current budget is implemented. Nominal12V is a bench choice only. Use current-limited laboratory power for simulator work.

The module web page and public manual differ on minimum supply and power demand. Use the conservative shared supply range 7..15V pending vendor confirmation; do not operate at the lower edge after the series diode drop. Startup/pump transients, fuse derating, input voltage/current limits and all external connections need actual review and measurement. General 0.25mm routing must not be accepted as a completed module-power design.

The display/storage/alarm ports are provisional host interfaces. No firmware work is included. The PCB is an unrouted placement draft; all patient-use release areas remain open. Manual/public descriptions do not establish compliance of the assembled device. Antenna keepout, return path, mounting clearances, exact connectors and component choices remain incomplete.

Sources: https://www.medlab-gmbh.de/english/downloads/mp01000_099.pdf (public manual v0.99, connector pages7-8 and serial page14); https://www.medlab-gmbh.de/english/modules/multiparameter-monitoring/mp01000/index.html ; https://www.ti.com/lit/ds/symlink/max3232e.pdf .

KiCad9-era file syntax; checks use installed KiCad10. KiCad9 opening is untested. No electrical verification, clinical safety or fabrication readiness claimed.
