# Plan: Notes app with checkbox items, synced with the phone over BLE

> Branch: per repo, see "Files in scope" · Status: **decided 2026-12-04**, ready to implement
> Builds on `app-platform-v1.md` (D1-D8 decided 2026-12-04) and the BLE spike
> (os `feature/ble-companion-spike`, companion `feature/ble-test-page`), which passed on
> an iPhone with Bluefy: connect 550 ms, ping 61 ms, auto-reconnect and reconnect after
> reload without the picker, home-screen icon via a Shortcuts "Open URL bluefy://..." action.

## Goal

A notes app in two halves:

- **Phone (companion page in Bluefy):** create, edit, delete notes. A note is free text in
  which some lines are checkbox items. Tick items off.
- **Sticky (app-notes, native ELF app):** swipe through notes, page through long notes,
  toggle checkboxes. No text editing on the device.

The two sync when the user presses **Sync** on the phone. iPhone only for now.

## Decided (user, 2026-12-04)

- Notes, not a single list: checkbox items are lines inside a note.
- Sync is manual (button on the phone), over BLE.
- Sticky: swipe left/right = next/previous note. UP/DOWN = previous/next page of the
  note; DOWN on the last page goes to the next note, UP on the first page to the last
  page of the previous note. Notes loop: after the last note comes the first, and back.
- Long notes are split into pages, not scrolled.
- The Sticky only toggles checkboxes; removing items happens on the phone.
- Check states sync back by edit timestamps.

## Constraints

- Apps stay independent ELF apps (D-series). The OS must not hard-code the notes format.
- Freestanding C in the app (no libc), like `app-notes/src/notes_core.c`.
- The phone page is static (GitHub Pages, public repo): no server, no accounts.
- The phone copy is not safe on its own: iOS may delete website data after about 7 days
  without use. The Sticky's copy must be able to restore the phone.

## Data model

```
note  { id: u64 (random, phone-made), title, body_rev: u32, updated_at, lines[] }
line  { id: u32 (unique in the note, phone-made), kind: text | check,
        text, checked: bool, checked_at: u32 (unix seconds) }
```

On the wire and on disk: UTF-8 text, Markdown-like so it stays readable and the existing
parser can be reused:

```
# 7f3a9c01d2e4b5a6 rev=12 Einkauf
@1 - [ ] Milch          ; @<line id>, checked_at follows the box when set:
@2 - [x]1733312400 Brot
@3 Für Samstag:         ; plain text line
```

## Conflict rules

- **Text and structure:** the phone always wins (only the phone edits them). A note
  deleted on the phone is deleted on the Sticky at the next sync.
- **Check state, per line id:** the newer `checked_at` wins. A tick on the device and a
  text edit of the same line on the phone do not conflict (different fields).
- **Clock:** the Sticky has a PCF8563 RTC (FreeInk `Rtc` lib) that keeps time through
  deep sleep. The phone sets it at the start of every sync, so both sides' timestamps
  are comparable without WiFi.

## Sync flow (proposal)

1. Phone connects (spike code: getDevices + auto-reconnect), sends `TIME now`.
2. Sticky sends a **summary**: for every note `id, rev, hash`; for every line whose check
   state changed since the last sync `note id, line id, checked, checked_at`.
3. Phone merges check states (newest wins), then sends only notes that differ
   (new, changed rev/hash) plus a list of deleted note ids.
4. Sticky writes the notes, replies with a CRC per note; phone marks the sync done.
5. **Restore:** if the phone has no notes (new phone, data evicted), it asks the Sticky
   for the full notes and keeps them.

Transport: the spike's framing (begin/data/end with CRC-32) carried over, with a message
type byte. Measured throughput with write-with-response is roughly 2 KB/s; sending only
changed notes keeps a normal sync under a second.

## Decisions N1-N3 (user, 2026-12-04): N1 b, N2 b, N3 as proposed

### N1. Where the BLE sync logic lives

| Option | | |
|---|---|---|
| a) In the OS | the OS speaks the notes protocol and writes the files; the app only reads/writes them | simple, works when the app is not open; but the OS knows the notes format |
| b) Generic app channel | the OS owns BLE and routes messages by app id to the app (`on_message`); the app does the sync | apps stay independent, other apps (MTG settings) can use the same channel; needs the app loaded (fine with D3 resident) |

**Recommendation: b).** It keeps the "independent apps" idea that the project is about.

### N2. Where notes are stored on the Sticky (D4 "files")

| Option | |
|---|---|
| a) SD card `/apps/notes/` | plenty of space; **SD on the Sticky is still untested** (`bugfix/sticky-sd-init`) |
| b) A small flash filesystem (LittleFS) carved from the 16 MB `apps` area, e.g. 1 MB | no SD needed; costs app-slot space |
| c) Host file API that uses SD when present, flash otherwise | robust, more code |

**Recommendation: b) for v1**, so the notes app does not depend on the SD fix; a) later
if notes outgrow it. Decide after the SD test if possible.

### N3. Limits for v1

Proposed: 50 notes, 200 lines per note, 200 bytes per line. Total worst case ~2 MB, but
realistic use is a few KB. Confirm or change.

## Files in scope (once decided)

- `sdk/include/sticky_api.h` - API v1 (D1-D4) plus `on_message`/`send_message` (N1 b) and
  a file API (N2).
- `os` - AppHostActivity, HomeActivity, BLE app channel (from `src/seed/BleSpike.cpp`),
  RTC time set, storage backend (N2).
- `app-notes` - new model (notes with text/check lines, ids, timestamps), pagination,
  UI (swipe, UP/DOWN, tap to toggle), sync handler. `notes_parse` stays for importing
  pasted lists.
- `companion` - notes list and editor, local storage, Sync button, merge, restore.

## Out of scope

- Android (Chrome works the same way, but untested), Google/cloud sync, editing text on
  the Sticky, sharing notes between several phones, MTG.

## Approach (order)

1. sticky_api v1 + AppHostActivity + HomeActivity (platform, needed by MTG too).
2. Storage backend (N2) and RTC time set.
3. app-notes model + pagination + host tests; then UI on the device.
4. BLE app channel (N1) + sync protocol, tested first from the PC (bleak script).
5. Companion notes UI + sync + restore; iPhone test.

## Acceptance / verification

- Host unit tests for the notes model, the text format round trip and the merge rules
  (including: tick on device + edit on phone of the same line keep both).
- PC (bleak) test of a full sync, a changed-only sync and a restore.
- On the iPhone: create two notes, sync, tick on the Sticky, edit on the phone, sync,
  both changes present on both sides; clear the page's data, restore from the Sticky.
- On the Sticky: swipe and UP/DOWN paging behave as decided; deep sleep and wake keep
  the notes.
