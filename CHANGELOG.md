# VaultInk changelog

Every release, newest first. The device shows the new entries once after an update.

## 0.81.0 (2027-01-01)

New page turn options, real file dates, and many fixes.

Computer tests and builds only, not run on a reader yet. LiveSync was tested against a local server: back up your vault before the first sync.

- **Tilt Gesture** (X3): turn pages by tilting, twisting like a steering wheel, or either (kos25k #46).
- **Hold to turn pages**: Long-Press Button Behavior > Turn Pages, every 0.1 to 1 second (kos25k #43).
- **Battery current in the status bar** (X3), off by default (kos25k #49).
- **Files the reader writes carry the real date and time** (kos25k #41).
- **LiveSync**: only notes deleted or renamed on purpose are deleted on the server. Fewer conflict copies, and nothing is sent after a passphrase change until you import the setup again.
- **Web page and WebDAV**: saved logins and keys can't be downloaded, and moving or replacing a file keeps the old one until the new one is in place.
- **Books**: fixes for lost text in EPUB, PDF, MOBI, HTML and CHM, and for damaged files.
- Fixes for bookmarks, Library, fonts, Habits, Sudoku and VaultEUC.

Good to know:

- Each book is processed once more when you first open it; big PDFs take minutes. In converted books your place can shift a little.
- Notes you deleted on the reader but didn't sync before this update: delete them in Obsidian too.
- OPDS logins go only to the catalog's own address, so books served from a second server with the same login are refused.

## 0.80.4 (2026-12-19)

Tilt page turn settings on the X3.

Tested on a computer only:

- **Tilt Sensitivity** (Settings > Controls): Low, Medium, High or Maximum. Medium is the speed tilt page turn always used (kos25k #46).
- **Tilt Turns** (Settings > Controls): both ways, next page only, or previous page only.
- Both only show on readers with a motion sensor, like Tilt Page Turn.

## 0.80.3 (2026-12-19)

Battery current on the X3.

Tested on a computer only:

- **The Battery page shows the current in mA on the X3** (Settings > System > Battery), the X3's battery gauge reading, updated every second (by the gauge's default it reads 0 under 5 mA), while the page is open (kos25k #45). The reader can't measure anything while it sleeps, and the gauge counts in 1 mA steps, so there is no µA figure. The X4 Pro's gauge has no current reading, so nothing changes there.

## 0.80.2 (2026-12-19)

Font downloads on the X3 and X4, part two.

Tested on a computer only:

- **Downloading a font works on the X3 and X4.** With 0.80.1 the font list opened, but a download stopped with a memory error: the list itself used about 21 KB (kos25k #36). A single download now frees the list while it runs and loads the list again after. "Download all" and "Update all" are unchanged and can still run out of memory on the X3.

## 0.80.1 (2026-12-19)

Font downloads on the X3 and X4.

Tested on a computer only:

- **Manage Fonts works on the X3 and X4 again.** The font list ran out of memory while it was read, so the screen said the list was invalid (kos25k #36, seen in his log on 0.80.0). The list is now read one font family at a time (from CrossPoint #4695).

## 0.80.0 (2026-12-19)

Fixes for the X3 and X4, and a batch of fixes from CrossPoint, for every device.

Checked by kos25k on his X3:

- **No more crash when the memory is short.** The debug log no longer takes 64 KB, and file transfer says no instead of crashing.
- **Holding Up or Down moves one item every half second** in lists, the reader menu and the Library. A hold used to jump a page (kos25k #35).
- **Library with buttons:** Down from the tabs goes to All / Books only, Confirm switches it, Down again goes to the list (kos25k #39). It could only be tapped before.

Tested on a computer only:

- **Library:** the Recent / ↑% / ↓% bar takes the button focus too, one Down after All / Books only; Confirm goes through the three (kos25k #39).
- **Settings > Controls > Short Back in Books Goes To:** Home, Browse Files or Library (kos25k #37). It replaces Short Back to File Browser and keeps its choice. A long Back goes to the file browser when the short one goes Home, and Home otherwise.
- **File transfer leaves about 5 KB more memory free** (from CrossPoint #4288 and #4286).
- **From CrossPoint:** no saved passwords over WebDAV (#4263); plugin tokens survive a failed write (#3956); TXT and Markdown with broken UTF-8 are repaired instead of cut off (#4643); no hyphens in headings (#4442); TrueType letter spacing rounded once (#4431); dictionary folder names longer than 31 bytes (#4507) and the reader line spacing in plain text definitions (#4633); the side buttons on dictionary pages (#4512); soft hyphens left out of contents titles (#4659); shaded boxes stay readable (#4587); the page counter on the last page (#4410); the bottom margin with a thick progress bar (#4444); a clip selection can reach the end of the page (#4306); the Home cover after a cache delete or theme switch (#4432, #4329); button remapping finishes on release (#4254); bidi brackets (#4295); XTC bit depth (#3806); section files never hold stale bytes (#3813); BMP, ZIP, image and file browser fixes (#4472).
- Books are laid out again the first time you open them after this update.

## 0.79.3 (2026-11-29)

Pictures in gray, for every device.

Checked on my X4 Pro (2026-11-29):

- **PNG pictures show their grays.** The picture viewer drew PNGs in black and white only, so a dark picture (a portrait in my vault) lost its face and came out almost all black. PNGs now get the same gray passes JPEGs always had. They take a bit longer to open.

## 0.79.2 (2026-11-29)

Fewer big gaps in justified text, for every device.

Checked on my X4 Pro (2026-11-29):

- **No more one-word lines stretched across the page.** Past a certain looseness every line used to count as equally bad, so a paragraph with words that can't be broken (like `VtM-Serkan/Sessions/),`) could end up with one line holding a single word and a huge gap. Now a looser line always counts as worse, and the space is shared by a few lines. A paragraph still never takes more lines than before.
- Books and notes are laid out again the first time you open them after this update.

Tested on a computer only:

- The X3 and X4 build has the same fix; it has not run on either reader yet.

## 0.79.1 (2026-11-28)

Fixes for reading a vault, for every device.

Checked on my X4 Pro (2026-11-28):

- **Odd characters in names.** A folder whose name starts with a letter the menu font lacks (a Korean ㅡ in my vault) showed a diamond. Letters the font can't draw, and emoji, are now left out of the shown name only, so the folder still opens.
- **Bases and Dataview blocks** show one line, "Obsidian Bases view (open it in Obsidian)" or "Dataview query (open it in Obsidian)", instead of their raw text.
- **Home in a note** (Go Home in the menu, or the Home gesture) opens the vault's home note: the Homepage plugin's note, else Home.md or index.md, else the vault's folder. Books still go to the Home screen.
- **Continue Reading** on the Home screen resumes the vault note you read last, on the same page.

Tested on a computer only:

- Reopening a note after ticking a task keeps your page.
- The X3 and X4 build has the same fixes and still fits (96.4%); it has not run on either reader yet.

## 0.79.0 (2026-11-24)

VaultInk for the Xteink X3 and the original X4.

- **A build for the X3 and X4.** Both use the ESP32-C3 chip and share one firmware, which finds out which of the two it is on when it starts. Install it from the install page (pick X3 or X4) or with `vaultink-0.79.0-x3-x4.bin` on the SD card. The update check on the reader picks the file for its own model.
- **What's smaller there.** To fit the C3's flash, only Noto Sans 14 pt is built in; other sizes and fonts download to the SD card from Manage Fonts. No TTF/OTF fonts, SSH, SFTP or USB Drive, and the GitHub certificate check is off.
- **Not tested on a device.** It builds and fits (6.3 of 6.55 MB), but nobody has run it on an X3 or X4 yet. LiveSync, big PDFs and big pictures may run short of memory on the C3. Please report what works.
- The X4 Pro firmware is the same as 0.78.1, plus the build fixes for the simulator.

## 0.78.1 (2026-11-18)

Fixes for Wi-Fi, the file browser header and GitHub downloads.

Checked on a real X4 Pro (2026-11-18):

- **GitHub's certificate is checked.** The update check, the font list and font downloads now check GitHub's certificate in the release too. They all worked on my reader, also after it had lost the date and had to set it first.
- **Long folder names in the file browser** end with "…" before the refresh, settings and search buttons, instead of running under them.
- **Wi-Fi log.** Each join now logs the scan, the try and, when it gives up, why. My saved network joined on the first try in all 5 joins.

Tested on a computer only:

- **A saved network that ran out of time gets a second try** before the list is shown, as long as it fits in 30 seconds. A wrong password or a missing network still gets one try. On my reader the timeout ("Saved network didn't join") did not happen again during the test, so the second try itself has not run there yet.
- **Sync all popups.** In LiveSync's Sync all, each vault's "Syncing..." box now replaces the one before it. Before, a shorter vault name left the edges of the last box around it. Sync all ran fine on my reader with this build, but the reader can't take screenshots during a sync, so I haven't seen the new box itself yet.

## 0.78.0 (2026-11-18)

More even word spacing, a smaller firmware, and fixes from CrossPoint 2.0.0.

Checked on a real X4 Pro (2026-11-18):

- **Even word gaps with hyphenation on.** Justified text with hyphenation is now broken a whole paragraph at a time, weighing each hyphen against loose lines, instead of filling one line after another. The big holes between words are gone, and a paragraph never takes more lines than before. Building a short chapter took about 0.17 s longer on my reader; a big chapter showed no difference.

Tested on a computer only:

- **Gap numbers.** In the simulator, Fira Sans 16 pt justified, the widest word gap went from 94 to 48 px on my Greek test text and from 134 to 65 px on English. English gets a few more hyphens than before.
- **Hyphenation by script.** In a book with no language set, Latin words take the patterns of the interface language (or English) and Cyrillic words take Russian ones.
- **35 KB smaller firmware.** A debug trace in the TLS library is compiled out (from CrossPoint #4213).
- **From CrossPoint 2.0.0:** a crash on the OPDS book details screen is fixed (#4165), .dict.dz dictionaries unpack in 8 KB pieces so they need less free memory (#3826), and some debug-only work is skipped in release builds (#4250).
- **Sleep.** The frontlight and display pins are held at a fixed level while the reader sleeps. Whether that lowers the drain is not measured yet.

## 0.77.2 (2026-11-16)

A fix for Wi-Fi when the last network is not around.

Checked on a real X4 Pro (2026-11-16):

- **Saved networks in range are joined first.** Before, the reader tried the last network it used (a phone hotspot of mine that was off) and then went on from there. Now it scans first and joins the strongest saved network in range without asking. On my reader it skipped the hotspot and joined my home Wi-Fi in about 7 seconds.

Tested on a computer only:

- **No more jump to Add hidden network.** When no saved network is in range, the network list shows why, with Scan again. Cancelling LiveSync says it did not sync for lack of Wi-Fi.
- **A scan that fails or finds nothing** is tried once more after a restart of the Wi-Fi radio, then up to three saved networks are tried directly. I saw scans come back empty on my reader after about 12 minutes awake; why, I don't know yet.
- **Sync on wake** scans and joins a saved network in range within 20 seconds in all, and skips the sync quietly if there is none. It never opens the network screen.

## 0.77.1 (2026-11-16)

Fixes for two things kos25k reported after 0.77.0 (#30, #15).

Checked on a real X4 Pro (2026-11-16, Fira Sans 16 pt, a Greek test book):

- **Words no longer glue together.** With Space condensing and Optical spacing on, a word gap could shrink to almost nothing. A gap now never goes under 60% of the font's space. Minimal punctuation still leaves its half space.
- **Letter spacing has five steps**: Off, Small, Medium, Large and Max. On a loose line the spare room goes between the letters first, so the word gaps stay closer to normal. On my test page Large and Max looked about like Medium.
- **A swipe from the top edge works over an open book menu** (#15). It closes the menu and opens quick settings, with no tap on the page first. Tried over the bottom bar and the Text panel; a swipe in the middle of a panel does not open it.

Tested on a computer only:

- With Hyphenation on, a very loose line can take one or two words from the line above. A line of three long words that can't be split still stretches.
- The swipe over the classic list menu, and no swipe while a popup is up. A key, a touch or a remote click during the short wait calls the panel off.

Known: a font size is saved as a place in that font's list of sizes, so switching fonts can change the size. The GitHub certificate check is still off in release builds.

## 0.77.0 (2026-11-16)

LiveSync for more than one vault, vaults that stay out of the Library, and two more Typography Engine settings asked for in #30. Each part says whether I checked it on my X4 Pro.

Checked on a real X4 Pro (2026-11-16):

- **LiveSync pulls whole vaults with pictures.** A Sync all of two vaults of mine (about 340 and 75 files) finished in about 2 minutes with nothing skipped, and the free internal memory never went under 90 KB. It took several runs to get there. The first pull stopped at the third file on a picture (the JSON library could not hold a string over 65,535 characters). The next brought about 150 files and then got no answers, and the reader went to sleep. Another left 104 bytes of internal memory, and one skipped three pictures of about 1.5 MB. What changed: a file's pieces are fetched in batches and written batch by batch, a picture stored as one piece is decoded inside the answer's own buffer, a sync keeps its memory in PSRAM, a request is sent whole, and the waits are shorter (10 s for a connection or the start of an answer, a silent server stops the sync after 30 s; one dead request had cost 168 s). Each fix has computer tests; on the reader I checked the result, not each fix on its own.

Tested on a computer only:

- **Up to four vaults in LiveSync** (the two-vault Sync all above ran on the reader; the rest here did not). Each profile is one database synced into its own folder under /Vaults, with a name you choose. Paste the vault's Setup URI on the web page with a Vault folder name, then finish it on the device. Settings > Vaults > LiveSync lists the profiles with Sync all, and the Sync tile and sync on wake go through them one after the other. The setup you have now becomes profile 1. Two profiles can't share a folder, a folder's sync state belongs to its vault, and Finish setup asks before the first sync into a folder that already has files. `scripts/livesync_setup_uri.py` re-encrypts a Setup URI with a new passphrase. Guide: docs/livesync.md.
- **A file that can't be fetched is skipped**, not the whole sync. It is listed with a reason in /.vaultink/<id>/livesync/skipped.txt, counted in the result line and tried again by the next sync. The sync still stops when the server itself can't be used, after more than 20 failed requests in a row, or when the skip list is full.
- **Vaults are not books.** Only the folders in /Vaults are vaults; a folder with .obsidian anywhere else is an ordinary folder again. Nothing under /Vaults shows in the Library, Recent, the Continue Reading card, Favourites or Random page. The Library index is rebuilt once after the update. The Vaults screen keeps its own recent notes.
- **Typography Engine: Space after punctuation and Optical spacing** (kos25k #30). Both are off by default, so nothing changes until you turn one on. Space after punctuation is Normal, Minimal or None: Minimal keeps half a space after , . ; : · ! ? and a closing quote or bracket, and justification leaves it alone; None leaves no space, and the line can still break after the mark. Optical spacing corrects each word gap by the empty room the font leaves beside the two letters around it. Left-to-right text only. Tried on an X4 Pro with Fira Sans 16 pt.
- The reader no longer goes to sleep right after a long job (a sync, a PDF conversion or a download of 5 seconds or more).
- LiveSync errors say what failed: the certificate hint shows only for a failed TLS handshake, and a server that could not be reached or did not answer says so. WebDAV uploads use the same fixed request code.

Known: in the earlier runs some requests got no answer from the server, and I did not find out why. The last run had none skipped. The GitHub certificate check is still off in release builds.

## 0.76.1 (2026-11-15)

A fix for PDFs that crashed the reader, and a book menu that shows only what the book's format supports. I found the crash with PDFs of my own: opening two big ones gave "System Crash".

Checked on a real X4 Pro:

- **Big PDFs open again.** Three PDFs of my own (24, 58 and 74 MB; the 58 MB one has 2472 pages) were converted from scratch and opened; two of them crashed before. The crash dump decodes to the PDF text extractor: it calls itself once per form inside a form and each call took 8.4 KB of stack, so by my estimate a page with three nested forms needs about 32 KB on a 24 KB task stack. A calculation, not something I could measure before the fix. After it, on the first run, the least free stack was 10,272 bytes (about 14 KB used). The extractor also uses far less memory: its tables are sorted lists instead of hash maps, the object cache is capped at 48 KB, and the free internal memory never fell below 99 KB in my three runs (it fell to between 112 and 140 bytes before). A conversion took 1.5 to 6 minutes. During one, small allocations (64 bytes and up) are placed in PSRAM; that is a global setting while a PDF converts, and it is switched back after.
- **A guard against running out of memory:** if free memory gets low, the extractor drops what it can reload, and if that is not enough it stops with a message and removes the half-written text. It never fired in my three runs; the test is on a computer.
- **The book menu shows only what the format supports** (kos25k #30). A book with one chapter (every PDF, TXT, MD note, MOBI, FB2, HTML, RTF, DOC and CHM, and an EPUB with one entry) has no Contents tile: the menu has Text and More. Seen on the reader with a PDF and a one-chapter EPUB. On a computer only: Embedded Style is hidden for TXT, notes and DOC, and "Book's style" is not offered for TXT, notes, DOC and PDF text, where the page is laid out as Justify. Settings > Reader still lists everything, and Book menu options still lists every row. The table of what each format shows is in docs/reading-and-files.md.

Tested on a computer only:

- The update check, the firmware download and the font list now say why they failed: the date is not set, the certificate was not accepted, there is no Wi-Fi, or the server cannot be reached. Where the certificate check is on (my developer build; it is still off in release builds) they never fall back to an unchecked connection, and a failed download leaves the old firmware in place.
- The developer link has `CLOCK UNSET` (full developer builds only, never in a release) to test that.
- The 34 languages other than English and Greek now have the texts added since 0.75.0 (Typography Engine, Transfer & Remotes and the others). They are machine-written and not checked by a native speaker; corrections are welcome (docs/translating.md).

Known: the GitHub certificate check is still off in release builds, and the backup and restore page is not published. A PDF this size needs a few minutes to convert the first time.

## 0.76.0 (2026-11-15)

The Typography Engine you asked for in #30, a Settings fix and two Gallery fixes. Each item says whether I checked it on my X4 Pro.

Checked on a real X4 Pro:

- **Typography Engine** (kos25k #30): Settings > Reader > Typography Engine, and the last row of a book's Text menu (it can be hidden or moved in Book menu options, and Reading presets keep it). All of it is off by default, so nothing changes until you turn something on. **Space condensing** (90 to 50%): a justified line may shrink its word gaps to fit one more word or syllable. **Letter spacing on loose lines** (Small, Medium): when a gap would grow by more than half a space, part of the room goes between the letters. **Locked space after a quote or dash**: the gap after a leading dash or a lone opening quote keeps its width. **Hyphenation mode**: patterns (as before), soft hyphens only, or off. **Letters before and after a hyphen** (1 to 5) and **Hyphenation language** (the book's language, or one of the 13 pattern sets, by name). I wrote it from published ideas, with no code from KOReader. I tried every setting on an English page, a Greek page and a dialogue page. 50% condensing is too strong (some gaps nearly vanish), and on the pages I looked at 70 and 80% changed nothing. It only works on left-to-right text: right-to-left, mixed-direction, CJK and ruby paragraphs are laid out as before.
- **The bottom row of Settings (System) reacts to a tap** without scrolling first. The list was 4 px too tall for its rows, so the last row was drawn clipped and got no touch area; the padding above the section headings now takes up the difference.
- **Dark pictures in the Gallery** are no longer solid black boxes. The grid is one black-and-white pass, and its dither turned every picture darker than about 60% gray to black; it now uses a two-level dither over the whole range. My "Image 01.png" was just a dark picture. The thumbnails are made again once (the old ones stay on the card, unused, in /.crosspoint/thumbs).
- The first Typography Engine popup in a book wraps long names, so every row shows its value (seen on the reader).
- The `[GFX] Outside range` error line when the Gallery opened is gone: its header rule was drawn one pixel past the edge (the search bar in a book had the same off-by-one).

Tested on a computer only:

- The Hyphenation switch agrees in Settings, on the web page and in the book when the Hyphenation mode is Off (turning it on puts the mode back to Patterns). The web settings page reads the list again after a save.
- A hand-edited condensing value below 50 means Off.

Every book is laid out again the first time you open it (the layout cache has a new version).

Known: the GitHub certificate check is still off in release builds. On my developer build it passed for the update check and the font list; the firmware download was not run. The backup and restore page for the web loader is written but not published: it failed to connect to a real reader in my browser. Only English and Greek have the new names; the other languages show them in English.

## 0.75.1 (2026-11-14)

A patch on 0.75.0: the SSH terminal gets its own font, and File Transfer on Home becomes Transfer & Remotes.

Checked on a real X4 Pro:

- **The SSH terminal connected to a real server** (a DietPi box) from the reader, and it has **its own font**: a fixed-width 1-bit font made from Terminus, drawn pixel for pixel in a grid of whole cells instead of the scaled UI font, so it is crisp. Four sizes: 6x12, 8x14, 8x16 (the default, 60 columns across the 480 px screen) and 10x18. It has box-drawing and block characters, bold and Greek. Zero-width characters take no cell, and the line and paragraph separators start a new line. Settings > Connectivity > SSH servers > Terminal text size. SFTP has still not been tried from a device.
- **File Transfer on Home is now Transfer & Remotes** (Greek: Μεταφορά & Διακομιστές). Its screen holds Join a Network, Calibre Wireless, Create Hotspot, USB Drive, Remote servers (WebDAV, FTP, SFTP) and SSH terminal. The Wi-Fi screen inside still says File Transfer. Settings > Connectivity keeps both server lists as shortcuts. Leaving an SSH session started from Transfer & Remotes returns to Home.

Not checked on a device: whether the Greek name fits its row.

Also in it (tested on a computer):

- The licences screen and docs/licenses.md list the terminal font: Terminus Font 4.49.1, SIL OFL 1.1. The subset in the firmware is called "the terminal font", as that licence asks of a changed copy.
- The X4 Pro firmware is about 85 KB bigger with the font (86.4% of the app slot).
- CI fixes: the formatter skips the vendored wolfSSH, and two cppcheck findings.

For developers:

- Developer builds only, never in a release image: `scripts/devlink.py push-update` sends your own developer build to the reader over Wi-Fi from a computer on the same network (the new FETCH command; tried on a real X4 Pro), STATUS says whether GitHub's certificate is checked (`verify_github`), and `scripts/devtest.py` plays scripted tests (docs/devlink.md).

Known and not fixed: the bottom row of Settings (System) ignores a tap until you scroll the list; the Books list still takes about 1.75 s to show; I haven't judged how readable the smallest terminal size (6x12) is on the panel; only English and Greek have the new names, the other 34 languages keep File Transfer on Home and show the new rows in English.

## 0.75.0 (2026-11-14)

Scroll mode, more formats and network tools, and the first release with parts checked on a real X4 Pro over the new developer link. Each item says how far it was tested: on a real X4 Pro, or on a computer only.

Checked on a real X4 Pro (a developer build of this code, over USB):

- **Search no longer freezes** the reader. Opening Search used to block for about 12 seconds on a vault of a few hundred notes while the index was checked, and memory ran very low. Now the keyboard appears in 0.8 s instead of 12.7 s, and a search of unchanged vaults is ready in about 2 s (the repeat index check takes 0.4 s, the results come about 2.3 s after you confirm). An unchanged vault costs one walk of its folders (a fingerprint in `state.txt`): no note is opened and the index is rewritten only when a note was added, changed or removed.
- **Gallery shows interlaced and 16-bit PNGs.** The PNG library refuses both, so those pictures were an empty frame. A second, slower decoder draws them. A page now shows first with the thumbnails it already has and fills in the rest.
- **Library shows the list first.** The list shows in about 1.8 s instead of 3.5 s. The read percents of the visible rows come with a second paint. A MOBI, FB2 or text book is no longer handed to the ZIP reader, so the false "EOCD signature not found" lines are gone from the log.
- **Home rows fit the screen**: with all 10 rows on, the tiles shrink, then close up, then Books and Vaults go to the plain size, so no row is cut off under the Continue card. In landscape 10 rows still don't fit.
- **Scroll mode** (kos25k #30): Settings > Reader > Continuous scrolling (off by default), with Scroll step and Clean screen every N scrolls, and a checkbox in the book's Text panel. An EPUB, and anything else the EPUB reader shows, scrolls instead of turning pages. It works on the device, but the whole screen refreshes on every step: a step took about 1.4 seconds against about 0.6 for a page turn. There is no partial refresh yet, and ghosting over a long session was not judged.
- **The HTTPS certificate check for GitHub works** in a developer build: wolfSSL was built without SHA-384, which GitHub's certificate chain is signed with, so the checked connection failed (error -232). With SHA-384 compiled in, the update check, the font list and a firmware download all passed with the check on. The release build still does not check GitHub's certificate: the switch stays off for one more release. Wikipedia and the translation lookup are always checked.
- **Open-source licences**: Settings > System > About > Open-source licences shows the GPL-3.0-or-later statement and lists every library, font and icon, and docs/licenses.md has the same list with the file each licence was read from.

Tested on a computer only (host tests, some in the simulator), not on a device:

- **Translate lookups**: when the dictionary has no entry, the Not found message offers Translate next to Wikipedia. Only the selected word or phrase and the two language codes are sent, and a question says so before the first use. It asks MyMemory (free, no key, 5000 characters a day) or a LibreTranslate server of your own (Settings > Connectivity > Translation). The reader has never connected to either service.
- **SSH terminal and SFTP client** (X4 Pro builds only): Settings > Connectivity > SSH servers. A shell on your own server on a line terminal (no vim or htop), with a Bluetooth keyboard or the key row on the screen, and SFTP in the same file browser as WebDAV and FTP. The password is typed at every connection and never saved, or the device signs in with its own Ed25519 key. The server's key is pinned at the first connection and a changed key is refused. Tried on a computer against a real OpenSSH server, never on a device (docs/ssh.md).
- **DOC and CHM books**: Word 97-2003 `.doc` files and `.chm` help files open as text books, listed with the MOBI row (now MOBI / AZW / FB2 / HTML / RTF / DOC / CHM). No formatting or pictures in a DOC, no pictures or links in a CHM; password-protected files and `.docx` are refused (docs/book-formats.md).
- **Gamepad buttons** (a scaffold): the buttons of one Bluetooth gamepad can be learned for the reader's actions under Bluetooth Page Turner > Gamepad Buttons. Buttons only, no sticks or triggers. It has never seen a real gamepad (docs/gamepad.md).
- **Auto warmth by the sun**: the Night Window setting can run from sunset to sunrise. Type your latitude and longitude and the times are worked out on the device (checked against USNO tables on a computer).
- **Gestures inside Reading presets**: Save preset asks "Include gestures", so a preset can carry your gestures and Quick Menu.
- **Developer link, debug page and a developer build you can install**: the developer build answers status and log requests over the USB cable. The one offered on the install page is read-only. It can't read or write your files or settings, press keys or flash anything. It can reboot the reader, change the log level, take a screenshot and write a small bench log to the card. The debug page (Chrome or Edge) makes a report file from it and uploads nothing. My own test runs used the full developer build; the read-only one and the debug page have not been tried on a reader yet (docs/debug-page.md, docs/devlink.md).

Licence: the X4 Pro firmware now also holds wolfSSH (GPL-3.0-or-later), next to wolfSSL (GPL-2.0-or-later) and Apache-2.0 libraries, so the firmware binaries are distributed under the GPL-3.0-or-later, with the source in this repository. VaultInk's own code stays MIT (NOTICE, docs/licenses.md).

Known and not fixed: the bottom row of Settings (System) ignores a tap until you scroll the list.

## 0.74.0 (2026-11-11)

A KOReader-parity milestone: new reading tools, more book formats, and file and highlight transfer. Everything here was tried on a computer and in the simulator, not on a device.

- **Book map** (More menu, EPUB): the book as one strip with a segment per chapter, a marker for where you are, ticks for bookmarks and highlights, and a "you were here" mark. Drag along the strip and let go to jump, or tap a bookmark tick to open it. There is no partial screen refresh yet, so dragging redraws the whole frame (at most five times a second). The chapter lists (Contents and the Select Chapter screen) now show each chapter's estimated start page.
- **Hidden flows** (EPUB): long press a chapter in the chapter list (or hold Confirm on button screens) to leave it out of the page count, page number, Go to page, Go to % and the progress percent. The chapter can still be read. KOReader sync and bookmarks keep the real numbers.
- **Gestures and the Quick Menu**: Settings > Reader > Gestures sets what the four corner taps, the centre tap and the four swipes do in the reader (next or previous page or chapter, reader menu, Quick Menu, night mode, frontlight, light panel, bookmark, refresh, screenshot, go home). Every row starts on Default, which is exactly how it worked before. The Quick Menu is a popup of up to six actions you choose. Reset gestures puts everything back. The buttons and the edge gestures can't be changed, so you can't lock yourself out.
- **FB2, HTML and RTF books** open like text books, with Greek in UTF-8, Windows-1253 and ISO-8859-7 (RTF too). Pictures and chapters are left out. They share the "MOBI / AZW" row of the Library format filter, so every .html on the card now shows in the Library.
- **Auto warmth by the clock**: Settings > Display turns the light warmer, and optionally night mode on, between two hours you pick. It acts only when the window starts or ends, a wake at night stays warm, and it needs the clock set.
- **Wikipedia lookup**: when the dictionary has no entry for a word, you can look it up on Wikipedia in the book's language (a plain-text summary). The connection is always certificate-checked.
- **Highlight exports**: Settings > Connectivity > Highlight Exports sets a Readwise token and a Memos server. Send a book's highlights from the Clippings screen or the Highlights export. Sent highlights are remembered, so sending again skips them. The Readwise and Memos fields were written from memory and no real server was tried (docs/exports.md).
- **WebDAV and FTP clients**: Settings > Connectivity > WebDAV and FTP servers. Browse a server, download a file into an SD folder you choose, upload a file from the card, make a folder. FTP is not encrypted and asks before every connect, and so does http://.
- **Certificate checks**: KOReader sync has a Check certificate switch (off by default). The update check and GitHub downloads are not checked yet, as before: that code is written and waits for a test on a real device.
- **Battery log** (from 0.73.1) also records the battery voltage and why the device woke, and the light goes off before every sleep.
- **Docs**: USB Drive (File Transfer over the USB-C cable) and the Power + Down screenshot combo now have guide pages.
- **Licence note**: wolfSSL (TLS 1.3) is GPL-2.0-or-later, so the firmware binaries are distributed under the GPL terms, with the source in this repository. VaultInk's own code stays MIT (NOTICE).

Not in this release: scroll mode (it needs a test on the device first), the SSH terminal and SFTP, the gamepad scaffold, and gestures as profiles inside Reading presets.

## 0.73.1 (2026-11-10)

Battery in sleep (kos25k, follows #31).

- **The battery log records more.** Each line in `/.vaultink/battery-log.tsv` can now end with the battery voltage in millivolts and why the device woke (power key held, USB power, power key not held and so on). The Battery page rates are the same. If the device wakes by itself at night, the log now shows it.
- **A wake that is not held through the check is logged.** The device goes back to sleep as before, but writes a wake and a sleep line, so you can see it.
- **The front light goes off before every sleep** on the X4 Pro too (it was only the Picco), including after a wake that goes straight back to sleep. I haven't measured whether the light used current in sleep.

From the log you sent, the device lost about 0.18% an hour asleep and did not wake by itself. I haven't found the cause yet. Tried on a computer, not on a device.

## 0.73.0 (2026-11-08)

Book menu options and PDF style (kos25k #15, #29).

- **Book menu options** (kos25k #15): Settings > Reader > Book menu options (the last row). Pick the **More** or the **Text** panel, then tap an entry to pick it up and tap where it goes, or switch to show or hide and tap an entry to hide it. Reset puts the panel back. Back and Go home in More always stay, and a panel is never left empty. Contents is the chapter list, so it has nothing to arrange.
- **PDF style** (kos25k #29): a PDF's text now keeps its headings, bold and italic (read from the PDF's font sizes and font names), and the boxes of 0.72.5. They show when Style is on, and a plain text shows when it is off. There is a **Style** checkbox at the bottom of the book's Text panel, and Settings > Reader > Text settings > Style does the same. A PDF is converted again the first time you open it with 0.73.0.

Tried on a computer and in the simulator, not on a device.

## 0.72.5 (2026-11-08)

PDF boxes show as rule lines (kos25k #29).

- **PDF as text** (kos25k #29): a tinted box in a PDF (a callout, a note, a code block) used to lose its box, because only the words come across. Now a line of twelve em dashes goes above and below the text that sat in a filled box, so you can see where it starts and ends. Only filled boxes count: chart frames, table borders, page backgrounds and pages with many boxes are left alone. A PDF you already opened keeps its old text until it is converted again (delete its folder under `/.vaultink/pdf/` to redo it).

Tried on a computer with his test PDF and about 50 others, not on a device.

## 0.72.4 (2026-11-07)

Plain folder icons (kos25k #6).

- **Folders** (kos25k #6): every folder has the plain folder icon again. The file type written inside it (0.69.0) is gone: it looked like the folder held only that type, and it read the folder from the card for every row. Files keep the type inside their page icon.

Tried in the simulator, not on a device.

## 0.72.3 (2026-11-07)

Names that use both lines, in Browse Files and the Library (kos25k #15).

- **Browse Files**: the file type no longer sits in a column at the far right. A short name has it right after the name, a long one runs over both lines and is cut with two dots only where the second line really ends, with the file type last; a name that fills both lines on its own shows no file type.
- **Library**: the icon sits closer to the left edge, the progress % comes right after it, then the title on up to two lines, and the file type after the title on the same rules. The author stays on the line below.

Tried in the simulator, not on a device.

## 0.72.2 (2026-11-07)

Folder icons follow File types (kos25k #6).

- **Folder icons** (kos25k #6): a folder shows the file type most of its files have, written inside the folder icon (TXT, MD, EPUB...). That count ignored the File types switches, so a folder of text files still said TXT after TXT was switched off, which looked like the text files were still listed. The count now leaves out the types you switched off.

Tried in the simulator, not on a device.

## 0.72.1 (2026-11-06)

The house on File Transfer, and long names in Browse Files (kos25k #17, #15).

- **House and moon on File Transfer** (kos25k #17): once the reader was connected and ready to transfer, a tap on the house did nothing, because that screen reads the touch itself while it serves the files and only looked for Back. A tap now goes home there too.
- **Long names** (kos25k #15): a name too long for its two lines is cut with two dots, and the file type follows straight after, so the last dot meets the dot of the extension.

Tried in the simulator, not on a device. The File Transfer screen needs Wi-Fi, so that fix is checked in the code only.

## 0.72.0 (2026-11-06)

File types that show, more of them, a refresh button and wider rows in Browse Files (kos25k #6, #15).

- **File types** (kos25k #6): switches for **Pictures**, **Drawings** (canvas and Excalidraw) and **ZIP files** next to the book formats, with All at the top. They apply to the search results too. Browse Files now lists the folder again whenever the choice (or the sort) is different from what it shows, however you came back to it: on a real reader the choice didn't always show (kos25k's "nothing changes").
- **Refresh** (kos25k #6): a button left of the gear that reads the folder again, so a file you just copied over Wi-Fi shows.
- **Wider rows** (kos25k #15): the icons sit closer to the left edge and the file type closer to the right edge, so long titles show more.
- A Browse Files choice saved in 0.71.0 keeps the book formats and starts with pictures, drawings and zips on.

Tried in the simulator, not on a device.

## 0.71.0 (2026-11-06)

A bigger house and moon, the Bluetooth mark that stays, and File types in Browse Files (kos25k #17, #6).

- **House and moon** (kos25k #17): the home button at the top is now a house, a slash and a crescent moon side by side, the moon the same size as the house. A tap anywhere on it goes home, a long press anywhere on it puts the device to sleep. It shows on the home screen too (a tap there does nothing, a long press sleeps), and the Continue Reading card sits a little lower so they don't touch.
- **Bluetooth mark** (kos25k #17): it stays in the top strip for as long as the Bluetooth Page Turner is switched on, with a ! until a remote is connected and without it once one is. It used to follow the radio, which stops when idle, so it came and went.
- **File types** (kos25k #6): the gear in Browse Files has a second row, File types, with a switch for EPUB, PDF, TXT, Markdown, XTC / XTCH, CBZ and MOBI / AZW, and All at the top to tick them all. Folders and other files (pictures, drawings, zips) always show. The Library's format list got an All row too.

Tried in the simulator, not on a device.

## 0.70.0 (2026-11-05)

Reading presets, a tidier More menu, a sleep long press on the house, and fixes (kos25k #12, #17, #14, #6).

- **Reading presets** (kos25k #12): Settings > Reader > Reading presets, and the last row of the book menu > More. Ten slots, "Preset 1" to "Preset 10". **Save preset** picks a slot and asks for a name (it starts as the slot's name). A slot holds the Text settings: font, size, line spacing, alignment, hyphenation, Focus Reading, Even Word Gaps, word and character spacing, margin, paragraph indent and the five Advanced Typography switches. In a book, one press on a slot applies it and the page is laid out again. Kept in /.crosspoint/reading-presets.json.
- **More menu order** (kos25k #12): Search, Go to % and Go to page first; the favourite toggle, Take screenshot, Show page as QR, Delete Book Cache, Go Home and Reading presets last. Frontlight and Night Mode are no longer in More (they stay in the quick settings and everywhere else).
- **Home button** (kos25k #17): a long press on the house icon at the top puts the device to sleep; a tap still goes home. The icon has a small crescent moon in its roof.
- **Continue Reading card** (kos25k #14): the star on a favourite made the title wrap while the author still showed, so Continue Reading ran into the author's name. Fixed, and the label sits closer to its progress bar.
- **Browse Files** (kos25k #6): the sort list has no "Recently opened" any more. Info shows when the file was last added or changed on the card (the later of its created and modified time), and the date sort uses the same.

Tried in the simulator, not on a device.

## 0.69.0 (2026-11-05)

Favourites stars, a Wi-Fi and Bluetooth mark, a sort gear for Browse Files, and bigger icons with the file type inside (kos25k #14, #17, #6, #15).

- **Favourites star** (kos25k #14): a ★ at the right of the Continue Reading card when that book is a favourite, before the file type in Browse Files, and at the right of the book card in the quick settings.
- **Wi-Fi and Bluetooth marks** (kos25k #17): a mark left of the battery as soon as the radio is on, with a ! until it is connected, gone when it is off. A hotspot that is up counts as connected.
- **Sort gear** (kos25k #6): in Browse Files, left of the magnifier. Name, newest, oldest, largest, smallest or recently opened, folders first, kept in every folder until you change it.
- **File type in the icon** (kos25k #15): bigger icons in Browse Files and the Library lists, with the type written in a book's icon and the most common type in a folder's.
- The ★ comes from the built-in UI fonts, which now carry it.

Tried in the simulator, not on a device. "Most used" sorting isn't there: the device doesn't count how often a book is opened, "recently opened" is the nearest it has. Book info's time (kos25k #6) and the Quick Resume sleep screen (kos25k #21) wait for his answers.

## 0.68.1 (2026-11-05)

A LiveSync fix.

- **LiveSync Setup URI**: the device said "Turn on end-to-end encryption (V2) in LiveSync first" for a vault that already used V2. The plugin leaves every setting that equals its default out of the Setup URI it copies, and V2 is the plugin's default, so the URI said nothing about the algorithm and the device took that for "not V2". A missing algorithm now counts as V2. The messages also say which part is wrong: encryption off, or the old V1 encryption.

Checked against the plugin's source and with host tests; not tried with a real vault.

## 0.68.0 (2026-11-04)

Go to page, and an even home screen (kos25k #29, #14).

- **Go to page** (kos25k #29): book menu > More > Go to page, under Go to %. A slider counts the pages the way the number in brackets in the status bar does, so it opens on the page you are on and ends on the estimated last page. The side buttons jump by a twentieth of the book. It is an estimate: it changes with the font and spacing. Not for notes.
- **Home screen** (kos25k #14): every launcher tile is the same height with the same gap, and the Books icon is bigger.
- **Books count** (kos25k #14): the Books tile counts books only, not notes, text files or canvases, and only the formats ticked in Book formats.

Tried in the simulator, not on a device.

## 0.67.1 (2026-11-04)

MOBI books with Huffman compression now open, and .azw and .azw3 files open too (kos25k #26).

- **Huffman/CDIC MOBI**: many MOBI files, including most Kindle-store downloads without DRM, use this compression, and 0.67.0 refused them with "can't be read". They open now. Tried with such a book (a poetry MOBI, 166 text records, 553 pages) in the simulator, not on a device.
- **.azw and .azw3**: they open like a MOBI, the Book formats row is now MOBI / AZW. Without DRM the text reads in order; pictures, links and chapters of the newer format (KF8) don't work yet, and a heading can sit apart from its paragraphs. Books with DRM are refused.
- The refusal messages now say "book", not "MOBI".

## 0.67.0 (2026-11-04)

MOBI books (kos25k #26).

- **MOBI / PRC**: `.mobi` and `.prc` books open in the reader and show in the Library and the file browser, with a MOBI / PRC row in Book formats (Settings > Library and the Library gear). The text comes from the file a record at a time; bold, italic, headings, lists, tables and pictures show. No chapters yet, the book is one chapter, like a .txt.
- A MOBI with DRM is refused with a message (Huffman compression too in 0.67.0, fixed in 0.67.1). `.azw` and `.azw3` are not supported.
- A Book formats choice saved before this update gets MOBI ticked.

Tried with a Project Gutenberg MOBI in the simulator and the host tests, not on a device.

## 0.66.1 (2026-11-04)

Experimental is now called Advanced Typography, and moved (kos25k #30).

- **Advanced Typography**: the row in Settings > Reader sits right after Search word, and in a book it is Text > Advanced Typography (last row). The five switches are the same.

## 0.66.0 (2026-11-04)

An Experimental section for text features, hanging punctuation, and Hide Status Bar in the book menu (kos25k #30, #12).

- **Experimental** (kos25k #30): Settings > Reader > Experimental (last row) and, in a book, Text > Experimental (last row). Five switches: Ligatures (fi, fl), Kerning, Widow/orphan control and Keep headings with text (all on by default, they were always on before), and Hanging punctuation (off, new). A change lays the book out again once.
- **Hanging punctuation**: an opening quote or bracket at the start of a line hangs into the left margin and a closing mark at the end of a justified line (period, comma, closing quote, the hyphen of a split word, Greek « » and ano teleia) into the right margin, up to 12 px. Needs some page margin.
- **Hide Status Bar** (kos25k #12): a row in the book menu under More, below Night Mode.
- While a book is open the kerning and ligature switches also apply to the menus; leaving the book puts them back.

Tried in the simulator and on the computer (host tests, device build). Not on a device: the hanging look and the Experimental switches need a real reader.

## 0.65.0 (2026-11-03)

Status bar options, a Battery page that splits the light, four more papyrus looks, and a Flashlight (kos25k #12, #20, #1, #28).

- **Status bar** (kos25k #12): Hide Status Bar moved into Settings > Reader > Customise Status Bar. New there: Book page number, shown in brackets like (37) next to the battery and counted from the first chapter (an estimate for books, it changes with the font), and Page number when bar is hidden.
- **Battery** (kos25k #20): Drain awake is two lines now, light off and light on, one below the other. The log didn't save the light before, so they need a few days of new data and they are approximate (the light is noted at each sleep). Asleep is the same as before.
- **Papyrus** (kos25k #1): four more page backgrounds drawn in code and inspired by the pictures: aged (dark edges), cracked, stained and crumpled. They are in Paper Button Cycle, Page Background and the contrast preview (seven tiles per row now).
- **Flashlight** (kos25k #28): Home > Plugins > Flashlight. The front light as an S.O.S., blinking or steady, with brightness, warmth and flash speed; it gives the light back as it was when you stop.

Tried in the simulator and on the computer (host tests, device build). Not on a device: the light, the battery split and the estimate of the page number need a real reader.

## 0.64.0 (2026-11-01)

Search in Browse Files, a safer Random page!, and typing and sync from the phone (kos25k #13, #15).

- **Search in Browse Files** (kos25k #13): a magnifier in Browse Files looks for files and folders by name through the whole card (accents and capitals never matter, up to 200 hits, 12 folders deep). A hit opens, or Show in folder takes you to it. It says when there may be more than it listed.
- **Random page!** (kos25k #15): only book formats are picked (not notes, logs, the changelog or crash files), and a peek is never remembered: it stays off the Continue card and the Recent list.
- **Book info** (kos25k #15): the file name is left out when it only repeats the title or author.
- **From phone**: the text keyboard has a From phone button that types in text the companion app left on the card (/.vaultink/phone-text.txt, up to 2,000 bytes).
- **LiveSync from the phone**: the companion app can leave /.vaultink/sync-request through File Transfer, and the reader runs one sync at its next wake. GET /api/livesync/status reports syncRequest.
- **Excalidraw**: compressed drawings (compressed-json) open now; filled ellipses and rotated shapes are drawn properly.
- **Companion 0.5.0**: an intro screen, About with the tech stack, the VaultInk documentation inside the app, file types in the Files list, and the Greek Up button no longer wraps.

Tried in the simulator and on the computer (host tests, device build). Not tried on a device, with a real Bluetooth keyboard or a real wheel.

## 0.63.0 (2026-11-01)

A Focus timer, Habits, Excalidraw drawings, Bluetooth keyboard typing, a better dice seed, and companion 0.5.0.

- **Dice seed**: every roll now starts from the chip's random generator mixed with the date and time, the battery percentage and the battery voltage, the clock's jitter and a counter. Sudoku puzzles and Random page! use it too.
- **Focus timer** (Home > Plugins): a Pomodoro timer. Focus, short break, long break, a long break after a set number of focuses. It follows the clock, so a sleeping reader still knows when the phase ended. Finished phases are logged to /.vaultink/focus.tsv. Keep-awake and vibrate-at-the-end are options.
- **Habits** (Home > Plugins): up to 16 daily habits, each with its last seven days as boxes, a streak and a total. Saved as a plain text file in /.vaultink/habits.txt.
- **Excalidraw viewer**: .excalidraw files and the Obsidian plugin's .excalidraw.md open in a viewer like the canvas one (fit, pan, zoom). Rectangles, ellipses, diamonds, lines, arrows, free drawing and text. Compressed drawings cannot be read yet.
- **Bluetooth keyboard typing** (Settings > Connectivity > Bluetooth Page Turner, off by default): a paired Bluetooth keyboard types into the on-screen keyboard's line, US and Greek. Not tried with a real keyboard.
- **Companion 0.5.0** (not released yet): a LiveSync status card and Bring notes in, a Google Keep Takeout importer. The reader has a new GET /api/livesync/status.

Not done: starting a LiveSync sync from the phone and typing from the phone into the reader. Both need the web server and a sync or an editor at the same time, which the reader cannot do safely. Tested in the simulator and on the computer; not on a device.

## 0.62.0 (2026-11-01)

VaultEUC, an electric unicycle companion, and three more Search in Book changes (kos25k #24).

- **VaultEUC**: third row of Home > Plugins. It connects over Bluetooth to a wheel (Begode, Veteran/Leaperkim, KingSong, InMotion V1 and V2, Ninebot S/E/Z, VESC), shows speed, battery, voltage, current, temperature, trip, power and more every 5, 10, 15 or 30 seconds (never faster), and checks your alarm limits on every update. Rides are logged to /VaultEUC on the SD card as CSV and listed in the ride history. Your wheels are remembered with their address. Units: km/h or mph (km/h by default), C or F (C by default). Keep-awake and vibration alerts are options, both off. A warning says not to use it while riding. Settings that change how the wheel rides are only sent when it is stopped, and there is no firmware update, calibration, lock or power-off. Wi-Fi is switched off while it is open, Bluetooth comes first. A demo wheel (Add a wheel > Demo ...) runs the whole thing without hardware. Not tried with a real wheel yet.
- **Search in Book** (kos25k #24): the gear is also on the first screen next to the word you type, the gear has Search range as well as the type, and the result lines have less padding so they run closer to both edges.

Tested in the simulator and on the computer (host tests, device build). Not tried on a device or with a real wheel.

## 0.61.0 (2026-11-01)

A dice roller, the Library tab order, and the rest of the Random page! and percent requests (kos25k #15 and #18).

- **Dice**: a built-in roller, second row of Home > Plugins after Sudoku. Pick the system with the top row: D&D and other polyhedral dice (1 to 20 dice, d4 to d100, a modifier, keep the highest, advantage and disadvantage, exploding), old World of Darkness (pool, difficulty, specialty, Willpower, Mage rerolls), Vampire V5 (pool, Hunger, difficulty, Willpower reroll, Rouse check that raises your Hunger), Chronicles of Darkness (again, rote, chance die), Fate, Powered by the Apocalypse, Blades in the Dark, Call of Cthulhu (bonus and penalty dice), Shadowrun, Savage Worlds, Year Zero (push) and Cyberpunk Red. Dice are drawn as tiles, Hunger dice black, criticals with a thick border. What you set is kept for next time. Buttons: Up and Down pick a row, Left and Right change it, Confirm rolls.
- **Library tab order** (kos25k #18): Settings > Library > Tab order. Tap a tab, then tap where it goes.
- **Random page!** (kos25k #15) now also picks comics, XTC books and PDFs. For comics and XTC nothing is saved while you look, so your place stays.
- **Library percent** (kos25k #15): the percent also shows in the Author tab's grouped view, under each title.
- **Fixes**: Settings > Display > Home Screen Rows lost the last rows of a saved order (the stored number was cut to 32 bits, ten rows need 40). An upload from the phone that ended just after the last bytes could leave the file cut short on the card.

Tried in the simulator and on the computer (host tests, device build). Not tried on a device.

## 0.60.0 (2026-11-01)

Sort the Library by how far you have read, a Random page, a paper contrast slider, faster Search in Book, and a default Library tab (kos25k #15, #1, #24 and #18).

- **Library** (kos25k #15): under the tabs, while Recent is open, a small bar with Recent, ↑% and ↓%. ↑% lists the most read books first, ↓% the least read. Every book row now shows how far you have read, as a number and %, to the right of the author. The first time you pick a percent sort the list is worked out in a few seconds.
- **Random page!** (kos25k #15): a new Home item, off until you switch it on in Settings > Display > Home screen items (VaultInk home). It opens a random page of a random EPUB. Nothing is saved while you look: the arrow at the bottom right goes back to where you were, "Stay here" keeps the page. With all ten items shown the rows are a little tighter.
- **Paper contrast** (kos25k #1): the first row of Settings > Reader > Paper Button Cycle opens a 0 to 100 slider with a tile of every background above it, changing as you move it.
- **Search in Book** (kos25k #24): it starts at the chapter you are in, then the ones before it, so the hits near you come first. Typing the same words again shows the last result at once. A new switch, Settings > Reader > Search word > Index books, makes each search remember what it read; later searches skip the chapters that cannot hold the words, with the same hits.

- **Search in Book, your last notes** (kos25k #24): the gear moved to the right edge, clear of the home button, and the result lines now start with just two dots and run to the edge of the row with no dots at the end.
- **Home after an update** (kos25k): the first Home after an update showed the CrossPoint home instead of the VaultInk one. The home skipped part of its set-up when it showed the companion app QR (shown once per update), so it came back without the VaultInk layout until you left it and came back. The set-up now finishes after the QR.
- **Changelog** (kos25k #9): the What's New note no longer stays in the Library's Recent list or replaces your current book on the Home after you read it. An entry left there by an earlier version is removed the next time you open it.
- **Library tab** (kos25k #18): Settings > Library > Open on tab picks the tab the Library opens on (Recent, Title, Author, Favourites or Folders). The Favourites row on the Home still opens Favourites.

Random page! draws from EPUB and text books. Tested in the simulator and on the computer (host tests, device build). None of it is tried on a device yet, so the speed on a real long book is not measured.

## 0.59.0 (2026-11-01)

Search word settings and exact match, Info on every file, and Sudoku (kos25k #24 and #6).

- **Search in Book** (kos25k #24): the result lines are longer and fill the row. The previous and next arrows are further apart and moved left. The search settings moved to Settings > Reader > Search word, which has a new Search type: partial match (a part of a word) or exact match (whole words only). Case and accents never matter. A gear next to the "Search in Book" title opens the type choice.
- **Browse Files** (kos25k #6): the long-press menu has Info as its last entry for every file and folder, with the date and time it was last changed. That includes the debug crash files.
- **Sudoku**: a built-in game, first row in Home > Plugins. Three levels, pencil notes, undo, hints, a timer, wrong digits boxed, and it saves where you left off.

Tested in the simulator (the search gear and type choice, the arrows) and on the computer (exact match, the Sudoku engine). The Sudoku screen and Info are not tried on a device.

## 0.58.1 (2026-11-01)

A crash fix for Search in Book, and crash logs now say VaultInk (kos25k #24).

- **Search in Book** (kos25k #24): pressing Back on the keyboard before typing anything crashed the device (it restarted with a panic). Back now returns to the reader menu. Found from the crash logs kos25k sent.
- **Crash logs** now start with "VaultInk version" instead of "CrossPoint version".

Tested on the computer (host tests, device build). The crash was traced from the logs to the Search in Book result handler; not re-tried on a device.

## 0.58.0 (2026-11-01)

A book-format filter for the Library, Search in Book that shows the words on the page, and drain per hour on the Battery page (kos25k #18, #24 and #20).

- **Library format filter** (kos25k #18): a gear button in the Library header, left of search and refresh, opens a short list of formats (EPUB, PDF, TXT, Markdown, XTC and CBZ). Untick what you don't want to see. The same list is in Settings > Library > Book formats, and Settings > Library > Format filter button hides the gear. PDFs now show in the Library too; the list is rebuilt once after the update.
- **Search in Book** (kos25k #24): after you pick a hit, the searched words are shaded on the page, and a bar at the bottom steps to the previous or next hit. The arrow at the bottom right goes back to exactly where you were; "Stay here" keeps the page you are on. While you look at hits, the reading position, reading time and sync are left alone. Settings > Reader has a switch to show Search in Book in the More menu, and a range: the whole book, or from the start to where you are.
- **Battery** (kos25k #20): drain per hour while asleep and while awake, worked out from the battery level at each sleep and wake. It needs a few days of use before it shows a number. The firmware cannot measure what each app draws, so the page says "Not measured" for that.

Tested in the simulator (the gear, the format list, hit highlights, stepping, return, progress file unchanged) and on the computer. Not tested on a device: how the drain figures look after real days of use.


## 0.57.0 (2026-10-31)

Search in Book is much faster, and the corner lock screen is plainer (kos25k #24 and #22).

- **Search in Book** (kos25k #24): it no longer lays out every chapter first. It reads each chapter's text straight from the book in small steps, so hits show up while it works and Back stops it at once, keeping what it found. Capitals and accents still don't matter, and part of a word matches. Each hit shows a few words around it and "chapter name · N%" (the page number when that chapter has been read before). Tapping a hit goes to that spot in the book.
- **Lock screen** (kos25k #22): with the tap-a-corner lock, the screen now shows only "Locked" and the owner's name and phone. The "Hold the marked corner" line and the small corner marks are gone.

Tested in the simulator on a 120-chapter test book: hits, Back in the middle of a search, picking a hit, and the new lock screen. Not tested on a device yet, so how fast it is on a long book is still to be seen.


## 0.56.0 (2026-10-31)

Folders tab (kos25k #18), PDFs a little wider, reading streaks, and sync ids for newer LiveSync setups.

- **Folders tab** (kos25k #18): the Library has a fifth tab, Folders, with one row per card folder and its book count. Tap one to see its books. Search from there goes to the Title tab. The tab names are shorter in Greek so all five fit.
- **PDF as text**: files locked with AES-256 (an empty user password) open now. Pages in three or four columns come out in reading order. Fonts that carry no text map are no longer read as garbage: a file where most of the text can't be read says so. Tables are still read as plain lines.
- **Reading stats**: the sleep screen adds your current and best streak and the books you finished (a book counts at 98% or more), and the month calendar marks every day you read.
- **LiveSync**: notes changed on the device are now sent also when the vault uses the newer id scheme (Setup URI with idDerivationVersion 1). Notes whose names start with an underscore are sent under the right id now.

Tested on the computer, not on a device or a real Obsidian: the PDF cases against generated files, the sync ids against the plugin's own test values, the Folders tab in the simulator.


## 0.55.0 (2026-10-31)

Search inside a book, and the lock screen follow-up (kos25k #24 and #22).

- **Search in Book** (kos25k #24): the reading menu has it above Toggle Bookmark (after the Bookmarks row when the book has bookmarks). Type a word or a short phrase: capitals and accents don't matter (Greek too), and part of a word matches too. Each result shows a few words around the hit, the chapter, and the page in that chapter on the right. Tap one to go there, the top row searches again. The first search in a book lays out the chapters you haven't read yet, so a long book takes a while; Back stops it and keeps what it found. The chapters stay laid out afterwards. At most 100 results, 3 per page.
- **Lock screen** (kos25k #22): the owner's name and phone sit under the four PIN dots, and under the "hold the marked corner" text in corner mode. While the lock screen is up, the swipe down from the top (the light panel) no longer opens.
- **Release notes** before an update: the 0.54.0 notes were too long for the reader to show; they are short now.

Tested in the simulator: a search in a test book (100 hits, a pick opened the right page, the keyboard and the results screen), and both lock layouts with an owner set. The matching is covered by host tests. Not tried on a device yet: how long the first search takes on a long book, and the light panel staying shut on the lock screen.


## 0.54.0 (2026-10-31)

Flashcards, plus the round of fixes from kos25k's #22, #21 and #14, and a few comic changes.

- **Flashcards**: write cards in your notes and review them with spaced repetition. Tag a note `#flashcards` and write `Front::Back` (`Front:::Back` for both ways), a few lines then a `?` line then the answer, or `{{gaps}}`. Vaults → Flashcards shows the decks with what is due and new; a tap shows the answer, then Again, Hard, Good or Easy. A note's reading menu has Flashcards too, for just that note. Nothing is written into your notes: the state is kept next to the search index on the card. Guide: docs/flashcards.md.
- **Lock Screen page** (kos25k #22): Settings → System → Lock Screen now holds everything, with the lock type first, then Lock After Sleeping, Unlock Corner and Corner Hold. There are also Owner's Name and Owner's Phone, shown at the top of the lock screen.
- **Owner on the sleep screen** (kos25k #21): Settings → Display → Owner on Sleep Screen puts the same two lines at the bottom, next to the battery percent.
- **Home card** (kos25k #14): with a long title, "Continue Reading" and the percent no longer overlap. They sit centred under the title. A two-line title hides the author so everything fits.
- **CBZ**: a page wider than tall shows as two halves in reading order, and the CBZ menu has a progress bar with a tick at each chapter. The page caches from 0.53.0 are rebuilt once so landscape pages split.
- **PDF as text**: a PDF in Browse Files opens as reflowing text (a link to one in a note should too, I haven't tried that one yet), Greek included, with the values of filled-in forms. The first time it reads the PDF and keeps the text on the card. Two columns read in order, and PDFs locked only against copying or printing (most shop-bought ones) open too. No pictures, tables or scans (a scan says it has no text; one that needs a password to open says so). I checked it against the desktop tool pdftotext on 30 PDFs I had around, and the word counts matched within a few percent.
- **Highlights to a vault note**: in a book with clippings, the reading menu has Highlights to a Vault Note. It writes `Highlights/<title>.md` in your vault with every clipping as a quote, and Sync now sends it to LiveSync like any note you changed on the reader.
- **Notes**: Join With Next Line in the line editor. Renaming a note now updates Markdown links to it (`[text](Old.md)`) as well as wiki-links.

Tested in the simulator: the flashcards (decks, review with every answer, the counts after a session, a note's own cards from its menu, Greek cards), the lock page and the owner lines on the lock and sleep screens, the home card with a two-line title, the join, a PDF read as text (Greek, a scan), the highlights export with one clipping. Host tests cover the card parser, the scheduler, the journal and deck index, and the link rewriting. Not tried on a device yet: any of it, the PDF reading of big files (time and memory), and the CBZ spreads and chapter ticks with real comics. Renaming a note with a Markdown link through the dialog is covered by the host tests only.


## 0.53.0 (2026-10-30)

Back to the roadmap: faster comics, block ids in search, and the companion's outbox (companion-0.4.0, released with it).

- **CBZ pages turn faster**: each page is decoded once and kept on the card as a screen-sized picture, and while you look at a page the next one is prepared. Turning forward, or back to a page you just saw, only draws the kept picture. A changed CBZ under the same name starts fresh.
- **Bigger PNG pages**: PNG pages and pictures go up to 24 megapixels (was 8), and up to 3072 pixels wide with transparency (4096 without). Before, a big scan showed "Page load error".
- **Search finds block ids**: search for a block's `^id` (with or without the `^`) and the result reads `Note > ^id` and opens the note at that block. The search index is rebuilt once.
- **Companion 0.4.0, the outbox**: with no reader around, the app still lets you write a note, and keeps it on the phone. Books and comics shared while the reader isn't reachable are kept too. Everything waiting is sent the next time the app finds the reader.

Tested in the simulator: a test CBZ with a 2400×4000 PNG page (decoded and cached, pages turned forward and back from the cache, the next one prepared ahead), and the block id search in the host tests. The companion's outbox on a phone against the simulator: a note written offline was kept and sent after connecting. Not tried yet: a book shared with no reader, page turn times and the bigger PNGs on the device, the search screen with a block id on the device.


## 0.52.0 (2026-10-30)

Fixes and more lock options, from kos25k's first tries (#23, #22, #9).

- **Reading stats counted nothing** when you left a book with Back or Home before the reader slept: only a sleep straight from the book saved the reading time. Now leaving the book saves it too, for EPUB, XTC/XTCH and CBZ.
- **Lock screen options** (Settings → System): **Lock After Sleeping** (always, or after 5, 10, 15, 30 minutes, 1, 2 or 3 hours; 30 minutes as before), **Unlock Corner** (any, or one of the four; only that one is marked), and **Corner Hold** (0 = a single touch, up to 10 seconds).
- **Symbols in the menus and update screen**: the interface fonts now have the task boxes ☐ ☑ and the arrows (→), so the release notes before an update show them instead of a box with a question mark. The reading fonts have the arrows now too, so What's New shows → instead of > (with an SD-card font it stays >).

Tested in the simulator: reading a book, going home and then sleeping logged the session; the corner lock with bottom right and 3 seconds (the wrong corner and a short hold stay locked, 3 seconds opens it). The new font symbols are built for every built-in size; not looked at on the device yet.


## 0.51.0 (2026-10-30)

Reading statistics on the sleep screen (kos25k #23).

- **Settings → Display → Sleep Screen → Reading stats**: while the reader sleeps it shows the time and date with the battery on top, how long you read today, this week, this month and in total, your last three books with a progress bar each, and this month's calendar with the percent your current book was at by the end of each day. A day you didn't read keeps the day before's percent.
- Reading time is counted from this version on, for books only (not notes), while pages turn. It's kept in `/.vaultink/reading-log.tsv` on the card; delete the file to start over.
- The clock has to be set for this (Wi-Fi time or Settings → System → Clock).

Tested in the simulator: real reading of a book was logged when it went to sleep, and the screen with a month of sample data (times, three books, the calendar carrying the percent). Not looked at on the device's screen yet.


## 0.50.0 (2026-10-30)

Real checkboxes for tasks.

- Tasks in your notes (`- [ ]` and `- [x]`) now show as boxes, ☐ and ☑, instead of the `[ ]` / `[x]` text. Tap a box to tick it, like before; the box has no underline any more.
- The boxes come with the built-in reading font (in every size and style). With a font from the SD card the tasks stay `[ ]` / `[x]`, because those fonts may not have the box symbols.
- Notes are laid out again once after the update.

Tested in the simulator: a note with open and done tasks, in a list and a numbered list, shows the boxes; tapping a box ticked the task in the file. Not looked at on the device's screen yet.


## 0.49.0 (2026-10-30)

A lock screen (kos25k #22).

- **Settings → System → Lock Screen**: **4-digit PIN** or **Hold a corner**. With a PIN, the reader asks for it on a keypad when it wakes after sleeping 30 minutes or more (and after a restart or a flat battery). With Hold a corner, a long press on any corner opens it.
- Forgot the PIN? Take the SD card out and delete `/.vaultink/lock-pin.txt` on a computer. The PIN keeps someone from picking the reader up and reading; the card itself isn't encrypted.
- Change the PIN or turn the lock off in the same menu.

Tested in the simulator: setting a PIN (typed twice, saved), a wrong PIN, the right PIN opening the home screen, and Hold a corner (a long press in the middle does nothing, a corner opens it). The 30-minute rule needs a real deep sleep, so it isn't confirmed on the device yet.


## 0.48.0 (2026-10-30)

Gallery and Browse Files fixes from kos25k (#8, #6).

- **Phone photos in the Gallery**: JPEGs over 8 megapixels (most phone photos are 12 MP or more) only showed their name. They now show as pictures, up to 50 MP. The first time a page of big photos is drawn takes longer; after that the thumbnails come from the cache.
- **Refresh**: the arrows next to the gear look through the folders again, for pictures you added or removed.
- **Chosen folders**: in the gear menu, **Add a folder** picks a folder for the Gallery, and **Chosen folders** shows only those. **Clear chosen folders** empties the list.
- **New folder in Browse Files**: a long press on blank space, in any folder (empty or not), now offers **New folder**. A long press on a file or folder still opens its menu, which also has New folder.

Tested in the simulator: 12 MP JPEGs (normal and progressive) as thumbnails, refresh picking up a picture copied in while the Gallery was open, adding a chosen folder, and New folder from a long press on blank space, in a full and an empty folder. How long big photos take on the device isn't measured yet.


## 0.47.0 (2026-10-30)

Search finds headings.

- When your search words are in one of a note's headings, the result reads **Note > Heading** (like Obsidian) and opens the note right at that heading, instead of at the top.
- A match in the title still opens the note at its start.
- The search index gets rebuilt once after the update (it now keeps each note's headings), so the first search takes a bit longer.

Tested in the simulator: a search for a word in a heading on the last page shows "Heading test > Zebra stripes" and opens on that page. Host tests cover headings in code blocks, Greek headings and the title rule. Not confirmed on the device yet.


## 0.46.0 (2026-10-30)

Release notes before updating (kos25k #9).

- **Settings → System → Check for Updates** now shows the new version's notes on one page before installing. Scroll them with Up/Down or a swipe; **Cancel** and **Update** stay at the bottom, so you can install without reading to the end.
- Notes longer than about 2 KB don't fit and the screen says there are none; the update still works.

Tested in the simulator (with a saved release, since it has no network): the notes scroll, Cancel goes back, Update starts the install. The real download from GitHub isn't confirmed on the device yet; you'll see it when the next update after this one comes.


## 0.45.0 (2026-10-30)

A Gallery filter, and New folder in an empty folder (kos25k #8, #6).

- The Gallery has a gear in its top right corner: show **All pictures**, **PNG only**, or **Pictures in vaults (notes)**, the pictures inside your Obsidian vaults. The choice is kept.
- In Browse Files, an empty folder has nothing to long-press, so a tap anywhere in it (or Confirm) now offers **New folder**.

Tested in the simulator: each Gallery filter, and New folder from an empty folder. Not confirmed on the device yet.


## 0.44.0 (2026-10-30)

Favourites on the home, rows you can hide, and a Battery page (kos25k #14, #20).

- The VaultInk home has a **Favourites** row: one tap to your favourite books (the Library's Favourites tab).
- **Settings → Display → Home Screen Items**: a switch for each home row (Vaults, Favourites, Search, Browse Files, Gallery, File Transfer, Plugins). Untick what you don't use. Books and Settings always stay.
- **Settings → System → Battery**: the charge, the voltage, whether it's charging and whether the charger is in, plus the battery temperature when the chip reports one. The X4 Pro's battery chip doesn't keep charge cycles or health, and charging can't be limited from the firmware.

Tested in the simulator: the Favourites row opening the Favourites tab, hiding Gallery from the home, and the Battery page (the simulator only has the charge and the charger; voltage, charging and temperature need the device and aren't confirmed yet).


## 0.43.0 (2026-10-30)

Manga read right to left, and a new website.

- CBZ manga: a CBZ that says it's right-to-left in its ComicInfo.xml opens that way, so the usual "next" swipe and button go to the previous page and the other way round. Confirm or the menu tap in the middle of the page shows **Right to left (manga): On/Off**, to change it for that book; the choice is kept.
- The install page at somnius.github.io/VaultInk has a new design: clearer install steps, screenshots of what VaultInk does, and the comics and companion app parts.

Tested in the simulator: a manga CBZ opened right to left from its ComicInfo.xml, the swipes went the other way, and turning it off made them normal again; host tests for reading the ComicInfo flag. Not confirmed on the device yet.


## 0.42.0 (2026-10-30)

The home button works on the first tap, and the companion app is one scan away.

- The house at the top (kos25k #17) is easier to hit: its tap area is wider and reaches the very top edge, and a tap that slips a little no longer opens quick settings instead. A real pull-down still opens quick settings.
- After What's New, the reader shows a QR code for the Android companion app (once per update). Scan it with your phone to get the app.

Tested in the simulator: taps at the top edge, beside the icon and a short slip all went home, a long pull-down opened quick settings; the QR decoded to the companion page and showed only once. Not confirmed on the device yet.


## 0.41.2 (2026-10-30)

- In the Gallery, tap a picture and choose **Set as sleep picture** (kos25k #21). Before, it was only on the Confirm button while viewing the picture, and the touch screen didn't show that.

Tested in the simulator: a PNG set from the Gallery menu became the sleep picture. Not confirmed on the device yet.


## 0.41.1 (2026-10-30)

- No change you can see: a code check fix for 0.41.0's PNG sleep picture.

Tested with the code checks and in the simulator.


## 0.41.0 (2026-10-30)

A home button at the top, and PNG sleep pictures (kos25k #17, #21).

- A small house in the middle of the top bar, between the time and the battery, goes to the home screen with one tap. It's on every screen with that bar, the quick settings panel too, but not on book or note pages, where the top is text. Off in Settings → Display → Home Button at the Top.
- PNG pictures can now be the sleep picture like JPEG: open one in the Gallery or Browse Files, Set as sleep cover, and Settings → Display → Sleep Screen Cover Mode crops it to fill the screen or fits it. The battery percent stays in its corner.

Tested in the simulator: the house in the Library and on the quick settings panel over a book, and a tap on it going home from both; a PNG set as the sleep picture in Fit and in Crop, and the sleep screen showing it with the battery percent. Not confirmed on the device yet.


## 0.40.0 (2026-10-30)

- CBZ covers and progress: the first page is the cover on the home's Continue card, with the progress bar.
- CBZ chapters: in a CBZ with folders, Confirm (or the menu tap in the middle of the page) opens the list of chapters, one per folder; pick one to jump to its first page.
- The Library shows notes and CBZ comics by name without ".md" or ".cbz" on the Title and Author tabs, like books.

Tested in the simulator: a CBZ with two chapter folders opened its list, and picking the second chapter went to its first page; the cover and progress on the home card; the Library titles without extensions. Not confirmed on the device yet.


## 0.39.0 (2026-10-30)

CBZ comics open.

- A CBZ file copied onto the card opens like a book, from Browse Files or the Library: each page fitted to the screen in grayscale, swipe or the buttons to turn, and it remembers the page. JPEG and PNG pages, in natural order (2 before 10); macOS leftovers and other files inside are skipped.
- Not yet: pages over 8 megapixels (2000×3000 is fine) show "Page load error", no WebP or CBR, no chapters or cover yet. For the best result on the X4 Pro, converting with Banana Comic Converter to XTCH is still better.
- The companion app can share CBZ files to the reader's Comics folder too (in its next version).

Tested in the simulator and with host tests: a three-page CBZ in the right order with its page remembered, a CBZ with folders, and the 8 MP limit with a big JPEG and PNG. Not confirmed on the device yet.


## 0.38.0 (2026-10-30)

Renaming a note keeps the links to it working.

- When you rename a note that other notes link to, VaultInk asks **Update links?** and says how many links in how many notes. **Update** changes `[[Old]]`, `[[Old|text]]`, `[[Old#Heading]]`, `![[Old]]` and paths like `[[People/Old]]` to the new name, only where they really lead to that note. **Leave them** keeps them as they are.
- The Backlinks list now also finds links that give only the end of a path, like `[[People/Nikos]]` for `Notes/People/Nikos.md`, the way Obsidian matches them.
- Not changed: links inside code, Markdown links like `[text](Old.md)`, canvases, notes over 256 KB, and links in the renamed note to itself.

Tested in the simulator on the demo vault: renaming Nikos updated the embed in Features and the path link in Welcome (one line each, the rest of both notes byte for byte the same), and left the link written inside code alone; host tests for the link rewriting. Not confirmed on the device yet.


## 0.37.0 (2026-10-30)

Recent notes.

- The Vaults screen lists your **Recent notes** under the vaults: the last five notes you read, from any vault, with the vault's name. Tap one to open it.

Tested in the simulator: the list shows the demo vault's last notes (What's New and other notes outside a vault are left out), and a tap opens the note. Not confirmed on the device yet.


## 0.36.2 (2026-10-30)

A fix for notes that embed other notes.

- A note that shows another note inside it (`![[Note]]`, or a heading or block of it) now updates when that other note changes. Before, it kept showing the old text until the note itself changed.

Tested in the simulator: the demo vault's Features note embeds Nikos; after Nikos changed, Features was rebuilt with the new text, and opening it again without changes didn't rebuild it. Not confirmed on the device yet.


## 0.36.1 (2026-10-30)

Faster comic pages.

- XTCH comics made for the X4 / X4 Pro (480×800, like Banana Comic Converter's X4 preset) are drawn much faster: the page is copied into the screen buffer a byte at a time instead of one pixel at a time, four times over. Other page sizes are drawn as before.

Tested in the simulator and with host tests: the pages come out exactly the same as before, pixel for pixel. How much faster it is on the device hasn't been measured yet.


## 0.36.0 (2026-10-30)

The Library groups authors (kos25k #18).

- **Settings → Library → Authors as folders**: the Author tab opens with one folder per author who has two or more books, showing how many; authors with one book show as the book. Tap a folder for that author's books, Back to go back. "Jane Austen" and "jane austen" are the same author.
- A long press on any book in the Library now opens the book menu on every tab (Open, Delete, Refresh, Favourites, Info). On Title and Author it also has **Group by letter** / **Group by author**, which used to be a hidden long press.

Tested in the simulator: the folders with Books only on and off, a folder and Back, a one-book author opening its book, and the new menu on the Author tab. A search on the Author tab with folders on wasn't tried, and nothing is confirmed on the device yet.


## 0.35.3 (2026-10-29)

- If you use one of the CrossPoint home screens, What's New now says so: VaultInk works best with its own home screen. New features arrive there first, and some are only there. Switch in Settings → Display → UI Theme → VaultInk.

Tested in the simulator on Lyra 3 Covers: the tip shows at the top of What's New; on the VaultInk home it doesn't. Not confirmed on the device yet.


## 0.35.2 (2026-10-29)

Book info on the home's recent books too (kos25k #15).

- On the home styles with a row of recent covers (like Lyra 3 Covers), long-press a cover, or hold Confirm on a selected one, for its Info. On the Cover grid home, hold Confirm on it. Only the VaultInk home's Continue card had it before.

Tested in the simulator on Lyra 3 Covers: a long press on the second cover shows that book's info, and a slow press on a menu row still opens it. The button hold (and the Cover grid home) weren't tried. Not confirmed on the device yet.


## 0.35.1 (2026-10-29)

A fix: books keep your place when their folder moves.

- Renaming or moving a folder (in Browse Files, or over WebDAV) now keeps the reading position, bookmarks, highlights, Recent and Favourites of every book inside. Before, those books started again from page 1.
- Renaming or moving a single book from the web page, WebDAV or the companion app keeps its place too. Before, only Browse Files did.

Tested in the simulator: a folder moved in Browse Files and over WebDAV, and a book renamed on the web page, each kept its progress, cover and Recent entry. Not confirmed on the device yet.


## 0.35.0 (2026-10-29)

Book info and a books-only Library (kos25k #15).

- Long-press a book for **Info**: title, author, file name, size, how far you've read and whether it's a favourite. In Browse Files, in every Library tab, and on the home's Continue card.
- The Library has an **All | Books only** switch under its tabs. Books only hides the vault notes from Recent, Title and Author (search too). It's remembered.

Tested in the simulator: Info from Browse Files, the Library menus and the Continue card; the switch on Recent and Title, remembered after reopening, and the long-press menu on the filtered list. A search with Books only on wasn't tried yet, and nothing here is confirmed on the device yet.


## 0.34.0 (2026-10-29)

Comics: convert them from the X4 Pro.

- Settings → Library → Convert comics shows a QR code for Banana Comic Converter by u/curseofthebanana. Scan it with your phone, the converter opens there, and the screen reminds you what to pick: the X4 / X4 Pro preset and XTCH. Then upload the file with the companion app or File Transfer, and it opens like a book.
- More in the comics guide: https://github.com/Somnius/VaultInk/blob/main/docs/comics.md

Tested in the simulator, in English and Greek: the screen and its text, and the QR code decoded from a screenshot opens the converter's page. Not confirmed on the device yet.


## 0.33.2 (2026-10-29)

A fix for comics and other XTC/XTCH files with chapters.

- Chapters now open on the right page in files made by Banana Comic Converter and other tools that follow the XTC format description. VaultInk (like CrossPoint, where this code comes from) read the chapter pages one off, so every chapter after the first started on the last page of the chapter before. Files from tools that number the pages the other way still open right: VaultInk now tells the two apart.
- A file whose first chapter has no name and is only one page long also keeps its other chapters now.

Tested in the simulator with test files of both kinds (chapters starting at page 0 and at page 1) and the unnamed first chapter: each chapter opens on its own first page. Not confirmed on the device yet.


## 0.33.1 (2026-10-29)

A fix for kos25k's #15.

- In a vault note, a swipe from the left edge to the right now goes back, the same as the arrow at the top: to the note you came from through a link, otherwise to the note's folder. Before, in a note opened from a folder that swipe was taken as previous page, so a one-page note seemed stuck. In notes, the previous page is the left tap zone. In books nothing changes: the swipe still turns to the previous page.
- Also a small code clean-up the build checks asked for. Nothing you'd notice.

Tested in the simulator: the swipe in a note opened from its folder (back to the folder), and in a book on page 2 (back to page 1, the book stays open). Not confirmed on the device yet.


## 0.33.0 (2026-10-29)

Settings search, from kos25k's #13.

- Settings has a Search settings row at the top. Type part of a setting's name and press OK; capitals and Greek accents don't matter. Each result says which section it's in, and a tap opens that section with the setting selected.
- Settings inside Text Settings (line spacing, fonts and the rest) open the Reader section on its Text Settings row, one tap away.
- The last row searches your notes for the same words. Back comes back to the results.

From #13 I left out searching every file on the card: there's no index of them and reading the whole card for each search would be very slow. The section name stands in for the category icons, and the X4 Pro has no storage besides the card.

Tested in the simulator: searching sleep, spacing and tomato (settings, Text Settings rows, and notes), opening a result further down a section, and the notes row coming back. Greek accent folding is the vault search's own; I didn't try a Greek query in the simulator. Not confirmed on the device yet.


## 0.32.0 (2026-10-29)

The home rows can go in any order now, the second part of kos25k's #14.

- Settings → Display → Home Screen Rows: tap a row to pick it up, then tap where it should go. Reset to default order is at the end. The Continue card stays on top. This is for the VaultInk home style.
- Fixed in 0.31.0's code: a check the build tools flagged (it could never be true). No change you'd notice.
- Behind the scenes, the Greek texts had filled their table, so the table can hold twice as much now. Every language reads its texts the same as before.

Tested in the simulator: moving Settings to the top in Greek, the home showing the new order, the saved order surviving a restart, and the order code with host tests (unknown or repeated rows, and rows added later). Not confirmed on the device yet.


## 0.31.0 (2026-10-29)

Favourites, from kos25k's #14.

- The Library has a fourth tab, Favourites, next to Author. It lists the books you marked, newest first.
- To add a book: inside it, tap the middle of the screen, More, then Add to Favourites. Or in the Library's Recent tab, long-press a book: the last entry adds or removes it.
- In the Favourites tab, tap to open, long-press or swipe left to take it off the list. The book itself stays on the card.
- Renaming or moving a book (file browser, reading menu or web page) keeps it in Favourites. If its file is gone some other way, opening it says so and offers to remove it.
- The four Library tabs are as wide as their names now, so all four fit, in Greek too.

From #14 I didn't do the 3x2 home grid or the 1 to 6 covers: those rework the old CrossPoint home styles. Reordering the home rows comes next.

Tested in the simulator: adding from the reading menu and from Recent, the label switching to Remove, the tab, a missing file, removing, and the tabs in English and Greek. Not confirmed on the device yet.


## 0.30.0 (2026-10-29)

Three follow-ups from kos25k, after he tested the last releases on his X4 Pro (thanks!).

- Line spacing has a level 0 now: no space between the lines at all. Descenders and the accents on the next line can touch at 0, that is what it means. Your current spacing stays the same after the update (the levels moved up by one to make room).
- A new page background, Papyrus cloudy: soft blotches of dots, lighter and darker in patches, with no strips or straight lines. If you set up your own Paper Button Cycle before, tick the new one in Settings → Reader → Paper Button Cycle.
- The CrossPoint home styles with a menu list (like the 3-covers one) have a Gallery entry now, with an icon, after Library. All six entries fit on the screen. The cover-grid style is unchanged.

Tested in the simulator: level 0 with Greek accented and polytonic text, the cloudy background behind text, the six-entry menu on the 3-covers style (Gallery and Settings open the right screens), and old saved spacing loading one level up. Not confirmed on the device yet.


## 0.29.0 (2026-10-29)

Getting ready for the Android companion app, which comes out as its own release right after this one.

- The device now shows up on your network as vaultink.local (it was crosspoint.local) while File Transfer is open, and it announces itself so apps can find it without typing an address.
- Notes you upload, rename, move or delete in /Vaults through the web page (or the companion app) now count as changed on the device, so the next LiveSync sync sends them to the server, same as notes changed on the device itself.
- The update check only offers real firmware releases now (a plain version like 0.29.0). The companion app has its own releases, and the device ignores them.
- The web server docs had one thing wrong: an upload never overwrites a file with the same name, it fails and says the file is already there.

Tested in the simulator and with my phone against the simulator: finding the device, uploading notes into a vault and seeing them on the changed list, and the update check rule on sample tags. Not confirmed on the device yet.


## 0.28.0 (2026-10-28)

LiveSync goes both ways now. That finishes Phase 4.

- Every Sync now (and the Sync tile, and sync on wake) first sends the notes you changed on the device, then pulls. That covers ticked tasks, edited notes, and new, renamed and deleted notes. The result line tells you how many went up.
- Nothing gets overwritten. If a note changed in Obsidian too since your last sync, you get both: Obsidian's version is kept as "Note (conflict date).md" next to yours, and both go up to the server.
- A note only leaves the device's list of changes once the server has it. If Wi-Fi drops halfway, the next sync just sends it again.
- One thing to do: if you set up LiveSync before this version, set it up once more (paste the Setup URI on the device's web page, then Finish setup). The device needs two values from your vault passphrase to send notes, and older setups didn't keep them. Until then, it pulls as before and tells you changes aren't sent.
- It works with the default LiveSync settings (end-to-end encryption, path obfuscation on). Notes over 256 KB aren't sent yet.

Tested against a local CouchDB with the official LiveSync command line tool, which is the plugin's own code. Every id the device makes matches the plugin's. Notes the device sent came back byte for byte: a new Greek note in 10 pieces, an edit, a delete, and a conflict where both sides changed. I tested it in the simulator, not on the device yet, and not with a real Obsidian install. Please keep a backup of your vault for the first syncs.


## 0.27.0 (2026-10-28)

More from kos25k (#12, and the follow-up on #10).

- In a book, the Text panel has all the layout settings now. Next to font, size, line spacing, alignment, hyphenation and focus reading, it has Even Word Gaps, word spacing, character spacing, screen margin and paragraph indentation. Every change shows right away on the page you're reading. The panel scrolls.
- Quick settings has a Library tile when you open it anywhere except in a book, next to the paper tile. In a book that spot is still Home, and the book card at the top takes you to the library.
- Even Word Gaps has two levels now. Slight is how 0.24.0 did it: gaps grow by up to half a space. Medium lets them grow by up to one space, so more lines reach the right edge and fewer stay short. Off is still the default.

I didn't make hyphenation split words at any letter to fill the short lines. In Greek (and English) a break only reads right between syllables, so "βελτ-ιωμένη" would look worse than the gap.

Tested in the simulator: the new rows in the Text panel (word spacing changed live), the Library tile, and Slight vs Medium on a Greek paragraph. Not tested on the device yet.


## 0.26.0 (2026-10-28)

Another small one, from kos25k (#11).

- When you swipe down quick settings over a book or note, the card at the top with the title and progress does something now. A tap opens the library (for a note, the note's folder in the vault). A long press goes to the home screen. The whole card is the button.

Tested in the simulator: a tap went to the library (and to the folder for a note), a long press went home, and the other tiles still work. Not tested on the device yet.


## 0.25.0 (2026-10-28)

A small one: tap zones.

- Settings → Controls → Tap Zones. "Whole page" is how it was, and stays the default. "Corners only" turns the page only when you tap one of the four corners: right corners go forward, left corners go back. Taps anywhere else do nothing, so a stray finger while reading doesn't flip the page. Swipes and the buttons work as before.
- It only does something when your page gestures allow taps (Settings → Controls → Next/Previous page gesture).

Tested in the simulator: with Corners only, a tap in the middle-right did nothing and the corners turned pages forward and back. Not tested on the device yet.


## 0.24.0 (2026-10-28)

Five more from kos25k (issues #2, #7, #8, #9, #10).

- Battery on the sleep screen: on the default sleep screen the percent now sits above the VaultInk logo. On covers and pictures it stays in the corner.
- Unzip: in Browse Files, a .zip has "Extract here" now. It unpacks into a new folder with the zip's name, right next to it. Nothing outside that folder gets written, and if the card fills up, the half-made folder is removed.
- Gallery: Home → Gallery shows the pictures on the card as a grid, nine to a page. Or long-press a folder in Browse Files → "Open as gallery" for just that folder and its subfolders. Tap a picture to view it, delete it, move it or copy it. The first time a page shows, the thumbnails take a moment; after that they come back fast.
- What's New: after an update, the device shows what changed, like this text, before anything else. Back leaves it. It's also under Settings → System → What's New, and you can turn it off there. Coming from 0.23.0 or older, it shows only this release, because older versions didn't remember which version they were.
- Even Word Gaps: Settings → Reader → Even Word Gaps. With justified text, a line only gets stretched a little. A line that would need big gaps stays ragged instead, with normal spaces. It's off by default.

Tested in the simulator: the sleep screen, unzipping (including a zip that tried to write outside its folder), the gallery with a subfolder and View/Back, What's New after an update, and Even Word Gaps on a Greek paragraph. Not tested on the device yet.


## 0.23.0 (2026-10-27)

You can edit notes on the device now, line by line.

- In a note: reading menu → More → Edit note. You get the note's lines with their numbers. Tap a line to edit it on the keyboard, add a line above or below, delete it, or move it up or down. Undo takes back your last changes (up to 20), Save writes the note and shows it again. Back asks before throwing away changes you didn't save.
- Everything you didn't touch stays byte for byte the same, line endings and all, so Obsidian and sync see only the lines you changed.
- If the note changed on the card while you were editing (a sync, say), Save doesn't overwrite it, it tells you instead.
- LiveSync treats edited notes like ticked tasks: never overwritten, a newer server copy goes next to it as a "(conflict ...)" note. Sending changes back to the server is the next step.
- Limits for now: notes up to 256 KB, lines up to 2000 characters, and you can't split or join lines yet.
- Also: the CI check that failed on 0.22.0 (code style only, the firmware was fine) is fixed.

Tested in the simulator: deleting a line and saving gave exactly the right bytes, and an edit through the keyboard kept the note's Windows line endings. Not tested on the device yet.


## 0.22.0 (2026-10-27)

First bit of editing on the device, and debug logs.

- Tick tasks: tap the [ ] box of a task in a note and it's saved. Works even with touch controls off. If the note changed meanwhile (say LiveSync brought a new version), it doesn't tick anything, it just shows the note again.
- New note, Rename note and Delete note, in the reading menu under More. Delete moves the note to the vault's .trash folder, like Obsidian does, nothing is deleted for real. Renaming doesn't fix links to the note yet.
- LiveSync never overwrites a note you changed on the device. If the server has a newer version too, it's saved next to yours as "Note (conflict 2026-10-27).md". Sending changes back to the server comes later.
- Every save goes through a temp file, so a power cut mid-save doesn't leave half a note.
- Debug logs, off by default: Settings → System → Debug Logs. The device then writes its log to the debug folder on the SD card (1 MB at most). When something goes wrong, email me the files at me@lefteros.com, not on GitHub. Every boot also logs why it started, which should help with screens that turn on by themselves. Details in docs/debug-logs.md.

Tested in the simulator: ticking (and that a changed note is refused), new note, rename, delete to .trash, and the debug log. LiveSync with a changed note is tested on the host against the recorded database. Nothing of this is tested on the device yet.


## 0.21.0 (2026-10-27)

LiveSync, the rest of Phase 3.

- The server's certificate is checked now, and so is its name. Seven common root certificates are built in (Let's Encrypt, DigiCert, Google Trust Services/Cloudflare, Amazon, Sectigo), so a normal HTTPS server works with nothing to set up. For a self-signed server put its certificate at /.vaultink/livesync/ca.pem. Or turn off "Check certificate" on the LiveSync screen. The connection stays encrypted then, but the server isn't checked.
- If you set up LiveSync on 0.19.0 or 0.20.0, the check is on after this update. If your sync stops working, the message tells you what to do: ca.pem, or turn the check off.
- A Sync tile in quick settings (swipe down), once LiveSync is set up. It syncs right away and then takes you back to what you were reading.
- Sync on wake, off by default: on the LiveSync screen, tap "Sync on wake" for every 6 or 24 hours. When the device wakes and that much time has passed, it joins your saved Wi-Fi by itself (10 seconds at most), pulls the changes and opens your book again. No saved network, low battery or no network in reach, and it just skips it.
- A fix in the TLS code underneath: when it checked a certificate, it never checked that the certificate was for the right server. Now it does.

Tested in the simulator against a local LiveSync database: the tile, and sync on wake. The certificate check can't be tested in the simulator, so it's not tested yet. That needs the device: a Let's Encrypt server, a self-signed one with ca.pem, and one on an IP address. Going back to the book after the sync also needs the device.


## 0.20.0 (2026-10-27)

Six requests from kos25k (issues #1 to #6), all in this one.

- Paper Button Cycle: Settings → Reader → Paper Button Cycle has a checklist of the page backgrounds. The paper tile in quick settings now only steps through the ones you tick.
- Battery on the sleep screen: the battery percent shows at the bottom right while the device sleeps. It's the charge when it went to sleep. You can turn it off under Settings → Display → Battery on Sleep Screen.
- Line spacing has ten levels now, 1 to 10, instead of Tight/Normal/Wide/Extra wide. 1 packs the lines tight, 10 is the old Extra wide. Your current spacing stays the same, it just shows as a number now (Normal is 6). It's under Settings → Reader → Text Settings → Layout, and in the reader's Text panel too.
- Hide Status Bar: Settings → Reader → Hide Status Bar hides the whole bar and gives its room to the text. There's no tap to hide it inside a book, because every change has to lay out the chapter again.
- Hyphenation is on by default now. Justified text without it gets big gaps between words. If you set it before, your setting stays: turn it on in the reader's Text panel if the gaps bother you.
- File browser: long-press a file or folder for Open, Delete, Rename, Move, Copy and New folder. Folders can be renamed now too. Move and Copy open a folder picker, pick a folder and tap "Put it in this folder". Nothing gets overwritten, and a copy that runs out of space leaves nothing half-written. One thing: if you move or rename a folder with books inside, those books start from the beginning again (their reading progress doesn't follow yet).

Tested in the simulator: the checklist and the paper tile, line spacing 1 and 10 and the move from the old setting, the sleep screen percent on the dark screen and over a gray picture, and copy and move in the file browser (a copied folder came out identical). Not tested on the device yet, the percent over cover pictures especially.


## 0.19.0 (2026-10-27)

LiveSync, read only. VaultInk can now pull a vault from Obsidian's Self-hosted LiveSync over Wi-Fi.

How: start File Transfer, open the device's page in a browser, and paste your LiveSync Setup URI under Settings → LiveSync. Then on the device go to Settings → Vaults → LiveSync → Finish setup and type the Setup URI's passphrase. After that, Sync now brings the vault into /Vaults/<database name>. New and edited notes come across, and so do deletes and renames. Deleted files go to a trash folder, nothing is thrown away. If Wi-Fi drops halfway, the next sync just picks up again.

It needs end-to-end encryption on (V2) and compression off. Path obfuscation is fine. The passphrase is never stored. The saved password and vault key are only obfuscated with the device's ID, so treat the SD card like a key to that vault. The server's certificate isn't checked unless you put its CA certificate at /.vaultink/livesync/ca.pem. Your notes stay end-to-end encrypted either way. The details are in docs/livesync.md.

Nothing goes back to the server yet. Editing and pushing come later.

Not confirmed on the device yet. I tested it end to end in the simulator against a real LiveSync database (filled by the official LiveSync CLI), with edits, a delete and a rename. On the real device the first unlock may take a while (310,000 rounds of key derivation). I don't know yet how long, that needs a hardware test.


## 0.18.1 (2026-10-27)

Back is easier to find. The X4 Pro has no Back key, so inside a note the only way back was a swipe in from the left edge of the screen, and it's easy to miss (thanks Kostas for catching that). Now a note's menu has **« Back** at the top: it goes to the note you came from, or to the note's folder. A canvas has a **«** button on top of its zoom buttons that does the same.

Not confirmed on the device yet, checked in the simulator.


## 0.18.0 (2026-10-27)

Zoom buttons, pictures and colours on canvases. There are now + and − buttons (and Fit) at the bottom right of a canvas, so you can zoom without the Confirm button, and the zoom level shows between them. A card that points to an image now shows the picture inside the card, and coloured cards and groups are shaded gray. E-ink has one gray to give, so all of Obsidian's colours look the same, but you can tell coloured cards apart from plain ones.

Also fixed: picture sizes like `![[photo.jpg|300]]` are now respected. Before, every picture was drawn full width.

Not confirmed on the device yet. Checked in the simulator with the demo vault (VaultInk-Demo.zip is still attached to 0.17.0).


## 0.17.0 (2026-10-27)

You can now put a whole Obsidian vault on the device from its web page. Zip the vault on your computer, start File Transfer on the device, open the device's page in the browser, and in Files press **Import Vault (.zip)**. The browser unpacks it and sends everything into `/Vaults/<name>/`, then it's right there under Vaults. If a vault with that name already exists, the new one goes next to it as "<name> (2)" instead of mixing in. Obsidian's own `.obsidian` settings folder is skipped, the device doesn't need it.

There's also a demo vault attached below (`VaultInk-Demo.zip`), made for testing: notes in English and Greek, links, callouts, highlights, embeds, pictures and a canvas. Import it with the button above and have a look around.

Not confirmed on the device yet. I tested the import against the simulator's web server (the files arrive byte for byte, Greek names too) and opened the result in the simulator.


## 0.16.0 (2026-10-27)

Canvases! `.canvas` files from Obsidian now open on the device. You see the whole board fitted to the screen, with its cards, groups and arrows (with their labels). Pan with the buttons or by swiping, press Confirm to zoom in (2x, 4x, 8x, then back to the whole board), and tap a card to open it: a card that points to a note opens that note, and a text card opens as a note of its own. Back takes you back to the canvas.

Canvases show up in the file browser, open from `[[links]]`, and the Vaults list remembers one as the last thing you read.

Not there yet: card colours (a coloured card just gets a thicker frame for now), pictures inside cards, and pinch to zoom.

Not confirmed on the device yet. I checked it in the simulator and ran it against the canvases in my own vaults (all parse fully, 51 to 106 cards).


## 0.15.0 (2026-10-27)

Small one. In Settings, the Text Settings row now shows your reading font and size ("Noto Sans 14") and the Language row shows the current language, so you don't have to open them to check. And the quick settings card now shows how far you are in XTC books too, not only EPUB, TXT and notes.

Not confirmed on the device yet. The XTC part is only build-tested, I had no XTC book in the simulator.


## 0.14.0 (2026-10-27)

New in Settings → Vaults: Highlight style. Pick how `==highlights==` look:

- Light gray (the default): a light gray band behind black text.
- Inverted: white text on black.
- Dark gray: white text on a dark gray band. With text anti-aliasing turned off this one comes out black, same as Inverted.

Not confirmed on the device yet, so the exact shade of the dark gray band on a real screen is still to be seen.


## 0.13.0 (2026-10-27)

`==Highlights==` are now a light gray band behind the text, like on a Kindle or Kobo, instead of an underline. So they no longer look like links, and the line doesn't cut through g, p, q and y.

Also, links that give part of a path, like `[[People/Anna]]` when the note really lives in `Notes/People/Anna.md`, now find the note the way Obsidian does. On my friend's vault that took broken links from about 2,100 down to 92, and what's left points at folders or old Logseq names.

Notes you've already opened get rebuilt once.

Not confirmed on the device yet.


## 0.12.0 (2026-10-27)

The home screen now shows how many books and vaults you have, right on the Books and Vaults rows ("128 books · recent reads", "2 Obsidian vaults on the SD card"). The book count comes from the library index, so before that's built the row just shows its usual text.

Not confirmed on the device yet.


## 0.11.0 (2026-10-27)

Callouts now look like callouts: a framed box with the title in bold, instead of just a bold line. Plain quotes stay indented like before.

Notes you've already opened get rebuilt once, so section embeds from 0.10.0 and the new callouts show up there too.

Not confirmed on the device yet.


## 0.10.1 (2026-10-27)

Fixed links to notes whose name has a dot in it, like "Dr. Smith", "Section 2.1" or a title that ends in "…". They were being read as a file with an extension and came up as not found. I ran every note of my own vaults through the converter: all links, images, embeds and heading/block links now resolve.

Not confirmed on the device yet.


## 0.10.0 (2026-10-27)

Embeds can now point at part of a note, the way Obsidian does: `![[Note#Heading]]` shows just that heading's section, and `![[Note#^id]]` shows just the paragraph or list item with that block id. If the heading or id isn't there, you get the whole note like before.

Not confirmed on the device yet.


## 0.9.1 (2026-10-27)

Links, images and embedded notes in a vault are now found from the search index's list of files, so opening a note no longer scans the whole SD card looking for them. That matters once a vault has thousands of notes. The list is written each time Search updates the index. Anything newer than that is still found the old way.

Also fixed: a plugin that hasn't been set up yet (like WebDAV with no server filled in) now says "Set up this plugin first" instead of trying to connect to a nonsense address.

Not confirmed on the device yet.


## 0.9.0 (2026-10-27)

Each vault now remembers the note you read last: the Vaults list shows "Last: <note>" and opening the vault lands right on it. There's also a Vaults group in Settings (under Reading) with a switch for that and a button to rebuild the search index if search ever looks off.

Not confirmed on the device yet.


## 0.8.10 (2026-10-26)

One menu at a time (kos25k's idea): quick settings no longer opens over the reading menu, so menus can't stack and leave ghosts of each other.

Tested on the device by kos25k.


## 0.8.9 (2026-10-26)

On UC8279 X4 Pro screens the page is redrawn with a stronger refresh after the reading toolbar closes, so no faint copy of the toolbar stays behind.

Tested on the device by kos25k.


## 0.8.8 (2026-10-26)

Fuller lines with Greek hyphenation. Words can now break next to a one-letter syllable (ά-νε-μος, ι-δέ-α), like Greek typesetting allows, so less empty space at the right edge.

Tested on the device by kos25k.


## 0.8.7 (2026-10-26)

A cleaner screen after quick settings closes (it left a faint copy behind on some screens), and the refresh tile now really cleans pages with text smoothing.

On kos25k's X4 Pro the leftover now clears with a swipe instead of needing the power button, but it's not fully gone yet.


## 0.8.6 (2026-10-26)

Hyphenation can be switched while reading: tap the middle of the page → Text → Hyphenation.

Tested on the device by kos25k.


## 0.8.5 (2026-10-26)

Fix: long option lists (font sizes in a book, screen margins) ran off the top of the screen, so the top choices were out of reach. They now scroll with a "· · ·" row.

Tested on the device by kos25k: font sizes inside the book and the margins list work.


## 0.8.4 (2026-10-26)

Fonts can be moved into /.fonts from the Wi-Fi file manager (it said "protected folder"), and screen margins go down to 0.

Tested on the device by kos25k: smaller margins work, and a .ttf font gives sizes in 1 pt steps.


## 0.8.3 (2026-10-26)

Fix: with a page background on, the whole page could turn pale on some X4 Pro screens (UC8279). Text smoothing is now off while a background is on.

Tested on the device by kos25k: updating over Wi-Fi worked, and text stays black on backgrounds.


## 0.8.2 (2026-10-26)

Fix: tapping the paper tile in quick settings could hit the rotate tile and turn the book upside down.

Tested on the device by kos25k: no more upside-down book.


## 0.8.1 (2026-10-26)

English and Ελληνικά are now at the top of the language list (Greek was hard to find), and About credits me with a link for donations.

Not tested on the device yet.


## 0.8.0 (2026-10-26)

Better notes: nested lists are indented, numbered lists keep their first number, footnotes work, and ![[Note]] on its own line shows that note inline. The web installer got a device picker.

Not tested on the device yet.


## 0.7.0 (2026-10-26)

Backlinks: in a note, More → Backlinks lists the notes that link to it, and Back takes you to where you were.

kos25k ran this one on his X4 Pro: it boots, the menus and quick settings work.


## 0.6.0 (2026-10-26)

Page backgrounds, mostly for fun: paper, sandpaper, three kinds of papyrus, toilet paper, kitchen paper and bath towel. Settings → Reader → Page Background, or the paper tile in quick settings.

Not tested on the device yet.


## 0.5.0 (2026-10-26)

Search across all your vaults (titles, aliases, tags and text, accents don't matter) and a Greek + English on-screen keyboard.

Not tested on the device yet, only in the simulator.

