#include "sticky_ui.h"

static const sticky_api_t* g_api;
static const sticky_event_t* g_ev;

void sui_begin(const sticky_api_t* api, const sticky_event_t* ev) {
  g_api = api;
  g_ev = ev;
}

int sui_drawing(void) { return g_ev == 0; }
const sticky_api_t* sui_api(void) { return g_api; }

static int inside(int32_t x, int32_t y, int32_t w, int32_t h) {
  return g_ev->x >= x && g_ev->x < x + w && g_ev->y >= y && g_ev->y < y + h;
}

int sui_tap_in(int32_t x, int32_t y, int32_t w, int32_t h) {
  return g_ev && g_ev->type == STICKY_EV_TAP && inside(x, y, w, h);
}

int sui_long_in(int32_t x, int32_t y, int32_t w, int32_t h) {
  return g_ev && g_ev->type == STICKY_EV_LONG_PRESS && inside(x, y, w, h);
}

void sui_text(int32_t font, int32_t x, int32_t y, const char* s, uint32_t flags) {
  if (!g_ev) g_api->draw_text(font, x, y, s, flags);
}

void sui_text_centered(int32_t font, int32_t cx, int32_t y, const char* s, uint32_t flags) {
  if (!g_ev) g_api->draw_text(font, cx - g_api->text_width(font, s, flags) / 2, y, s, flags);
}

int sui_button(int32_t x, int32_t y, int32_t w, int32_t h, const char* label, uint32_t flags) {
  if (g_ev) return sui_tap_in(x, y, w, h);
  const int sel = (flags & SUI_SELECTED) != 0;
  if (sel) g_api->fill_rect(x, y, w, h, 1);
  else g_api->draw_rect(x, y, w, h, 3, 1);
  const uint32_t tf = (sel ? STICKY_TEXT_WHITE : 0u) | ((flags & SUI_BOLD) ? STICKY_TEXT_BOLD : 0u);
  int32_t font = STICKY_FONT_LARGE;
  if (g_api->text_width(font, label, tf) > w - 12) font = STICKY_FONT_NORMAL;
  const int32_t lh = g_api->line_height(font);
  g_api->draw_text(font, x + (w - g_api->text_width(font, label, tf)) / 2, y + (h - lh) / 2, label, tf);
  return 0;
}

/* ---- seven-segment numbers ---- */

/* Segment bits: a top, b top-right, c bottom-right, d bottom, e bottom-left, f top-left, g middle */
static const uint8_t kSegs[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

static void digit(int32_t x, int32_t y, int32_t h, int d, int32_t black) {
  const int32_t w = h / 2, t = h / 9 > 2 ? h / 9 : 2, half = h / 2;
  const uint8_t s = kSegs[d];
  if (s & 0x01) g_api->fill_rect(x, y, w, t, black);
  if (s & 0x02) g_api->fill_rect(x + w - t, y, t, half, black);
  if (s & 0x04) g_api->fill_rect(x + w - t, y + half, t, h - half, black);
  if (s & 0x08) g_api->fill_rect(x, y + h - t, w, t, black);
  if (s & 0x10) g_api->fill_rect(x, y + half, t, h - half, black);
  if (s & 0x20) g_api->fill_rect(x, y, t, half, black);
  if (s & 0x40) g_api->fill_rect(x, y + half - t / 2, w, t, black);
}

static int ndigits(int32_t v) {
  int n = 1;
  uint32_t u = v < 0 ? (uint32_t)(-v) : (uint32_t)v;
  while (u >= 10) u /= 10, n++;
  return n;
}

int32_t sui_number_width(int32_t height, int32_t value) {
  const int32_t cell = height / 2 + height / 6; /* digit + gap */
  return ndigits(value) * cell - height / 6 + (value < 0 ? cell : 0);
}

int32_t sui_number(int32_t x, int32_t y, int32_t height, int32_t value, int32_t black) {
  const int32_t width = sui_number_width(height, value);
  if (g_ev) return width;
  const int32_t cell = height / 2 + height / 6;
  const int32_t t = height / 9 > 2 ? height / 9 : 2;
  int32_t cx = x;
  if (value < 0) {
    g_api->fill_rect(cx, y + height / 2 - t / 2, height / 2, t, black);
    cx += cell;
  }
  const int n = ndigits(value);
  uint32_t u = value < 0 ? (uint32_t)(-value) : (uint32_t)value;
  for (int i = n - 1; i >= 0; i--) {
    digit(cx + i * cell, y, height, (int)(u % 10), black);
    u /= 10;
  }
  return width;
}

/* ---- strings ---- */

int sui_strlen(const char* s) {
  int n = 0;
  while (s && s[n]) n++;
  return n;
}

void sui_cat(char* dst, int cap, const char* s) {
  int n = sui_strlen(dst);
  while (s && *s && n < cap - 1) dst[n++] = *s++;
  dst[n] = '\0';
}

void sui_cat_int(char* dst, int cap, int32_t v) {
  char tmp[12];
  int n = 0, i = 0;
  uint32_t u = v < 0 ? (uint32_t)(-v) : (uint32_t)v;
  do tmp[n++] = (char)('0' + u % 10), u /= 10;
  while (u);
  char out[13];
  if (v < 0) out[i++] = '-';
  while (n) out[i++] = tmp[--n];
  out[i] = '\0';
  sui_cat(dst, cap, out);
}
