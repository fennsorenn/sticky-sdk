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
 * Status: v0 is the elf_loader proof of concept. Expect it to grow.
 */
#ifndef STICKY_API_H
#define STICKY_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STICKY_API_VERSION 0u

/* Functions the host provides to apps. */
typedef struct sticky_api {
  uint32_t version; /* STICKY_API_VERSION the host implements */
  uint32_t size;    /* sizeof(sticky_api_t) as compiled into the host */

  /* Writes one line to the host log, tagged with the app name. */
  void (*log)(const char* msg);
  /* Milliseconds since boot. */
  uint32_t (*millis)(void);
} sticky_api_t;

/* What an app hands back to the host. */
typedef struct sticky_app {
  uint32_t api_version; /* STICKY_API_VERSION the app was built against */
  const char* name;     /* short display name, e.g. "MTG" */

  /* Called once after loading. Return 0 on success. */
  int (*on_start)(void);
  /* Called before the app is unloaded. */
  void (*on_stop)(void);
} sticky_app_t;

typedef const sticky_app_t* (*sticky_app_entry_fn)(const sticky_api_t* api);

/* Marks the single exported entry point of an app. */
#define STICKY_APP_ENTRY \
  __attribute__((visibility("default"))) const sticky_app_t* sticky_app_entry(const sticky_api_t* api)

#ifdef __cplusplus
}
#endif

#endif /* STICKY_API_H */
