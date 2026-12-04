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
