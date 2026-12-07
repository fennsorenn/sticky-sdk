# sticky_ui

`include/sticky_ui.h`, `src/sticky_ui.c`. Linked into an app when its Makefile sets
`SDK_UI := 1` (see [build.md](build.md)).

## Contents

- Immediate-mode helpers: `sui_button`, `sui_text`, seven-segment `sui_number` (for
  digits larger than the host fonts), string helpers (incl. zero-padded `sui_cat_pad`).
- `sui_date(local_seconds, &d)`: calendar fields (year, month, day, hour, minute,
  second, wday 0 = Monday) from unix time plus `api->utc_offset`.
- Frames (see below).

## Frames

`sui_frame(x, y, w, h, rot)` selects a screen rectangle and a rotation
(`SUI_ROT_0/90/180/270`). After that, everything works in the frame's own upright
coordinate system:

- drawing: `sui_fill`, `sui_rect`, text, widgets;
- size: `sui_width()` / `sui_height()` (swapped vs. the screen rect for 90/270);
- hit tests: `sui_tap_in`, `sui_long_in`, `sui_swipe_in` (returns the swipe direction
  in frame coordinates, so "up" means up as seen by whoever the frame faces);
- conversion: `sui_to_screen` / `sui_to_local`.

Rotated text inside a frame uses the host's `STICKY_TEXT_ROT*` flags
([sticky_api.md](sticky_api.md)); on a host without rotation support the text comes out
upright.

## Extending

New widgets should draw and hit-test only through the frame-aware primitives so they
work in every rotation. Frame transform tests live in `test/test_sticky_ui.c`
(`make test`).
