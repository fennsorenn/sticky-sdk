/*
 * sticky_api.h - host <-> app interface for seed native apps.
 *
 * Apps are independently built ELF files that the seed OS loads at runtime
 * (Espressif elf_loader). The boundary is plain C:
 *
 *   - The app exports exactly one symbol, sticky_app_entry().
 *   - The host calls it with a pointer to its function table (sticky_api_t).
 *   - The app returns a pointer to its own descriptor (sticky_app_t).
 *
 * Apps never link against host symbols by name; everything goes through the
 * table. That keeps C++ name mangling, IDF internals and host refactors out of
 * the ABI.
 *
 * Compatibility rules:
 *   - Fields are only ever appended. A host checks app->api_version, an app
 *     checks api->version and api->size before using newer fields.
 *   - Any change to an existing field is a breaking change (major SDK bump and
 *     a new STICKY_API_VERSION).
 *
 * Threading: the host never calls two app callbacks at the same time, so an
 * app needs no locking. Drawing functions may only be used inside on_draw.
 *
 * v1 (decisions D1-D4, sdk dev-notes/plans/app-platform-v1.md):
 *   - drawing with host primitives and host fonts (UTF-8), redraw requests
 *   - input as events: tap, long press, swipe, side buttons
 *   - apps stay loaded; resume/pause when they come to the front or leave it,
 *     save before deep sleep
 *   - small key/value storage per app
 *   - appended later in v1 (check api->size): on-screen keyboard, files,
 *     live screens (ticks, keep awake, sleep with the app's own frame), buzzer,
 *     climate sensor, local time offset and OS alarms, hardware random
 *     numbers, motion sensor (shake events, acceleration)
 *
 * v2: the app descriptor (sticky_app_t) has a Home icon.
 * The OS's own gestures are never passed to apps: swipe up from the bottom
 * edge goes Home, a long press on the Action button is the power button.
 */
#ifndef STICKY_API_H
#define STICKY_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 2: sticky_app_t gained `icon`. The host table (sticky_api_t) is unchanged;
 * a v2 host still loads v1 apps. */
#define STICKY_API_VERSION 2u

/* ---- Drawing (D1) ------------------------------------------------------ */

/* Host fonts. All support UTF-8 including German umlauts. */
enum {
  STICKY_FONT_SMALL = 0,
  STICKY_FONT_NORMAL = 1, /* the OS's UI font */
  STICKY_FONT_MEDIUM = 2,
  STICKY_FONT_LARGE = 3, /* largest built-in size (18 pt); draw bigger digits yourself */
};

/* draw_text / text_width flags */
#define STICKY_TEXT_BOLD 0x1u
#define STICKY_TEXT_WHITE 0x2u /* white text, for use on black areas */
/* Rotation of draw_text, clockwise around (x, y), which stays the text's
 * top-left corner. ROT90: the text's "up" points right (readable from the
 * screen's left edge). text_width ignores the rotation. Added in v1 without a
 * version bump: hosts without rotation support draw the text upright. */
#define STICKY_TEXT_ROT90 0x4u
#define STICKY_TEXT_ROT180 0x8u
#define STICKY_TEXT_ROT270 0xCu
#define STICKY_TEXT_ROT_MASK 0xCu
#define STICKY_TEXT_ROT_SHIFT 2

/* request_redraw modes */
#define STICKY_REDRAW_FAST 0u /* partial e-ink refresh, quick, may leave ghosting */
#define STICKY_REDRAW_FULL 1u /* full refresh with flashing, clears ghosting */

/* Raw framebuffer (D1 c), for special cases only. 1 bit per pixel, bit set =
 * white, rows of `stride` bytes, in the panel's physical orientation (which
 * can differ from the logical screen the other drawing functions use). */
typedef struct sticky_fb {
  uint8_t* pixels;
  int32_t width;
  int32_t height;
  int32_t stride;
} sticky_fb_t;

/* ---- Input (D2) -------------------------------------------------------- */

enum {
  STICKY_EV_TAP = 1,        /* x, y */
  STICKY_EV_LONG_PRESS = 2, /* x, y, fired while the finger is still down */
  STICKY_EV_SWIPE = 3,      /* x, y = start point, code = STICKY_SWIPE_* */
  STICKY_EV_BUTTON = 4,     /* code = STICKY_BTN_*, on press */
  STICKY_EV_TEXT = 6,       /* the keyboard opened by text_input closed: code 1 = text entered
                               (read it with text_result), 0 = cancelled */
  STICKY_EV_FILES = 7,      /* files changed from outside (the phone); re-read what you show */
  STICKY_EV_ROTATE = 5,     /* x, y = touch-down point, code = STICKY_ROTATE_*; once per full
                               circle drawn with one finger (added in v1, older hosts never send it) */
  STICKY_EV_TICK = 8,       /* the tick asked for with set_tick is due */
  STICKY_EV_ALARM = 9,      /* an alarm set with set_alarm is due: code = its id. The OS brought
                               the app to the front for it (and woke the device if it slept). */
  STICKY_EV_SHAKE = 10,     /* the device was shaken (set_motion(1) asks for these) */
};

enum { STICKY_ROTATE_CW = 1, STICKY_ROTATE_CCW = 2 };

enum { STICKY_SWIPE_LEFT = 1, STICKY_SWIPE_RIGHT = 2, STICKY_SWIPE_UP = 3, STICKY_SWIPE_DOWN = 4 };

enum {
  STICKY_BTN_UP = 1,     /* upper side button */
  STICKY_BTN_DOWN = 2,   /* lower side button */
  STICKY_BTN_ACTION = 3, /* short press on the Action (power) button */
};

typedef struct sticky_event {
  uint32_t type; /* STICKY_EV_* */
  int32_t x;     /* logical screen coordinates */
  int32_t y;
  uint32_t code; /* STICKY_SWIPE_*, STICKY_ROTATE_* or STICKY_BTN_* */
  /* Fingers of a SWIPE or ROTATE gesture: 0 or 1 = one finger, 2 = two.
   * Appended in v1: apps built earlier never read it. */
  uint32_t fingers;
} sticky_event_t;

/* ---- Host function table ----------------------------------------------- */

enum { STICKY_LANG_EN = 0, STICKY_LANG_DE = 1 };

/* file_* results below 0 */
enum {
  STICKY_FILE_ENOENT = -1, /* no such file or folder */
  STICKY_FILE_EEXIST = -2, /* already exists, or folder not empty */
  STICKY_FILE_EACCES = -3, /* hidden or protected item */
  STICKY_FILE_EIO = -4,    /* storage error, or no storage */
};
#define STICKY_FILE_DIR 0x80000000u /* file_list *info: folder flag; the rest is the size */

/* Functions the host provides to apps. */
typedef struct sticky_api {
  uint32_t version; /* STICKY_API_VERSION the host implements */
  uint32_t size;    /* sizeof(sticky_api_t) as compiled into the host */

  /* v0 */
  /* Writes one line to the host log, tagged with the app name. */
  void (*log)(const char* msg);
  /* Milliseconds since boot. */
  uint32_t (*millis)(void);

  /* v1: drawing, only inside on_draw. Coordinates are logical screen pixels,
   * (0,0) top left. Text y is the top of the line. */
  int32_t (*screen_width)(void);
  int32_t (*screen_height)(void);
  void (*clear)(void); /* whole screen white */
  void (*fill_rect)(int32_t x, int32_t y, int32_t w, int32_t h, int32_t black);
  void (*draw_rect)(int32_t x, int32_t y, int32_t w, int32_t h, int32_t line_width, int32_t black);
  void (*draw_line)(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t line_width, int32_t black);
  void (*draw_text)(int32_t font, int32_t x, int32_t y, const char* utf8, uint32_t flags);
  int32_t (*text_width)(int32_t font, const char* utf8, uint32_t flags);
  int32_t (*line_height)(int32_t font);
  /* Fills *fb; returns 0, or -1 outside on_draw. */
  int32_t (*framebuffer)(sticky_fb_t* fb);

  /* v1: asks the host to call on_draw soon. Several requests before the next
   * draw are merged into one (FULL wins). Callable from any app callback. */
  void (*request_redraw)(uint32_t mode);

  /* v1: key/value storage, private to the app, kept across reboots.
   * Keys up to 15 characters. kv_get returns the stored length (which can be
   * larger than len; only len bytes are copied), or -1 if the key is unknown.
   * kv_set returns 0 on success. */
  int32_t (*kv_get)(const char* key, void* buf, uint32_t len);
  int32_t (*kv_set)(const char* key, const void* data, uint32_t len);

  /* v1: wall-clock time in Unix seconds, 0 if the clock is not set. */
  uint32_t (*time_now)(void);

  /* v1: the OS's UI language, STICKY_LANG_*. */
  uint32_t lang;

  /* Appended in v1, check api->size before use: the OS's on-screen keyboard.
   * text_input opens it with a title and initial text, for at most max_len
   * bytes, turned by quarter_turns clockwise relative to the app's screen
   * (0..3, as STICKY_TEXT_ROT*), so it can face a player. Returns 0 if it
   * opens. The app stays loaded underneath; when the keyboard closes it gets
   * STICKY_EV_TEXT and a full redraw. text_result copies the entered text
   * (NUL-terminated, cut to cap bytes) and returns its full length. */
  int32_t (*text_input)(const char* title, const char* initial, uint32_t max_len, uint32_t quarter_turns);
  int32_t (*text_result)(char* buf, uint32_t cap);

  /* Appended in v1, check api->size before use: files on the user's storage
   * (the SD card), shared with the reader and the phone's file explorer.
   * Paths are absolute and UTF-8 ("/Notes/List.md"). Hidden items (names
   * starting with '.') and the OS's own stores are refused. Errors are
   * STICKY_FILE_E* (< 0). When the phone changes files, the app in front gets
   * STICKY_EV_FILES. */
  /* The index-th entry of a folder (hidden ones skipped, in storage order):
   * returns 1 with its name (NUL-terminated, cut to cap) and *info = size,
   * or STICKY_FILE_DIR for a folder; 0 past the last entry. */
  int32_t (*file_list)(const char* dir, uint32_t index, char* name, uint32_t cap, uint32_t* info);
  /* File size in bytes. */
  int32_t (*file_size)(const char* path);
  /* Reads up to len bytes from offset; returns the count (0 at the end). */
  int32_t (*file_read)(const char* path, uint32_t offset, void* buf, uint32_t len);
  /* Replaces the whole file with data (written to a temp file first, so a
   * crash leaves the old or the new version). Returns 0. */
  int32_t (*file_write)(const char* path, const void* data, uint32_t len);
  int32_t (*file_remove)(const char* path); /* a file or an empty folder */
  int32_t (*file_mkdir)(const char* path);  /* also creates missing parents; 0 if it exists */
  int32_t (*file_rename)(const char* from, const char* to);

  /* Appended in v1, check api->size before use: time, live screens, buzzer,
   * climate sensor and alarms. None of these may be called inside on_draw. */
  /* Offset of local time from UTC in seconds at unix_time (the OS's timezone
   * and daylight-saving setting): local = unix_time + utc_offset(unix_time). */
  int32_t (*utc_offset)(uint32_t unix_time);
  /* One STICKY_EV_TICK in about ms milliseconds; a new call replaces the
   * pending one, 0 cancels it. Ticks only reach the app in front, and the
   * pending tick is dropped when the app leaves the front. */
  void (*set_tick)(uint32_t ms);
  /* Live screen, 1 = on (default off, reset when the app leaves the front).
   * While a live app is in front, sleeping (idle timeout or the power button)
   * keeps the app's last frame on the panel instead of the OS sleep screen,
   * and the idle timeout is short (about a minute). For a pending tick the OS
   * wakes from sleep shortly before it is due, reopens the app (on_resume),
   * delivers the tick, lets the app redraw and sleeps again. A press on the
   * Action button wakes into the app. Apps are reloaded at every wake: keep
   * what must survive in kv storage (on_save runs before each sleep). */
  void (*set_live)(uint32_t on);
  /* 1 keeps the device awake while the app is in front (a running stopwatch,
   * a ringing alarm); 0 allows sleep again. Reset when the app leaves the front. */
  void (*keep_awake)(uint32_t on);
  /* Buzzer tone of freq_hz for ms milliseconds, without blocking; a new tone
   * replaces a playing one, freq_hz 0 stops it. Returns 0, or -1 when there
   * is no buzzer. */
  int32_t (*beep)(uint32_t freq_hz, uint32_t ms);
  /* Room climate: temperature in 1/100 degrees Celsius and relative humidity
   * in 1/100 percent. Returns 0, or -1 when there is no sensor or it failed. */
  int32_t (*climate)(int32_t* centi_celsius, int32_t* centi_humidity);
  /* Alarm id (0..STICKY_ALARMS-1) at unix_time; 0 cancels it. At that time
   * the OS wakes the device if it sleeps, brings the app to the front and
   * sends STICKY_EV_ALARM with code = id. An alarm fires once (set it again
   * for a repeating one) and is kept across sleep and reboots. Returns 0, or
   * -1 for a bad id. */
  int32_t (*set_alarm)(uint32_t id, uint32_t unix_time);

  /* Appended in v1, check api->size before use: 1 while the app's frame is
   * what a sleeping device shows (a live app's sleep and its redraws while
   * asleep, until the user wakes it); 0 otherwise. Draw a calm version then,
   * without controls. The OS draws a lock mark in the bottom 50 px. */
  uint32_t (*asleep)(void);

  /* Appended in v1, check api->size before use: motion sensor and randomness. */
  /* A random number from the hardware random generator. */
  uint32_t (*random)(void);
  /* 1: while the app is in front, keep the motion sensor on and send
   * STICKY_EV_SHAKE when the device is shaken; 0: off. Leaving the front turns
   * it off: call it again in on_resume. Returns 0, or -1 without a sensor. */
  int32_t (*set_motion)(uint32_t on);
  /* Acceleration in milli-g along the screen's axes as the app sees it: x to
   * the right, y down, z out of the screen (lying flat face up: z ~ +1000).
   * Only while set_motion(1) is on. Returns 0, or -1. */
  int32_t (*accel)(int32_t* x_mg, int32_t* y_mg, int32_t* z_mg);
} sticky_api_t;

#define STICKY_ALARMS 8u /* alarms per app */

/* What an app hands back to the host. Every callback may be NULL. */
typedef struct sticky_app {
  uint32_t api_version; /* STICKY_API_VERSION the app was built against */
  const char* name;     /* short display name, shown on Home, e.g. "MTG" */

  /* v0 */
  /* Called once after loading (at boot). Return 0 on success. */
  int (*on_start)(void);
  /* Called before the app is unloaded. */
  void (*on_stop)(void);

  /* v1: the app came to the front / left it. Apps stay loaded in between. */
  void (*on_resume)(void);
  void (*on_pause)(void);
  /* v1: input while the app is in front. */
  void (*on_event)(const sticky_event_t* ev);
  /* v1: draw the whole screen. The host refreshes the panel afterwards. */
  void (*on_draw)(void);
  /* v1: persist state now; the device is about to deep sleep. Called for
   * every loaded app, in front or not. */
  void (*on_save)(void);

  /* v2: Home menu icon, STICKY_ICON_BYTES long, or NULL for the default:
   * STICKY_ICON_SIZE x STICKY_ICON_SIZE pixels, rows top to bottom, 4 bytes per
   * row, most significant bit = leftmost pixel, 1 = ink. Make one from an SVG
   * with sdk/tools/svg2icon.py. Read once when the app is loaded. */
  const uint8_t* icon;
} sticky_app_t;

#define STICKY_ICON_SIZE 32u
#define STICKY_ICON_BYTES (STICKY_ICON_SIZE * STICKY_ICON_SIZE / 8u)

typedef const sticky_app_t* (*sticky_app_entry_fn)(const sticky_api_t* api);

/* Marks the single exported entry point of an app. */
#define STICKY_APP_ENTRY \
  __attribute__((visibility("default"))) const sticky_app_t* sticky_app_entry(const sticky_api_t* api)

#ifdef __cplusplus
}
#endif

#endif /* STICKY_API_H */
