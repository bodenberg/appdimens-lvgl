# Changelog

## Latest — in production (`main`)
- New example app, `examples/showcase`: every feature on six touch pages, for LVGL v8.3+ and v9, with a simulator for the computer (`examples/simulator`) whose `--check` tests every page on five panels.
- Passes all 15,347 cases of the AppDimens [conformance kit](https://github.com/bodenberg/appdimens/tree/main/conformance), checked in CI (`tests/conformance`).
- Core, new: `ad_mm_sp/ad_cm_sp/ad_inch_sp`, `ad_cm_px/ad_inch_px`, `ad_radius_from_diameter/_circumference`, `ad_resize_steps/_at/_search`, `ad_input_sanitize/_same`.
- Core, fixed: resize never tries more than 4,096 candidates, and a huge range no longer overflows an integer; fixed-point factors below zero round to the nearest.
- Core, faster: `ad_metrics_init` runs `log` and `pow` once per axis (3 times faster on a PC, 9 times fewer instructions on a Cortex-M0 without libm), with bit-identical tables.
- Custom strategies, fixed: JSON and formulas load when the application's locale has a decimal comma (pt_BR, de_DE…), where even the presets were missing; a blank id is refused; `adc_decode_strategy` no longer leaves a strategy pointing to freed memory; `adc_dp` notices a change of only device type, orientation, smallest width or multi-window in a snapshot rebuilt in place; calls with more than 64 arguments use them all; very deep input and lack of memory are errors, not crashes.
- Custom strategies, lighter: evaluating a formula takes about 0.7 KB of stack instead of 3.6 KB (Cortex-M4); replaced strategies are freed by `adc_reset`.
- `lv_appdimens` builds the snapshot in place, which saves 2 KB of stack (4 KB with `AD_FIXED_POINT`), and skips the work when nothing changed.
- Custom scaling strategies: `appdimens_custom.h` (C99 single header, C++ compatible) ports `appdimens-dynamic` library-custom — shared JSON document, text formulas, code factors/formulas, rules, built-ins and presets; `adc_dp/adc_sp/adc_px`; `tests/test_custom.c` reproduces the 540-case cross-platform fixture.

## 3.2.0 — first release
- LVGL 8.3+ / 9.x integration: display tracking (resolution + rotation events), PIXEL and DPI modes, font scale, UI mode.
- Integer Q16.16 hot path (no FPU), Q8 fractional inputs, string expressions, literal percent space.
- Responsive style bindings (incl. pad_all), font picking, change listeners. Zero heap.
- Packaging: ESP-IDF component + Kconfig, PlatformIO, Arduino, Zephyr module, CMake.
- Tests against LVGL 8.3 and 9.2 (ASan/UBSan, 16/32-bit coords), core parity tests, Cortex-M cross-compile CI.
