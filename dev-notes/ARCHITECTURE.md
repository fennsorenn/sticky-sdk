# Architecture (sdk)

Shared SDK for seed native apps: the host<->app interface, app build rules and an
optional UI helper library. Used by `../os` (host side) and `../app-*` (app side).
Decisions behind the interface: `plans/app-platform-v1.md` (D1-D8).

## Modules

| Module | Status | Notes |
|--------|--------|-------|
| `sticky_api.h` (host interface) | implemented (v1, branch `feature/api-v1`) | Function table `sticky_api_t`; app exports only `sticky_app_entry(api)`. v1: drawing, events, lifecycle, key/value storage. Fields are append-only. |
| Rotated text (`STICKY_TEXT_ROT*`) | implemented | `draw_text` flags, added in v1 without a version bump. See [modules/sticky_api.md](modules/sticky_api.md). Host side: `../os` `AppRegistry.cpp`. |
| File API (`file_*`, `STICKY_EV_FILES`) | implemented, untested on device | Branch `feature/files-api`. SD file access appended after `text_result`; apps check `api->size`. Host side: `../os` `AppRegistry.cpp` (`feature/app-files`). Design: [plans/notes-md.md](plans/notes-md.md). See [modules/sticky_api.md](modules/sticky_api.md). |
| Live screens, buzzer, climate, time, alarms | implemented (host untested on hardware) | Branch `feature/clock-api`. `utc_offset`, `set_tick`, `set_live`, `keep_awake`, `beep`, `climate`, `set_alarm`; `STICKY_EV_TICK`/`STICKY_EV_ALARM`. Appended to v1 (check `api->size`). Host side implemented in `../os` `feature/clock-host`, untested on hardware. See [modules/sticky_api.md](modules/sticky_api.md), [plans/app-platform-v1.md](plans/app-platform-v1.md) (2026-12-07). |
| Sleep frame flag (`asleep`) | implemented | Appended after `set_alarm` (check `api->size`). Returns 1 while the app's frame is what a sleeping device shows; apps draw a calm version without controls. Host side: `../os` `AppRegistry.cpp`. See [modules/sticky_api.md](modules/sticky_api.md). |
| Motion and random (`random`, `set_motion`, `accel`, `STICKY_EV_SHAKE`) | implemented (shake untested on hardware) | Branch `feature/motion-api`. Appended after `asleep` (check `api->size`). Host side: `../os` `feature/motion-host`. See [modules/sticky_api.md](modules/sticky_api.md). |
| App icon (`sticky_app_t.icon`, API v2) | implemented | Branch `feature/app-icons`. 32x32 1-bit Home icon; `STICKY_API_VERSION` is 2 (`sticky_api_t` unchanged). A v2 host loads v1 apps; a v1 host rejects v2 apps. Tool `tools/svg2icon.py`. See [modules/sticky_api.md](modules/sticky_api.md), [modules/build.md](modules/build.md). Host side: `../os` `AppRegistry`, Lyra theme. |
| `sticky_ui` helpers | implemented | Opt-in (`SDK_UI := 1`). Immediate-mode widgets plus rotated "frames". Date helpers `sui_date`, `sui_cat_pad` (branch `feature/clock-api`). See [modules/sticky_ui.md](modules/sticky_ui.md). |
| Build rules (`mk/app.mk`, `mk/app.ld`, `tools/pack_app.py`) | implemented | Freestanding build, build-time language, `check-symbols`. See [modules/build.md](modules/build.md). |
| Host tests (`make test`) | implemented | `test/test_sticky_ui.c`: frame transforms. |

## Apps using this SDK

- `../app-clock` (implemented, untested on hardware): clock with timer, stopwatch, alarm; apps slot 3.
- `../app-thermo` (implemented, untested on hardware): temperature, humidity, time; apps slot 4.
- `../app-dice` (implemented, shake untested on hardware): dice roller ("Würfel"/"Dice"); apps slot 0.
