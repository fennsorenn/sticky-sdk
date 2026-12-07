# App build rules

`mk/app.mk` (included by each app's Makefile), `mk/app.ld`, `tools/pack_app.py`.

- `APP_LANG=de|en` (default `de`); `de` defines `APP_LANG_DE`.
- `SDK_UI := 1` adds the sticky_ui helpers ([sticky_ui.md](sticky_ui.md)).
- Compiled with `-ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns` so GCC
  emits no implicit libc calls (memset/memcpy etc.); apps get nothing from the host
  except the `sticky_api_t` table.
- `make check-symbols`: links the app objects relocatably (`-r`) and fails on any
  undefined symbol. Run it after adding code that might pull in libc.
- `app.ld` aligns `.rodata` to work around the elf_loader 2.1.0 `.text` rounding bug
  (see `../os/dev-notes/ARCHITECTURE.md`).
- SDK host tests: `make test` in the sdk root (`test/test_sticky_ui.c`).

## Icon tool (`tools/svg2icon.py`)

Generates an app's Home icon header ([sticky_api.md](sticky_api.md), App icon):

    svg2icon.py icon.svg NAME [--license FILE] [--threshold N] [--preview] > src/icon.h

- Needs ImageMagick. Renders at 4x and averages down to 32x32.
- `--threshold` 0-255, default 110 (lower = thinner); the default gives ~2 px strokes,
  matching the OS's built-in Home icons.
- `--license FILE` copies the icon set's license into the header comment (Lucide: ISC;
  Feather: MIT, for icons such as clock).
- Current app icons come from Lucide SVGs in `../os/freeink-sdk/libs/assets/Icons/lucide`.
