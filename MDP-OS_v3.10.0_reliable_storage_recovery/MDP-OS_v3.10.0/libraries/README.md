# MDP library catalogue

`catalogue.json` maps all 78 catalogue products to shared packages and preliminary
device-specific requirements. It is a dependency register, not a claim that every
driver, measurement method or application is implemented. Product mappings with
unselected hardware remain provisional. Proprietary OEM protocols and validated
medical algorithms are recorded as gaps rather than substituted with generic code.

`zephyr-lock.json` pins Zephyr and 13 external projects to exact commits from the
installed Zephyr manifest. `../west.yml` provides the matching project-owned
manifest for a separate workspace. The existing workspace's manifest selection
has not been changed. Do not replace its `.west/config` to try this manifest.

From the firmware root, using the configured Python environment:

```powershell
python scripts/libraries.py validate
python scripts/libraries.py sync --workspace C:/Users/ponk3/mdp-zephyr --all-source
python scripts/libraries.py check --workspace C:/Users/ponk3/mdp-zephyr --all-source
```

The sync command fetches exact commits and preserves modified tracked files and
non-repository content. It does not reset repositories or update Zephyr itself.
Use `--bundle core`, `ui`, `storage`, `updates`, `encoding`, `arm_optional` or
`hostap_optional` to select source bundles; repeat `--bundle` to combine them.
Reports can be saved with `--report <path>`.

Fetching source does not enable a feature. Keep each image's Kconfig and
Devicetree limited to its actual hardware and tested features. CMSIS DSP/NN is
optional ARM source, not an ESP acceleration backend. ESP uses its vendor Wi-Fi
stack; fetching hostap does not replace it. TFT/touch bindings still require the
exact display assembly and wiring. LittleFS, MCUboot and cryptography source
availability does not establish configured partitions, protected keys, recovery,
or an authenticated update deployment.

The source repositories retain their own license files. The installation report
records discovered top-level license filenames, not a distribution license audit.
Review the licenses and enabled components before distributing a firmware image.

Build the current application with:

```powershell
./scripts/build-current.ps1 -BuildDirectory C:/Users/ponk3/Desktop/meds/builds/reference
./scripts/build-current.ps1 -MB01 -BMON01 -BuildDirectory C:/Users/ponk3/Desktop/meds/builds/mb01-bmon
```

The build helper checks pinned core sources first and does not flash a device.
Product contracts remain draft and operation-blocked until their requirements,
drivers, pipelines and hardware evidence are supplied and reviewed.
