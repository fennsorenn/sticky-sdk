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
