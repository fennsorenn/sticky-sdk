/* Host-side tests for sticky_ui frames (cc test/test_sticky_ui.c src/sticky_ui.c -Iinclude). */
#include <stdio.h>
#include <string.h>

#include "sticky_ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int32_t last_rect[4];
static uint32_t last_text_flags;
static int32_t last_text_xy[2];
static int32_t sw(void) { return 800; }
static int32_t sh(void) { return 480; }
static void fill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t b) {
  (void)b;
  last_rect[0] = x, last_rect[1] = y, last_rect[2] = w, last_rect[3] = h;
}
static void text(int32_t f, int32_t x, int32_t y, const char* s, uint32_t fl) {
  (void)f, (void)s;
  last_text_xy[0] = x, last_text_xy[1] = y, last_text_flags = fl;
}

int main(void) {
  sticky_api_t api;
  memset(&api, 0, sizeof api);
  api.screen_width = sw, api.screen_height = sh, api.fill_rect = fill, api.draw_text = text;
  sui_begin(&api, NULL);

  /* round trip for every rotation, frame (100,50) 300x200 */
  for (int r = 0; r < 4; r++) {
    sui_frame(100, 50, 300, 200, r);
    CHECK(sui_width() == (r & 1 ? 200 : 300) && sui_height() == (r & 1 ? 300 : 200));
    for (int32_t u = 0; u < sui_width(); u += 7)
      for (int32_t v = 0; v < sui_height(); v += 5) {
        int32_t sx, sy, u2, v2;
        sui_to_screen(u, v, &sx, &sy);
        CHECK(sx >= 100 && sx < 400 && sy >= 50 && sy < 250);
        CHECK(sui_to_local(sx, sy, &u2, &v2) && u2 == u && v2 == v);
      }
    /* full-frame fill covers exactly the frame */
    sui_fill(0, 0, sui_width(), sui_height(), 1);
    CHECK(last_rect[0] == 100 && last_rect[1] == 50 && last_rect[2] == 300 && last_rect[3] == 200);
    sui_text(0, 0, 0, "x", STICKY_TEXT_BOLD);
    CHECK(last_text_flags == (STICKY_TEXT_BOLD | ((uint32_t)r << STICKY_TEXT_ROT_SHIFT)));
  }
  /* ROT_90 faces the left edge: local top-left is the frame's top-right corner */
  sui_frame(0, 0, 200, 480, SUI_ROT_90);
  sui_text(0, 0, 0, "x", 0);
  CHECK(last_text_xy[0] == 199 && last_text_xy[1] == 0);
  /* local "up" swipe for a reader at the left edge is a screen swipe right */
  sticky_event_t ev = {STICKY_EV_SWIPE, 50, 100, STICKY_SWIPE_RIGHT, 1};
  sui_begin(&api, &ev);
  sui_frame(0, 0, 200, 480, SUI_ROT_90);
  CHECK(sui_swipe_in(0, 0, sui_width(), sui_height()) == STICKY_SWIPE_UP);
  sui_frame(0, 0, 800, 240, SUI_ROT_180);
  CHECK(sui_swipe_in(0, 0, sui_width(), sui_height()) == STICKY_SWIPE_LEFT);
  sui_frame(600, 0, 200, 480, SUI_ROT_270);
  CHECK(sui_swipe_in(0, 0, sui_width(), sui_height()) == 0); /* starts outside */
  ev.type = STICKY_EV_TAP, ev.x = 10, ev.y = 470;
  sui_frame(0, 0, 200, 480, SUI_ROT_90); /* screen bottom-left = local bottom-right */
  CHECK(sui_tap_in(sui_width() - 20, sui_height() - 20, 20, 20));

  /* bitmap: runs become rects; 0b0110 -> one 2-pixel run at x+1 */
  sui_begin(&api, NULL);
  static const uint32_t bm[1] = {0x6};
  last_rect[0] = -1;
  sui_bitmap(10, 20, bm, 4, 1, 3, 1);
  CHECK(last_rect[0] == 13 && last_rect[1] == 20 && last_rect[2] == 6 && last_rect[3] == 3);

  /* dates: 2000-02-29 12:34:56 was a Tuesday; 2026-12-07 00:00 a Monday */
  sui_date_t d;
  sui_date(951827696, &d);
  CHECK(d.year == 2000 && d.month == 2 && d.day == 29 && d.hour == 12 && d.minute == 34 && d.second == 56);
  CHECK(d.wday == 1);
  sui_date(1796601600, &d);
  CHECK(d.year == 2026 && d.month == 12 && d.day == 7 && d.hour == 0 && d.wday == 0);
  sui_date(0, &d);
  CHECK(d.year == 1970 && d.month == 1 && d.day == 1 && d.wday == 3);
  char pad[16] = "";
  sui_cat_pad(pad, sizeof pad, 7, 2);
  sui_cat(pad, sizeof pad, ":");
  sui_cat_pad(pad, sizeof pad, 123, 2);
  CHECK(pad[0] == '0' && pad[1] == '7' && pad[2] == ':' && pad[3] == '1' && pad[5] == '3' && pad[6] == 0);

  if (failures) return printf("%d failed\n", failures), 1;
  printf("sticky_ui: all tests passed\n");
  return 0;
}
