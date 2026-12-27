<div align="center">

# AppDimens for LVGL

**Design once. The same UI keeps its proportions on a 240×240 round watch, a 320×240 TFT, an 800×480 panel, a 1024×600 HMI and a 1080p kiosk — and adapts by itself when the resolution or rotation changes.**

[![Release](https://img.shields.io/badge/release-3.2.0-1d4ed8.svg)](CHANGELOG.md)
[![LVGL](https://img.shields.io/badge/LVGL-8.3%20%7C%209.x-15803d.svg)](#install)
[![MCU](https://img.shields.io/badge/hot%20path-integer%20only%20(no%20FPU)-f59e0b.svg)](#precision-and-performance)
[![License](https://img.shields.io/badge/license-Apache%202.0-15803d.svg)](LICENSE)

Part of the [AppDimens family](https://github.com/bodenberg/appdimens) — same tokens and math as Android, iOS, Flutter, React Native, Web, .NET, GTK, Qt, Roku, Python and Games.

🇧🇷 [Resumo em português](#-resumo-em-português)

</div>

## Install

Version 3.2.0 has no version tag yet. Until the first release, use the repository itself (copy it, a submodule, or its Git address in PlatformIO's `lib_deps`); the registry names below are for after it.

| Toolchain | How |
|-----------|-----|
| **ESP-IDF** (ESP32, S2, S3, C3, C6, P4) | `idf.py add-dependency "bodenberg/appdimens-lvgl^3.2.0"` or copy into `components/` |
| **PlatformIO** | `lib_deps = bodenberg/appdimens-lvgl@^3.2.0` |
| **Arduino** | Library Manager → *AppDimens LVGL* (or zip install) |
| **Zephyr** | add as a module (`zephyr/module.yml`) |
| **CMake** (STM32CubeIDE, NXP MCUXpresso, RP2040 SDK, Linux fbdev/DRM/SDL) | `add_subdirectory(appdimens-lvgl)` → `appdimens::lvgl` |
| Anything else | add `src/lv_appdimens.c` and `src/` to your build |

Requires LVGL **8.3+ or 9.x**. No heap, no threads, no OS.

## First lines of code

```c
#include "lv_appdimens.h"

lv_appdimens_init(NULL);                          // default display; follows resolution + rotation

lv_obj_set_size(btn, lv_ad_sdp(120), lv_ad_asdp(44));
lv_obj_set_style_pad_all(card, lv_ad_sdp(12), 0);

static lv_style_t st;                              // styles that re-apply themselves on every change
lv_style_init(&st);
lv_ad_style_bind_pad_all(&st, AD_SCALED, AD_SLOT(AD_VAR_S, 0), 12);
lv_ad_style_bind(&st, LV_STYLE_RADIUS, AD_SCALED, AD_SLOT(AD_VAR_S, 0), 10);

static const lv_font_t * const fonts[] = { &lv_font_montserrat_14, &lv_font_montserrat_20, &lv_font_montserrat_28 };
lv_obj_set_style_text_font(label, lv_ad_font_for(fonts, 3, AD_SCALED, 0, 16), 0);  // best bitmap font for 16ssp
```

## Example app and simulator

[`examples/showcase`](examples/showcase/showcase.c) shows everything on six touch pages, for LVGL v8.3+ and v9: the 12 strategies
side by side, axis variants and suffixes, custom strategies (JSON, a text formula and a C function), resize, a ruler in real
millimetres, text with the font scale, and resolution, rotation, pixel or DPI mode and device type.

![Pages of the example app on an 800 x 480 panel](docs/images/showcase.png)

On a computer (install SDL2 for the window; LVGL is downloaded unless you give `-DLVGL_DIR=`):

```bash
cmake -S examples/simulator -B build/simulator && cmake --build build/simulator
./build/simulator/appdimens-lvgl-showcase 480x320        # mouse = touch, R = rotate, 1 to 5 = other panels
./build/simulator/appdimens-lvgl-showcase --check shots  # checks every page on five panels and saves the screens
```

On a board, add `examples/showcase/showcase.c` to the build, enable the Montserrat fonts it lists in `lv_conf.h` and call
`showcase_create()` after `lv_init()` and the display driver. Only the open page is in memory: the whole tour of `--check` peaks
at 38 KB of LVGL heap on v9 and 23 KB on v8, on a 64-bit computer.

[`examples/basic.c`](examples/basic.c) is the smallest possible program.

## Modes

| Mode | Design unit | Use when |
|------|-------------|----------|
| `LV_APPDIMENS_MODE_PIXEL` (default) | px of a **300 px-wide** reference | one product family, panels of similar pixel density |
| `LV_APPDIMENS_MODE_DPI` | Android dp (density = `lv_display_get_dpi() / 160`) | the same firmware on panels with very different DPI |

Text scale (accessibility): `lv_appdimens_set_font_scale(1.25f)`. UI mode: `lv_appdimens_set_ui_mode(AD_UI_WATCH)`.

## API at a glance

| Call | Returns |
|------|---------|
| `lv_ad_sdp/hdp/wdp/sdpa/asdp/ftsdp/flsdp/pwsdp/logsdp/dgsdp/fsdp(v)` | px (integer) |
| `lv_ad_ssp(v)`, `lv_ad_assp(v)` | text px × font scale |
| `lv_ad_sdpPh/sdpLw/hdpLw/wdpLh(v)` | orientation inverters |
| `lv_ad_px(strategy, AD_SLOT(variant, flags), v)` | any of the 528 combinations |
| `lv_ad_px_q8(strategy, slot, v * 256)` | fractional design values |
| `lv_ad_dimen("16sdp", fallback)` | parse from config/JSON (not per frame) |
| `lv_ad_space_w(50)`, `lv_ad_space_h(10)` | literal % of the display |
| `lv_ad_style_bind[_ex]`, `lv_ad_style_bind_pad_all`, `lv_ad_style_unbind` | responsive styles |
| `lv_ad_font_pick`, `lv_ad_font_for` | nearest bitmap font |
| `lv_appdimens_add_listener(cb, user)` | re-layout hook |

The portable core (`src/appdimens.h`) is also available directly: `ad_sdp(m, 16)` etc.

## Custom strategies

Your own scaling rule, shared with every AppDimens platform (same JSON document and text formulas),
through the C99 single header `appdimens_custom.h`:

```c
#define ADC_IMPLEMENTATION
#include "appdimens_custom.h"
adc_load_json(json_text, err, sizeof err);                       /* ids + "default" */
float pad = adc_dp(adc_get("brand"), lv_appdimens_get_metrics(), 16);
adc_strategy *hud = adc_formula("base * pow(sw / 360, 0.8)", err, sizeof err);
```

Reproduces the cross-platform 540-case fixture. Details: [docs/CUSTOM.md](docs/CUSTOM.md).

## Precision and performance

- **Integer hot path:** a token is one 64-bit integer multiply over a Q16.16 table (verified: on Cortex-M0 the call
  compiles to `__aeabi_lmul` only — no soft-float). Factors are computed once per resolution change.
- **Footprint:** ~6 KB code (Cortex-M0, `-Os`), ~5.4 KB RAM with 64 bindings (`LV_APPDIMENS_MAX_BINDINGS`).
- **Parity:** core tests check 10 704 values against reference vectors in float, double, no-libm and fixed point;
  the fixed path is within ±0.5 px of the exact value.
- **Tested** against LVGL 8.3 (16- and 32-bit coords) and 9.2 with a headless display, under ASan/UBSan; cross-compiled
  for Cortex-M0/M4/M7/M33.

Docs: [Guide](docs/GUIDE.md) · [Skill](skills/appdimens-lvgl/SKILL.md) · [LLMS.txt](LLMS.txt)

<!-- appdimens-family:begin (maintained in bodenberg/appdimens tools/family_block.py) -->
## 🌍 AppDimens family

Same token names and the same math on every platform — [hub](https://github.com/bodenberg/appdimens) · [AI agent skills](https://github.com/bodenberg/appdimens-skills) · [custom strategies](https://github.com/bodenberg/appdimens/blob/main/DOCS/CUSTOM.md) (one JSON for every platform).

| Platform | Library | Scaled `16` |
|---|---|---|
| Android — Jetpack Compose, Views, Java | [appdimens-dynamic](https://github.com/bodenberg/appdimens-dynamic) | `16.sdp` · `16.sdp(context)` |
| Android — XML resources | [appdimens-sdps](https://github.com/bodenberg/appdimens-sdps) | `@dimen/_16sdp` |
| Android — XML text sizes | [appdimens-ssps](https://github.com/bodenberg/appdimens-ssps) | `@dimen/_16ssp` |
| Kotlin / Compose Multiplatform | [appdimens-kmp](https://github.com/bodenberg/appdimens-kmp) | `16.sdp` |
| iOS · macOS — SwiftUI, UIKit, AppKit, Metal | [appdimens-ios](https://github.com/bodenberg/appdimens-ios) | `16.sdp` |
| Flutter | [appdimens-flutter](https://github.com/bodenberg/appdimens-flutter) | `16.sdp` |
| React Native / Expo | [appdimens-react-native](https://github.com/bodenberg/appdimens-react-native) | `sdp(16)` |
| Web — HTML/CSS, React, Vue, Svelte, Angular | [appdimens-web](https://github.com/bodenberg/appdimens-web) | `sdp(16)` · `16sdp` |
| .NET — MAUI, WPF, WinForms, WinUI, Android | [appdimens-net-binding](https://github.com/bodenberg/appdimens-net-binding) | `16.Sdp()` · `{sdp:16}` |
| Qt 5/6 — QML, Widgets | [appdimens-qt](https://github.com/bodenberg/appdimens-qt) | `AppDimens.sdp(16)` · `16_sdp` |
| GTK 3/4 and portable C99 | [appdimens-gtk](https://github.com/bodenberg/appdimens-gtk) | `16sdp` (CSS) · `ad_sdp(&m, 16)` |
| LVGL 8/9 — MCUs, embedded Linux | **appdimens-lvgl** (this repository) | `lv_ad_sdp(16)` |
| Roku — BrightScript / SceneGraph | [appdimens-roku](https://github.com/bodenberg/appdimens-roku) | `sdp(16)` · `ad.sdp(16)` |
| Python — Tkinter, Qt, Kivy, pygame, Blender | [appdimens-py](https://github.com/bodenberg/appdimens-py) | `ad.sdp(16)` |
| PHP — Laravel, Symfony, WordPress | [appdimens-php](https://github.com/bodenberg/appdimens-php) | `$d->sdp(16)` · `16sdp` |
| Rust — egui, iced, Slint, Bevy, embedded | [appdimens-rust](https://github.com/bodenberg/appdimens-rust) | `d.sdp(16.0)` |
| HarmonyOS — ArkTS, ArkUI | [appdimens-harmonyos](https://github.com/bodenberg/appdimens-harmonyos) | `sdp(16)` |
| Go — Fyne, Gio, Ebitengine | [appdimens-go](https://github.com/bodenberg/appdimens-go) | `d.Sdp(16)` |
| Games — Unity, Unreal, Godot, C/C++, .NET, Android | [appdimens-games](https://github.com/bodenberg/appdimens-games) | `64f.ASdp()` · `AppDimens.asdp(64)` · `appdimens::asdp(64)` |

<!-- appdimens-family:end -->

## 🇧🇷 Resumo em português

**AppDimens para LVGL** (v8.3 e v9): use `lv_ad_sdp(16)` em vez de `16` e a interface mantém a proporção em qualquer
display (relógio redondo, TFT 320×240, painel 800×480, HMI 1024×600…), atualizando sozinha quando a resolução ou a
rotação mudam. Caminho quente só com inteiros (funciona em MCU sem FPU), sem alocação dinâmica, ~6 KB. Pacotes para
ESP-IDF, PlatformIO, Arduino, Zephyr e CMake. O aplicativo de exemplo completo, com simulador para
computador, está em [`examples/showcase`](examples/showcase/showcase.c).

## Author

**Jean Bodenberg** — [@bodenberg](https://github.com/bodenberg) · Apache 2.0
