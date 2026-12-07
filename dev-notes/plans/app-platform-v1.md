# Proposal: app platform v1 (host API, app manager, install)

> Status: **decided 2026-12-04** (written overnight after the elf_loader spike passed).
> Implemented: sticky_api v1 (D1-D8) and the host in os `feature/app-host`.

## Decisions taken (2026-12-04)

| # | Decision |
|---|---|
| D1 | c) host primitives as the normal path, framebuffer access for special cases; batched `request_redraw` |
| D2 | a) event callbacks (tap, long-press, swipe, buttons); Action long-press reserved = Home |
| D3 | a) apps stay resident + `on_save`. Revisit how many apps can stay loaded if more apps are added |
| D4 | c) key/value **and** files. Notes need files (see `notes-sync-v1.md`) |
| D5 | a) `apps` flash partition now, web upload later, SD later |
| D6 | adopt the 32 MB layout |
| D7 | C for v1 |
| D8 | `LANG=de\|en` at build time |

The option tables below are kept as the record of what was considered.

## Where we are

- sticky_api v0 (`include/sticky_api.h`): `log`, `millis`; app exports only
  `sticky_app_entry(api)` and returns `sticky_app_t` (`name`, `on_start`, `on_stop`).
- Proven on hardware (os branch `feature/flash32-apps-partition`): an app built here,
  written to flash with esptool independently of the OS, is loaded at boot into PSRAM
  (4.6 ms, 384 B), called both ways, unloaded with 0 B leaked.

## Goal of v1

Enough API for the two real apps: **MTG life counter** (touch-select a player, +/- via
touch and the UP/DOWN buttons, 2-5 players, simple commander damage/poison) and
**Notes** (to-do/shopping list from the phone, tick items off). Plus a home screen that
switches between Reader, MTG and Notes without reboot.

## How it fits into the OS

CrossPoint runs an activity stack: each activity's `loop()` handles input, a shared
render task calls `render()`. The plan adds two activities in `../os`:

- **HomeActivity (seed)**: tiles for Reader + every installed app.
- **AppHostActivity**: owns one loaded app. `loop()` turns CrossPoint input into app
  events, `render()` calls the app's draw callback with a drawing context.

## Decisions

### D1. Drawing API

| Option | What the app gets | + | - |
|---|---|---|---|
| a) Host primitives | `fill_rect`, `draw_text(font,size)`, `draw_line`, `draw_bitmap`, `text_width` | Apps tiny, consistent look, host fonts (incl. umlauts) | API grows with every new need |
| b) Raw framebuffer | pointer + stride + `refresh(region, mode)` | Maximum freedom, API stays small | Every app needs its own text rendering/fonts (big) |
| c) Both | a) plus framebuffer access for special cases | Flexible | Two ways to do one thing |

**Recommendation: c), with a) as the normal path.** Text is the hard part on e-ink;
apps should use the host's fonts. MTG needs large digits: the host offers a few sizes.

Refresh control is part of D1 either way: `request_redraw(partial|full)`. The host
batches requests (e-ink partial refresh is ~0.3-0.5 s) so mashing a button changes
the number several times but redraws once.

### D2. Input model

| Option | |
|---|---|
| a) Event callback `on_event(const sticky_event_t*)` | touch down/up/tap/long-press/swipe with x,y; button UP/DOWN press/repeat/release |
| b) Polling `api->input_state()` from a tick callback | simpler host, apps reimplement gestures |

**Recommendation: a).** The host already detects taps/long-press/swipes; apps should
not duplicate it. The **Action button long-press is reserved by the host** = back to
Home, never passed to apps, so every app can always be left the same way.

### D3. Lifecycle and switching

| Option | |
|---|---|
| a) Keep apps resident | switching = pause/resume, instant; RAM: apps are tiny, PSRAM has ~7 MB free |
| b) Unload on leave | app must save/restore all state every time |

**Recommendation: a) resident, plus `on_save` before deep sleep/power-off** so state
(life totals, list) survives sleep. Callbacks: `on_start`, `on_resume`, `on_pause`,
`on_event`, `on_draw`, `on_save`, `on_stop`.

### D4. App storage

| Option | |
|---|---|
| a) Key/value via host (NVS namespace per app) | small state (life totals, settings); works without SD |
| b) Files on SD under `/apps/<id>/` | bigger data (lists, logs); needs SD |
| c) Both | |

**Recommendation: c), start with a).** MTG needs only a few bytes; Notes fits KV too
until lists get large.

### D5. Where installed apps live

| Option | How to install | |
|---|---|---|
| a) `apps` flash partition (top 16 MB, proven tonight) | esptool now; later upload via the CrossPoint web UI | works without SD; needs a small slot table for several apps |
| b) SD card `/apps/*.elf` | copy files onto the card | easiest for users; depends on the Sticky SD fix |
| c) Both: SD for installing, flash as the installed copy | copy to SD or upload via web, OS installs to flash | robust, a bit more code |

**Recommendation: a) now (it works today and needs no SD), add the web upload, keep b)
as a later convenience.** Requires accepting the 32 MB flash layout (D6).

### D6. 32 MB flash layout

The Sticky has 32 MB; upstream CrossPoint uses 16 MB. The experiment keeps the first
16 MB identical to upstream and adds `apps` at 0x1000000. Risk: low (Seeed's factory
firmware itself runs from above 16 MB); upstream merges touching `partitions.csv` need
the same change mirrored into `partitions_sticky32.csv`.
**Recommendation: adopt.**

### D7. C or C++ for apps

C is what v0 proves. C++ needs host-provided `operator new/delete`,
`__cxa_pure_virtual`, no exceptions/RTTI (see elf_loader limits).
**Recommendation: C for v1** (MTG and Notes are small state machines); revisit later.

### D8. Languages (German/English at build time)

Each app compiles both string tables; `make LANG=de|en` selects one via `-DAPP_LANG_DE`.
The host passes its own language so mismatches can be logged. **Recommendation as
described.**

## Proposed order once decided

1. sticky_api v1 header + host implementation (AppHostActivity, D1-D4).
2. HomeActivity with Reader + installed apps; Action long-press = Home.
3. Slot table for several apps in the `apps` partition (D5) + install tool.
4. app-mtg, then app-notes (Google Tasks sync dropped 2026-12-06; the phone companion syncs over BLE).

## Addendum 2026-12-07: live screens and alarms (clock API)

For the planned `../app-clock` (slot 3) and `../app-thermo` (slot 4). Status: header
committed on `feature/clock-api`; host WIP in `../os` `feature/clock-host`.

| # | Decision |
|---|---|
| D9 | Append to v1 (`utc_offset`, `set_tick`, `set_live`, `keep_awake`, `beep`, `climate`, `set_alarm`, `STICKY_EV_TICK` = 8, `STICKY_EV_ALARM` = 9, `STICKY_ALARMS` = 8); no v2 |
| D10 | "Hybrid" live mode: awake while a stopwatch/timer runs or the screen was recently touched, otherwise deep sleep between ticks with a timer wake back into the app (app keeps its frame on the panel) |
| D11 | Alarms are OS-level and wake the device from sleep |
