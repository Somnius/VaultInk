# VaultInk roadmap

VaultInk is built in phases. Details for each feature are in [SPECS.md](SPECS.md); what is in and out of
scope is in [SCOPE.md](SCOPE.md). VaultInk is a fork of CrossPoint Reader; its upstream roadmap is at
[crosspoint-reader/crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader/blob/develop/ROADMAP.md).

Status: ✅ done · 🚧 in progress · ⏳ next · 💤 later · ❌ dropped

**Where it stands (0.35.3, 2026-10-30):** Phases 0-3 are done in software; what is left there
needs the device (timings, certificate checks against real servers, refresh behaviour). Phase 4 is
done: ticking tasks, new/rename/delete notes, the line editor, and sending changes back to LiveSync. Phase 6 (Android companion) is in progress: `companion-0.2.0` is out (with the comic converter
inside), tested against the simulator on one phone (see [docs/companion.md](docs/companion.md)). Everything since 0.19.0
is tested in the simulator and on the host. kos25k confirmed on his X4 Pro (2026-10-28, issues
#1-#12): paper backgrounds, line spacing, Hide Status Bar, sleep battery %, the file explorer,
What's New, Even Word Gaps, the book card tap/long press, the Text panel rows and the gallery's
long press. The rest (LiveSync push, editing, certificates, the companion over Wi-Fi) still needs a
device test: see each release's notes.

Target device: Xteink X4 Pro only. Until the device arrives, testing is in the simulator (X4 Pro mode)
and host tests.

---

## 0.64.0 plan (decided 2026-11-01: every open issue and every "not done" fixed before the next release; nothing is released until Lef says so)

From kos25k's issues (all checked, open and closed, on 2026-11-01):
* ✅ (released in 0.64.0) **#13 Browse Files search** (asked again 2026-10-29): a search at the top right of Browse Files that finds files of any extension by name, with a long press on a result for Info, Copy, Move and Show in folder (the folder opens with the file in the middle of the screen, highlighted). Not books-only, no index: it walks the card in small steps with Back to stop, like Search in Book.
* ✅ (released in 0.64.0) **#15 Random page!**: pull only book formats (no changelog or crash-log texts), and never put the book on the Home's Continue Reading card unless it is later opened by hand from the Library. **#15 Info**: the long-press Info shows the title and author twice; remove the duplicate.
* ✅ **Companion app (screenshot from kos25k, 2026-11-01)**: the file list shows what type each file is (its extension as a chip, since long names are cut) and the Up button's text wraps in Greek ("Πά νω"). Done in companion 0.5.0 (chip + icon by kind, one-line toolbar that scrolls); compiled, not yet run on a phone.
* ✅ **Companion app, from Lef**: an intro screen that explains what the app does (it must show on first start), an About entry in the three-dot menu with pills for the tech stack of the companion and of VaultInk, and VaultInk's full documentation inside the app as a helper (offline). Done in companion 0.5.0 (four-page intro, ⋮ menu with Intro/Help/About, docs bundled as assets at build time with search and a Kotlin Markdown reader); compiled and unit tested, not yet run on a phone.
* ✅ **Not done in 0.63.0, done now through files** (the web server cannot run next to an editor or a sync, so both go through a small file on the card that the phone uploads while File Transfer is open): a LiveSync sync from the phone (`/.vaultink/sync-request`; the companion's LiveSync card has **Sync when I leave File Transfer** when the status says `syncRequest`; the reader runs one sync at the wake after File Transfer and deletes the file) and typing into the reader from the phone (`/.vaultink/phone-text.txt`, up to 2000 bytes; **Type into the reader** at the bottom of the companion's Note tab, with an outbox fallback; the reader's next text-entry screen shows a **From phone** button that inserts it and deletes the file). Companion side built and unit tested, not yet run on a phone. Compressed Excalidraw drawings (`compressed-json`, LZ-string): ⏳.
* ✅ Closed after kos25k tested on a real device: #9, #16 (his router), #18, #20, #22, #24. Still open and waiting for him: #19 (needs a close photo of a gap), #1 (separate contrast screen: fine or inline?).
* ⏳ Needs hardware, cannot be settled here: VaultEUC on a real wheel, Bluetooth keyboard typing with a real keyboard, the XTCH refresh choice.

## Asked by Lef, for a later release (2026-11-16)

* 💤 Dice roller: a history of the last rolls (what was rolled and the result), kept until the
  roller is closed or saved on the card, and an animation while rolling that lasts at least 1 to
  1.5 seconds before the result shows (e-ink: a few fast partial refreshes of tumbling dice faces).

## 0.80.0 (2026-12-19)

* ✅ (0.80.0; checked by kos25k on his X3) X3/X4: the debug log no longer takes 64 KB and file transfer refuses instead of crashing when memory is short; held Up/Down steps one item per 500 ms (#35); All | Books only takes the button focus (#39).
* ✅ (0.80.0; computer tests and builds only) The Recent sort bar takes the button focus after All | Books only (#39); `backShortToFileBrowser` is now a choice: short Back in a book goes 0 Home, 1 file browser, 2 Library (#37; old 0/1 keep their meaning).
* ✅ (0.80.0; computer tests and builds only) CrossPoint batch 1: #4263, #3956, #3813, #4587, #4659, #4633, #4507, #3806, #4295, #4254, #4329, #4432, #4410, #4444, #4306, #4512, #4472, #4643, #4442, #4431, and #4288, #4286 (web server heap). Section and book caches bumped. Batch 2 (memory) and batch 3 (SDK rebase, TLS) come later.
* 💤 One lock around every I2C user on the shared bus (gyro poll in the main loop, battery gauge in the render task, clock): Arduino's TwoWire unlocks before `read()`, so two tasks can in theory mix up a reading. Never seen on a device; needs its own change and a device test.
* ✅ (not released; tested on a computer against a real CouchDB 3.5.3, not on a reader) LiveSync makes no conflict copy when the server already has the same text as the note here (the same edit on both sides, or a send whose answer was lost). Known limit: a send whose answer was lost, then another edit before the next sync, still leaves a conflict copy with the earlier text; nothing is lost.
* ✅ (not released; tested on a computer against a real CouchDB 3.5.3, not on a reader) LiveSync asks for the database's version and salt before it sends: after a passphrase change on the server, notes in the old key no longer get into the new database. A power cut while the sync state is replaced no longer leaves later edits unsent, and a note that lost its revision is asked for alone, not with a whole pull.
* 💤 LiveSync: a note edited or added on the SD card by a computer (card reader, USB drive) is not on the list of changes: it is not sent, and a later change of the same note on the server replaces it without a copy. Needs a record of what the last sync wrote (size and date, or a hash), and every writer in the firmware has to keep it. docs/livesync.md warns about it.
* ✅ (not released; computer tests and builds only) Long-Press Button Behavior has Turn Pages: pages keep turning while a page button is held, every 0.1 to 1 s (Held Page Turn Interval), side and front buttons (kos25k #43). The screen sets the real limit: a turn that comes while a page is being drawn is left out.
* ✅ (not released; computer tests and builds only) Files the reader writes on the SD card carry the real date and time, debug logs and crash files too (kos25k #41). /crash_report.txt itself is written before the time zone is loaded, so its time is UTC; the copy in /debug has the local time.
* ✅ (not released; computer tests and builds only) Tilt Gesture for IMU boards: tilt sideways, twist like a steering wheel (gyro Z), or either; sensitivity, direction and Inverted apply to all (kos25k #46). Clockwise = next page comes from the axis mapping, not felt on a device yet.
* ✅ (not released; computer tests and builds only) Battery current in mA in the reader status bar, off by default, BQ27220 boards (X3) only (kos25k #49).
* ✅ (0.80.4; computer tests and builds only) Tilt Sensitivity (400/270/180/120 deg/s, 270 = old fixed value) and Tilt Turns (both / next only / previous only) for IMU boards (kos25k #46). Thresholds other than 270 not felt on a device.
* ✅ (0.80.3; computer tests and builds only) Battery page: BQ27220 Current() (0x0C, instant, 5 mA deadband) in mA on the X3 (kos25k #45, follows #40). No sleep µA: nothing reads the gauge while asleep, 1 mA steps.
* ✅ (0.80.2; computer tests and builds only) Single font download frees the font list when the heap is under the TLS limit, then fetches it again: on kos25k's X3, 0.80.1 logged `Low heap for download (33656 free, 24564 max block)` (#36). Bulk download/update still keep the list.
* ✅ (0.80.1; computer tests and builds only) Font manifest streamed one family at a time (CrossPoint #4695, `FontManifestReader`): on kos25k's X3, 0.80.0 logged `Manifest parse error: NoMemory` (#36). Taken out of batch 2.
* Open: #38 washed-out text on the X3 went away with Text Anti-Aliasing off; the X3 default is unchanged.

## Taken from CrossPoint 2.0.0 (2026-11-18, not released yet)

Five upstream changes ported by hand (no shared history). Host tests pass and `x4pro-dev` builds;
none of it has run on a reader.

* ✅ CrossPoint #4213: the wolfSSL debug trace is compiled out (`scripts/patch_wolfssl.py`), unless
  a build sets `FREEINK_WOLFSSL_DEBUG` for all sources. `x4pro-dev` flash use went from 7,327,914 to
  7,292,338 bytes (35,576 less).
* ✅ CrossPoint #4165: the OPDS crash on the book details screen. The browser changes its entries,
  rows and SD font caches under the render lock; the details page keeps its properties off the
  render task's stack.
* ✅ CrossPoint #4250: the library list's page log and the dictionary's heap query are built only
  when debug logs are (`LOG_LEVEL >= 2`). No change for `x4pro` and `x4pro-dev`, which have them.
* ✅ CrossPoint #4214: `scripts/patch_pioarduino_cache.py` rebuilds the Arduino core when
  `custom_component_add` or `custom_component_remove` change; the CI cache keys include the script.
  Only for builds with `custom_sdkconfig`; `x4pro-dev` asks for none, so nothing was rebuilt here.
* ✅ CrossPoint #3826: a dictionary lookup in a `.dict.dz` file takes its 32 KB inflate window as
  four 8 KB blocks, so it no longer needs one free 32 KB block (`lib/uzlib`, `lib/InflateReader`,
  `src/util/DictZip.cpp`). EPUB unzip uses the same inflate code with one block, as before. New host
  test `test/inflate_reader` (needs zlib). Still to do: a dictionary lookup and an EPUB open on a
  reader.

## Next (reviewed by Gemini and Grok, 2026-10-30)

In this order, each also listed in its phase below:

1. kos25k #18: ✅ 0.36.0 Authors as folders and the book menu on every tab. ✅ 0.56.0 a Folders tab
   (one row per card folder, books bucketed by the index's folder id), then
   tab order (needs tab ids split from tab positions first; maybe only a default tab).
2. kos25k #17: a home button in the status bar, between the time and the battery, on every screen.
3. 1c.2: ✅ 0.36.1 XTCH pages drawn byte-wise; the refresh choice needs the device.
   1c.3: ✅ 0.39.0 CBZ reader v1; ✅ 0.40.0 chapters, cover; ✅ 0.53.0 page cache, next page
   prepared ahead, PNG up to 24 MP.
4. 1c.1: ✅ Share to VaultInk from other apps into /Comics (companion-0.3.0). Still to check: name
   clash, full card, dropped Wi-Fi.
5. ✅ companion-0.3.0 (share to the reader, Not now, update check without a reader).
   ✅ companion-0.4.0, the outbox (notes and shares kept on the phone until the reader is found).
6. Phase 1 leftovers: ✅ 0.47.0 heading anchors in the index (search opens at the heading); ✅ 0.53.0 block ids too; ✅ 0.50.0 checkbox glyphs for tasks (✅ 0.36.2: a note
   rebuilt when an embedded note changes; ✅ 0.37.0: recent notes in the Vaults screen).
7. Phase 4 leftover: ✅ 0.38.0 links rewritten when a note is renamed (wiki-links).

✅ 0.59.0: kos25k #24 Search word settings (Settings > Reader > Search word), partial/exact match, gear in Search in Book, longer result lines, arrows further apart; #6 Info (size, modified date/time) on every file and folder in Browse Files; Sudoku, a built-in game in Home > Plugins (lib/Sudoku).
✅ 0.63.0: dice seed from the date/time + battery percent + battery voltage + the chip's generator; Focus timer and Habits (Home > Plugins); Excalidraw viewer (.excalidraw and .excalidraw.md, uncompressed); Bluetooth keyboard typing (off by default, untested with a keyboard); companion 0.5.0 built, not released (LiveSync status, Keep Takeout importer). Open: sync from the phone and typing from the phone (the web server cannot run next to a sync or an editor), compressed Excalidraw, a real keyboard test.
✅ 0.62.0: VaultEUC (lib/Euc protocols for Begode, Veteran, KingSong, InMotion V1/V2, Ninebot S/E/Z, VESC with a fake wheel for each; src/euc Bluetooth client; VaultEucActivity; docs/vaulteuc.md); kos25k #24 gear on the keyboard screen, Search range in the gear, fuller result lines. Open: everything needs a real wheel (protocol points marked UNVERIFIED, InMotion V13/V14 handshake); after 0.62.0 the GitHub page and site get a refactor with new screenshots.
✅ 0.61.0: Dice roller (lib/Dice engine, DiceActivity, second built-in row of Home > Plugins: polyhedral with advantage/keep/explode, oWoD, V5 with Willpower reroll and Rouse, CoD, Fate, PbtA, Blades, CoC, Shadowrun, Savage Worlds, Year Zero, Cyberpunk Red); Library tab order (Settings > Library > Tab order); Random page! also for CBZ, XTC and PDF; percent in the Author tab; HomeRows saved only 32 bits; upload end with a hung-up client. Still open: the XTCH refresh choice (needs the device); the contrast slider stays a separate screen.
✅ 0.60.0: kos25k #15 Recent tab ↑%/↓% sorts and percent beside the author, "Random page!" home item (off by default); #1 paper contrast slider with a preview of every background; after-update home showing the CrossPoint home (the companion QR skipped the home set-up); #9 the What's New note is no longer put in the recents or on the home card; #18 Settings > Library > Open on tab (the default tab; reordering the tabs is not done); #24 the gear at the right edge and result lines that fill the row; Search in Book starts at the current chapter, shows the last result again for the same words, and has an opt-in per-book trigram index (Settings > Reader > Search word > Index books).
✅ 0.58.1: crash fix (kos25k #24): Back on the Search in Book keyboard with no query gave a result with no data and std::get aborted; now it cancels back to the reader menu, and the handler checks with get_if. Crash logs say "VaultInk version".
✅ 0.58.0: kos25k #18 Library format filter (gear in the header, Settings > Library, PDFs listed in the Library, index format 3); #24 Search in Book shows the words on the page with previous/next/return/stay-here bar, no progress saved while looking, range and More-menu settings; #20 battery drain per hour asleep and awake from a sleep/wake log (per-app drain cannot be measured).
✅ 0.57.0: kos25k #24 follow-up: Search in Book reads each chapter's text directly (ChapterTextSearcher, no layout, 50 ms steps, Back at once, hits as found); #22: the corner lock screen shows only "Locked" and the owner lines.
✅ 0.56.0: Folders tab in the Library (kos25k #18); PDF as text: AES-256 files with an empty password, three and four columns, fonts with no text map are never read as garbage; reading stats part 2 (streaks, finished books, read days on the calendar); LiveSync push for the newer id scheme (idDerivationVersion 1) and the right id for names starting with an underscore. Cut from this release: tables in PDFs, covers built when idle, the SD-card language loader (the compiled-in language tables are 482 KB of flash, about 5.8% of the app slot; a loader only pays if languages leave the firmware, which changes how releases are packed).
✅ 0.55.0: kos25k #24 Search in Book (reading menu, case-insensitive, hits with their page, one search per word or phrase; chapters are laid out on the first search); #22 follow-up: owner lines under the PIN dots and the corner text, the top-edge light panel is off while locked.
✅ 0.54.0: Flashcards from vault notes (Phase 10); PDFs read as text (Phase 7); the Lock Screen page with owner name and phone, owner on the sleep screen, the home card with long titles (kos25k #22, #21, #14); Join With Next Line in the editor; Markdown links rewritten on rename; CBZ landscape spreads as two halves and a progress bar with chapter ticks (caches from 0.53.0 rebuilt once). Release notes must stay under ~1.9 KB (the device drops longer ones). Nothing of it has run on a device yet.
✅ 0.53.0 (with companion-0.4.0): the companion's outbox; CBZ page cache and PNG pages over 8 MP; block ids in search.
✅ 0.52.0: reading time saved when a book is left (not only at sleep); lock options (after, corner, hold); arrows and task boxes in every built-in font.
✅ 0.51.0: kos25k #23 reading statistics sleep screen (reading log on the card, times, last 3 books, month calendar).
✅ 0.50.0: tasks as real ☐ / ☑ boxes in notes (built-in fonts).
✅ 0.49.0: kos25k #22 lock screen: 4-digit PIN or a long press on a corner, after 30 minutes asleep.
✅ 0.48.0: kos25k #6 New folder from a long press on blank space; #8 phone photos (JPEG up to 50 MP), Gallery refresh, chosen folders.
✅ 0.47.0: search finds headings, `Note > Heading`, and opens the note at that heading.
✅ 0.46.0: kos25k #9 the release notes before an OTA update, scrolling, with Update always on screen.
✅ 0.45.0: kos25k #8 Gallery filter (all, PNG, vault pictures), #6 New folder in an empty folder.
✅ 0.44.0: kos25k #14 Favourites home row + Home Screen Items (hide rows), #20 Battery page (CW2017: charge,
voltage, charging, temperature; no cycles/health/limit on this chip).
✅ 0.41.0: kos25k #17 home button in the header strip (0.42.0: wider tap area, slips count), #21 PNG as the sleep picture (crop or fit).
kos25k #20 battery: no charger chip the firmware can drive (CW2017 gauge only), so no charge limit;
health/cycles depend on the CW2017 datasheet (to check); sleep-screen percent while charging would
need timed wakes. Waiting on kos25k: #16 (File Transfer address not found, 0.35.3) and #19
(justified text like KOReader; his photo compares a much wider screen, asked for a close-up). Device-only: the dimmer, LiveSync certificates
and PBKDF2 timing, the hardware checklist. Reading statistics: ✅ 0.51.0 the first part (#23, a reading log and the stats sleep screen).

## 🚧 Phase 0 - Setup

**Goal:** a VaultInk build that runs, with the project name, docs and update channel in place.

* ✅ Fork from CrossPoint `develop` (116195b4).
* ✅ Specs, roadmap and scope written.
* ✅ NOTICE (CrossPoint copyright kept, third-party licences).
* ✅ README rebuilt as VaultInk, with simulator screenshots and an honest feature list.
* ✅ Rename to VaultInk (USB names, version 0.1.0, boot and sleep screens, web UI).
* ✅ OTA update check pointed at Somnius/VaultInk releases (`vaultink-<version>-x4pro.bin`, tags
  without "v").
* ✅ Simulator build with `-DSIMULATOR_DEVICE_X4_PRO` (touch).
* ✅ CI and release workflows for `x4pro` firmware and simulator only; issue templates for VaultInk.
* ✅ Language list puts English and Ελληνικά first (0.8.1; Greek was 12th, below the first screen,
  and a tester missed it).
* ✅ Greek UI strings. ⏳ Lef reviews the strings written for VaultInk.
* ✅ Greek monotonic and polytonic in the UI fonts and hyphenation.
* ✅ "Updating for new version..." message when a book's cache is rebuilt after an update.
* ✅ VaultInk logo (open book with a V) on boot, sleep and the web UI.
* ✅ Public repo Somnius/VaultInk, history starting from an import of CrossPoint (credited in the
  first commit, LICENSE and NOTICE); CrossPoint's agent, governance and contributing files left out.
* ✅ About screen: logo, what VaultInk is based on (CrossPoint Reader, FreeInk SDK, ideas from
  CrossNext and KOReader SimpleUI), thanks to kos25k for testing.
* ✅ Welcome guide on the first start (five pages with pictures), again once after an update that
  changes it (switch in Settings → System), and any time from Settings → System → Welcome Guide.
* ✅ README: the welcome guide's pages as illustrated instructions.
* ✅ Translation guide (`docs/translating.md`), a GitHub issue form to request a language, and
  `scripts/i18n_status.py` to see what each language is missing.
* ✅ Web installer on GitHub Pages (somnius.github.io/VaultInk): ESP Web Tools 10.4.0; the page and
  the locally built full image are pushed to the `gh-pages` branch (nothing is built on GitHub) (release
  assets have no CORS headers). Marked as a test build; the button unlocks after ticking "I
  understand this is untested". ✅ Device picker (0.8.0); X4 Pro steps (0.8.1): back up the
  SD card, put the app bin (not factory) on it, boot mode (Power + both page buttons, from Lef),
  what erasing wipes; X4/X3 pointed to CrossPoint until 0.79.0 (see below).
* ✅ (0.79.1, computer tests and builds only, not tried on a device) Vault fixes: emoji left out of shown names (no diamond), Bases/Dataview blocks as one placeholder line, Home in a note opens the vault's home note (Homepage plugin, Home.md, index.md, else the vault folder), the VaultInk Continue Reading card resumes the last note, reopening a note keeps its page. Open: the huge justified gap seen in a note; a host test with the same shape shows total-fit keeps it small (28 px against 144 px line by line), so the cause on the reader is still unknown. Known limits: a Bases/Dataview block inside a quote or callout still shows as code, an unclosed one hides the rest of the note (as in Obsidian); the placeholder's language is cached with the note until it rebuilds; drop caps don't skip emoji format marks.
* ✅ X3 and X4 (0.79.0): the ESP32-C3 build (`gh_release`, `vaultink-<ver>-x3-x4.bin`) fits after
  `-DOMIT_FONTS` (Noto Sans 14 pt only, 6.31 of 6.55 MB); `Wire1` only where the chip has two I2C
  buses; the install page offers it (ESP32-C3 entry in manifest.json). Run on an X3 by one tester (kos25k) since 0.80.0; no run on an X4 reported yet.
  Building it locally needs `scripts/build_c3.sh` (platform 55.03.311 wants tool-scons 4.8.1 but
  PlatformIO 6.2 runs 4.11.1, and with custom_sdkconfig the platform deletes it mid-build).
  Known limit: the host tests are built with all four sizes; the 14 pt-only path has no host test.
* ✅ Fix: CrossPoint's `release.yml` was still building firmware on GitHub for every published
  release and replacing the locally built OTA file (`--clobber`). Found on 0.8.5; that run was
  cancelled before it uploaded. Removed `release.yml` and `release_candidate.yml`; local builds put
  back on 0.5.0 and 0.8.2–0.8.5. The GitHub-built OTA files on 0.6.0–0.8.1 were deleted (no local
  copy of those; OTA only ever takes the latest release).
* ✅ Test builds 0.2.0 to 0.9.0 published (web installer and GitHub releases, marked untested); the
  deploy script makes the release too, so the device's update check sees each one.
* ✅ Device testing, by kos25k (X4 Pro, UC8279 display controller, GT911 touch): 0.7.0 booted with
  menus and quick settings working; every release from 0.8.2 to 0.8.10 tested on his reader. The bugs
  he found (language list, paper tile rotating the book, faded pages with backgrounds, the /.fonts
  move, off-screen option lists, menu ghosts, Greek hyphenation gaps) are fixed in those releases.
  The dimmer-light try (0.8.11) failed on his device and was withdrawn.
* ⏳ First hardware-tested release, once the X4 Pro arrives and passes the hardware checks below.

## 🚧 Phase 1 - Vault reader

**Goal:** open a real vault from the SD card and read it like in Obsidian.

* ✅ Bigger app slots: `spiffs` partition dropped (nothing used it), 7.94 MiB per slot
  (`partitions_vaultink.csv`). Firmware now uses 71% of a slot (0.8.0). Done before the first test build,
  so nobody needs an extra USB flash.
* ✅ Home: **Vaults** right after **Books**; vault picker (`/Vaults/*`; until 2026-11-15 also top-level folders with
  `.obsidian`), each vault opens in the folder browser. ✅ (0.37.0) Recent notes: the last five vault notes read, under the vaults in the picker. ⏳ Greek path checks on device.
* ✅ Continue card covers vault notes too (no longer: vaults are not books, see the entry of 2026-11-15); ✅ each vault remembers its last note (0.9.0): the picker
  shows "Last: <note>" and opening the vault lands on it, selected in its folder.
* ✅ Settings: a Vaults group (0.9.0), under Reading: Open Vault at Last Note, Rebuild Search Index.
* 🚧 `lib/Vault`: Markdown parser. Done: `MarkdownToHtml` (headings, emphasis, highlight, strike,
  code, lists, tasks, quotes, callouts, tables, rules, frontmatter and comments hidden, block ids,
  wikilinks, Markdown and bare links, image embeds), 17 host tests, wired into the reader's `.md`
  path so notes render with the book reader. ✅ Links between notes (Obsidian resolution,
  headings, same-note jumps, Back through 16 notes, "Note not found") and embedded images found
  anywhere in the vault. ✅ Greek and polytonic in the built-in reading font, so notes and books
  read Greek without an SD font. ✅ (0.8.0) Nested lists indented, numbered lists keep their first
  number (`<ol start>`, EPUBs too), lists inside quotes, quotes indented, footnotes (raised number
  that links to the note's footnote), note embeds `![[Note]]` on their own line (the note's text
  under its title, one level, up to 32 KB). ✅ (0.10.0) Heading and block embeds:
  `![[Note#Heading]]` shows that heading's section, `![[Note#^id]]` the list item or paragraph
  with that block id (the whole note when the anchor isn't found). ✅ (0.36.2) A note is rebuilt when a note it embeds
  changes (its size, like the note itself). ✅ (0.50.0) Tasks show as real boxes ☐ / ☑ in the built-in
  fonts (Noto Sans Symbols 2 glyphs added to every size); an SD-card font keeps `[ ]` / `[x]`. ✅ (0.18.0) Image
  sizes `![[pic.png|300]]` are honoured on the device (the width also goes in as CSS, which
  the layout reads). ✅ (0.13.0) `==highlight==` is a light gray band behind the text
  (like Kindle and Kobo), not an underline, so it doesn't look like a link or cut descenders.
  ✅ (0.14.0) Settings → Vaults → Highlight style: Light gray (default), Inverted (white on black),
  Dark gray (white on a dark gray band, shaded by the anti-aliasing passes; black when text
  anti-aliasing is off). ✅ (0.11.0)
  Callouts are a framed box with the title in bold.
* Note reader with links, back stack, image and note embeds, block refs.
* 🚧 Index on SD, incremental, for vaults of 60 MB and more. ✅ Search index per vault (title,
  aliases, tags, outgoing links, words), updated by size and modification time. ✅ (0.9.1) Links,
  images and note embeds are found from the index's file list, so they don't scan the SD card
  (the scan is the fallback for files added since the last index update). ✅ (0.47.0) Headings stored: a
  search match in a heading opens the note there. ✅ (0.53.0) Block ids `^id`: searching for one
  opens the note at that block. ✅ (0.75.0, checked on a real X4 Pro in a developer build) An
  unchanged vault costs one walk of its folders (a fingerprint in `state.txt`): no note is opened
  and the index isn't rewritten; Search shows the keyboard first.
* 🚧 Search: ✅ Search row on home, all vaults at once, Greek and accent folding, tags and aliases,
  exact words ranked first. ✅ Greek on-screen keyboard (with English, switched by the globe
  key; offered to the FreeInk SDK upstream). ✅ Backlinks: More → Backlinks in a note lists the
  notes that link to it; Back from one returns to the note (0.7.0).

**Done when:** synthetic test vaults pass the host tests, and Lef's own vaults (tested locally only,
never in the repo) open and render every feature they use (SPECS.md 5.1) in the simulator.
✅ (0.10.1, 2026-10-27) Lef's two own vaults were checked locally (contents never leave this machine):
every note converts, and all 3,376 links, 79 images, 7 note embeds and 126 heading/block anchors
resolve; the simulator indexes both (281 + 38 notes) and renders their notes. The check found one
bug, fixed in 0.10.1: link names with a dot ("Dr. Smith", titles ending in "…") were taken for
files with an extension. ✅ (0.13.0) A third vault too (a friend's, with Lef's OK): its partial-path links (`Folder/Note`
for a note several folders deeper) didn't resolve; they now match the end of any path, like
Obsidian (2,133 unresolved -> 92; left: links to folders and old Logseq paths). Canvases are Phase 2.

## 🚧 Phase 1b - New home, menus and reading stats

**Order:** the home and menu design comes first, before Phase 1's screens, so vault screens are
built once in the new style.

**Goal:** a home screen and menus that are clear to use on touch and buttons, not CrossPoint's
menus with a new name. Designed as screens first (simulator mock-ups), then built.

* ✅ Home with Books and Vaults first, then the rest, as the new default style.
* ✅ Settings grouped by task (Reading, Device).
* ✅ Search row on home.
* 🚧 Counts on the home rows: ✅ (0.12.0) Books ("128 books · recent reads", from the library index
  when it exists) and Vaults ("2 Obsidian vaults on the SD card"). ✅ (0.15.0) Settings rows show
  their current value, now also the sub-screens: Text Settings ("Noto Sans 14") and Language.
* Built as a new home style and made the default; CrossPoint's styles stay selectable for now.
* 🚧 Quick settings on CrossPoint's control centre (status-bar tap, top swipe or a bound button):
  done: Sleep / Transfer / Home tiles, book title and live progress over an EPUB, TXT or note
  (they share the EPUB reader), and ✅ (0.15.0) over an XTC book. ✅ Sync tile (0.21.0, Phase 3).
* ⏳ Dimmer lowest light (kos25k): tried in 0.8.11 as 11-bit PWM at 25 kHz; on his device the light
  then neither changed nor switched off, so 0.8.11 was withdrawn and reverted. Next: find why the
  11-bit LEDC setup fails on the device (clock source / ledcAttach result) before trying again.
* ✅ One menu at a time (0.8.10, kos25k's idea): the quick-settings swipe/tap does nothing while the
  reading toolbar, one of its panels, an option list or the classic reading menu is open, so two
  menus never stack and leave ghosts of each other.
* ✅ Fix (0.8.9, kos25k's video, UC8279): closing the reading toolbar left a faint copy of it on the
  page (0.8.7 made the quick-settings case clear with a swipe, not this one). On UC8279 the page
  redraw after the toolbar closes now uses a Half cleanup refresh. Tested by kos25k.
* ✅ Fix (0.8.7, kos25k on UC8279, photos): after quick settings closed, a faint image of the panel
  stayed on the glass and showed under the reading menu until a sleep/wake. Closing quick settings
  now hands a Half cleanup refresh to the screen underneath, and anti-aliased pages now honour such
  a promoted refresh too (they ignored it, so the refresh tile didn't clean them either). Tested by
  kos25k.
* ✅ Hyphenation switch in the reading toolbar's Text panel (0.8.6, kos25k), so it can change
  while reading; before it was only in Settings.
* ✅ Fix (0.8.5, kos25k, from his video): option lists taller than the screen ran off the top
  (margins 0/1/2, and the in-book font sizes 8/9 with a .ttf were out of reach; it looked like a
  freeze). The popup now shows what fits around the current choice and pages through the rest with
  a "· · ·" row (tap) or the buttons.
* ✅ Fix (0.8.4, kos25k): the Wi-Fi file manager refused to move fonts into `/.fonts` ("Cannot move
  into protected folder": every dot folder counted as protected). `/.fonts` is allowed now.
* ✅ Screen margins down to 0 (kos25k): 0..40 px; the reader's margin list offers 0, 1, 2, 3, 4,
  5, 6, 8, 10, 12, 15, 20..40 (the list holds 16). Default stays 5.
* ✅ Fuller lines with Greek hyphenation (0.8.8, kos25k): Greek used the TeX default minima 2/2,
  which drop every break next to a one-letter syllable (ά-νε-μος, ι-δέ-α, ω-ραί-α); on 19 sample
  words that was 17 lost breaks. Greek and polytonic now use babel-greek's 1/1. Trade-off: a single
  letter can end a line (ε-νώ); can be limited to 2/1 if that reads badly. ✅ Font sizes
  in 1 pt steps work with a .ttf on the SD card (8..22 pt, confirmed by kos25k); the built-in font
  has 12/14/16/18.
* ✅ Fix (0.8.3, found by kos25k on a UC8279 X4 Pro): with a page background on, the text
  anti-aliasing pass faded the whole page, text included. AA is now skipped while a background is
  on (with AA off he saw the page stay sharp). Tested by kos25k.
* ✅ Fix (0.8.2, reported by kos25k on the device): taps on the paper tile could land on the rotate
  tile above it and turn the book upside down. Unlabelled tiles now answer only on their circle,
  and the rows are further apart.
* ✅ Page backgrounds (kos25k's idea, mostly for fun): plain, paper, sandpaper, papyrus soft/medium/
  hard, cloudy papyrus (0.30.0, #1), toilet paper, kitchen paper, bath towel. In Settings → Reader and as a quick-settings tile.
  EPUB and notes only for now; XTC pages are pre-rendered. Ideas for more: parchment, linen,
  graph paper, kraft, newsprint, rice paper, cardboard, denim.
* ✅ (0.20.0, kos25k's issues #1-#6) Settings → Reader → Paper Button Cycle picks which
  backgrounds the quick-settings tile steps through. Battery percent on the sleep screen
  (Settings → Display → Battery on Sleep Screen, on by default). Line spacing in ten levels, 1 to
  10 (1 packs the lines tight, 10 is the old Extra wide; old settings keep their spacing); level 0,
  no space between lines, added in 0.30.0 (#4 follow-up).
  Settings → Reader → Hide Status Bar gives its room to the text (no tap toggle: every change
  lays the chapter out again). Hyphenation is on by default, since justified lines without it get
  wide word gaps. The file browser's long-press menu adds Move, Copy (files and folders, through
  a folder picker), New folder and folder rename. Since 0.35.1 a moved or renamed folder carries
  its books' progress too (and the web page and WebDAV keep it for files and folders). Details: docs/reading-and-files.md. Reviewed by Gemini
  and Grok (design and diff); tested in the simulator, not yet on the device.
* ✅ (0.24.0, kos25k #2, #7-#10) Battery % above the logo on the default sleep screen; Extract here
  for .zip files (zip-slip safe, cleanup on failure); What's New after an update (CHANGELOG.md
  built from the GitHub releases by scripts/gen_changelog.sh, the newest 12 embedded by
  scripts/embed_changelog.py); Gallery (Home → Gallery, or a folder's Open as gallery; pixel-cache
  thumbnails; from 0.30.0 also on the CrossPoint list-menu home styles, #8 follow-up); Even Word Gaps (justified lines stretch gaps by at most half a space, else ragged).
  Reviewed by Gemini and Grok; tested in the simulator.
* ✅ Favourites (0.31.0, kos25k #14): a fourth Library tab, books added from the reading menu or the
  Recent long-press; the store follows renames/moves/deletes; content-width tabs so four labels fit
  (Greek too). From #14 not done: the 3x2 home grid and 1-6 covers (they rework CrossPoint's old
  home styles), sort by progress, a favourites slot on the home.
* ✅ Home row order (0.32.0, #14): Settings → Display → Home Screen Rows, tap a row then where it
  goes; stored as packed row ids with a repair rule (util/HomeRowOrder.h, host-tested). The Greek
  string table was full (15-bit offsets), so offsets are now stored halved: 64 KB per language.
* ✅ Settings search (0.33.0, kos25k #13): settings by name (folded like the vault search), each
  result opens its section on that row; a last row searches the notes for the same words. Not done
  from #13: searching every file on the card (no file index; a full scan per search is too slow),
  category icons (the section name is shown instead), and "device storage" (the X4 Pro has none).
* ✅ kos25k #15 (planned with Fable, reviewed by Gemini and Grok):
  * ✅ Fixed in 0.33.1: in a vault note opened from a folder, the left-edge swipe (Back on the
    X4 Pro) was ignored by the reader and turned to the previous page (reproduced in the
    simulator). In notes the swipe now runs the same Back as the header arrow; books keep it as
    previous page.
  * ✅ 0.35.0: Book info on long-press: a popup with title, author, file name, size, progress and favourite
    (blank fields left out), from the file browser's long-press menu, the Library menus and the
    home's Continue card.
  * ✅ 0.35.0: Books without notes in the Library: an All | Books only switch on the Library screen, applied to every
    tab, instead of a two-line board under Recent (that tap already flips the sort).
* ✅ (0.27.0, kos25k #12 and #10) The reader's Text panel has every layout setting (Even Word
  Gaps, word and character spacing, margin, indentation added; one shared list of choices in
  src/util/TextOptions.h); a Library tile in quick settings away from a book; Even Word Gaps has
  Slight (half a space) and Medium (one space). Words are never split outside syllables: kos25k
  asked to fill the ragged lines by breaking words anywhere, which would read wrong in Greek.
* ✅ (0.26.0, kos25k #11) The book card at the top of quick settings: tap → library (a note: its
  folder), long press → home. No extra library icon: the whole card is the touch target.
* ✅ (0.25.0) Tap Zones → Corners only (off by default): taps turn pages only in the four corners
  (kos25k pointed at another reader doing it; also meant for future boards with few buttons).
* Looked at (kos25k, justified Greek with wide gaps): with hyphenation on, lines are filled one at
  a time; an optimal-fit breaker that also weighs every hyphenation point (designed with Gemini and
  Grok, tried in the simulator) gave the same lines on his paragraph, so it was not shipped. The
  loose lines come from long words next to short unbreakable ones ("για"); left alignment avoids
  them. A gap cap would leave ragged lines inside justified text, which CrossPoint removed on
  purpose. Open: a "max gap" option if readers want it.
* ✅ 0.35.1 (from 0.20.0): book state follows a moved or renamed folder (caches, bookmarks,
  clippings, recent books, favourites; the vault index rebuilds on its own). To do: check the sleep-screen percent over covers on the device.
* ✅ Reader menu: CrossPoint's toolbar sheet (default on touch) kept; tool names added under the
  icons.
* ✅ Swipe down from the top for quick settings. ✅ Swipe up for the reading menu: CrossPoint's
  Settings → Controls → Show Reader Menu → Swipe Up (boards with a Home key, like the X4 Pro).
* Reading statistics on the device: ✅ time, sessions, ✅ 0.56.0 streaks, calendar and finished books on the sleep screen; notes count too (not done).
* Library speed: build covers when idle so key presses stay fast (planned for the device batch: the safe version is one cover per idle tick, timing needs a device).
* Greek name for the cover-grid style: Εξώφυλλα (done).
* Ideas taken from CrossNext (MIT) are credited in NOTICE.

* ✅ (0.17.0) Import a vault from a `.zip` on the web page (Files → Import Vault (.zip)):
  unpacked in the browser, sent into `/Vaults/<name>/`, never over an existing vault; folders
  right under `/Vaults` count as vaults without `.obsidian`. A demo vault (`demo-vault/`, notes
  in English and Greek, pictures, a canvas) for testers, attached to the releases as a zip.

## ⏳ Phase 1c - Comics and manga

**Goal:** read comics and manga comfortably on the X4 Pro. Conversion happens off the device, in
[Banana Comic Converter](https://seethroughme.github.io/Banana-Comic-Converter/) by u/curseofthebanana
(GitHub: seethroughme), a free browser tool (phone or computer, no AI) that cuts panels and repacks
them for small e-ink screens and outputs XTC, XTCH, EPUB and CBZ. It's an independent project; its
author agreed to VaultInk linking to it. VaultInk never converts on the device. Guide:
[docs/comics.md](docs/comics.md). Planned with Fable, reviewed by Gemini and Grok (2026-10-29).

What works already: XTC (1-bit) and XTCH (2-bit) open as books with chapters, progress and a cover
(0.33.2: chapter tables written 0-based, as the format description and the converter do, open on
the right page; CrossPoint read them as 1-based, so chapters started one page early);
EPUB comics show their pictures; the companion app's Files tab can upload any file to the card.

* ✅ Device QR (0.34.0): Settings → Library → Convert comics shows a QR code for the converter
  with a caption crediting its author.
* ⏳ **1c.1 Guide and flow (S).** docs/comics.md (which output to pick, splitting big files, where to
  put them), README/SPECS, a short line on the device's empty Library, the credit. Companion app: a
  "Convert a comic" entry that opens the converter in the phone's browser (not inside the app), and
  a share target for any file whose name ends in .xtc, .xtch, .epub or .cbz (by display name, since
  phones send content:// links without an extension) that uploads to /Comics with a progress bar.
  Defined cases: a name already on the card, the card full, Wi-Fi dropping mid-upload (the partial
  file is removed). Doesn't wait for the companion outbox.
* 🚧 **1c.2 XTCH page turns (M).** ✅ 0.36.1, the host part: a 480x800 XTCH page in Portrait goes
  into the frame buffer byte by byte (a panel row is one XTCH column, lib/GfxRenderer/XtchPlanes.h,
  host-tested against the per-pixel code; other sizes and orientations still draw per pixel). To do:
  time it and pick the refresh on the device. Planned as: a
  row/byte copy into the frame buffer instead of drawing every pixel in several passes (the XTC
  column order needs a transposing copy; host-tested against known pages), then the refresh: a FAST
  refresh is likely 1-bit and drops the grays until the next HALF, so XTCH may need a grayscale
  partial or a HALF on every page. The speed-up is testable on the host; the waveform choice and
  ghosting need the device. An optional FAST-only mode for 1-bit XTC with a manual full refresh.
* 🚧 **1c.3 CBZ reader (L).** ✅ 0.39.0 v1: lib/Cbz/CbzPages (host-tested page list: JPEG/PNG,
  natural order, junk skipped, folders as chapters) and CbzReaderActivity (page copied to the cache
  folder, drawn in grayscale like the picture viewer, progress kept; .cbz in the browser, Library,
  next-book and cache handling). ✅ 0.40.0 chapter list (folders), cover and progress on the home.
  ✅ 0.53.0 .pxc page cache (decoded once, next page prepared after the refresh, caches 3 pages
  away dropped), PNG cap 24 MP and rows up to 3072 px RGBA. ❌ Decoding straight from the zip is dropped: JPEGDEC and PNGdec seek in the file, which a Deflate stream can't do, and the temp page is already deleted once its .pxc exists. For people who copy raw CBZ files without converting. lib/Cbz
  (host-tested): JPEG/PNG entries only (WebP said not supported), natural sort (2 before 10),
  `__MACOSX`, `._*`, `Thumbs.db` skipped, entry names sanitised before any path join, one rule for
  flat and foldered zips (folders = chapters), ZIP64 / Deflate64 refused with a message. Pages
  are copied from the zip to a temp file (removed after decoding) and decoded by the existing streaming decoder, fitted to
  480x800 with grayscale dither, kept as 2-3 .pxc pixel caches in a fixed pool; one decode at a
  time; the next page is prepared only after the current refresh and .pxc write finish. Large scans
  are scaled while decoding instead of refused. v1 is fit-to-screen only (no half-page scrolling:
  it costs a refresh per half and fights the tap zones). Thumbnail from page 0 written once. .cbz
  in the file type checks, Library, file browser and reader. CBR (RAR) won't open: rezip it or run
  it through the converter.
* ✅ **1c.4 Manga order and covers (M).** ✅ 0.43.0: right to left per CBZ (ComicInfo.xml
  YesAndRightToLeft, or the toggle at the top of the CBZ menu, kept in rtl.bin), next/previous
  swapped; covers came in 0.40.0. ✅ landscape spreads: a page wider than tall is
  shown as two halves in reading order (right half first for manga), each cached as its own
  .pxc. ✅ chapter marks: pages fill the screen, so the bar with a tick per chapter
  sits at the top of the CBZ menu. The converter already asks for the reading direction
  (right-to-left or left-to-right) and orders the pages for it, so this is mainly for raw CBZ:
  right-to-left as a per-book flag that swaps what next and previous mean (taps, swipes and
  buttons), never reversing the file; off by default; set from ComicInfo.xml
  (`<Manga>YesAndRightToLeft</Manga>`) once the CBZ reader exists. Covers in the Library. Landscape spreads in raw CBZ: split left/right in reading order
  (later, with RTL).
* ❌ On-device conversion or panel detection, CBR/RAR, WebP.

Order: 1c.1 → 1c.2 (host part now, refresh tuning when the device arrives) → 1c.3 → 1c.4.

## 🚧 Phase 2 - Canvas, read only

* ✅ (0.16.0) Streaming `.canvas` reader (`lib/Vault/Canvas`, JSON Canvas 1.0): cards, groups,
  arrows with labels and ends, side anchors; card text stays in the file (offset and length) and
  only a 160-byte preview is kept, so long cards aren't dropped. Up to 2,000 nodes and 4,000
  edges. Lef's three canvases (51 to 106 nodes) parse in full.
* ✅ (0.16.0) Viewer: fits the canvas to the screen, pans (buttons, swipes), zooms in steps of 2
  up to 8x (Confirm; past 8x back to fit), tap a card to open it: a file card opens its note or
  image, a text card opens as a note, Back returns to the canvas at the same pan and zoom. Canvases show in the file
  browser, open from `[[Board.canvas]]` links, and a vault remembers one as its last note.
* ✅ (0.18.0) Coloured cards and groups are shaded light gray (one grey for Obsidian's six
  colours; black text stays readable), and a file card that points at a PNG or JPEG shows the
  picture fitted inside it.
* ✅ (0.18.0) On-screen zoom controls instead of pinch (the input layer has no two-finger
  events): a column at the bottom right, clear of the gesture edges, with +, the zoom level
  (Fit, 2×, 4×, 8×), − and Fit; zoom is around the screen centre, a tap on the column never
  opens the card under it, and every 5 zoom taps (and every Fit) a full refresh clears ghosts.
* ✅ (0.18.1) Back on screen, for boards without a Back key (X4 Pro, kos25k): « Back at the top
  of a note's More menu (previous note, else the note's folder) and a « button on top of the
  canvas controls. The left-edge swipe still works.
* To do: a low-detail frame while dragging (panning today jumps by button or swipe, so there is
  no drag to speed up yet).

## 🚧 Phase 3 - LiveSync pull

* ✅ Encryption pinned from the source and the real library's test vectors (E2EE V2, path
  obfuscation, Setup URI in both passphrase modes); `lib/LiveSync/LiveSyncCrypto` decrypts them
  (host tests). Local CouchDB 3.5 in Docker for testing (throwaway, `.work/couchdb`).
* ✅ Test data from the real thing: the official Self-hosted LiveSync CLI filled the local CouchDB
  from the demo vault (E2EE V2, path obfuscation, chunk size 60); a dump of it is the test
  fixture. `lib/LiveSync/LiveSyncPull` turns its docs back into all 13 files byte for byte
  (text and pictures), checks the remote version (refuses > 13 or unknown features), and fails
  cleanly with a wrong passphrase.
* ✅ The pull engine (`lib/LiveSync/LiveSyncEngine`, design reviewed by Gemini and Grok): version
  and salt checks, `_changes` in pages of ids only (deletes can't be filtered away), file docs and
  chunks by `_all_docs?keys=`, files through a temp file, deletes and renames to a trash folder,
  the id->path map and checkpoint saved only after a whole page. Host tests against the recorded
  database, and a local run against the live Docker CouchDB: a first pull, then an edit, a delete
  and a rename made through the official LiveSync CLI, all landed exactly.
* ✅ (0.19.0) On the device: the Setup URI is pasted on the web page (kept encrypted), the
  passphrase typed on the device (never stored), the vault key derived with a PBKDF2 that yields
  to the watchdog, the profile with its secrets obfuscated, Settings → Vaults → LiveSync with
  Finish setup, Sync now and Forget (docs/livesync.md). Checked end to end in the simulator against
  the Docker CouchDB: setup, then a pull into `/Vaults/vaultink-test` identical to the source.
* ✅ (0.21.0) Certificates checked by default: seven root certificates built in
  (`scripts/gen_ca_bundle.sh`), `ca.pem` replaces them, and a Check certificate switch. The
  FreeInk SDK's TLS client now checks the host name too (it only checked the chain before) and
  stops when a CA doesn't load. A quick-settings Sync tile (back to the book after the sync), and
  opt-in sync on wake every 6 or 24 hours over the saved Wi-Fi. Designs and diff reviewed by
  Gemini and Grok; tile and wake sync tested in the simulator against the Docker CouchDB.
  Certificate checking can't be tested in the simulator (its HTTPS client doesn't check), so
  it needs the device.
* ✅ (0.77.0; a Sync all of two vaults ran on a real X4 Pro 2026-11-16, the rest is computer tests) **More than one vault**: up to four LiveSync profiles, each a database
  into its own folder under `/Vaults` with a name you choose (spaces, capitals, hyphens), so `vtm`
  can be `/Vaults/Constantinople By Night`. `POST /api/livesync/setup` takes `vault` and `profile`,
  `GET /api/livesync/status` lists `profiles` (the old keys stay, for profile 1), the web page's
  LiveSync box has a vault folder field, and Settings → Vaults → LiveSync lists the profiles with
  Sync all; the tile, sync on wake and the sync request go through them one after the other. The
  old single profile moves to profile 1 by itself. Two profiles can't share a folder.
  `scripts/livesync_setup_uri.py` re-encrypts a Setup URI with a passphrase that is easier to type.
  After review: a folder's sync state carries the vault it belongs to (server, database, user),
  and a setup for another vault moves the old state aside (unsent notes list, revisions,
  checkpoint, trash) so one database's unsent notes never go into another, while the same vault
  set up again keeps everything; folder names compare without case in Latin with accents, Greek
  and Cyrillic too, and a profile keeps its saved spelling; Finish setup asks before the first
  sync into a folder that has files (`folderExists` on the web); a Setup URI for a vault already
  synced updates that profile; the status' top-level keys describe the first profile set up; a
  profile that can't be read counts as a failed sync; the move from one profile is retried; the
  script's `--out` makes a new private file (`--force` to replace).
  Computer tests (profile files, the web request, the script against the firmware's decryption)
  and builds only: **not run on a reader or in the simulator**, so Sync all with two real
  databases and the memory left for the second vault are still to be seen (docs/livesync.md).
* ✅ (0.77.0, written 2026-11-15; computer tests and builds; a later build with all the LiveSync fixes synced two vaults on a real X4 Pro 2026-11-16, this change was not checked on its own)
  Pictures and other big files in a LiveSync vault. A first pull on an X4 Pro stopped at the third
  file with "The server's answer could not be read (too big or not JSON)" after a 228 kB answer
  the server had sent whole. Found on a computer: the JSON library kept string lengths in 2 bytes
  and refuses a document with a string over 65,535 characters, which one piece of a picture
  passes; it now uses 4 bytes. Also: a file's pieces are fetched in batches sized for 1.5 MB per
  answer and written out batch by batch (before, all of a file's pieces sat in memory); an answer
  is capped at 2 MB and a cut-off one is no longer parsed; a file that can't be fetched or decoded
  is skipped with a reason in `/.vaultink/<id>/livesync/skipped.txt`, counted in the result line
  and tried again by the next sync, while a dead server or a refused login still stops the sync;
  every unusable answer is logged with its status, type, length, bytes read and the parser's
  error. See docs/livesync.md, "Big files, limits and skipped files". Whether this is what the
  reader hit is not confirmed until it runs there: the new log line names the error.
* ✅ (0.77.0, written 2026-11-15; computer tests and builds; a later build with all the LiveSync fixes synced two vaults on a real X4 Pro 2026-11-16, this change was not checked on its own)
  After the first pull on a reader (about 150 files in, then requests with no answer, then sleep):
  a request body is written until the socket has taken all of it, with a 30 s stall limit and a
  log line that says how many bytes went out (the shared HTTP code of every POST and PUT, and
  WebDAV uploads); a job that held the reader for 5 seconds or more restarts the sleep timer when
  it ends, so a long sync no longer ends in sleep; a batch of pieces whose answer is too big is
  asked again in halves down to one piece; more than 20 failed requests in a row stop the sync
  (before, every file was skipped and the sync said done); a full skip list (2000) stops it too
  (before, files past it were never asked for again). See docs/livesync.md, "Sending a request,
  and the screen staying on". The fault in the sending code is real, but these request bodies are
  under 1 KB, so it is **not known** whether it is what the reader hit: the new log lines will say.
* ✅ (0.77.0, written 2026-11-15; computer tests and builds; a later build with all the LiveSync fixes synced two vaults on a real X4 Pro 2026-11-16, this change was not checked on its own)
  LiveSync connections after an answer that was cut: the sync closes the connection itself when an
  answer was not read to its end (the shared HTTP code already did) and logs "connection closed
  after an unfinished answer"; the request code moved to `LiveSyncHttp.h` and runs in computer
  tests over the real HTTP client and fake sockets that count every open and close. A failed
  request logs the internal memory left. From a reader's log of that day: the two skipped pictures
  were one piece each with an answer over 2 MB (nothing to halve; needs streamed reading, cap
  unchanged), and the requests without an answer are **not explained** by a reused connection; the
  internal memory had been down to 536 bytes. See docs/livesync.md, "Sending a request, and the
  screen staying on".
  Also: a chunked answer is whole only when its last blank line was read (the shared HTTP code
  kept the connection after waiting 30 s for it, and the late bytes became the start of the next
  answer), a change list not read to its end is not applied, and the result screen tells a failed
  TLS handshake (certificate hint) from a server that could not be reached and from one that did
  not answer (English, Greek).
* ✅ (0.77.0, written 2026-11-16; computer tests and one x4pro-dev build; a later build with all the LiveSync fixes synced two vaults on a real X4 Pro 2026-11-16, this change was not checked on its own) LiveSync after a reader's log of a "Sync all" of two vaults: the internal memory fell
  to 4 KB in the first one. Found in the code: blocks of 64 bytes and less stayed in the internal
  memory during a sync, and the sync's two tables hold about 220 bytes of them for every file of
  the vault; now every block of a sync comes from the PSRAM. Whether that is all of it is **not
  known** (the vault's file count is not in the log); the log now has the free memory at every
  step. The buffer for one piece is taken once at three quarters of the largest free PSRAM block
  (three files were skipped because a piece was longer than its record suggested). Waits of 10
  seconds for a connection and for the start of an answer, a request sent twice at most: a silent
  server stops the sync after 30 seconds (one dead request had cost 168). The progress bar is
  drawn every 2.5 seconds at most. The requests without an answer are still **not explained**.
  See docs/livesync.md.
* ✅ (0.77.0, written 2026-11-16; computer tests and builds; a later build with all the LiveSync fixes synced two vaults on a real X4 Pro 2026-11-16, this change was not checked on its own)
  LiveSync after a reader's log with the internal memory fine (149 KB free) and requests still
  left without an answer after three pictures were skipped as too big. A picture stored as one
  piece: a request for one piece may get an answer up to half of the largest free PSRAM block
  (6 MB at most, 2 MB for batches as before); it is not parsed into a JSON document, the piece is
  decrypted and decoded inside the answer's own buffer, taken once at the size the file's record
  gives. Connections: the HTTP client stops both sockets on every close and counts its
  connections; the log has `LSY connect #N (new TLS session)` for each and `closed after an
  unfinished answer` / `closed after a request with no answer` for each close; a request that only
  reads is sent once more on a new connection before it counts as failed. No path that skips the
  close after a cut answer was found in the code, and the requests without an answer are still
  **not explained**. See docs/livesync.md, "Sending a request, and the screen staying on".
* To do (LiveSync): run the above on a reader (a picture of one piece over 2 MB; the connect and
  close lines when requests stop being answered); the in-place decryption on the reader's AES
  hardware; a piece over half of the free PSRAM still needs streamed reading.
* To do: timing the 310,000 rounds on the S3 (hardware); certificate checking on the device
  (Let's Encrypt server, self-signed with ca.pem, an IP address); the return to the book after
  a sync (the simulator doesn't replay that restart).

* Setup URI import, E2EE V2, path obfuscation.
* CouchDB `_changes` with checkpoints, chunk assembly, attachments on demand.
* Local Docker CouchDB test setup and decryption test vectors.
* Rough effort from research: 1-2 weeks, plus about 1 week for encryption. Not reliable until the
  encryption details are pinned with test vectors.

## ✅ Phase 4 - Editing and LiveSync push

* ✅ (0.22.0) 4a, designs reviewed by Gemini and Grok: tap a task box to tick it (the converter
  writes `task:<line>:<hash>` links, checked against the file before saving; works with touch
  controls off), new / rename / delete note from the reading menu (delete goes to the vault's
  `.trash`), saves through `.tmp` with recovery when the note opens, and a per-vault list of notes
  changed on the device that the LiveSync pull respects (conflict copies, no deletes). Host tests
  for the toggle and the pull; tick, new, rename and delete checked in the simulator.
* ✅ (0.22.0) Debug logs to `/debug` on the SD card, opt-in (docs/debug-logs.md), for the
  "screen turned on by itself" report from kos25k; every boot logs its wake and reset reason.
* ✅ (0.23.0) 4b, the line editor (designs and diff reviewed by Gemini and Grok): More → Edit
  note lists the source lines; Edit / Insert above / Insert below / Delete / Move up / Move down,
  Undo (20), Save. Every untouched line keeps its bytes, ending and the BOM (`lib/Vault/LineBuffer`,
  host tests); Save refuses when the note changed on the card since it was opened. Tested in the
  simulator: delete + save gave the exact bytes, an edit through the keyboard kept CRLF.
* ✅ (0.28.0) 4c, LiveSync push (write format pinned from the plugin source in
  .work/livesync-write-spec.md; design and diff reviewed by Gemini and Grok): chunk ids (xxh64 +
  the plugin's mixed hash, float semantics kept) and legacy note ids match every id in a CLI-made
  database; chunks via _bulk_docs, the note PUT on top of the last pulled _rev (revs.tsv), never
  over a newer server version (the pull keeps both, then both go up). Sync now = push, pull, push
  again after conflicts. Checked end to end in the simulator against the Docker CouchDB and the
  official LiveSync CLI (new, edit, stale edit refused, delete, conflict).
* ✅ (0.38.0) Links rewritten on rename, after asking (wiki-links that resolve to the note, not in
  code; util/LinkUpdate + lib/Vault/LinkRewrite, reviewed by Gemini and Grok).
* ✅ Markdown links `[text](Old.md)` are rewritten on rename too (`lib/Vault/LinkRewrite`, host-tested; not driven through the rename dialog in the simulator yet).
* ✅ Join With Next Line in the line menu (`LineBuffer::join`, host-tested, one Undo; checked in the simulator: two lines joined, Undo (1)). Later: split lines (needs a cursor, so a multi-line keyboard), a multi-line keyboard, push for vaults with
  no path obfuscation, a test against a real Obsidian install. ✅ 0.56.0: push for the newer id scheme (idDerivationVersion 1, host-tested against the plugin's own vectors; real Obsidian and the Docker end-to-end run still to do).
* Touch keyboard editor (English + Greek; the Greek layout is done, 0.5.0), atomic save, task toggles, new/rename/delete.
* Push with the plugin's chunker, conflict copies.
* Rough effort from research: 2-4 weeks for push.

## 💤 Phase 5 - Bluetooth keyboard

* BLE HID host (NimBLE), US and Greek layouts.
* Checked 2026-10-31: the FreeInk SDK's `BleKeyboardHost` already decodes keyboard reports into typed characters (`KeyEvent.ch`, printable ASCII; special keys apart), and
  `lib/BlePageTurner/src/Runtime.cpp` reads and throws them away (`drainRemote`, `pollEvent`). Nothing reaches `KeyboardEntryActivity`.
  Missing before a keyboard types: a typed-key queue from the runtime into the text entry screen, a radio that stays up outside the reader,
  a pairing flow for keyboards (they show a passkey to type on the keyboard; the SDK injects the passkey today), and the Greek layer (the SDK
  gives ASCII only: Greek needs the host layout table and the tonos dead key). All of that needs a keyboard in hand to try, so it waits for the device.
* Remote buttons on top of CrossPoint's BLE page turner (`lib/BlePageTurner`: up to 4 remotes,
  learned buttons, tap and hold): camera shutter remotes and page turners already work as BLE
  HID (volume / arrow keys). Add actions beyond page turns (open quick note, sync, home).
* Flic 2: pair directly in Flic's "Universal" (HID keyboard) mode, which needs no Flic app at
  run time; hold-to-repeat isn't supported by Flic in that mode. Or through a Flic Hub: a hub SDK
  package (JavaScript on the hub) sends clicks to VaultInk's web server on the LAN.
* Research and test list of other BLE buttons and remotes before claiming support.

## 🚧 Phase 6 - Android companion

**Goal:** an Android app that talks to the device over Wi-Fi through its web server (Bluetooth
comes with Phase 5). Kotlin, Android only. Guide: [docs/companion.md](docs/companion.md).

* ✅ In this repo, `companion/` (`com.lefteros.vaultink`), Kotlin + Compose, signed release APK.
  Its releases are tagged `companion-x.y.z` and never marked Latest.
* ✅ Finding the device: last address, `vaultink.local`, then mDNS (the device now announces
  `vaultink` and `_http._tcp`, since 0.29.0).
* ✅ Note tab: quick note into a vault folder, share target for text and pictures (pictures to
  `attachments/`, linked with `![[...]]`).
* ✅ Files tab: browse the whole card, upload and download with a progress bar, new folder,
  rename, move, delete.
* ✅ Settings tab: the device settings in one card per category, changed live.
* ✅ Device tab: address, version, in-app update check (GitHub `companion-*` releases). Replaced
  by the Home tab in companion 0.6.0.
* ✅ Light and dark look following the phone, status bar kept visible.
* ✅ English and Greek.
* ✅ First-start intro (what the app is, what the reader needs, the tabs), a clearer connect step,
  and a one-line hint on each tab; reviewed with Gemini and Grok.
* ✅ Simulator: deletes from the app got a garbled path (request arguments freed by the main loop
  while the handler ran on the simulator's server thread); fixed for simulator builds only.
* ✅ Firmware 0.29.0: notes uploaded, renamed, moved or deleted through the web
  server in `/Vaults` are marked changed for LiveSync; the OTA check ignores non-firmware tags.
* ⏳ Phone test of the intro, then a real X4 Pro over Wi-Fi when it arrives: mDNS, transfers and
  their progress bar at Wi-Fi speed; installing an app update once a second companion release exists.
* ✅ Released firmware 0.29.0 and `companion-0.1.0` (2026-10-29; the companion release is not
  marked Latest, and CI skips `companion-*` tags).
* ✅ `companion-0.2.0`: comics. Files → Convert a comic opens Banana Comic Converter inside the
  app (live site in a WebView); its blob: downloads are caught by an injected script and sent to
  `/Comics` on the reader or saved on the phone. Message channel limited to the converter's
  origin, other links open in the browser, an offline screen when the site can't be reached.
  Tested on a phone end to end against the simulator (converted, sent, opened in the reader).
* ✅ `companion-0.3.0` (2026-10-30): books and comics shared from other apps go to `/Books` or
  `/Comics` on the reader, with a progress bar; files it can't open or read are named, not dropped.
  "Not now" in the update dialog, and the app update check on the not-found screen too. Tested on a
  phone against the simulator (a share from the file manager); "Not now" waits for a newer release.
* ✅ `companion-0.4.0` (2026-10-30): an outbox. A note written or a book shared while the reader
  can't be reached is kept on the phone (it survives the app closing) and sent, oldest first, the
  next time the reader is found; each item is deleted only once the reader took it. Notes can be
  written with no reader, into a vault the app saw before. Tested on a phone against the
  simulator (a note kept offline, sent after connecting; a comic shared from the Files app with no reader, kept as "1 item waiting" and sent after connecting, same size on the card).
* 💤 Type into the device from the phone (live keyboard).
* 🚧 `companion-0.5.0` (in progress): **Bring notes in** for Google Keep (Takeout `.zip` or the
  unzipped `Takeout/Keep` folder, through the document picker): each note becomes Markdown with
  front matter (created, updated, tags from labels, source: keep), `# Title`, text, checklists as
  `- [ ]`/`- [x]`; bin skipped, archived kept, attachments left out; count shown before sending,
  progress, outbox when the reader is away. Pure Kotlin converter with JUnit tests. Plus a
  **LiveSync card** on the Device tab reading the new `GET /api/livesync/status` (firmware 0.63.0);
  Sync now is shown only when the firmware reports `canSync`, which it doesn't yet (a sync runs on
  the reader's LiveSync screen; leaving File Transfer restarts the device). Not yet tested on a phone.
  Also in 0.5.0: file-type chips and icons in the Files list, a one-line scrolling toolbar (Greek
  "Πάνω" no longer wraps), a ⋮ menu in the header with **Intro**, **Help** and **About**, the intro
  grown to four pages (what the app does, how it finds the reader, privacy), an About screen (version,
  MIT, links, tech-stack pills, credits) and **Help**: the repo's `README.md` and `docs/*.md` copied
  into the APK at build time (no images) with a search and a Kotlin Markdown reader (`Markdown.kt`,
  JUnit tests). Compiled and unit tested only, not yet run on a phone.
* 🚧 `companion-0.6.0` (built, not released; run on a OnePlus phone against a real X4 Pro (Home, the Note tab's vault list, Settings and the Fonts list seen working); backup and restore, uploads, saving in Reader setup and rotation are unit tests only): a
  **Home** tab in place of Device (tabs: Home / Note / Files / Settings) with a navy masthead from
  `GET /api/status` (board, firmware version, address, Wi-Fi signal in dBm, time since restart, free
  memory, in tabular figures), the LiveSync section with its sync button, the outbox count and the
  app update check; a "Reader not reachable" screen that says what to open on the reader; `/api/status`
  asked again only in the foreground with Home shown, no sooner than every 10 s, 20 s after one miss,
  stopped after two until **Try again** (`PollPolicy`). **Reader setup** at the top of Settings, on
  endpoints the reader already has: Wi-Fi networks (`/api/wifi`), LiveSync setup
  (`/api/livesync/setup`: Setup URI, vault folder, profile), OPDS catalogues (`/api/opds`), remote
  servers (`/api/remotes`), fonts (`/api/fonts`: list, upload a `.ttf`/`.otf`/`.cpfont` from the
  system picker, delete); passwords in dotted fields, never logged or kept. New look: navy on
  paper, a warm charcoal dark theme, Literata for titles (bundled, OFL-1.1, in the licence list),
  a type scale, settings as grouped lists with thin dividers, one filled button per screen, 150 ms
  fades. English and Greek. 26 new JUnit tests (endpoint JSON, request bodies, polling times).
  Asked for but not possible without a firmware change, so left out: battery percent and
  millivolts, the current screen and the frontlight on Home (`/api/status` has none of them), and a
  passphrase field in LiveSync setup (the endpoint takes none; it is typed on the reader).
  Also in 0.6.0, unit tested and built only: **Backup** in Settings. Save the reader's settings
  (switches, choices, numbers) and its Wi-Fi, OPDS and remote server lists as one JSON file
  (`vaultink-settings-YYYY-MM-DD.json`, format version 1) through the system save dialog, with no
  password, passphrase, Setup URI or text setting in it; restore one after a summary and a
  confirmation: only keys the reader has now, choices by their option text, missing list entries
  added without passwords, nothing deleted, and a report of what changed, was added, skipped or
  failed (`Backup.kt`, 13 JUnit tests). All three lists have a `GET`, so none is left out; fonts and
  LiveSync profiles are not part of a backup (💤: font files are large, and a profile is a secret).
  Screenshots from the phone are in README and docs/companion.md.
  ⏳ On the phone: backup and restore, a font upload, saving a network, a catalogue and a server,
  the LiveSync setup, a rotation with a form open, the Greek text.
* 💤 Home on the phone: `battery`, `batteryMv`, the open screen and the frontlight in `GET /api/status`
  (firmware), then shown on the companion's Home.
* 💤 Bring notes in, the rest: Samsung Notes (`.sdocx` export) -> contacts (one note per contact plus a
  `.vcf` backup) -> formats Obsidian's Importer handles. Other apps' private databases can't be read
  without root, so only exports and sharing.
* 💤 Start a LiveSync sync from the phone (`POST /api/livesync/sync`): needs a sync that runs next
  to the web server, or a File Transfer exit that hands over to the LiveSync screen without the restart.

## 💤 Phase 7 - PDF trial

* Render one PDF page on the ESP32-S3 with PSRAM; go/no-go. Can run early as a spike.
* ✅ (2026-10-31) Spike result: drawing pages (a PDF renderer with fonts, graphics and images) is a no-go for now; **reading the text is a go**.
  `lib/Pdf/PdfText` (host-tested, 12 tests) opened all 30 PDFs found in Lef's local vaults (phone and browser prints,
  ReportLab sheets, Quartz and Skia output; contents never left the machine), and the word count matched poppler's
  `pdftotext` within 3% on 26, within 20% on the rest once form-field values were added; 1 to 20 ms a file on the host.
  ✅ wired in: a `.pdf` in Browse Files (or a link to one) opens as reflowing text through a cached `.txt`
  (`src/util/PdfConvert`), tested in the simulator with Greek text; a scan says it has no text; a read PDF shows in Recent and on the Continue card.
  ✅ (0.76.1; three PDFs of 24, 58 and 74 MB converted from scratch and opened on a real X4 Pro 2026-11-15) two big PDFs (25 and 58 MB, pages drawn as forms inside forms) reset the reader on open: the content interpreter's stack frame was 8.4 KB a level on a 24 KB stack. It is 1.2 KB now, and the fonts and objects kept between pages have limits (58 MB book: 19.8 MB at the peak on the computer before, 4.4 MB after).
  ✅ (0.76.1; free internal memory never fell below 99 KB on the real X4 Pro in three runs, the memory guard itself is computer tests only) internal memory while a PDF is read: on an X4 Pro the 25 MB book (166 pages) converted, but the internal heap went from 144 KB free to 140 bytes (the PSRAM stayed at 6.5 MB free): the PDF code keeps a book in blocks under 4 KB, and those come from the internal heap first. Counted on the computer (32-bit build, blocks under 4096 bytes at the peak): 648 KB for that book, 1434 KB for the 58 MB one, most of it the object cache (477 KB) in the first and the fonts' tables (993 KB) and the cross-reference table (231 KB) in the second. Now 195 KB and 408 KB (the tables are one block each, the cache is 48 KB), and on a board with PSRAM blocks over 64 bytes go to the PSRAM while a PDF is read (11 KB and 12 KB internal by the same count). A memory guard drops the cache and the fonts when under 40 KB is free and stops with **This PDF needs more memory than the reader has** under 20 KB, in place of a reset. The text of both books is byte for byte the same as before.
  Still to do: timing and memory on the device (big PDFs: a 30 MB file is read in pieces, never whole), a link in a note to a PDF in another
  folder (a `[[Rules.pdf]]` link resolves, host-tested, but opening one is not driven in the simulator), tables. ✅ 0.56.0: AES-256 files (empty password), three and four columns, and CID fonts without a ToUnicode map (Unicode CMaps are read, the rest is never emitted as garbage). ✅ PDFs locked only against copying or printing (an empty user password: RC4 40/128 and AES-128) are read; checked on files from Ghostscript and LibreOffice and a generated AES-128 file; one that needs a password says so. ✅ Two columns come out in reading order (a gutter found from where the text lines sit; host-tested).

## ✅ Phase 8 - Website

* ✅ Web installer page (somnius.github.io/VaultInk), redesigned 2026-10-30, then the same day: a
  back to top button, a "See it move" section with the GIFs, a sliding row of more screens, the
  companion's phone screens, fade-ins (off for reduced motion), and a new share image (og-2.png).
* ✅ App page: [lefteros.com/en/apps/vaultink](https://lefteros.com/en/apps/vaultink/) (the main app page, built in the lefteros.com project) and the fundraiser page [lefteros.com/en/vaultink-donation](https://lefteros.com/en/vaultink-donation/). Credited in About, README, the web installer and release notes (0.8.1).

## 💤 Phase 9 - Watch-only wallet

* Bitcoin xpub/descriptor or address list; receive address QR; opt-in balances from a server the
  user picks (self-hosted recommended). No keys or seeds on the device, ever (SPECS.md 11a).
* Wallet file encrypted on the SD card; unlock with a passphrase. Unlocking with the paired phone (companion app over
  BLE) is only built if it costs no noticeable battery (Lef, 2026-10-31: if it eats battery, no); measure first, otherwise drop it. Companion scans wallet QR codes. Needs Phase 5 (BLE) and Phase 6.
* Done when: BIP84 test vectors pass on the host, and the simulator shows addresses and a QR.

## 🚧 Phase 10 - Flashcards from vault notes

**Goal:** review spaced-repetition cards written in your own notes, on the reader, with no companion
and no network. Design in `.work/flashcards-design.md`, reviewed by Gemini and Grok per step.

* Card syntax (a subset of the Obsidian Spaced Repetition plugin): `Front::Back`, `Front:::Back`
  (both ways), multi-line cards split by a `?` or `??` line, and clozes `{{x}}` (plus `**x**` only
  when the note has `sr-cloze: bold`). `==x==` is never a cloze (VaultInk shows it as a highlight).
  Only notes tagged `#flashcards` (the tag is fixed for now; `#flashcards/greek` makes a deck) are
  read, so Dataview `key::value` lines don't turn into cards. The plugin's `<!--SR:...-->` comments
  are skipped, never written.
* Scheduling is SM-2 (Again, Hard, Good, Easy) in `lib/Vault/CardScheduler`, whole days; the state
  of each card lives in a sidecar on the card, `/.vaultink/<vault>/cards.tsv` (an append-only
  journal, newest line wins, compacted past 1 MB), never in the notes (LiveSync conflicts). A card
  is known by a hash of its note path and folded text, so an edited card starts again as new.
* The deck list comes from the search index's tags and a stamped `cards.idx`, so the SD card isn't
  walked note by note. The first row of Vaults (and a note's reading menu) opens the decks; the review screen shows the front,
  a tap reveals the back, four buttons rate it (touch and physical buttons). Needs the clock set.
* Steps (one commit each): ✅ 1 parser + tests (`lib/Vault/Flashcards`, 14 host tests); ✅ 2 scheduler + tests (`lib/Vault/CardScheduler`, 8 host tests); ✅ 3 card store + tests (`lib/Vault/CardStore`, 9 host tests);
  ✅ 4 deck scan + tests (`lib/Vault/CardIndex`, 9 host tests); ✅ 5 review and deck screens, settings, strings (the entry is the first row of Vaults, the home screen has no room for a ninth row); ✅ 6a Flashcards in a note's reading menu (that note's cards only); ✅ 6b screenshots in the README; a Flashcards home row if the home gets room. Images in cards, learning steps and an Anki import are later.

## 💤 SD-card plugins

* Extend VaultInk with SD-card plugins instead of adding to the firmware.
* Plugins are web pages and on-device catalogs (download, sign in, reading events); they can't run
  code on the device, so games and timers can't be plugins.
* Bundled from CrossPoint's Plugin Hub releases (not copied into this repo; licences checked
  first): Dictionaries, WebDAV, Send2Ereader. Send2Ereader uses a third-party server, so it is
  off until the user turns it on. Later: a wallpaper plugin. Check for a Greek dictionary.
* Reading Statistics: built into the firmware (Phase 1b) instead of the plugin; read the plugin's
  history format so existing stats can be imported.
* VaultInk plugins to write:
  * Vault upload from the browser, then hand the vault to LiveSync so only changes travel later
    (saves battery and data on big vaults).
  * Quick note from the phone into a vault inbox.
  * ✅ (built into the reading menu instead of a plugin) Highlights from books exported to a vault note: `Highlights/<title>.md`, host-tested builder, checked in the simulator with one clipping (the chapter heading shows only when the clipping has a chapter name).
  * Vault from a Git repo, public or private, with a fine-grained GitHub token (read-only,
    one repo), stored only on the SD card.
  * Anki deck download.

## 💤 Later from CrossNext

* Flashcards built from vault notes: Phase 10 below. Habits, Pomodoro.

## 💤 Fonts

* A "Suggested fonts" list in Settings → Reader → Manage Fonts, with English and Greek reading
  fonts the device downloads into `/.fonts/` on the SD card. Only fonts whose licence allows
  redistribution (e.g. OFL); many Windows fonts that Wine setups install (Microsoft core fonts)
  don't, so each font is checked first.
* Mark fonts that cover polytonic Greek.
* How: VaultInk publishes its own fonts catalog (the `.cpfont` format and manifest that Manage
  Fonts already reads, built by a fonts workflow into a separate VaultInk fonts repo), and the
  device's manifest URL points there instead of CrossPoint's.
* Checked 2026-10-26 by opening each font file (Google Fonts copies): full Greek **and polytonic**
  in Literata, Noto Serif, Noto Sans, Gentium Book Plus, Gentium Plus, Cardo, EB Garamond,
  Alegreya, GFS Didot, GFS Neohellenic, Fira Sans, Ubuntu. Monotonic Greek only: Source Serif 4,
  Vollkorn, Open Sans, Roboto, Commissioner. Little or no Greek in the Google Fonts copies:
  Charis SIL, Andika, PT Serif, Cormorant Garamond, Old Standard TT, Roboto Serif.
* Still to check: the other GFS families from the Greek Font Society's own site (OFL), and
  Liberation and Droid fonts (from the Winetricks list; redistributable, unlike the Microsoft
  fonts there). Variable fonts need static instances first (the converter can't set axes).

## 💤 Languages on the SD card

* Indic languages and Burmese as UI languages loaded from the SD card, not built into the
  firmware (they need their own fonts and text shaping). Check first whether the firmware can load
  a UI language from the SD card at all; if not, design that.
* Checked 2026-10-31: no, every language is compiled into flash (36 YAML files, 990 keys, about 480 KB
  of strings and offset tables in `lib/I18n/I18nStrings.cpp`; `I18N.get` reads those tables only, a
  missing key falls back to English). A pack could be a file `/.languages/xx.tsv` keyed by the
  `STR_*` name (never the StrId number, which moves when a key is added), read into RAM at the
  language switch (about 10-20 KB for a full language) and asked first by `I18N.get`; the generator
  would have to emit the name table. UI text in a script the built-in fonts lack already falls back to
  the SD font (`SdCardFontSystem`, probes for Greek, Cyrillic, Han, Arabic and others). The real
  blocker for Indic and Burmese is shaping: the firmware only does bidi and Arabic forms
  (`lib/MiniBidi`), so syllables would be drawn unreordered. Plan: the pack loader first (it also
  lets people add a language without a firmware build), shaping only once someone brings a font
  and a test text.

## 💤 Hardware checks (when the X4 Pro arrives)

* Boot screen, home rows, focus outline and ghosting, cover on the Continue card.
* A Greek folder name, Greek and polytonic books with an SD font, the cache "Updating" message.
* Quick settings tiles, welcome guide, About.
* Update check once a release exists.
* Scan the I2C bus for a motion sensor the stock firmware doesn't use (none expected).

## 🚧 Developer link (decided 2026-11-13; developer build only, never in a release)

* ✅ (0.75.0, computer tests only, not compiled for the device) First slice: the `x4pro-dev`
  build, a serial line reader that never waits (in every build; `CMD:SCREENSHOT` is unchanged),
  `CMD:STATUS`, `LOG`, `REBOOT`, `BOOTLOADER`, `PING`, `HELP` with one JSON line each, and
  `scripts/devlink.py` (status, cmd, screenshot, bench to CSV). [docs/devlink.md](docs/devlink.md)
* ✅ (0.75.0, computer tests only, not compiled for the device) Second slice: the SD bench log
  for drain tests with the cable out (`CMD:BENCH <minutes>`, off by default, a CSV row every N
  minutes while awake to `/.vaultink/bench.csv`, capped at 256 KB, no radio and no timer;
  `devlink.py bench-file` turns the file into drop per hour by light state); the developer label
  (version `…-x4pro-dev`, `"build":"dev"` in STATUS, the update screen says that an update installs
  the release build); `x4pro-dev-verify`, the same build with GitHub's certificate checked, for the
  live test of the Release B gate below.
* ✅ (0.75.0, computer tests only, not compiled for the device) Third slice: `CMD:KEY`
  (BACK CONFIRM LEFT RIGHT UP DOWN; POWER is refused), `CMD:TAP x y` and `CMD:SWIPE` put input into
  a 16-event queue that is played where the hardware is read, so screens and the auto-sleep timer
  see it as real; `CMD:LS`, `CMD:GET` (2880 bytes a reply, base64) and `CMD:PUT` for `/debug`,
  `/screenshots` and the bench and battery logs in `/.vaultink` only (an allow-list: no settings,
  passwords, vaults or books); `CMD:FLASH <sd path>` runs the SD firmware update's checks and
  writes the other slot without restarting. `devlink.py key | tap | swipe | ls | get | put | flash`.
* Still to do: build and flash `x4pro-dev` and try every command on an X4 Pro; `BOOTLOADER` with
  esptool; the JTAG one try (`pio debug -e x4pro-dev`); the awake A/B runs from the guide, with the
  SD bench log; confirm the `x4pro` build did not grow; the live test with `x4pro-dev-verify`
  (docs/devlink.md, "Live test: GitHub's certificate").
  Third slice on a reader: a scripted page turn, a tap, a `get` of the bench log, a flash from SD
  followed by `REBOOT` and a `STATUS` that shows the new build.
* ✅ (0.75.0; `x4pro`, `x4pro-dev`, `x4pro-dev-user` and `x4pro-dev-verify` compile and
  link, computer tests only, nothing run on a reader) Device test harness, slices 1 to 3:
  `scripts/devtest.py` plays a JSON scenario (key, tap, swipe, wait, expect on STATUS, shot) over
  one open port, logs every step to `.work/devtest/<run>/steps.jsonl` with the pictures, exits
  0/1/2 and has `--dry-run`; it refuses POWER, REBOOT, BOOTLOADER, FLASH and PUT when the file is
  read, drives only `"build":"dev"`, keeps a 30% battery floor, stops on UsbDrive, Sleep and the
  update screens, and takes a picture and a STATUS when a step or the run times out. Firmware,
  `x4pro-dev` only: `STATUS` gains `visit`, `renders`, `queued`, `wifi`, `ble`, `orientation`,
  `screen_w`, `screen_h`; `STATUS LITE` (no battery read, no render lock); `CMD:WAIT [activity]
  [timeout_ms]`, answered from the main loop when the input queue is empty and the screen in front
  is painted; `CMD:SCREENSHOT` sent in pieces that wait for room and `CMD:SHOTCRC` to check it
  against. `devlink.py wait`, `screenshot --verify`. Still to do: all of it on an X4 Pro
  (docs/devlink.md, "What is not checked yet").
* 🚧 (2026-11-14, computer tests only, not compiled for the device, nothing run on a reader)
  A build over Wi-Fi: `CMD:FETCH <http url> <sd path> <sha256>` makes the reader download a
  `.bin` to its card (plain http from a private IPv4 address only, no host names, no redirects, a
  path `FLASH` could read, 30% battery floor, written to `<path>.part` and hashed on the way,
  renamed only when the hash is right, an existing file replaced only when its name starts with
  `fw` or it is under `/debug`, no folders made, a 180 s limit, cancelled by any new command), then
  `FLASH <sd path> [sha256]` (new: with the hash it flashes only that file) and `REBOOT` finish.
  `devlink.py fetch` and `devlink.py push-update <file.bin> --expect <version>` (serves only that
  file from a server inside the script on the computer's LAN address, FETCH, FLASH with the hash,
  REBOOT, STATUS until the version matches). `x4pro-dev` and `x4pro-dev-verify` only. Still to do: compile it, and every
  item of docs/devlink.md, "What is not checked yet".
* ✅ (0.77.2, 2026-11-16, computer tests and x4pro-dev builds; on an X4 Pro the first version's Join a Network scanned, skipped an out-of-range saved network and joined the home network in 7 s; the rest not run on a reader)
  Wi-Fi when the saved network is not there (Lef's report: starting LiveSync away from the last
  network ended at adding a new network). Every job that needs Wi-Fi (LiveSync, OPDS, the update
  check, font downloads, KOReader sync, lookups, SSH) now scans first and joins a saved network in
  range without asking, strongest first, then the others, then the last connected one if the scan
  did not list it. A scan that fails or lists nothing (seen on the X4 Pro after 12 minutes awake,
  cause unknown) is run once more after a restart of the radio, then the last connected network
  and up to two more are tried unseen. With none in range or none connecting the network list is shown with the reason under the title, saved
  networks marked, and a "Scan again" row before "Add hidden network"; Back cancels, and LiveSync
  then says "Not synced: no Wi-Fi connection." Sync on wake scans and tries the saved networks in
  range (a scan of 5 s at most, 10 s each, 20 s in all) and skips with a log line otherwise; it
  never opens the Wi-Fi screen. Still to do on a reader: a failed or empty scan, a hidden
  network, the list with its reason line, LiveSync's cancel message, sync on wake.
* ✅ (0.78.1, 2026-11-18, unreleased, computer tests and x4pro builds, not run on a reader)
  "Saved network didn't join" with the home network first in the list at full signal (Lef's X4 Pro,
  0.77.2-x4pro-dev, 09:46). The debug log of that start shows the cause: the home network was in
  the scan and got its one try, which ended after 7,010 ms, the 7 s limit of an automatic try
  (other joins of the same network in the same logs took 3.7 to 4.2 s); the list came up, and
  Confirm on the row joined it in 3.7 s. A network whose try runs out of time now gets one more try
  after every other saved network had its first (`MAX_JOIN_TRIES` 2); a network that refuses or
  is not found is still tried once, and so is one whose try ran out of time with a password or
  security reason from the radio. A second try only starts while it can end within 30 s of the
  start of the join. Not known: why that one try got no answer in 7 s; the log had
  no status or reason. It has now: "Join gave up: <name>, timed out / refused / network not found
  after N ms (status, disconnect reason, automatic or by hand)", the try number with the scan's
  RSSI and channel on "Attempting saved network", a summary line per scan, and a failed or empty
  scan logs its result code, duration, uptime and free heap. The empty scans after 12 minutes awake
  are not in these logs and not explained; only their log line changed. Still to do on a reader:
  a join that times out once (hard to cause on purpose), and reading the new lines.
* ✅ (0.78.1, 2026-11-18, unreleased, computer tests and x4pro builds, not seen on a reader or in the simulator)
  File browser: a long folder name in the header ran under the refresh and gear buttons (Lef's
  screenshot of "Wilderness Survival & Foraging" on the X4 Pro). The header got the whole band for
  its title while the screen drew its three buttons on top. The title now ends with "..." 8 px
  before the first button. Still to do on a reader: look at it with a long and a short folder name.
* 🚧 (2026-11-15, unreleased, computer tests and builds only (x4pro-dev-verify flash 87.0 %, x4pro-dev-user 86.8 %, x4pro 86.6 %), nothing run on a reader)
  Testing a checked connection without a date: `CMD:CLOCK UNSET` (`devlink.py clock-unset`) sets
  the system clock to 0 and forgets the latest time this run has seen, so the next checked
  connection has to sync first; `STATUS` has `clock_valid` (the firmware's own rule,
  `trustedtime::trustedNow()` not 0) and `epoch`. `x4pro-dev` and `x4pro-dev-verify` only; the
  read-only build's command list is as it was. The update check, the firmware download, the font
  list and the font downloads now say why a request got no answer, one line each under their
  "failed" heading: "Wi-Fi not connected", "Date not set: can't check the server", "Can't reach
  server", "Server certificate not accepted" (English and Greek). The last is worked out (port 443
  takes a connection, the checked handshake did not), because the TLS client gives no code. No
  path sends an unchecked request after a clock failure, and a failed firmware download leaves the
  running image as the one that boots (both were so before; read from the source). Still to do:
  the two runs of docs/devlink.md, "Testing without a date", on an X4 Pro.
* Next slice (not started): settings get/set; a Home key and two-finger gestures for the input
  queue. `x4pro-dev` only (`VAULTINK_DEVLINK_FULL`), never in the build users may install.
* ✅ (0.75.0, computer tests only, not compiled for the device, not tried in a browser) Debug
  page and a developer build users may install (decided 2026-11-13: allowed, read-only):
  `x4pro-dev-user` = the release build + a read-only link (PING, HELP, STATUS, LOG, BENCH, REBOOT,
  SCREENSHOT; no BOOTLOADER, keys, touches, SD files or flashing: that code is now behind
  `VAULTINK_DEVLINK_FULL`, which only `x4pro-dev` and `x4pro-dev-verify` define);
  `site/debug.html` + `site/debuglib.js` (Web Serial, desktop Chrome/Edge: live log, STATUS table,
  screenshot, a report with opt-in log lines and screenshots and a best-effort redaction the user
  checks before saving; nothing is uploaded); a "Developer build" section on the install page
  (`manifest-dev.json`); `deploy_web_installer.sh` builds and publishes it and has `--dry-run`; a
  Debug Report issue form; "Help us debug" in the README and in the companion's About.
  [docs/debug-page.md](docs/debug-page.md)
* Backup and restore page (2026-11-14, computer tests only, **not tested on a real reader yet**): `site/backup.html` + `site/backuplib.js` read the X4 Pro's whole 16 MB flash to a file over Web Serial (esptool-js 0.7.0) and write such a file back; still to do: try read, restore, the restart and the automatic download mode on an X4 Pro. [docs/backup-restore.md](docs/backup-restore.md)
* Still to do for the debug page: build `x4pro-dev-user` and check its size; run
  `deploy_web_installer.sh --dry-run`; try the page on a reader on Linux and Windows (COM port and
  driver: unverified); reconnect after sleep; Android Chrome (unverified, not supported yet); the
  companion debug view over USB (later).
* Not planned: debugging over Wi-Fi, framebuffer streaming.

## 🚧 Open-source licences (2026-11-13)

* ✅ (0.75.0, computer tests only, not compiled for the device, companion not built) Every
  library, font and icon with its licence, read from its own licence file: docs/third-party.json,
  and from it [docs/licenses.md](docs/licenses.md), NOTICE, the device's screen (Settings > System >
  About > Open-source licences, with a detail view per component), the companion's About screen and
  the loader page.
* Still to do: build `x4pro` and look at the two screens on an X4 Pro (rows, the detail view, Greek);
  measure the flash it adds; build the companion; redeploy the site.
* Still `not verified` (no licence file to read offline): Lucide icons, the typst/hypher
  hyphenation patterns, the HTML entity table from diy-esp32-epub-reader, the Self-hosted LiveSync
  id scheme, ESP Web Tools on the loader page. Read each licence at its source and fill it in.

## 💤 Battery (needs the device)

* Already in (from CrossPoint): CPU drops to 80 MHz after 3 s idle, deep sleep with the panel off
  after the auto-sleep time (Settings, 1-30 min or never).
* Light sleep between page turns and while a page is shown. Measure current on the X4 Pro before
  and after; keep it only if it saves power without slowing page turns.

## 💤 Later

* Audio attachments, Excalidraw drawings.
* Indic and Burmese text shaping and fonts.
* ✅ XTC and CBZ share their live progress like the EPUB reader (TXT opens in the EPUB reader).
* More devices: M5Stack PaperMono / PaperMono Lite first, then Seeed reTerminal Sticky, then other
  Xteink models (the X3 and X4 Classic have a motion sensor: face-down sleep, lift to wake, tilt
  page turns). Same 800x480 screen and 8 MB PSRAM; each needs UI checks and hardware tests.
  No test devices yet, so these stay simulator-only and unreleased until someone can test them.

---

## Risks

* The LiveSync database format is not a stable API (generation 12 to 13 this autumn). We pin tested
  versions and refuse unknown ones.
* Flash: the x4pro build uses 67% of the (bigger) app slot (~2.7 MB free). Vault, canvas, sync and
  editor code must fit in that, or flash is freed (e.g. built-in fonts or UI languages to SD).
* Big vaults and canvases must be streamed; nothing loads whole into RAM.
* E-ink canvas pan/zoom needs partial refresh to feel usable.
* Android silent self-update and PDF speed are unverified until tried.

## How this roadmap changes

* A phase starts when the previous one is done or an item is carried over with a note here.
* Changes are made by Lef.

- 0.64.0 status: Grok review fixes applied (Random page recents, book-info name check, LzString first code, search "may be more", phone text outbox on refusal). Host tests, x4pro build, companion tests and cppcheck vs HEAD clean. README, SPECS and site text updated (site not deployed). Waiting for hardware checks and Lef's go.

## KOReader parity milestone (decided 2026-11-10; planned with Opus, Fable and Grok; nothing is released until Lef says so)

What it is: close the gaps against KOReader that kos25k and Lef picked. Lef's calls: no text-to-speech, no Dropbox, **WebDAV, FTP and SFTP clients are in**, an **SSH terminal is in**, the **gamepad is a scaffold only** (input plumbing, no games), **VaultEUC stays in the firmware**. Sizes and effort below are estimates from reading code, not measurements; the flash left is about 1.70 MB (0.73.1 binary 6,626,464 of 8,323,072 bytes, 79.6%), so every step reports its flash cost after a real build. The sleep-drain investigation (0.73.1) is still open, so nothing here adds a wake-up.

* **Step 0, before any new code:**
  * ✅ wolfSSL licence checked (2026-11-10): wolfSSL 5.7.2 is GPL-2.0-or-later (dual-licensed with a commercial licence), linked into the firmware. Done: NOTICE and README now say the binaries are distributed under the GPL terms and the repo's own source stays MIT. The SSH library is chosen (2026-11-13): wolfSSH, GPL-3.0-or-later, which makes the X4 Pro binaries GPL-3.0-or-later from the first release with SSH; NOTICE, docs/licenses.md, README, the site and the About screen say so. No component in docs/third-party.json is GPL-2.0-only (test/test_licenses.py checks); four firmware components are still `not verified`.
  * 💤 Measure on a device: free internal heap and flash with a TLS session and the Bluetooth keyboard together, and a scroll prototype (below).
* **Release A: reader features with no network** (all host-testable, about 120 KB together):
  * ✅ (0.74.0, computer tests only) Hidden flows: long-press a chapter in an EPUB's chapter list to leave it out of the book percent, the book page number, Go to page and Go to %. The list is a `hidden.bin` beside the reading position, so no cache version bump was needed. lib/HiddenFlows is host-tested (test/hidden_flows). Still to do before a release: the device build and its flash cost, the long press in both chapter lists on an X4 Pro and in the simulator, screenshots.
  * ✅ (0.74.0, computer tests only) Auto warmth and night mode by time (a schedule; sun position is the next line). Reviewed by Fable and Grok; bugs fixed: night warmth survives a wake, the light panel edits the night value at night, turning it off restores the day side, an untrusted clock does nothing.
  * ✅ (0.74.0, computer tests only, not compiled for the device yet) Customisable gestures and a Quick Menu: Settings → Reader → Gestures maps the four corner taps (with Tap Zones on Corners only), the centre tap and the four swipes to an action; Default keeps the older settings, so nothing changes until a row is edited. Buttons, edge swipes and the long press are fixed, and there is a Reset gestures row. lib/Gestures is host-tested (test/gestures). Still to do before a release: the device build and its flash cost, every gesture and the Quick Menu on an X4 Pro and in the simulator (the Quick Menu repaints the page under it on each highlight move: check the speed), screenshots.
  * ✅ (0.75.0, computer tests only, not compiled for the device yet) Sun position for the auto warmth schedule: Settings → Display → Night Window = Sunset to Sunrise, with a latitude and longitude typed in degrees with one decimal. lib/AutoSchedule/SunTimes.h has NOAA's sunrise equations, host-tested against the U.S. Naval Observatory's tables within 2 minutes (Athens, Reykjavik, Sydney, Quito, Fiji) and for the polar day and night (Tromsø). Fixed Hours stays the default; the hours also decide on a polar date and while no location is set. Still to do before a release: the device build and its flash cost (double maths from libm), one evening switch-over and a wake after it on an X4 Pro, typing a minus and a dot on the device keyboard, the web settings page, screenshots.
  * ✅ (0.75.0, computer tests only, not compiled for the device yet) Gestures as profiles inside Reading presets: Save preset in Settings → Reader → Reading presets asks "Include gestures" (default No); a preset saved with Yes carries the nine touches and the six Quick Menu rows and sets them when applied, with a message. Old presets and old files stay layout-only, and a layout-only preset is written exactly as before. A damaged gestures block is ignored. Host-tested in test/reading_presets. Still to do before a release: the device build and its flash cost, save and apply on an X4 Pro and in the simulator (the two popups in a row, the message in the book), screenshots. Also later: the same gesture table in the TXT, XTC and comic readers, brightness and warmth step actions.
  * ✅ (0.74.0, computer tests only) Skim widget, book map and page browser: More → Book map in an EPUB is one strip with a segment per chapter (hidden chapters as slivers), marks for bookmarks and clippings and a "you were here" box; drag to preview the chapter, percent and page, let go to jump, tap a bookmark mark to open it. No thumbnails: the chapter lists show the page each chapter starts on instead. lib/BookMap is host-tested (test/book_map). No partial refresh was used (HalDisplay has none), so scrubbing is whole-frame fast refreshes, throttled. Not wired to a gesture yet (lib/Gestures was not in this branch). Still to do before a release: the device build and its flash cost, the drag on an X4 Pro (ghosting, speed) and in the simulator, both orientations, screenshots.
  * ✅ (device build compiles, reviewed by Fable and Grok) FB2, HTML and RTF into the existing text pipeline (like MOBI): lib/Fb2, lib/Html, lib/Rtf and lib/Txt/MarkupBook are written and host-tested (test/markup_books), listed under the MOBI / AZW row. Still to do before a release: the device build and its flash cost, a run in the simulator and on an X4 Pro, screenshots. No pictures, no chapters, no zipped FB2.
* **Release B: network, after certificate checks reach the shared HTTP code** (until this step only LiveSync checked certificates):
  * ✅ (0.78.1, 2026-11-18, unreleased; computer tests and x4pro-dev and x4pro-gh_release builds; the handshake itself was seen on an X4 Pro on 2026-11-14 and 15 in x4pro-dev-verify, this change has not run on a reader) The gate below is lifted for the X4 Pro: `-DVAULTINK_VERIFY_GITHUB=1` is in `[x4pro_flags]`, `x4pro-gh_release`, `x4pro-gh_release_rc` and `x4pro-dev-user`, so the release checks GitHub's certificate for the update check, the firmware download and the font list. Why it was off: the gate of 2026-11-11, nobody had seen the handshake on a device. What changed: the first try on an X4 Pro failed with -232 (no SHA-384 in wolfSSL), `-DWOLFSSL_SHA384` went into `[base]` (67417b12, 2026-11-14), and after it the update check, the font list and a firmware download passed (notes/device-run-2026-11-14.md), and the update check and font list again on 2026-11-15. Not done from the gate's list: the two runs with no date (`devlink.py clock-unset`, with and without NTP reachable) and reading the free heap during the handshake; the Wikipedia lookup is checked in every build and is a control only. Other boards stay off: none has run the test (the C3 boards have far less heap). test/test_verify_github_envs.py checks which builds have the flag. **Before tagging**: on a reader with the 0.78.1 developer build, STATUS says `verify_github` true, then the update check, the font list and one font download, and the two no-date runs of docs/devlink.md. If the update check fails there, take the flag out of the three release-type envs again.
  * ⛔ Release gate (2026-11-11): GitHub's certificate (the update check, firmware download and font list) is NOT checked in 0.74.0, as before; `tlspolicy::VERIFY_GITHUB` in lib/TlsPolicy/TlsPolicy.h is false. Wikipedia IS always checked. Turn VERIFY_GITHUB on only after a device has done the steps below (it was written to always verify, with no off switch). Nobody has seen a real handshake with these roots on a device: P-384 chains (GitHub via Sectigo E46 and USERTrust ECC, Wikipedia via ISRG X2) may need more than the ~50 KB heap this build has for them (SP math is only enabled for P-256), and an unset clock fails the check. Turn it on only after a device has done an update check, a font download and a Wikipedia lookup with it on. A failure there would stop Wi-Fi updates; the web installer would still work.
  * ✅ (0.74.0, computer tests only, not compiled for the device) Step 1, certificate checks in the shared HTTP code: lib/TlsPolicy (host-tested, test/tls_policy). GitHub (update check, firmware download, font list; the font files still come over plain http after the redirect, checked by CRC as before) and Wikipedia are always checked against built-in roots, with no switch; servers you set up (OPDS, KOReader sync, plugin servers) stay encrypted but unchecked unless you turn the check on, so nothing changes for existing setups. KOReader sync got a **Check certificate** switch (device and web settings, off by default; also used for clipping sync); with it on, `/.crosspoint/ca.pem` replaces the built-in roots and a ca.pem that can't be read stops the request. A clock near 1970 is synced first and the request stops if that fails. The root list grew from 7 to 10 (USERTrust ECC and Sectigo E46 for GitHub, GlobalSign R3): +2,846 bytes of certificate text in flash; the whole step's flash cost needs the device build.
    * ❌ Certificate pinning (SHA-256 of the server certificate): skipped. SecureNet in the read-only SDK keeps the wolfSSL session private and has no verify callback, so the peer certificate can't be read. Needs an SDK change.
    * 💤 A Check certificate switch per OPDS server: left out (the server store, the device and web editors and the fetch and download calls of the OPDS browser all need it). OPDS stays encrypted but unchecked. WebDAV, when it comes, should take the switch from the start.
    * 💤 LiveSync still has its own copy of the rule and its own `/.vaultink/livesync/ca.pem`; moving it onto lib/TlsPolicy is a later clean-up.
    * Still to do before a release: the device build and its flash cost; on an X4 Pro, the update check, a firmware download and a font download with the checks on (if the handshake fails there, updates over Wi-Fi stop working, so this is the first thing to test), the same after a cold boot with no date, KOReader sync with the switch on against a Let's Encrypt server and against a self-signed one with ca.pem, and free heap during a checked handshake.
  * ✅ (0.74.0, computer tests only, not compiled for the device) Step 2, Wikipedia lookup as plain text: when the dictionary has no entry the Not found message offers Wikipedia; Wi-Fi comes up on that tap and goes down as soon as the answer is in; the summary shows on the definition screen in the book's language (else the menu language, else English). lib/Wikipedia is host-tested (test/wikipedia: titles, language choice, the summary reader with a Greek page, a 404, a disambiguation page, the 8 KB cut). Still to do before a release: the device build and its flash cost; on an X4 Pro and in the simulator, a hit, a miss, a disambiguation page, no saved Wi-Fi, a network with a sign-in page, free heap during the lookup, the width of the offer in Greek, the return to the same page, screenshots. Known limits: needs a dictionary to be set (the offer is in its Not found message), EPUB only, exact titles only (no search), a disambiguation page shows a message, not its list.
  * ✅ (0.75.0, computer tests only, not compiled for the device) Translation in the dictionary lookup: the Not found message offers Translate next to Wikipedia. MyMemory with no key by default (its documented limits: 5000 characters a day, 500 bytes a request; credited in every result), or a LibreTranslate server of your own (Settings → Connectivity → Translation: address, API key stored like the other tokens, Check certificate off by default). Only the selection and the two language codes are sent, and a question says so before the first use. lib/Translate is host-tested (test/translate: addresses with Greek, the request body, the answer reader on captured MyMemory answers and hand-written ones, 429 and the quota signs). MyMemory is always certificate-checked: its chain ends at Amazon Root CA 1, one of the built-in roots (checked with OpenSSL on a computer). [docs/dictionary.md](docs/dictionary.md). Still to do before a release: the device build and its flash cost; on an X4 Pro, **verify the TLS handshake with api.mymemory.translated.net** (if it fails there, translation through MyMemory does not work at all), a hit, a miss, the two-choice popup and its width in Greek, the first-use question, free heap during the request, the return to the page; what MyMemory really sends at the daily limit; one real LibreTranslate server. Known limits: needs a dictionary to be set, EPUB only, MyMemory needs the book's language, single words often translate poorly.
  * ✅ (0.74.0, computer tests only, not compiled for the device, never tried against the real services) Highlight exports to Readwise and Memos: Settings → Connectivity → Highlight Exports holds the Readwise token and the Memos address, token and Check certificate switch (also on the web settings page, which never gets a stored token back); in a book, More → Highlights to a Vault Note asks where to once one is set up, and the Clippings screen offers the same. Wi-Fi comes up only for that job and goes down after it; a small file per book remembers what went where, so sending again sends only the new ones, with Send all again. Readwise is always certificate-checked (readwise.io joined the always-checked hosts, against all ten built-in roots); Memos is the user's server with the switch. lib/HighlightExport is host-tested (test/highlight_export: golden JSON with Greek, quotes, newlines, control characters, long highlights and empty title or author, batches, the sent marks, the answer mapper). docs/exports.md says the tokens can be read by anyone holding the card and the reader, and lists what is unverified.
    * ❌ Joplin: cut. Its API is the desktop app's local Web Clipper service, not a server the reader can reach.
    * Still to do before a release: the device build and its flash cost; one real send to a Readwise account and to a Memos server (every API field in docs/exports.md is from memory); the TLS handshake with readwise.io on an X4 Pro (which root it chains to is not known) and free heap during a 20-highlight request; the popups in Greek, a cancelled Wi-Fi join, a 401 with a wrong token, the return to the same page; screenshots.
  * ✅ (0.74.0, computer tests only, not compiled for the device, no real server tried) WebDAV client: Settings → Connectivity → WebDAV and FTP servers (up to 6: name, address, user, password, a **Check certificate** switch that is on for a new server; the same fields on the web settings page, which never gets a stored password back). The browser lists a folder (PROPFIND Depth 1 read as it arrives with expat: name, size, folder flag, date; 500 entries and 16 KB of names at most, with a line when the list is cut), downloads a file to the chosen SD folder through a `.part` file, uploads a file picked from the card (PUT with Content-Length from a 4 KB buffer, no chunked upload) and makes a folder (MKCOL). Basic sign-in; http:// asks on the screen before every connection; redirects only to the same host and never from https to http. lib/WebDav and lib/RemoteFiles are host-tested (test/webdav, with hand-written Nextcloud, Apache mod_dav and bare-bones answers). Details: docs/webdav-ftp.md.
    * ❌ Skipped: DELETE, rename and move on the server; resuming a broken download; Digest sign-in; paging or search in a folder over 500 entries; an upload through a redirect (it fails with a message); IPv6 literal addresses.
    * 💤 The password is stored like the OPDS ones (scrambled with the hardware address, not encrypted); a real key from lib/DeviceSecret for all the credential stores is a later step.
  * ✅ (0.74.0, computer tests only, not compiled for the device, no real server tried) FTP client, plain text: the same screens through one interface (src/network/RemoteFsClient.h). Passive mode (EPSV, then PASV; the address in a PASV answer is ignored), USER/PASS (anonymous when the user is empty), TYPE I, MLSD or LIST (Unix and DOS), RETR to a `.part` file, STOR as `name.part` then RNFR/RNTO, MKD, CWD, QUIT. "Not encrypted" is shown, with Cancel preselected, before every connection. lib/Ftp is host-tested against a scripted in-memory server (test/ftp).
    * ❌ Skipped: FTPS (explicit or implicit TLS), active mode, resume (REST), SIZE/MDTM, delete and rename, the year of a LIST line that prints a time.
  * Still to do before a release, for both: the device build and its flash cost; the simulator build (there the clients are stubs, so connecting fails by design); on an X4 Pro: a Nextcloud server over https with Check certificate on and off, a self-signed server with ca.pem, an http:// server, a redirect from http to https, vsftpd or a NAS over FTP (EPSV and PASV, MLSD and LIST), a folder with more than 500 entries, a download and an upload of some tens of MB, Cancel in the middle of each, a wrong password, free heap during a list of 500 entries with TLS up, Greek names, the "not encrypted" question in Greek (its length in the dialog), screenshots.
* **Typography Engine** (kos25k #30), a separate option from Advanced Typography.
  * ✅ (written 2026-11-15, unreleased, computer tests only: test/typography_engine and test/reading_presets; compiled for the X4 Pro, flash 86.4 % to 86.5 %, 11.4 kB more; **first run on a real X4 Pro 2026-11-15 (a developer build): the settings screen, the Text panel row with its two popups, the language names, and a justified English and Greek page with condensing 50 to 80 % and Medium letter spacing all work, and every setting went back to Off cleanly; condensing 50 % is too strong (gaps nearly vanish), at 70 and 80 % the pages I looked at did not change (no extra word fit), and 60 % fit one more word on a Greek line; the wrapped first popup (all seven rows with their full text) and Hyphenation mode Off (no hyphens on a Greek page) were also seen on the device; Soft hyphens only, the minimum letters (5 and 5) and the language override (English on Greek text: no hyphens) were also tried on the device 2026-11-15 and worked, and Locked space worked on a dialogue test page (the gap after a leading dash stays narrow instead of stretching)**) Settings > Reader > Typography Engine and row 14 of the book's Text panel (also in Book menu options and in Reading presets), seven settings, all off by default so no layout changes: Space condensing (Off, 90 to 50 %: the gaps of a justified line may shrink to fit one more word or syllable), Letter spacing on loose lines (Off, Small 1 px, Medium 2 px; not on a paragraph's last line), Locked space after an opening quote or dash, Hyphenation mode (Patterns, Soft hyphens only, Off), Letters before and after a hyphen (Default, 1 to 5), Hyphenation language (Book language or one of the 13 pattern sets; Greek words keep the Greek patterns only with Book language). Written from the published ideas, with no KOReader or crengine code read or copied. The section cache version went to 77, so every book is laid out again once.
  * ✅ (written 2026-11-15, unreleased, computer tests only, compiled for the X4 Pro; **first run on a real X4 Pro 2026-11-15 (a developer build): the settings screen, the Text panel row with its two popups, the language names, and a justified English and Greek page with condensing 50 to 80 % and Medium letter spacing all work, and every setting went back to Off cleanly; condensing 50 % is too strong (gaps nearly vanish), at 70 and 80 % the pages I looked at did not change (no extra word fit), and 60 % fit one more word on a Greek line; the wrapped first popup (all seven rows with their full text) and Hyphenation mode Off (no hyphens on a Greek page) were also seen on the device; Soft hyphens only, the minimum letters (5 and 5) and the language override (English on Greek text: no hyphens) were also tried on the device 2026-11-15 and worked, and Locked space worked on a dialogue test page (the gap after a leading dash stays narrow instead of stretching)**) Polish after review: in the book, picking one of the seven opens the list of its choices as in Settings (the Locked space switch still flips); the language list shows each language's own name (English, Français, Deutsch, Русский, ... Ελληνικά, Ελληνικά (πολυτονικά)), also in the settings list of the web page, which showed a number; Hyphenation mode Off now shows as off on the Hyphenation checkbox (book Text panel and Text settings), in the Text settings sample and in dictionary pages, and pressing the checkbox then switches hyphenation on with Patterns; a Space condensing value outside 50 to 100 in a hand-edited settings file or preset (0, for one) means Off, not 50 %; dictionary definitions, the book details description and the Text settings sample are laid out with the engine off even while a book that uses it is open.
  * ✅ (written 2026-11-15, unreleased, computer tests only, compiled for the X4 Pro; **not seen on a reader or in the simulator yet**) Two fixes from the first run on the X4 Pro. The book's first Typography Engine popup cut long rows ("Letter spacing on loose li…", "Hyphenation mode: Patt…"), so a value could not be read: a row now wraps to as many as three lines, so the name and the value are whole, every row is as tall as the longest needs, and a list too tall for the screen pages as other popups do. The Hyphenation switch of the web settings page (and of the generic settings list) showed the saved switch while the Text settings and the book's checkbox showed off with Hyphenation mode Off: it now shows the same as they do, switching it on also puts a mode of Off back to Patterns, and switching it off clears the switch only. The settings file and its keys are the same. Known limit: after such a save the web page still shows the old Hyphenation mode until it is loaded again.
  * ✅ (0.77.0, written 2026-11-16, computer tests only: test/typography_engine and test/reading_presets; compiled for the X4 Pro and the simulator, flash 7,238,034 to 7,240,626 bytes, 2.6 kB more, still 87.0 %; **not seen on a reader or in the simulator**) Two more settings, both off by default, asked by kos25k with a photo of a justified Greek page (Fira Sans 16 pt). **Space after punctuation**: Normal, Minimal (the space after `, . ; : · ! ?`, a closing quote `» ” ›` or a closing bracket is half a space and is never stretched by justification or shrunk by Space condensing) or None (no space; the line can still break after the mark). **Optical spacing**: a switch; each word gap is corrected by the side room of the two glyphs around it (right side bearing of the last glyph, left side bearing of the first, from the font's advance, left offset and bitmap width; built-in and SD card fonts), measured against the paragraph's average so the text keeps its length; at most 40 % of a space per gap, never under 30 %. Rows 4 and 5 of the Typography Engine screen and popup (nine rows now), settings keys typoPunctSpace and typoOptical, preset keys tpunct and toptical, bits 18 to 20 of the packed word; the section cache version is the same (a layout without them has the same signature). Limits: the side room is the glyph's box only, so white inside the box (beside the top of ς, in the corners of ο) is not seen and the listed pairs may improve less than hoped; that needs the glyph pictures, which are not in memory while a book is laid out. Uneven gaps between short words (2 to 5 letters): nothing more was changed for them. A justified line already gives every gap the same number of extra pixels, so what differs inside one line is the side room of the letters (which Optical spacing corrects as far as the glyph boxes show it); measuring the white of each glyph row by row would do more and is not written.
  * ✅ (0.77.1, 2026-11-16; computer tests: test/typography_engine; on a real X4 Pro with Fira Sans 16 pt and a Greek book: the gap floor and letter spacing) Three fixes after the 0.77.0 run on the X4 Pro with Fira Sans 16 pt and Greek books. **A floor under a word gap**: Space condensing and Optical spacing together never leave an ordinary gap under 60 % of the font's space (rounded up), in both line breakers and the line builder; the space after punctuation in Minimal or None is not held to it. Condensing at 50 % therefore gives what 60 % gives. **Letter spacing on loose lines** has Large and Max (3 and 4 px, at most a third of the font's space), and the letters now take the spare room first, so the gaps stay near normal; before, Medium's second pixel needed gaps of about three times a space. **Loose line balancing** (Hyphenation on, with Space condensing or Letter spacing on): the line above a very loose line gives it its last word or two when that makes the looser of the two less loose. A book that uses the engine is laid out again once.
  * ✅ (written 2026-11-16, unreleased; computer tests: test/typography_engine, and builds for the X4 Pro and the simulator (x4pro-dev flash 7,333,530 bytes, 88.1 %; the size before the change was not measured); simulator pages measured, **not run on a reader**) **Even gaps with Hyphenation on.** Justified left-to-right text with Hyphenation on is now broken by weighing the whole paragraph (total fit, after Knuth and Plass) where each line was filled as far as it went: a line may end at a word gap or at any hyphenation point, each line costs by how far its gaps stretch or shrink (the square of it), a hyphen costs as much as a line whose gaps each grow by a whole space, each further hyphenated line in a row a quarter of that more; the breaks are compared by the number of lines first and by cost only among those with the fewest (after review, 2026-11-17: the cost of 20000 a line that did this before could be outbid by one very loose line, whose cost is now also capped at gaps ten spaces wide), and the last line costs by its width, so a paragraph never takes more lines than filling line by line and its gaps are on average not wider; no limit on hyphenated lines in a row (a limit of two made such paragraphs a line longer and their gaps wider than 0.77.2). Space condensing keeps its 60 % floor and Letter spacing on loose lines counts as room. Words are measured in parts and only the chosen breaks split a word. With the engine on or off; no new setting. The line-by-line breaker with loose line balancing stays for other alignments, paragraphs over 400 words or with more than 1600 hyphenation points (a paragraph gets all of its points or the other breaker: the first version stopped taking points at 512 or two a word, which left the end of a long paragraph without hyphenation and with more lines than line by line), a word wider than the line that no hyphenation point makes fit, text laid out a few lines at a time, RTL/CJK/ruby paragraphs and when the memory is not there (the tables: 6.4 kB for the words and a table of breaks that grows with the hyphenation points found, 16 kB for 400 words with 600 points and 32 kB at most; 4 kB and 16 bytes a word of room at the start, 4 kB before the hyphenator runs on each word, the prefix of every chosen split, and room for the list of breaks and the longer word lists, reserved in one step: all of that before a word is split, so the other breaker always gets the words as they were; the word deque still takes a small block now and then during the splits, as in the other breaker). After the same review the search no longer stops too early for a hanging first line (negative text-indent) or gaps under zero, and with no book language a word of Latin or Cyrillic letters with letters of any other script is not given a pattern set. The simulator pages of the three test texts are the same, pixel for pixel, as before these review fixes. Measured on simulator pages (Fira Sans 16 pt, a 480 px page, word gaps counted from the screenshots; not on a reader) against 0.77.2: Greek prose of 16 paragraphs: widest gap 48 px against 94, mean gap 19.16 against 19.19 px, 22 lines with a gap over two spaces against 27, 63 hyphenated lines in both, the same 141 lines; with Letter spacing on loose lines at Medium 41 against 80 px, 15.31 against 15.41 px, 3 against 2 such lines, 42 against 63 hyphenated lines. English prose of 16 paragraphs: 65 against 134 px, 22.86 against 23.52 px, 52 against 51 such lines and 23 against 15 hyphenated lines (the hyphens it adds are what cut the widest gaps); with Letter spacing 69 against 94 px, 17.43 against 17.62 px, 16 in both, 14 against 15. The longest run of hyphenated lines on these texts is the same as in 0.77.2 (7 in the Greek, 2 in the English), and with Letter spacing 3 against 7 in the Greek and 2 in both in the English. About twice the time of the old breaker for a 400-word paragraph on a computer. **A book that names no language** (empty, und, mul, zxx, mis, or not a two- or three-letter code) now hyphenates by script with Hyphenation language at Book language: Cyrillic words with the Russian patterns (Ukrainian with a Ukrainian interface), Latin words with the interface language's patterns when it has some, else English; a book that names a language without patterns is left as before. Saved chapter pages are built again once (section file version 79, LAYOUT_REVISION 2; the section header now holds a layout key, compared for every section: the layout revision and, for a book that names no language, the pattern sets its words take by script).
  * 💤 Before a release of that: on an X4 Pro, a justified Greek and an English book with Hyphenation on next to 0.77.2 (hyphens, loose lines, runs of hyphens), with Space condensing and Letter spacing on, the time to lay out a long chapter and the free heap while it does, a book with no language, and a change of the interface language with such a book open (its saved pages should be built again).
  * 💤 Before a release of those three: on an X4 Pro, the Greek pages of the report (condensing 50 % with Optical spacing and Minimal; a line of three to five long words with each letter spacing choice), whether 4 px at Max looks torn apart, and the time to lay out a long chapter.
  * 💤 Before a release of those two: on an X4 Pro, the same Greek page with Fira Sans 16 pt, each choice alone and together with Space condensing and Locked space; a built-in font and an SD card font; the nine-row popup in the book; the time to lay out a long chapter with Optical spacing on.
  * ❌ Not done: RTL, mixed-direction, CJK and ruby paragraphs are left as they were; the DP line breaker (Hyphenation off) does not count a condensed line as better or worse than an uncondensed one beyond its usual cost; no preview.
  * 💤 Before a release: on an X4 Pro, a justified Greek and an English book with each setting, at small and large font sizes (how 90 % rounds with a narrow space), letter spacing with SD-card and built-in fonts, with Hanging punctuation and Even Word Gaps on, in a highlight and in search hits (they measure with the line's own letter spacing), and the time to lay out a long chapter.
* **Options by book format** (kos25k): the book menu shows only what the open book's format can use.
  * ✅ (0.76.1; Contents left out seen on a real X4 Pro with a PDF and a one-chapter EPUB, the rest computer tests only: test/format_features; compiled for the X4 Pro, flash 86.6 % before and after, 740 bytes more (7,208,350 to 7,209,090); **not seen on a reader or in the simulator**) Contents (the toolbar tool, and Select Chapter in the classic list) shows only when the table of contents has two or more entries, so not for TXT, PDF, MOBI, FB2, HTML, RTF, DOC, CHM and notes (one entry each), nor for an EPUB with one entry; the toolbar then has two tools. The Text panel's Embedded Style row is left out for TXT, Markdown notes and DOC (plain paragraphs, nothing to switch). Alignment's Book's Style choice is left out for TXT, notes, DOC and PDF text (no alignment in the page; it would equal Justify). Checked in the converters first: HTML and CHM keep the align attribute (the MOBI filter), FB2 and RTF write text-align, a PDF's text has style marks, so those keep the row. Book menu options still lists every row and saved orders stay valid. The table is in docs/reading-and-files.md.
  * ❌ Not done: the settings screens outside the toolbar (Settings > Reader, and Text Settings of the classic list menu) still show every option; TXT, notes and PDF text are still taken as English for "Hyphenation language: Book language" (documented, not changed); Embedded Style also picks the size of the pieces a very long paragraph is laid out in (320 or 750 words), which a TXT, note or DOC can no longer switch from inside the book.
  * 💤 Before a release: on an X4 Pro and in the simulator, a TXT, a PDF, a note and an EPUB: the two-tool toolbar with touch and with buttons, the Text panel without the Style row, the four-choice alignment list.
* **Release C: scroll mode** (kos25k #30), alone, because it touches every page-based thing (progress, bookmarks, KOReader sync).
  * ✅ 0.75.0 (written 2026-11-13; first run on a real X4 Pro 2026-11-14 in a developer build: it works, a step took about 1.4 s, 699 ms display and 341 ms gray pass, against about 0.6 s for a page turn; ghosting over a long session not judged): Settings > Reader > Continuous scrolling (off by default), Scroll step, Clean screen every N scrolls; the switch as row 13 of the book's Text panel and in Book menu options. lib/ScrollView holds the view math (host-tested, test/scroll_view). The section cache is unchanged (no version bump): the view starts at a line of a cached page and runs on into the next pages. The saved place is the page of the top line, so bookmarks, KOReader sync, the book map and hidden flows are untouched; the top row is kept in scroll.bin.
  * ❌ Not done: chapters do not join (a scroll stops at the chapter's end, the next step changes chapter, as a page turn does): a view over two chapters needs two sections laid out in memory at once. Top and bottom tap zones (the page-turn tap zones are used). The paragraph gap where a paragraph ends at a page's end. A scrolled selection screen (highlight and dictionary show the whole page of the pressed line). The reading log counts a scroll step as a page turn.
  * 💤 Before a release: the device build (this code was never compiled for the device) and its flash cost; the simulator; on an X4 Pro: ghosting photos after 5/10/20 steps and ms per step for each Scroll step, with text anti-aliasing on and off; a whole chapter forward and back in both orientations; free heap while a view is made of two or three pages; a chapter that is still being laid out; pictures, tables, boxes and a drop cap at the view's edges; a highlight made and shown in a scrolled view; a link tapped in the lower page of a view; switching the mode mid-book; reopening on the same line after sleep; swipes against the edge gestures; the Bluetooth page turner and automatic page turn; Greek strings on screen.
* **Release D: SSH** (device only):
  * ✅ (0.75.0, computer tests only, not compiled for the device, never tried with a real gamepad) Gamepad scaffold, input plumbing only: the buttons of one Bluetooth gamepad learned for the reader's actions (Bluetooth Page Turner → Gamepad Buttons), through the raw button edges the SDK already gives (`BleKeyboardHost::popRawButton()`, no SDK change). lib/Gamepad is host-tested (test/gamepad: learn, conflict, another pad, the saved text and its bounds, the settings keys; the routing in lib/BlePageTurner's tick tests). Nothing mapped = no change. [docs/gamepad.md](docs/gamepad.md). Still to do before a release: the device build; one real BLE gamepad (which one Lef has is not known): does it pair, are its codes stable, do sticks at rest hide its buttons. Known limits: buttons only (no sticks, triggers, two buttons at once), one pad, non-turn actions in EPUB only. Analogue axes and hat switches need an SDK change: propose upstream later.
  * 🚧 SSH terminal (written 2026-11-13, 0.75.0; computer tests and a live check against OpenSSH on the computer; 0.75.1: the terminal connected to a real server from a real X4 Pro with the new fixed-width font, SFTP not run on a device): Settings > Connectivity > SSH servers; a line terminal, not vim or htop; BLE keyboard (Ctrl combinations, Tab, arrows) and a key row on the touch screen (Kbd, Enter, Esc, Tab, Ctrl latch, ^C, PgUp/PgDn, arrows, Disconnect); known_hosts pinning with the fingerprint shown at the first connection and a hard stop on a changed key; the password typed each time and never stored, or an Ed25519 key made on the device (sealed under /.vaultink/ssh, shown as text and QR); opened from Settings only, so the lock screen is always in front of it after a wake; ends with the screen (Disconnect, sleep, USB Drive), then Wi-Fi off. docs/ssh.md.
    * Library: wolfSSH 1.6.0 vendored in lib/wolfssh (GPL-3.0-or-later), built only with `VAULTINK_SSH=1` (the X4 Pro envs). wolfSSL gains `WOLFSSL_WOLFSSH`, `HAVE_ED25519`, `WOLFSSL_ED25519_STREAMING_VERIFY`, `WOLFSSL_SHA512` there.
    * Licence: done in the repo (NOTICE, docs/licenses.md, README, the site, the About screen): the X4 Pro binaries become GPL-3.0-or-later from the first release with SSH.
    * Open before a release: the PlatformIO build and its real flash cost (estimate 150 to 210 KB: every object was compiled with the ESP32-S3 toolchain outside PlatformIO, sizes before the linker drops unused code); a bench run with STATUS heap figures before, during and after the key exchange, with and without a Bluetooth keyboard linked, to set `sshdevice::MIN_FREE_HEAP` / `MIN_LARGEST_BLOCK` (60 KB / 24 KB are a first choice, not measured); a password sign-in against a real server; whether the Bluetooth keyboard keeps typing while Wi-Fi is up; how the 8 pt UI font reads in 10-pixel (80 columns) and 8-pixel (60 columns) cells, and whether a real fixed-width font is needed; the redraw rate on the panel.
    * Security review fixes (2026-11-14, after the first PlatformIO build; computer tests and the live check only, **not rebuilt with PlatformIO, not run on a device**): known_hosts has a MAC line keyed from the device secret, and a file that is unreadable, too big or changed outside the device is a hard stop (no "trust?" question, nothing written) with **Forget all host keys** in the SSH list as the reset; the host key that passed at sign-in is kept and compared at every later key exchange; one 30 s deadline for the key exchange and the sign-in, Back or a tap cancels; a typed key waits at most 3 s; only the end-of-file answer ends an SFTP read; a download stops at the listed size or 2 GiB; typed passwords are wiped once the sign-in is over; CSI parameters past the eighth are dropped. Still open from the review: the heap gate is unmeasured; a server can hide the header line for about six seconds with `ESC[?1049h`; the TCP connect (8 s) cannot be cancelled.
    * Where it lives (2026-11-14; computer tests and one simulator build, **not built with PlatformIO for a device, not seen on a device**): the Home row File Transfer is now **Transfer & Remotes** (Greek: Μεταφορά & Διακομιστές) and its screen has two more rows after USB Drive: **Remote servers** (the WebDAV, FTP and SFTP list) and, in builds with SSH, **SSH terminal** (the SSH servers only). Back from a list is that screen again, then Home. Settings > Connectivity keeps its two rows as shortcuts to the same lists; OPDS stays where it was. The Wi-Fi screen with the address keeps the title File Transfer (new text key STR_WIFI_TRANSFER). English and Greek at first; after 0.76.0 (unreleased) the other 34 languages got the texts added since 0.75.0 as well (22 per language: the Home row name and its description, the three new rows with their descriptions, the terminal text size, the Typography Engine settings; their old Home row name moved to STR_WIFI_TRANSFER). These translations are machine-written, not yet reviewed by a native speaker, and corrections are welcome (docs/translating.md). Three longer help texts that name Transfer & Remotes (STR_GUIDE_BOOKS_BODY, STR_CONVERT_COMICS_CAPTION, STR_LIVESYNC_HELP), like the rest of what VaultInk added before 0.75.0, still show in English there. Back from a list puts the cursor on the row that was opened. After a session that used Wi-Fi the device restarts (as before, for a clean heap): to Home after the file browser, and after the terminal to Home when the list was opened from Transfer & Remotes or to Settings when it was opened from Settings > Connectivity; leaving the terminal before the radio came up restarts nothing.
    * Terminal font (2026-11-14, after the first run on a real X4 Pro showed uneven, squeezed letters and diamonds for box lines; computer tests only, **not rebuilt with PlatformIO, not seen on a device**): the terminal now has its own fixed-width 1-bit font, copied pixel for pixel into equal cells (the 8 pt UI font, scaled per letter into 8-pixel cells, is gone from the grid). Four sizes with **Terminal text size** in the SSH servers list: 6 x 12 (80 columns on the 480-pixel side), 8 x 14 and 8 x 16 (60, 16 is the default), 10 x 18 (48); the columns follow the cell width and only whole cells are drawn. Box-drawing characters and block elements are drawn from the font and meet from cell to cell; inverse is white on black. The font is a subset of Terminus Font 4.49.1 (OFL-1.1, in docs/third-party.json and on the licences screen in the SSH builds), 84 KB of flash by the size of its tables (the real cost needs a build). Open: how each size reads on the panel, the default size, bold at 8 and 10 pixels, the size cannot be changed during a session.
  * 🚧 SFTP client on the same library and session code (written 2026-11-13, same state): a third protocol in the WebDAV/FTP browser; browse, download (.part then rename), upload, new folder; the folder is read in batches so the 500-entry cap bounds memory.
  * 💤 Gamepad scaffold: a raw HID report map to the action list. `BleKeyboardHost` is in the read-only SDK and parses only the keyboard and consumer pages, so this needs an SDK change or a raw-report hook.
* 🚧 DOC and CHM books in the firmware (written 2026-11-13/14, Lef's decision of 2026-11-13 to build them; 0.75.0; computer tests only, **not built with PlatformIO, not run in the simulator or on a device**): `.doc` (Word 97-2003) and `.chm` open through the text-book path like FB2/HTML/RTF, listed under the MOBI row (now MOBI / AZW / FB2 / HTML / RTF / DOC / CHM). Our own MIT code, no library: lib/Doc (OLE2 container, FIB, piece table; text only, fields show their result, tables as text, notes at the end; password-protected and Word 6/95 refused) and lib/Chm (ITSF/ITSP directory, #SYSTEM, the .hhc contents order, our own LZX decoder with the window from PSRAM, 2 MB at most). Tests: test/markup_books with a fixture writer for each format, damaged-file loops under ASan/UBSan, one .doc written by LibreOffice, the LZX decoder against 7-Zip both ways and one real 10 KB .chm. [docs/book-formats.md](docs/book-formats.md#doc-and-chm-in-detail).
  * Flash: the three parser files compiled with the ESP32-S3 toolchain outside PlatformIO at -Os are 19.7 KB of code (DOC 7.1, CHM 10.2, LZX 2.4), before the glue, two icons and one string; an estimate of 20 to 30 KB in the firmware, not a measured link.
  * Open before a release: the PlatformIO build and its real flash cost; a run in the simulator and on an X4 Pro; a .doc written by Microsoft Word and a real .chm help file with a contents list and several compressed frames (none was at hand); whether the PSRAM blocks (window, 38 KB of input, the page table) are there on a device with a book open; how long a large .chm takes to lay out; whether the longer row name fits the Book formats list; the Library scan reads each .chm's directory for its title: time on a card with many of them; `.docx` (zip and XML) is a separate item.
* **Not in the firmware** (the companion app or a desktop tool turns them into EPUB, XTC or text): OCR and scanned-PDF reflow, DjVu. A scan is a picture of a page: it needs OCR to reflow, and OCR language data is bigger than the free flash; DjVuLibre is a large GPL library. A converter in the companion app is planned, not written.
* **Dropped:** text-to-speech, Dropbox.

## 0.65.0 plan (from kos25k's issues of 2026-11-01, answered 2026-11-03)
* ✅ (0.65.0, simulator only) #12 Hide Status Bar moved into Customise Status Bar; Book page number "(37)" (an estimate for books) and Page number when bar is hidden.
* ✅ (0.65.0) #20 Battery: drain awake with the light off and on (needs new data; approximate).
* ✅ (0.65.0) #1 four new procedural papyrus looks (aged, cracked, stained, crumpled). ⏳ the system-wide contrast slider waits for his answer on what it should change.
* ✅ (0.68.0, simulator only) #29 Go to page in the book menu under More (estimate by the bracket page number); #14 equal home tiles, bigger Books icon, Books count of books only.
* ✅ (0.69.0, simulator only) #14 favourites star (Continue Reading card, Browse Files, quick settings card), #17 Wi-Fi and Bluetooth marks, #6 sort gear in Browse Files, #15 bigger icons with the file type inside. Waiting on kos25k: #6 what is wrong with Book info's time, #21 his Sleep Screen settings. #6 'most/less used' became 'recently opened' (no open counter exists).
* ✅ (0.70.0, simulator only) #12 Reading presets + More order, #17 long press on the house sleeps and a moon in the icon, #14 Continue Reading spacing, #6 Recently opened removed and Info time is the added/changed time. Asked kos25k what 'filters on the central parent folder' means (the sort already applies in every folder).
* ✅ (0.71.0, simulator only) #17 house and moon side by side, also on the home screen, Bluetooth mark follows the setting; #6 File types in the Browse Files gear. Closed #21 (he withdrew it). Grok and Fable agreed on building all three; they differed on the moon (tap sleeps vs long press only), the long press only was chosen so a mistap can't blank the screen.
* ✅ (0.72.0, simulator only) #6 File types for pictures/drawings/zips + applied to search + reload when the choice changes (he reported 'nothing changes' on his reader; the simulator did change, cause on the device unknown), refresh button; #15 wider Browse Files rows. Closed #12 and #14 (he tested on the real device). #17 'works except in file transfer': asked what happens there. #31 battery standby: waiting for his A/B test (log analysed: about 0.15%/h over 59 h asleep, sleep code unchanged since 0.58.0).
* ✅ closed #27 (he tried a real shutter, works)
* ⏳ #27 Bluetooth shutter: waiting for his test (the page turner may already work).
* ✅ (0.65.0) #28 Flashlight as a built-in tool (S.O.S., blink, steady; brightness, warmth, speed).
* ❌ #26 MOBI/AZW/AZW3 (no parser, flash), #29 PDF reflow (text-only today), #30 Experimental typography (half exists; ligatures/variable fonts don't fit); widow/orphan and hanging punctuation stay as maybes.
* ✅ closed with thanks: #16, #18, #24; #19 closed as not planned (word expansion stays on the list).

## 0.66.0 plan (kos25k #30, #12; answered 2026-11-03)
* ✅ (0.66.0, simulator only) #30 Experimental section (Settings > Reader and the book's Text panel) with switches for ligatures, kerning, widow/orphan control, keep headings with text, and new hanging punctuation. Declined: font weight, variable fonts, OpenType shaping beyond ligatures and kerning. Asked kos25k what he means by Advanced Greek Typography (Greek hyphenation, polytonic and Greek fonts already exist).
* ✅ (0.66.0) #12 Hide Status Bar toggle in the book menu under More.

## 0.67.0 plan (kos25k #26; reopened 2026-11-04)
* ✅ (0.67.0, simulator only) #26 MOBI / PRC: read a record at a time through the text-book path, about 12 KB of flash (the earlier "doesn't fit" answer was wrong, the program partition is 79.6% full with 1.69 MB free). DRM and Huffman MOBI refused with a message; AZW/AZW3 stay out. 0.67.1: Huffman/CDIC added after kos25k's .mobi failed with it (my "rare" was wrong). Later: chapters from page breaks and the guide, EXTH cover; .azw/.azw3 added in 0.67.1 (KF8 reads as plain text in order: no pictures, links or chapters).
* ✅ (0.72.1, simulator only) #17 house tap on File Transfer once connected (the web server loop swallowed the tap); #15 long names end with two dots meeting the extension's dot. #6 'txt and md still show with the switch off': could not reproduce in the simulator (hidden there), asked which screen.
* ✅ (0.72.2, simulator only) #6 'txt and md still appear' was folders drawn with the TXT/MD type icon (the type count ignored File types); the count now follows the switches.
* ✅ (0.72.3, simulator only) #15 Browse Files and Library names use both lines: type right after a short name, cut with two dots only at the end of line 2, none when the name fills both lines; Library has the percent right of the icon.
* ✅ (0.73.0, computer tests) #15 Settings > Reader > Book menu options: reorder and hide the More and Text panels' entries
* ✅ (0.77.1, 2026-11-16; computer tests: test/panel_after_menu; on a real X4 Pro: the swipe over the bottom bar and the Text panel; not on the reader: the classic menu, popups and the last wait fixes) #15 a swipe down from the top edge over the open book menu (toolbar, its panels, or the classic menu) closes the menu and opens quick settings once the page is painted again; still one menu at a time. Not while a popup is up or after the classic menu turned the screen; gives up after 3 s. The other way (quick settings to the book menu) is not written. docs/reading-and-files.md.
* ✅ (0.73.0, computer tests) #29 PDF style: headings, bold and italic from the PDF, shown with Style on, plain with it off; a Style checkbox in the Text panel
* ✅ (0.72.5, computer tests only) #29 filled boxes in a PDF show as em-dash rule lines in the converted text (the borders were dropped because only the words come across)
* ✅ (0.72.4, simulator only) #6 plain folder icons for every folder (he could not paste into a folder with a typed icon; the Move code never looks at the icon, so the real cause is still unknown, asked which step stops).
* 🔶 (0.73.1, computer tests only) battery in sleep (kos25k, follows #31): the log shows about 0.18 %/h asleep and no sleep that woke by itself, so no cause is found. Added millivolts and the wake cause to the battery log, and the frontlight goes off before every sleep on the X4 Pro (was Picco only; whether it leaked is not measured). Open: a current measurement on a device, and the rail that stays on in sleep.
* 🔶 (unreleased, computer builds, not run on a reader) sleep current test T1 (kos25k #31): the X4 Pro's two frontlight pads (GPIO8 cool, GPIO9 warm) are taken off the PWM, driven LOW and held through deep sleep, and the holds are released at boot before the light is set up. Log line at sleep: `SLP frontlight pads held low`. Open: whether it changes the sleep current (a measurement on a device), and that the light still works after a wake.
* 🔶 (unreleased, computer builds, not run on a reader) sleep current test T1, second change (kos25k #31): after the panel's deep-sleep command the X4 Pro's display SPI pads are held through deep sleep at their idle levels (CS GPIO13 and DC GPIO18 HIGH, SCLK GPIO12 and MOSI GPIO11 LOW), and the holds are released at boot before the controller probe and the display setup. BUSY (GPIO6), RST (GPIO14) and GPIO1 are not touched. Log lines: `SLP display SPI pads held (CS/DC high, SCLK/MOSI low)` at sleep and `Display driver: <name> (variant NN)` once at boot. Open: whether it changes the sleep current, and that the screen still paints after a wake.
* ✅ (0.75.0, checked on a real X4 Pro in a developer build) Gallery: interlaced PNGs and PNGs with 16 bits per channel are shown (PNGdec refuses both with error 5, so two of eight vault attachments were an empty frame on the device). A second decoder (lib/Epub/Epub/converters/PngSlowDecoder) samples the picture into a gray canvas of the output size, then it is dithered and cached like any other; it also serves pictures in books and the full-screen view. A page now shows first with the cached thumbnails and fills in the rest. Open: which of the two kinds the device's pictures are, the time per picture, and whether a full-screen canvas fits in memory.
* ✅ (not released; tried on a real X4 Pro 2026-11-15: 'Image 01.png' now shows its dark picture and the '[GFX] Outside range' line no longer appears when the Gallery opens) Gallery: a dark picture was a black box. The grid is drawn in one black-and-white pass, where every gray level below white is black, and the 4-level dither only gave white pixels from gray 157 up (-40..+35 around a threshold of 192). Thumbnails now get a two-level dither over the whole range (`RenderConfig::oneBit`, JPEG and PNG), in new caches named `..._bw.pxc`; the old thumbnail caches stay on the card unused. The interlaced decoder itself is checked: gradients (gray, RGB, palette, RGBA, 8 and 16 bit) decode the same with and without Adam7 and agree with Pillow. The picture was just dark: it was black because of the 4-level dither, not the decoder. Also the '[GFX] Outside range' line when the Gallery opens: the header rule was drawn to x = screen width, one pixel past the edge.
* ✅ (0.79.3; checked on a real X4 Pro 2026-11-29 with a dark portrait PNG) Picture viewer: PNGs were drawn in the black-and-white pass only, so every gray level below white was black and a dark picture lost its midtones. They now get the gray passes JPEGs get (BW + LSB + MSB + BW, four decodes). Since the CrossPoint import; not a regression.
* ✅ (0.77.0; computer tests and builds only, not tried in the simulator or on a device) Vaults are not books (decided 2026-11-15). Only the folders in `/Vaults` are vaults: a top-level folder that holds `.obsidian` is an ordinary folder again. The Library never lists anything in `/Vaults` (every reader rebuilds its index once), and a vault's files are not put in the recent list, on the Continue Reading card, in Favourites or in Random page!; entries saved earlier are dropped when the lists load. The Vaults screen keeps its own recent notes (`/.vaultink/recent-notes.txt`), which starts empty. Search and Browse Files are unchanged. Open: anyone with a vault outside `/Vaults` has to move it there.
* ✅ (0.75.0, checked on a real X4 Pro in a developer build) Library opens with the list first: the read percents of the visible rows come with a second paint, are kept by path while the screen is open, and are read without the protected-content check. A MOBI, FB2 or text book is no longer handed to the ZIP reader (no more "EOCD signature not found" errors in the log). Open: the time to the first paint on the device (it was about 3.5 s).
* ✅ (0.75.0, checked on a real X4 Pro in a developer build and seen in the simulator) Home rows fit the screen: with all 10 rows on, the tiles shrink, then close up, then Books and Vaults go to the plain size, then the status lines go, so no row is cut off under the Continue card (it was worked around by hiding Gallery and Favourites). Open: 10 rows in landscape still don't fit.
