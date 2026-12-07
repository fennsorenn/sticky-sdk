# sticky_api.h

Only the parts documented so far; the full v1 surface is in the header itself.

## Text rotation flags

- `STICKY_TEXT_ROT90`, `STICKY_TEXT_ROT180`, `STICKY_TEXT_ROT270`; mask
  `STICKY_TEXT_ROT_MASK`, shift `STICKY_TEXT_ROT_SHIFT` (2), so
  `(flags & MASK) >> SHIFT` is the number of clockwise quarter turns.
- Text is rotated clockwise around `(x, y)`, which stays the text's top-left corner.
  ROT90 means the text's "up" points right, i.e. it reads from the screen's left edge.
- `text_width` ignores rotation.
- Added without an API version bump: older hosts ignore the bits and draw upright.
  Apps that depend on rotation cannot detect this from `api->version`.
- Host implementation: `../os` `src/seed/AppRegistry.cpp` (`apiDrawText`).
- Apps normally use it through `sticky_ui` frames ([sticky_ui.md](sticky_ui.md))
  rather than directly.

## File API (appended in v1)

Status: implemented, untested on device (branch `feature/files-api`). Design:
[../plans/notes-md.md](../plans/notes-md.md).

- Function pointers `file_list`, `file_size`, `file_read`, `file_write`, `file_remove`,
  `file_mkdir`, `file_rename`, appended after `text_result`. No version bump: apps detect
  support with `api->size >= offsetof(sticky_api_t, file_rename) + sizeof(api->file_rename)`.
- Paths are absolute UTF-8 on the SD card (e.g. `/Notes/List.md`). Hidden items (`.` names)
  and the OS's own stores are refused.
- Errors are negative: `STICKY_FILE_ENOENT` (-1), `STICKY_FILE_EEXIST` (-2, also folder not
  empty), `STICKY_FILE_EACCES` (-3, hidden/protected), `STICKY_FILE_EIO` (-4, also no storage).
- `file_list(dir, index, name, cap, &info)`: index-th visible entry in storage order (not
  sorted), returns 1, or 0 past the end; `info` is the size or `STICKY_FILE_DIR` for a folder.
- `file_read` reads at an offset; `file_write` replaces the whole file atomically (temp file
  then replace); `file_mkdir` creates missing parents and returns 0 if it exists;
  `file_remove` takes a file or an empty folder.
- Event `STICKY_EV_FILES` (7): the phone changed files; re-read what is shown.
- Host implementation: `../os` `src/seed/AppRegistry.cpp` (`apiFile*`), rules shared with the
  BLE file explorer in `../os` `src/seed/SeedFiles.cpp`.

## Live screens, buzzer, climate, time, alarms (appended in v1)

Status: header implemented (branch `feature/clock-api`), host WIP (`../os`
`feature/clock-host`). Decisions D9-D11 in
[../plans/app-platform-v1.md](../plans/app-platform-v1.md). Full semantics are in the
header comments.

- Appended after `file_rename`; detect with `api->size`. None may be called in `on_draw`.
- `utc_offset(t)`: local = UTC + offset (OS timezone/DST). Calendar fields via
  `sui_date` in [sticky_ui.md](sticky_ui.md).
- `set_tick(ms)`: one `STICKY_EV_TICK` (8); replaces the pending one, 0 cancels; only the
  front app, dropped when it leaves the front.
- `set_live(1)`: sleeping keeps the app's frame instead of the sleep screen, short idle
  timeout; the OS wakes for a pending tick or the Action button and reopens the app.
  Apps are reloaded at every wake, so keep state in kv (`on_save` runs before sleep).
- `keep_awake(1)`: no sleep while the app is in front (running stopwatch, ringing alarm).
  `set_live` and `keep_awake` reset when the app leaves the front.
- `beep(freq, ms)`: non-blocking, -1 without buzzer. `climate(&c, &h)`: 1/100 degC and
  1/100 %RH, -1 without sensor.
- `set_alarm(id, t)`: id < `STICKY_ALARMS` (8), 0 cancels; fires once with
  `STICKY_EV_ALARM` (9, code = id), wakes the device and brings the app to the front;
  survives sleep and reboots.

## Sleep frame flag `asleep` (appended in v1)

Status: implemented.

- `uint32_t (*asleep)(void)`, appended after `set_alarm`; detect with `api->size`.
- Returns 1 while the app's frame is what a sleeping device shows: a live app's sleep
  frame and its redraws during glance wakes. 0 otherwise.
- Apps should then draw a calm version without controls (e.g. no tab bar).
- The OS draws a lock mark in the bottom 50 px, so apps keep that area free.
- Host implementation: `../os` `src/seed/AppRegistry.cpp` (`apiAsleep`, returns the lock
  overlay flag).

## Motion and random (appended in v1)

Status: implemented (branch `feature/motion-api`); builds and loads on the device, shake
untested on hardware.

- Appended after `asleep`; detect with `api->size`.
- `uint32_t (*random)(void)`: hardware RNG.
- `int32_t (*set_motion)(uint32_t on)`: while the app is in front, the OS keeps the IMU
  on and sends `STICKY_EV_SHAKE` (10). Leaving the front turns it off, so apps call it
  again in `on_resume`. Returns -1 without a sensor.
- `int32_t (*accel)(int32_t* x_mg, int32_t* y_mg, int32_t* z_mg)`: milli-g on screen axes
  (x right, y down, z out of the screen). Only works while motion is on.
- Host implementation: `../os` `src/seed/AppRegistry.cpp` (`apiRandom`, `apiSetMotion`,
  `apiAccel`); shake detection in `../os` [motion.md](../../../os/dev-notes/modules/motion.md).

## App icon (API v2)

Status: implemented (branch `feature/app-icons`).

- `sticky_app_t` gained `const uint8_t* icon`; `STICKY_API_VERSION` is now 2. This is the
  only v2 change: the host table `sticky_api_t` is unchanged and the `api->size` checks
  still apply.
- Compatibility: a v2 host loads v1 apps (no icon); a v1 host rejects v2 apps.
- Format: `STICKY_ICON_SIZE` (32) square, `STICKY_ICON_BYTES` (128). Rows top to bottom,
  4 bytes per row, MSB = leftmost pixel, 1 = ink. `NULL` means the default icon.
- Apps keep the bitmap in `src/icon.h` (generated, see `tools/svg2icon.py` in
  [build.md](build.md)) and set `.icon = kIcon`.
- Host side: `../os` `src/seed/AppRegistry` converts it once at load into the renderer's
  layout; the Lyra theme draws it on Home, other themes show a placeholder.
