/* Seed example app: exercises sticky_api v1 (drawing, events, storage).
 *
 * UP/DOWN change a counter, a tap moves a marker, a swipe is shown by name,
 * the counter is stored with kv_set and survives reboots. */
#include <sticky_api.h>

static const sticky_api_t* g_api;
static int g_counter = 41; /* .data: checks that writable data is relocated */
static int g_tap_x = -1, g_tap_y = -1;
static const char* g_last = "-";

/* No libc: tiny int-to-text helper. */
static void fmt_int(char* out, int v) {
  char tmp[12];
  int n = 0, neg = v < 0;
  unsigned u = neg ? (unsigned)(-v) : (unsigned)v;
  do tmp[n++] = (char)('0' + u % 10), u /= 10; while (u);
  if (neg) *out++ = '-';
  while (n) *out++ = tmp[--n];
  *out = '\0';
}

static int hello_start(void) {
  int stored;
  if (g_api->kv_get("counter", &stored, sizeof stored) == (int)sizeof stored) g_counter = stored;
  else g_counter++; /* first run: 42 proves .data relocation */
  g_api->log("hello: started");
  return 0;
}

static void hello_save(void) { g_api->kv_set("counter", &g_counter, sizeof g_counter); }

static void hello_resume(void) { g_api->request_redraw(STICKY_REDRAW_FULL); }

static void hello_event(const sticky_event_t* ev) {
  switch (ev->type) {
    case STICKY_EV_BUTTON:
      if (ev->code == STICKY_BTN_UP) g_counter++, g_last = "button UP";
      else if (ev->code == STICKY_BTN_DOWN) g_counter--, g_last = "button DOWN";
      else g_last = "button ACTION";
      hello_save();
      break;
    case STICKY_EV_TAP:
      g_tap_x = ev->x, g_tap_y = ev->y, g_last = "tap";
      break;
    case STICKY_EV_LONG_PRESS:
      g_last = "long press";
      break;
    case STICKY_EV_SWIPE:
      g_last = ev->code == STICKY_SWIPE_LEFT    ? "swipe left"
               : ev->code == STICKY_SWIPE_RIGHT ? "swipe right"
               : ev->code == STICKY_SWIPE_UP    ? "swipe up"
                                                : "swipe down";
      break;
  }
  g_api->request_redraw(STICKY_REDRAW_FAST);
}

static void hello_draw(void) {
  const sticky_api_t* a = g_api;
  const int w = a->screen_width(), h = a->screen_height();
  char num[12];
  a->clear();
  a->draw_text(STICKY_FONT_LARGE, 24, 20, a->lang == STICKY_LANG_DE ? "Hallo von einer App" : "Hello from an app",
               STICKY_TEXT_BOLD);
  a->draw_line(24, 20 + a->line_height(STICKY_FONT_LARGE) + 6, w - 24, 20 + a->line_height(STICKY_FONT_LARGE) + 6, 2,
               1);

  fmt_int(num, g_counter);
  const int boxW = 220, boxH = 120, boxX = (w - boxW) / 2, boxY = h / 2 - boxH / 2;
  a->fill_rect(boxX, boxY, boxW, boxH, 1);
  const int tw = a->text_width(STICKY_FONT_LARGE, num, STICKY_TEXT_BOLD | STICKY_TEXT_WHITE);
  a->draw_text(STICKY_FONT_LARGE, boxX + (boxW - tw) / 2, boxY + (boxH - a->line_height(STICKY_FONT_LARGE)) / 2, num,
               STICKY_TEXT_BOLD | STICKY_TEXT_WHITE);

  a->draw_text(STICKY_FONT_NORMAL, 24, h - 3 * a->line_height(STICKY_FONT_NORMAL), "UP/DOWN: counter, tap: marker", 0);
  a->draw_text(STICKY_FONT_NORMAL, 24, h - 2 * a->line_height(STICKY_FONT_NORMAL), g_last, STICKY_TEXT_BOLD);
  if (g_tap_x >= 0) {
    a->draw_rect(g_tap_x - 12, g_tap_y - 12, 24, 24, 3, 1);
    a->draw_line(g_tap_x - 6, g_tap_y, g_tap_x + 6, g_tap_y, 1, 1);
    a->draw_line(g_tap_x, g_tap_y - 6, g_tap_x, g_tap_y + 6, 1, 1);
  }
}

static const sticky_app_t g_app = {
    .api_version = STICKY_API_VERSION,
    .name = "Hello",
    .on_start = hello_start,
    .on_resume = hello_resume,
    .on_event = hello_event,
    .on_draw = hello_draw,
    .on_save = hello_save,
};

STICKY_APP_ENTRY {
  g_api = api;
  if (api->version < 1 || api->size < sizeof(sticky_api_t)) return 0; /* host too old */
  return &g_app;
}
