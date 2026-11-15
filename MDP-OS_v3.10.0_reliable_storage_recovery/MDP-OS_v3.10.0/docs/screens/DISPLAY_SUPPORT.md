# MDP-OS Display, Multi-Panel, Waveform and Alarm UI — v2.0.0

## Status and safety boundary

This release adds reusable engineering foundations. It does **not** provide a clinically validated patient monitor, diagnostic waveform viewer, regulated alarm system, or certified UI. The on-screen alarm is supplementary. A display, backlight, LVGL task, DMA engine, memory bus or firmware can fail; no software overlay can guarantee that an alarm is visible. Required alarm functions must remain independent of the display path and use the product's risk-controlled audible/visual/hardware annunciators.

The waveform chart is a normalized visualization of sample frames supplied by the acquisition layer. It reports channel, sample rate, unit and quality metadata. It does not calibrate the amplitude/time axes, filter signals, calculate SpO2, diagnose rhythms, detect alarms or validate a physiological measurement. Do not use it as a diagnostic trace until the product's full acquisition, timing, calibration, rendering and usability paths have been verified.

## 1. Multiple independent displays and routing

`mdp_display_multi.c` maintains a bounded registry of display devices. Each registered display has a stable ID, capability snapshot, optional board renderer and user context. APIs provide:

- explicit registration/unregistration and per-display info;
- independent brightness, blanking and bounded rectangular writes;
- routes for status, waveform, alarm, configuration and diagnostics;
- optional board-specific alarm-present callback on the selected alarm route.

The primary panel is still provided by Zephyr's `zephyr,display` chosen node. Additional nodes may be exposed through these optional chosen properties:

```dts
/ {
    chosen {
        mdp-display-secondary = &secondary_panel;
        mdp-display-tertiary = &tertiary_panel;
        mdp-display-alarm = &alarm_panel;
        mdp-display-configuration = &service_panel;
    };
};
```

These labels are an integration template, not a ready-made overlay. Each right-hand node must be a real, enabled Zephyr display device with its own compatible driver, bus, pinctrl, power and panel configuration. The application currently auto-registers the chosen nodes above when present. A board may instead call `mdp_display_register_device()` directly with an exact `DEVICE_DT_GET()` object. The secondary device defaults to the waveform route; the alarm device defaults to the alarm route. Other route choices are set with `mdp_display_select_route()`.

A route selects one target display; it does not mirror LVGL rendering to every panel. LVGL remains associated with the display configured by the Zephyr LVGL integration. For a non-LVGL secondary panel, a board renderer must consume the MDP route and draw its own view. The `present_alarm` callback allows a board/display provider to render a dedicated local alarm banner, but it is optional and cannot replace independent alarm hardware.

## 2. Waveform rendering

`mdp_waveform_view.c` provides bounded histories for:

- ECG I, II and III;
- PPG RED and IR;
- plethysmogram;
- respiration;
- auxiliary stream.

`mdp_ui_waveform_push()` copies bounded input samples into a per-channel ring. The LVGL task is refreshed through a delayable work item, separate from the acquisition thread or interrupt. `CONFIG_MDP_UI_WAVEFORM_REFRESH_MS` controls display refresh only; it does not set sensor sample rates, acquisition scheduling or alarm evaluation timing.

The portable RGB565 renderer accepts a caller-owned canvas and explicit range/colors. It does not allocate memory. The LVGL chart uses a normalized view of the selected snapshot and labels the UI as a preview. Per-channel history metadata records first/last sample timestamps, nominal sample period, sample rate, batch sequence discontinuities and whether the ring is rolling. A sample-rate change starts a new history so samples from different timebases are not plotted as if they were uniform. These display counters do not replace acquisition-level sequence validation, timestamp synchronization or dropped-sample monitoring. Real product screens must define clinically meaningful calibrated ranges, time bases, lead labels, scaling, sweep speed, grid, timestamps, quality/staleness indicators and signal-loss behavior from product requirements.

The LVGL chart is an optional feature: enable `CONFIG_MDP_UI_WAVEFORM` only when LVGL chart support is included. Acquisition and alarm logic must continue if the chart refresh is delayed or unavailable.

## 3. Alarm presentation and priority

The UI has an alarm state with active flag, priority, code, sequence, title and detail. The LVGL implementation uses a top-layer overlay with explicit priority text and code, not color alone. `mdp_ui_set_alarm_policy()` configures:

- `wake_all_displays`: wake all registered display devices while an alarm remains active;
- `use_dedicated_display_route`: call the optional alarm renderer on the selected alarm route;
- `color_independent_presentation`: retained as product presentation policy; current overlay always includes text and code.

The default policy wakes all registered panels and tries the dedicated alarm route. If no board renderer exists, the dedicated route returns `-ENOTSUP`; the LVGL primary overlay remains the software fallback. That fallback is not a safety guarantee. The independent MDP alarm service/output callbacks and hardware alarm path remain separate.

Do not allow a screen-only alarm to be acknowledged, silenced or cleared in place of the validated alarm state machine. Silence/acknowledge/latching semantics belong to the alarm service and product-specific risk controls, not this rendering layer.

## 4. Touch calibration and input management

The touch API supports:

- raw min/max range mapping;
- X/Y swap and inversion;
- optional six-coefficient Q16.16 affine mapping (`mdp_touch_calibration.affine_q16`), with coefficient bounds and singular-transform rejection.

The affine equations are:

```text
x = (a*raw_x + b*raw_y + c) / 65536
y = (d*raw_x + e*raw_y + f) / 65536
```

The six values are signed Q16.16 coefficients produced by a measured calibration procedure for the exact touch controller, glass, mounting orientation and panel resolution. The configurator captures/export these values; a product-specific provisioning layer must apply them through `mdp_display_touch_calibration_set()`. Nine-point nonlinear mapping is still a board-side provider extension.

The MDP input bridge prefers the `zephyr,touch` chosen node. If that chosen node is absent, it falls back to observing all Zephyr Input events; production products should set a specific touch source so keypads, encoders and unrelated pointer devices are not mixed together. Zephyr's LVGL pointer input binding can also be used where appropriate; select an explicit input phandle in Devicetree.

## 5. Display power management

Each display can have an independent `mdp_display_power_policy` with dim/sleep timeout, active/dim brightness and touch wake behavior. The power service is opt-in at runtime and has no product default timeouts. Configure it per display with `mdp_display_power_policy_set()` only after confirming that the panel driver supports the selected blanking/brightness operations.

An active MDP display alarm overrides the idle timer, requests unblank and full brightness, and records the alarm-active state. A critical product alarm must also inhibit display power loss through independent system/power controls where required by the risk analysis. The display policy alone cannot guarantee power or visibility if the panel or board power domain fails.

E-paper, OLED, memory LCD and backlit TFT panels have different sleep/wake and retention behavior. A common timeout does not imply equivalent power behavior across display types. On each activity event, the idle timer is reset; if `wake_on_touch` is enabled, MDP requests the optional provider wake callback, unblanks the panel and restores active brightness. A board provider may implement `set_power_state(display, sleep, user_data)` for panel-controller sleep/wake commands. If absent, the portable fallback is display blanking only; this does not promise that panel power or controller state is physically removed.

## 6. Hardware acceleration and DMA

`mdp_display_render_backend_register()` lets an exact board/display provider register:

- accelerated rectangle/blit callback;
- DMA/accelerator capability flags;
- source-buffer and pitch alignment;
- optional cache-clean callback;
- optional dedicated alarm presentation callback;
- optional panel/controller sleep/wake callback.

The provider's `write_region()` must be synchronous with respect to source-buffer lifetime: it must not return while hardware may still read the supplied buffer. An asynchronous DMA driver must provide its own lifetime/queue model above this contract or wait for completion before returning. Cache-maintenance capability requires a cache-clean callback. Invalid non-power-of-two alignment values and misaligned buffer/pitch submissions are rejected.

No DMA/GPU provider is included for a particular MCU in this increment. SoC acceleration is optional and must be implemented and registered per exact board/display/peripheral. Examples of potential future platform-specific providers include NXP PXP/LCDIF, STM32 DMA2D/LTDC, ESP32 PPA/LCD_CAM where supported, and Renesas/Infineon/TI display engines where an upstream Zephyr driver exposes compatible hooks. Those examples are opportunities to investigate, not current support claims.

## 7. Product layouts and accessibility

`mdp_ui_set_product_layout()` now changes the card arrangement for engineering, patient monitor, wearable, diagnostics, neonatal and infusion templates. Machine-readable UI layout profiles are in `boards/display_panels/ui_profiles/` with region IDs, layout intent, accessibility requirements and validation gates. They all remain `engineering_template_unvalidated`.

The LVGL engineering UI supports configurable high contrast, large text scaling (when LVGL version supports transforms), reduced motion setting, color-independent alarm labels, and a minimum touch-target size for navigation controls. Product layouts rearrange the status-card region for patient-monitor/neonatal/diagnostics versus wearable/infusion/engineering profiles. The templates do not yet provide a complete, separately composed LVGL app instance per physical display; secondary panels need a board renderer or independent application context. These settings are a foundation, not complete assistive-technology support. Screen-reader semantics, focus order, text overflow, dynamic language, glove operation, outdoor visibility, color vision and alarm differentiation need product-level work.

Product-specific usability validation should be tied to intended use, user groups, environment, risk controls and the applicable standards (for example IEC 62366-1 usability engineering, IEC 60601-1-8 alarm systems/signals, IEC 62304 software lifecycle and ISO 14971 risk management, as applicable). This project has not run human-factors studies or demonstrated conformity.

## 8. Configurator and generated profile

The Screens & Touch page now exports:

- display count and status/waveform/alarm route selection;
- waveform channel/history/refresh settings;
- alarm overlay, dedicated route and wake-all policy;
- per-display dim/sleep and brightness policy;
- rendering backend, draw buffer count, alignment, cache policy and memory budget;
- touch source and range/affine calibration coefficients;
- product layout and accessibility settings.

The export is a build-time engineering profile. It is not dynamically applied to a running device; the product's protected configuration loader must validate, authorize and apply these values. The configurator's DMA/GPU field requests a backend but does not prove that backend exists.

## 9. Verification gates still outstanding

- Add/register exact additional display nodes and compile each board/shield combination.
- Render to each physical display independently and verify routing, partial update, orientation, pixel format and concurrent panel operation.
- Validate touch calibration against a known target grid and test multiple input devices, touch/encoder/keypad focus and disconnect faults.
- Verify brightness, blanking, sleep/wake, alarm wake override and panel-specific power state.
- Implement and benchmark the actual board DMA/GPU provider, cache coherency, alignment, buffer lifetime, frame tearing and fallback paths.
- Validate waveform timebase, calibrated amplitude, timestamp jitter, dropped frames, lead-off, stale samples and quality indication using known signal sources.
- Inject display, backlight, DMA, LVGL, memory and panel power failures while confirming independent alarms remain functional.
- Conduct product-specific hazard analysis, usability engineering and regulatory verification before any clinical use.

No full target build, physical panel/touch test, hardware accelerator benchmark, clinical waveform validation or usability study has been performed for this v2.0.0 increment.
