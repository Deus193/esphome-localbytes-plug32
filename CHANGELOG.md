## [Unreleased](https://github.com/LocalBytes/esphome-localbytes-plug32/compare/v0.1.1...main)

### Added
- Factory Reset / Resets Required: Ensure factory reset will trigger on 7 cycles.
- Power On State: Users can, at runtime, change the plugs default power state.

### Changed
- Voltage Divider is limited to 1.5 to 2.5 (was 1.0 to 4.0).
- Web page groups now match Home Assistant's device page (Sensor and Control, Configuration, Diagnostic), using each entity's category instead of custom groups.

## [0.1.1](https://github.com/LocalBytes/esphome-localbytes-plug32/compare/v0.1.0...v0.1.1) (2026-11-25)

### Added
- Patched `hlw8032` component.
  - Adds power_factor_tolerance (default 5%): Adds a tolerance for rounding power factors above one.  
    PF>1 on the chip is often the result of either noise, or a desync.
    As the HLW has free-running channels, the frame is not an atomic snapshot, and a pure resistive load may show above 1 for a few frames.  
  - Adds min_current (default 50 mA): Current is only reported when power / voltage exceeds it.
    This is similar to the cse7766 component, so the noise floor isn't published as a current with no load.
  
### Removed
- Patched `cse7766` component.
  - Production plug better with the default hlw8032.

- Patched `wifi` component.
  - Calibration did not trigger, removed for now to revisit later.

## [0.1.0](https://github.com/LocalBytes/esphome-localbytes-plug32/releases/tag/v0.1.0) (2026-09-15)
 
Initial Public Release.

### Added:
- Custom `cse7766` component
  - Despite the plug using the `hlw8032` IC, the cse7766's methodology was easier to adjust to add multipliers.
  - Added voltage, current and power multipliers, editable at runtime.
  - Can be used to calibrate the readings against a meter you trust.

- Custom `wifi` component
  - Added an `on_scan_complete` automation that runs when a Wi-Fi scan finishes.
  - Allows the plug to use the result to trigger automatic calibration, by adjusting the multipliers