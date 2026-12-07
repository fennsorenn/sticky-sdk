/*
 * sticky_ui.h - small helpers for seed apps, built into the app (no libc).
 *
 * Immediate-mode UI: the same function describes the screen for drawing and for
 * handling input. Call sui_begin() with ev == NULL inside on_draw (draw pass)
 * or with the event inside on_event (input pass). Widgets draw in the draw pass
 * and report "hit" in the input pass:
 *
 *   static void screen(void) {
 *     if (sui_button(20, 20, 200, 60, "New game", 0)) start_new_game();
 *   }
 *   on_draw:  sui_begin(api, NULL); screen();
 *   on_event: sui_begin(api, ev);   screen();
 *
 * Frames: sui_frame() selects a screen rect and a rotation; all widgets,
 * drawing and hit tests that follow use that frame's own upright coordinates
 * (0..sui_width() x 0..sui_height()). Use it to draw a player's area facing
 * them. sui_begin() resets to the whole screen, unrotated.
 *
 * Enable with `SDK_UI := 1` before including app.mk.
 */
#ifndef STICKY_UI_H
#define STICKY_UI_H

#include <stdint.h>

#include "sticky_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Widget flags */
#define SUI_SELECTED 0x1u /* drawn inverted (black, white text) */
#define SUI_BOLD 0x2u

void sui_begin(const sticky_api_t* api, const sticky_event_t* ev);
/* 1 in the draw pass, 0 in the input pass. */
int sui_drawing(void);
const sticky_api_t* sui_api(void);

/* Frame rotations, clockwise quarter turns. SUI_ROT_90 faces a reader at the
 * screen's left edge, SUI_ROT_180 the top edge, SUI_ROT_270 the right edge. */
enum { SUI_ROT_0 = 0, SUI_ROT_90 = 1, SUI_ROT_180 = 2, SUI_ROT_270 = 3 };

/* Select a frame: screen rect x/y/w/h, content rotated by rot. */
void sui_frame(int32_t x, int32_t y, int32_t w, int32_t h, int rot);
/* Size of the current frame in its own coordinates. */
int32_t sui_width(void);
int32_t sui_height(void);
/* Frame <-> screen coordinates. sui_to_local returns 1 if inside the frame. */
void sui_to_screen(int32_t u, int32_t v, int32_t* sx, int32_t* sy);
int sui_to_local(int32_t sx, int32_t sy, int32_t* u, int32_t* v);

/* Shapes in frame coordinates (draw pass only). */
void sui_fill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t black);
void sui_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t lw, int32_t black);

/* 1-bit bitmap (draw pass only): h rows of w <= 32 bits, the most significant
 * of the w bits is the leftmost pixel; set bits are drawn, scaled by scale. */
void sui_bitmap(int32_t x, int32_t y, const uint32_t* rows, int w, int h, int scale, int32_t black);

/* Input pass: 1 if the event is a tap (or, for sui_long, a long press) inside the rect. */
int sui_tap_in(int32_t x, int32_t y, int32_t w, int32_t h);
int sui_long_in(int32_t x, int32_t y, int32_t w, int32_t h);
/* Input pass: for a swipe starting inside the rect, its direction in frame
 * coordinates (STICKY_SWIPE_*), else 0. */
int sui_swipe_in(int32_t x, int32_t y, int32_t w, int32_t h);
/* Input pass: direction of a swipe event in frame coordinates, wherever it
 * started (STICKY_SWIPE_*), else 0. */
int sui_swipe_dir(void);
/* Input pass: for a circle gesture starting inside the rect, +1 clockwise,
 * -1 counter-clockwise, else 0 (the same for every frame rotation). */
int sui_rotate_in(int32_t x, int32_t y, int32_t w, int32_t h);

/* Framed button with centred text; returns 1 when tapped (input pass). */
int sui_button(int32_t x, int32_t y, int32_t w, int32_t h, const char* label, uint32_t flags);

/* Text helpers (draw pass only; no effect in the input pass). */
void sui_text(int32_t font, int32_t x, int32_t y, const char* s, uint32_t flags);
void sui_text_centered(int32_t font, int32_t cx, int32_t y, const char* s, uint32_t flags);

/* Seven-segment number, any height (digits are height/2 wide). Draws a minus
 * sign for negative values. Returns the width it takes; draws only in the draw pass. */
int32_t sui_number(int32_t x, int32_t y, int32_t height, int32_t value, int32_t black);
int32_t sui_number_width(int32_t height, int32_t value);

/* Strings without libc. sui_cat/sui_cat_int append to a NUL-terminated buffer
 * of capacity cap and never overflow it. */
int sui_strlen(const char* s);
void sui_cat(char* dst, int cap, const char* s);
void sui_cat_int(char* dst, int cap, int32_t v);
/* Appends v with at least `digits` digits, zero-padded ("07"). */
void sui_cat_pad(char* dst, int cap, int32_t v, int digits);

/* Calendar fields of a local time in seconds since 1970 (unix time plus
 * api->utc_offset). wday: 0 = Monday .. 6 = Sunday. */
typedef struct sui_date {
  int32_t year, month, day; /* month 1..12, day 1..31 */
  int32_t hour, minute, second, wday;
} sui_date_t;
void sui_date(int64_t local_seconds, sui_date_t* out);

#ifdef __cplusplus
}
#endif

#endif /* STICKY_UI_H */
