# sticky-sdk

SDK for native apps on the seed OS for the Seeed reTerminal Sticky (ESP32-S3,
e-paper): the app interface `include/sticky_api.h`, the small UI helper library
`sticky_ui`, the build rules `mk/app.mk` and tools.

An app is a position-independent ELF built with the ESP32-S3 Xtensa GCC (from
PlatformIO's `toolchain-xtensa-esp-elf`), without libc. See `examples/hello`.

```
make -C examples/hello              # build/hello.app.elf
make -C examples/hello install SLOT=0   # write it to apps slot 0 over USB
```

## Releasing an app

App repositories release through the reusable workflow
`.github/workflows/app-release.yml`: on a version tag it builds the German and
English ELF, writes `manifest.json` (`tools/release_manifest.py`: id, version,
API version, names, file sizes and SHA-256) and attaches them to the release.
The device's app installer reads the manifest from
`https://github.com/<repo>/releases/latest/download/manifest.json`.
