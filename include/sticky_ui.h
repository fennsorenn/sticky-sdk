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

/* Input pass: 1 if the event is a tap (or, for sui_long, a long press) inside the rect. */
int sui_tap_in(int32_t x, int32_t y, int32_t w, int32_t h);
int sui_long_in(int32_t x, int32_t y, int32_t w, int32_t h);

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

#ifdef __cplusplus
}
#endif

#endif /* STICKY_UI_H */
