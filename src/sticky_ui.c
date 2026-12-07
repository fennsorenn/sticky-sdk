#include "sticky_ui.h"

static const sticky_api_t* g_api;
static const sticky_event_t* g_ev;

/* Current frame: screen rect and quarter turns clockwise. */
static int32_t g_fx, g_fy, g_fw, g_fh;
static int g_rot;

void sui_begin(const sticky_api_t* api, const sticky_event_t* ev) {
  g_api = api;
  g_ev = ev;
  sui_frame(0, 0, api->screen_width(), api->screen_height(), SUI_ROT_0);
}

int sui_drawing(void) { return g_ev == 0; }
const sticky_api_t* sui_api(void) { return g_api; }

/* ---- frames ---- */

void sui_frame(int32_t x, int32_t y, int32_t w, int32_t h, int rot) {
  g_fx = x, g_fy = y, g_fw = w, g_fh = h, g_rot = rot & 3;
}

int32_t sui_width(void) { return (g_rot & 1) ? g_fh : g_fw; }
int32_t sui_height(void) { return (g_rot & 1) ? g_fw : g_fh; }

void sui_to_screen(int32_t u, int32_t v, int32_t* sx, int32_t* sy) {
  switch (g_rot) {
    case SUI_ROT_90:
      *sx = g_fx + g_fw - 1 - v, *sy = g_fy + u;
      break;
    case SUI_ROT_180:
      *sx = g_fx + g_fw - 1 - u, *sy = g_fy + g_fh - 1 - v;
      break;
    case SUI_ROT_270:
      *sx = g_fx + v, *sy = g_fy + g_fh - 1 - u;
      break;
    default:
      *sx = g_fx + u, *sy = g_fy + v;
  }
}

int sui_to_local(int32_t sx, int32_t sy, int32_t* u, int32_t* v) {
  switch (g_rot) {
    case SUI_ROT_90:
      *u = sy - g_fy, *v = g_fx + g_fw - 1 - sx;
      break;
    case SUI_ROT_180:
      *u = g_fx + g_fw - 1 - sx, *v = g_fy + g_fh - 1 - sy;
      break;
    case SUI_ROT_270:
      *u = g_fy + g_fh - 1 - sy, *v = sx - g_fx;
      break;
    default:
      *u = sx - g_fx, *v = sy - g_fy;
  }
  return *u >= 0 && *v >= 0 && *u < sui_width() && *v < sui_height();
}

/* Local rect -> screen rect. */
static void rect_to_screen(int32_t x, int32_t y, int32_t w, int32_t h, int32_t* rx, int32_t* ry, int32_t* rw,
                           int32_t* rh) {
  int32_t ax, ay, bx, by;
  sui_to_screen(x, y, &ax, &ay);
  sui_to_screen(x + w - 1, y + h - 1, &bx, &by);
  *rx = ax < bx ? ax : bx;
  *ry = ay < by ? ay : by;
  *rw = (ax < bx ? bx - ax : ax - bx) + 1;
  *rh = (ay < by ? by - ay : ay - by) + 1;
}

void sui_fill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t black) {
  if (g_ev || w <= 0 || h <= 0) return;
  int32_t rx, ry, rw, rh;
  rect_to_screen(x, y, w, h, &rx, &ry, &rw, &rh);
  g_api->fill_rect(rx, ry, rw, rh, black);
}

void sui_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t lw, int32_t black) {
  if (g_ev || w <= 0 || h <= 0) return;
  int32_t rx, ry, rw, rh;
  rect_to_screen(x, y, w, h, &rx, &ry, &rw, &rh);
  g_api->draw_rect(rx, ry, rw, rh, lw, black);
}

void sui_bitmap(int32_t x, int32_t y, const uint32_t* rows, int w, int h, int scale, int32_t black) {
  if (g_ev || w < 1 || w > 32) return;
  for (int r = 0; r < h; r++) {
    for (int c = 0; c < w;) {
      if (!(rows[r] >> (w - 1 - c) & 1u)) {
        c++;
        continue;
      }
      int run = 1; /* one rect per horizontal run of set pixels */
      while (c + run < w && (rows[r] >> (w - 1 - c - run) & 1u)) run++;
      sui_fill(x + c * scale, y + r * scale, run * scale, scale, black);
      c += run;
    }
  }
}

/* ---- input ---- */

static int inside(int32_t x, int32_t y, int32_t w, int32_t h) {
  int32_t u, v;
  if (!sui_to_local(g_ev->x, g_ev->y, &u, &v)) return 0;
  return u >= x && u < x + w && v >= y && v < y + h;
}

int sui_tap_in(int32_t x, int32_t y, int32_t w, int32_t h) {
  return g_ev && g_ev->type == STICKY_EV_TAP && inside(x, y, w, h);
}

int sui_long_in(int32_t x, int32_t y, int32_t w, int32_t h) {
  return g_ev && g_ev->type == STICKY_EV_LONG_PRESS && inside(x, y, w, h);
}

int sui_swipe_in(int32_t x, int32_t y, int32_t w, int32_t h) {
  if (!g_ev || g_ev->type != STICKY_EV_SWIPE || !inside(x, y, w, h)) return 0;
  return sui_swipe_dir();
}

int sui_swipe_dir(void) {
  if (!g_ev || g_ev->type != STICKY_EV_SWIPE) return 0;
  /* screen direction vector -> local (inverse of the frame rotation) */
  int32_t dx = 0, dy = 0, du, dv;
  switch (g_ev->code) {
    case STICKY_SWIPE_LEFT: dx = -1; break;
    case STICKY_SWIPE_RIGHT: dx = 1; break;
    case STICKY_SWIPE_UP: dy = -1; break;
    case STICKY_SWIPE_DOWN: dy = 1; break;
    default: return 0;
  }
  switch (g_rot) {
    case SUI_ROT_90: du = dy, dv = -dx; break;
    case SUI_ROT_180: du = -dx, dv = -dy; break;
    case SUI_ROT_270: du = -dy, dv = dx; break;
    default: du = dx, dv = dy;
  }
  if (du < 0) return STICKY_SWIPE_LEFT;
  if (du > 0) return STICKY_SWIPE_RIGHT;
  return dv < 0 ? STICKY_SWIPE_UP : STICKY_SWIPE_DOWN;
}

int sui_rotate_in(int32_t x, int32_t y, int32_t w, int32_t h) {
  if (!g_ev || g_ev->type != STICKY_EV_ROTATE || !inside(x, y, w, h)) return 0;
  return g_ev->code == STICKY_ROTATE_CW ? 1 : -1; /* rotating a frame keeps the turn direction */
}

/* ---- text and widgets ---- */

void sui_text(int32_t font, int32_t x, int32_t y, const char* s, uint32_t flags) {
  if (g_ev) return;
  int32_t sx, sy;
  sui_to_screen(x, y, &sx, &sy);
  g_api->draw_text(font, sx, sy, s, (flags & ~STICKY_TEXT_ROT_MASK) | ((uint32_t)g_rot << STICKY_TEXT_ROT_SHIFT));
}

void sui_text_centered(int32_t font, int32_t cx, int32_t y, const char* s, uint32_t flags) {
  if (!g_ev) sui_text(font, cx - g_api->text_width(font, s, flags) / 2, y, s, flags);
}

int sui_button(int32_t x, int32_t y, int32_t w, int32_t h, const char* label, uint32_t flags) {
  if (g_ev) return sui_tap_in(x, y, w, h);
  const int sel = (flags & SUI_SELECTED) != 0;
  if (sel) sui_fill(x, y, w, h, 1);
  else sui_rect(x, y, w, h, 3, 1);
  const uint32_t tf = (sel ? STICKY_TEXT_WHITE : 0u) | ((flags & SUI_BOLD) ? STICKY_TEXT_BOLD : 0u);
  int32_t font = STICKY_FONT_LARGE;
  if (g_api->text_width(font, label, tf) > w - 12) font = STICKY_FONT_NORMAL;
  const int32_t lh = g_api->line_height(font);
  sui_text(font, x + (w - g_api->text_width(font, label, tf)) / 2, y + (h - lh) / 2, label, tf);
  return 0;
}

/* ---- seven-segment numbers ---- */

/* Segment bits: a top, b top-right, c bottom-right, d bottom, e bottom-left, f top-left, g middle */
static const uint8_t kSegs[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

static void digit(int32_t x, int32_t y, int32_t h, int d, int32_t black) {
  const int32_t w = h / 2, t = h / 9 > 2 ? h / 9 : 2, half = h / 2;
  const uint8_t s = kSegs[d];
  if (s & 0x01) sui_fill(x, y, w, t, black);
  if (s & 0x02) sui_fill(x + w - t, y, t, half, black);
  if (s & 0x04) sui_fill(x + w - t, y + half, t, h - half, black);
  if (s & 0x08) sui_fill(x, y + h - t, w, t, black);
  if (s & 0x10) sui_fill(x, y + half, t, h - half, black);
  if (s & 0x20) sui_fill(x, y, t, half, black);
  if (s & 0x40) sui_fill(x, y + half - t / 2, w, t, black);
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
    sui_fill(cx, y + height / 2 - t / 2, height / 2, t, black);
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

void sui_cat_pad(char* dst, int cap, int32_t v, int digits) {
  char tmp[16];
  int n = 0;
  uint32_t u = v < 0 ? (uint32_t)(-(v + 1)) + 1u : (uint32_t)v;
  do {
    tmp[n++] = (char)('0' + u % 10);
    u /= 10;
  } while (u && n < 15);
  while (n < digits && n < 15) tmp[n++] = '0';
  if (v < 0 && n < 15) tmp[n++] = '-';
  char out[16];
  for (int i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
  out[n] = 0;
  sui_cat(dst, cap, out);
}

/* Seconds since 1970 to a civil date (Howard Hinnant's days_from_civil, inverted).
 * 32-bit arithmetic only: apps link without libgcc's 64-bit division. Valid 1970..2106. */
void sui_date(int64_t t, sui_date_t* o) {
  const uint32_t u = t < 0 ? 0u : t > 0xFFFFFFFFll ? 0xFFFFFFFFu : (uint32_t)t;
  const uint32_t days = u / 86400u, secs = u % 86400u;
  o->hour = (int32_t)(secs / 3600u);
  o->minute = (int32_t)(secs / 60u % 60u);
  o->second = (int32_t)(secs % 60u);
  o->wday = (int32_t)((days + 3u) % 7u); /* 1970-01-01 was a Thursday */
  const uint32_t z = days + 719468u;
  const uint32_t era = z / 146097u;
  const uint32_t doe = z - era * 146097u;
  const uint32_t yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
  const uint32_t doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
  const uint32_t mp = (5u * doy + 2u) / 153u;
  o->day = (int32_t)(doy - (153u * mp + 2u) / 5u + 1u);
  o->month = (int32_t)(mp < 10u ? mp + 3u : mp - 9u);
  o->year = (int32_t)(yoe + era * 400u + (o->month <= 2));
}
