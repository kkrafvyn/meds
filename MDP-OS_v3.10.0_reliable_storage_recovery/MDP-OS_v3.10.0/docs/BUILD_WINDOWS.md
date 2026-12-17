# Build MDP-OS on Windows 10/11

For the current source tree and pinned dependencies, follow
[`libraries/README.md`](../libraries/README.md) and use `scripts/build-current.ps1`.
The legacy commands below assume a separate copy in `applications/mdp-os`; changes
in this folder do not automatically update that copy. Version is in `app/VERSION`.

These instructions use the pinned Zephyr 4.5.0 source baseline. Install the toolchain and SDK components required by the targets you intend to build.

## 1. Install host tools

```powershell
winget install Kitware.CMake Ninja-build.Ninja oss-winget.gperf Python.Python.3.12 Git.Git oss-winget.dtc wget 7zip.7zip
```

Open a new PowerShell window and verify `cmake`, `ninja`, `py -3.12`, `git` and `dtc` are available.

## 2. Create a Zephyr 4.5.0 workspace

```powershell
$Workspace = "$HOME\mdp-zephyr"
New-Item -ItemType Directory -Force -Path $Workspace | Out-Null
py -3.12 -m venv "$Workspace\.venv"
& "$Workspace\.venv\Scripts\python.exe" -m pip install --upgrade pip west
& "$Workspace\.venv\Scripts\west.exe" init -m https://github.com/zephyrproject-rtos/zephyr --mr v4.5.0 $Workspace
Set-Location $Workspace
& "$Workspace\.venv\Scripts\west.exe" update
& "$Workspace\.venv\Scripts\west.exe" packages pip --install
& "$Workspace\.venv\Scripts\west.exe" zephyr-export
```

Fetch board-specific binary blobs only when required by the selected vendor/SoC. For Espressif targets, follow the Zephyr 4.5.0 Espressif board documentation and fetch the required HAL blobs.

## 3. Install Zephyr SDK

```powershell
Set-Location "$Workspace\zephyr"
& "$Workspace\.venv\Scripts\west.exe" sdk install
```

Select toolchains needed by the MCU architectures in the board matrix. The full matrix spans Xtensa, Arm and RISC-V, so a minimal single-architecture toolchain installation will not build every target.

## 4. Add MDP-OS to the workspace

Extract the MDP-OS archive and copy it into the workspace, for example:

```powershell
New-Item -ItemType Directory -Force -Path "$Workspace\applications" | Out-Null
Copy-Item -Recurse "C:\dev\MDP-OS_v1.2.0" "$Workspace\applications\mdp-os"
Set-Location $Workspace
```

## 5. Build one target

```powershell
west build -p always -b esp32s3_devkitc/esp32s3/procpu applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b nucleo_h563zi applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b nrf52840dk/nrf52840 applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b rpi_pico/rp2040 applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b qemu_riscv32 applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b esp32p4_function_ev_board/esp32p4/hpcore applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b frdm_imxrt700/mimxrt798s/cm33_cpu0 applications/mdp-os/app -- -DMDP_PROFILE=reference
west build -p always -b esp32p4x_function_ev_board/esp32p4/lpcore --sysbuild applications/mdp-os/app -- -DMDP_PROFILE=reference
```

Use the exact `build_target` field in `boards/board_matrix.json` for all other targets.

## 6. Build the selected board matrix

Primary physical targets:

```powershell
Set-Location "$Workspace\applications\mdp-os"
.\scripts\boards\build_matrix.ps1
```

Include optional companion-core and virtual targets:

```powershell
.\scripts\boards\build_matrix.ps1 -IncludeOptional -IncludeVirtual
```

Build a selected target:

```powershell
.\scripts\boards\build_matrix.ps1 -Only esp32s3_devkitc_esp32s3_procpu
```

The script builds only. It never flashes boards or performs irreversible provisioning. The `p01_sepsis` profile is currently restricted to the ESP32-S3 DevKitC overlay target; use the `reference` profile for the broader board matrix.

## 7. Board-specific overlays

The generic adapter requires a ready Zephyr console. Optional resources are discovered through Device Tree. Add aliases such as `mdp-i2c0` only after verifying the chosen controller and pinctrl on the exact board revision. Do not assume that I2C controller labels, GPIO numbering, pinmux or sensor placement are the same across boards.

The existing MAX30102 overlay is for the ESP32-S3 DevKitC P01 research wiring only. Do not reuse its pin assignments or assume the same node is present on another board. Create a new product/board overlay from that board's schematic when required.

## 8. Flashing and physical qualification

Build success is not permission to flash. Before flashing, identify the exact board model/revision, bootloader, debug interface and runner from the official Zephyr board page. Flash one board at a time. Confirm console output and peripheral readiness, then run board-specific electrical and sensor tests.

QEMU targets are virtual and cannot verify physical sensors, timing, electrical safety, battery behavior or radio performance. Companion-core images (for example M7/M4 or nRF5340 app/network) require an explicit inter-core and shared-resource design before integration.

## 9. Host-side tests

```powershell
.\tests\host\run_host_tests.ps1
py -3.12 .\tests\host\test_board_matrix.py
```

These tests validate MDP-owned host logic and board-matrix structure only. They do not substitute for Zephyr target builds or hardware verification.
