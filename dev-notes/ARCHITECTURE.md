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
| `sticky_ui` helpers | implemented | Opt-in (`SDK_UI := 1`). Immediate-mode widgets plus rotated "frames". See [modules/sticky_ui.md](modules/sticky_ui.md). |
| Build rules (`mk/app.mk`, `mk/app.ld`, `tools/pack_app.py`) | implemented | Freestanding build, build-time language, `check-symbols`. See [modules/build.md](modules/build.md). |
| Host tests (`make test`) | implemented | `test/test_sticky_ui.c`: frame transforms. |
