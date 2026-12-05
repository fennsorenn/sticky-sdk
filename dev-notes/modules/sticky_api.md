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
