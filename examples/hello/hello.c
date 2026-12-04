/* Minimal seed app: proves loading, relocation and calls in both directions. */
#include <sticky_api.h>

static const sticky_api_t* g_api;
static int g_counter = 41; /* .data: checks that writable data is relocated */

static int hello_start(void) {
  g_counter++;
  g_api->log(g_counter == 42 ? "hello from a loaded app: data ok" : "hello: data relocation BROKEN");
  return g_api->millis() > 0 ? 0 : -1;
}

static void hello_stop(void) { g_api->log("hello: stopping"); }

static const sticky_app_t g_app = {
    .api_version = STICKY_API_VERSION,
    .name = "Hello",
    .on_start = hello_start,
    .on_stop = hello_stop,
};

STICKY_APP_ENTRY {
  g_api = api;
  return &g_app;
}
