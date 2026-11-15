# MDP-PWR01 replaceable SMD power card - A0

New 50x35mm power daughterboard, all 13 electrical components SMD. Four mounting holes are mechanical, not electrical through-hole assembly. Surface-mount keyed JST-GH connector candidates. Exact inductor, fuse, capacitor and connector ordering variants remain preliminary. Board is an unrouted placement draft, not an assembled or tested regulator.

Input nominal12V regulated bench supply. AP63205WU-7 buck generates5V. Input PTC and SS34 reverse-polarity diode are initial fault controls; the protected-input passthrough is not a regulated12V output. J2:1/2GND,3/4+5V,5/6VIN_PROT. Preliminary budget:5V500mA and VIN_PROT300mA; enforce and verify the budget on a real assembly. No connector-current sharing, peak-power or thermal qualification is claimed.

Circuit follows the manufacturer's fixed5V application starting values. Do not autoroute the switcher and accept it without reviewing hot-loop area, SW node, bootstrap loop, FB sense, copper widths/return plane and capacitor placement. Validate under startup, transient load, short circuit, thermal and input-fault conditions. Source: https://www.diodes.com/datasheet/download/AP63200-AP63201-AP63203-AP63205.pdf .

This card does not yet guarantee that a failed buck cannot pass input voltage to the host. Independent receiving-board overvoltage/disconnect protection, branch current protection and reverse-current/back-power controls remain required. PTC/diode alone do not contain all destructive faults. Do not label the host protected merely because the power card is replaceable.

No hot-swap. Disconnect external supply, USB and battery, discharge and verify rails before replacement; service access must prevent patient operation during replacement. Board revision/pinout and connector keying must be checked. Battery charging and mains/medical isolation stay outside this card until designed and reviewed. Current USB-powered DevKit boards cannot be powered from J2 without a reviewed power-path revision.

KiCad9-era syntax, actual checks use KiCad10; KiCad9 runtime untested. No patient readiness, fabrication readiness, circuit verification or fault-containment guarantee.
