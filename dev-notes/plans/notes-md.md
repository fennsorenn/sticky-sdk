# Plan: Notes as Markdown files (supersedes parts of notes-sync-v1)

> Branches: sdk `feature/files-api`, os `feature/app-files` (from `feature/ble-files`),
> app-notes `feature/md-notes`, companion `feature/notes` (from `feature/file-explorer`)
> Status: decided 2026-12-05, in progress

## What changed against notes-sync-v1 (user, 2026-12-05)

- Notes are plain Markdown files, one per note, in `/Notes` on the SD card. The file name
  (without `.md`) is the title. Checkbox items are GitHub task list lines (`- [ ]`, `- [x]`).
- Storage is SD only for now: the OS does not start without a card, so a flash fallback would
  never run. Apps reach files only through the host file API, so flash can be added in the OS
  later without touching the app or the phone. (Replaces N2.)
- The phone syncs by reading and writing those files over the BLE file protocol
  (`os/src/seed/BleFiles.cpp`). No per-app BLE channel. (Replaces N1.)
- Merge: the phone keeps the version of each note from the last sync (the base) and merges
  three ways on Sync. The Sticky only toggles checkboxes, so its changes are tick changes:
  a tick is matched to its line by the line's text (without the box). Phone edits win on a
  clash; a tick on a line the phone deleted is dropped. No ids or timestamps in the files.
- Phone editor: an easy Markdown editor. If several proven ones fit, the user picks in the
  morning; the page lets them switch editors.

Still valid from notes-sync-v1: the device UI (swipe = next/previous note, UP/DOWN pages,
notes loop, paging not scrolling, the device only toggles), manual Sync button, iPhone/Bluefy
first, the phone copy is not safe alone (restore from the Sticky when the phone has nothing),
limits (50 notes, 200 lines, 200 bytes per line; bigger files are shown cut, not rejected).

## Pieces

- **sdk:** `file_list/size/read/write/remove/mkdir/rename` in `sticky_api_t` (appended, v1),
  `STICKY_EV_FILES`.
- **os:** the file API on top of `Storage` (same protection rules as BleFiles); BleFiles marks
  "files changed" after writes, and the app host turns that into `STICKY_EV_FILES`.
- **app-notes:** Markdown subset parser (headings, paragraphs, lists, task items, bold/italic
  markers dropped, code as plain text), word-wrapped pagination, rendering, tap on a task item
  toggles it and writes the file back (read-modify-write, so a newer phone version is not
  overwritten by a stale copy).
- **companion:** `notes/` page: list, editor, local storage (IndexedDB), Sync: list `/Notes`,
  download changed files, 3-way merge per note, upload merged results, delete/rename
  propagation, restore when the phone has nothing.

## Sync rules (phone side)

For each note name in phone ∪ base ∪ device:

| phone vs base | device vs base | result |
|---|---|---|
| same | same | nothing |
| changed | same | upload phone |
| same | changed | take device |
| changed | changed | merge: phone text + device tick changes (by line text) → upload, keep |
| deleted on phone | any | delete on device (device tick changes are lost) |
| new on device | – | take device |
| deleted on device | unchanged on phone | delete on phone |
| deleted on device | changed on phone | upload phone (phone edits win) |

After a sync, base = the result for every note. Renames on the phone are delete + create.
