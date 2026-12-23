# Reading settings and file actions

The guide to how VaultInk reads books and handles files: page backgrounds, text settings, Advanced Typography, the status bar, the Library, search, the file browser, the lock screen, the Battery page and the small tools. Most of it started as requests from kos25k, the tester, and the version where each part arrived is in its title. For the formats a book can have, see [book-formats.md](book-formats.md).

## Contents

**Reading and text**

- [Auto warmth and night mode by the clock](#auto-warmth-and-night-mode-by-the-clock)
- [Page backgrounds: Paper Button Cycle](#page-backgrounds-paper-button-cycle)
- [Paper contrast (0.60.0)](#paper-contrast-0600)
- [Line spacing, 0 to 10](#line-spacing-0-to-10)
- [Advanced Typography (0.66.0, renamed from Experimental in 0.66.1)](#advanced-typography-0660-renamed-from-experimental-in-0661)
- [Typography Engine (0.76.0)](#typography-engine-0760)
- [Screenshots](#screenshots)
- [Reading presets](#reading-presets-0700)
- [Book menu options](#book-menu-options-0730)
- [Options by book format](#options-by-book-format)
- [Continuous scrolling](#continuous-scrolling-0750)
- [The More menu in a book](#the-more-menu-in-a-book-0700)
- [Go to page](#go-to-page-0680)
- [Hidden chapters](#hidden-chapters-left-out-of-the-page-count)
- [Book map](#book-map-and-page-numbers-in-the-chapter-list)
- [Hide Status Bar and the book page number](#hide-status-bar-and-the-book-page-number)
- [The book card in quick settings (0.26.0)](#the-book-card-in-quick-settings-0260)
- [Quick settings over the book menu (0.77.1)](#quick-settings-over-the-book-menu-0771)
- [Tap Zones: corners only (0.25.0)](#tap-zones-corners-only-0250)
- [Gestures and the Quick Menu](#gestures-and-the-quick-menu)
- [Even Word Gaps (0.24.0, levels in 0.27.0)](#even-word-gaps-0240-levels-in-0270)
- [In the book: the Text panel (0.27.0)](#in-the-book-the-text-panel-0270)
- [Word gaps and hyphenation](#word-gaps-and-hyphenation)
- [Search in a book](#search-in-a-book)
- [Search settings (0.33.0)](#search-settings-0330)
- [Highlights to a vault note](#highlights-to-a-vault-note)
- [Random page! (0.60.0, 0.61.0, 0.64.0)](#random-page-0600-0610-0640)

**Library, books and files**

- [Favourites (0.31.0)](#favourites-0310)
- [Book info (0.35.0)](#book-info-0350)
- [Books only in the Library (0.35.0)](#books-only-in-the-library-0350)
- [Folders tab (0.56.0)](#folders-tab-0560)
- [MOBI, AZW and AZW3 books (0.67.0, 0.67.1)](#mobi-azw-and-azw3-books-0670-0671)
- [Format filter (0.58.0)](#format-filter-0580)
- [Long-press in the Library, Authors as folders (0.36.0)](#long-press-in-the-library-authors-as-folders-0360)
- [Library in quick settings (0.27.0)](#library-in-quick-settings-0270)
- [Library: sort by progress, tab order (0.60.0, 0.61.0)](#library-sort-by-progress-tab-order-0600-0610)
- [Home screen rows (0.32.0)](#home-screen-rows-0320)
- [Sorting, icons and stars in Browse Files (0.69.0)](#sorting-icons-and-stars-in-browse-files-0690)
- [Wi-Fi and Bluetooth marks (0.69.0)](#wi-fi-and-bluetooth-marks-0690)
- [File browser: Move, Copy, New folder, Rename](#file-browser-move-copy-new-folder-rename)
- [Search in Browse Files (0.64.0)](#search-in-browse-files-0640)
- [Gallery (0.24.0)](#gallery-0240)
- [PDF as text](#pdf-as-text)
- [Going back from a note (0.33.1)](#going-back-from-a-note-0331)

**Device, screens and tools**

- [Your own sleep picture (PNG too, 0.41.0)](#your-own-sleep-picture-png-too-0410)
- [Home button at the top (0.41.0)](#home-button-at-the-top-0410)
- [Reading statistics on the sleep screen (0.51.0)](#reading-statistics-on-the-sleep-screen-0510)
- [Battery percent on the sleep screen](#battery-percent-on-the-sleep-screen)
- [Battery page (0.44.0)](#battery-page-0440)
- [Lock screen (0.49.0)](#lock-screen-0490)
- [What's New after an update (0.24.0)](#whats-new-after-an-update-0240)
- [Dice (0.61.0)](#dice-0610)
- [Excalidraw drawings (0.63.0)](#excalidraw-drawings-0630)
- [Bluetooth keyboard typing (0.63.0)](#bluetooth-keyboard-typing-0630)
- [Sudoku (0.59.0)](#sudoku-0590)


## Auto warmth and night mode by the clock

**Settings → Display** (boards with a frontlight): **Auto Warmth by Clock** turns the schedule on. **Night From (hour)** and **Night Until (hour)** set the window on the local clock (default 20 to 7; it can cross midnight, and the same hour twice means never). **Night Warmth** is the warmth used inside the window, and **Night Mode at Night** also turns night mode on for it. At the start of the window the light goes to the night warmth, at the end back to your day warmth.

It only acts when the window starts or ends, so a change you make in the light panel stays until the next switch. Inside the window the light panel changes the night warmth, and outside it the day warmth. A wake at night is still warm. Turning the setting off puts the day side back. It needs the clock to be set (Settings → System → Clock); with no trusted time it does nothing. It adds no wake-ups, so it does not touch sleep. Computer tests only, not tried on a device.

### Sunset to sunrise

**Night Window** chooses what the window is: **Fixed Hours** (the default, the two hours above) or **Sunset to Sunrise**. For the sun the reader needs to know where you are: **Latitude** and **Longitude**, typed in degrees with one decimal, north and east positive, south and west with a minus. Athens is 38.0 and 23.7, New York 40.7 and -74.0, Sydney -33.9 and 151.2. A comma works as the decimal mark, a second decimal is rounded, an empty line clears the field, and anything that is not a number in range (latitude up to 90, longitude up to 180) is refused with a message. Both can also be set on the web settings page; a value typed there that is not a number counts as not set.

With both set, the light goes to the night warmth at today's sunset and back at today's sunrise, worked out on the device from the date, your time zone and daylight saving (Settings → System → Clock). There is no network and no location service in it, and the place stays in the settings file on the card. The times agree with the U.S. Naval Observatory's tables to about two minutes in the computer tests (Athens, Reykjavik, Sydney, Quito, Fiji; summer and winter).

The two hours still matter in two cases, where they decide instead of the sun: while the latitude or longitude is not set, and on a date when the sun does not rise or does not set where you are (the polar day and the polar night, north of about 66° or south of -66°). "Sunset" here is the usual one: the top of the sun at the horizon, not the end of twilight. Nothing changes if you leave Night Window on Fixed Hours. Computer tests only, not tried on a device.

## Page backgrounds: Paper Button Cycle

The paper tile in quick settings (swipe down from the top) changes the page background. By
default it steps through all fourteen: plain, paper, sandpaper, papyrus soft, medium and hard, toilet
paper, kitchen paper, bath towel, and (from 0.30.0) papyrus cloudy: soft blotches of dots with no
strips or lines, like a cloudy sky. From 0.65.0 there are four more papyrus looks, drawn in code and
inspired by pictures kos25k sent (they look like them, not the same): aged (dots that thicken
towards the edges), cracked, stained and crumpled (creases). A cycle you set up earlier doesn't
include the newer ones; tick them in the checklist below.

**Settings → Reader → Paper Button Cycle** has a checklist of them. Untick the ones you don't
want, and the tile skips them. At least one always stays ticked. If the background in use isn't
ticked, the next tap goes to the next ticked one.

All ticked is saved as "all", so a background added in a later version joins the cycle too.
Settings → Reader → Page Background still picks any background directly. A background change
only redraws the page, nothing is laid out again.

## Your own sleep picture (PNG too, 0.41.0)

In the **Gallery**, tap a picture and choose **Set as sleep picture** (0.41.2), then confirm. Or open
it in the Gallery or Browse Files and press the Confirm button. JPEG, PNG (since 0.41.0, kos25k #21) and BMP work. **Settings → Display →
Sleep Screen Cover Mode** decides how it's sized: **Crop** fills the screen and cuts the edges,
**Fit** shows it all. The picture is stored as `/sleep.bmp` in four grays. In the transparent
overlay sleep modes a PNG is still used as an overlay, as before.

## Home button at the top (0.41.0)

On screens with the top bar (the Library, Settings, Browse Files, the quick settings panel and the
rest), a small house sits in the middle, between the time and the battery (kos25k #17). Tap it to
go to the home screen. It isn't drawn on book and note pages, where the top is text (swipe down for
the panel, which has it), nor on the home screen itself, nor when the clock is set to the centre.
Its tap area is wide and reaches the top edge, and a short slip of the finger counts as a tap (0.42.0); a longer pull-down still opens quick settings. Turn it off in **Settings → Display → Home Button at the Top**.

## Reading statistics on the sleep screen (0.51.0)

**Settings → Display → Sleep Screen → Reading stats** (kos25k #23) shows, while the reader sleeps:

- the date, battery and charging on top, and the time, large;
- how long you read **today**, **this week** (from Monday), **this month** and in **total**;
- the last three books you read, each with a bar and its percent (books only, no notes);
- this month's calendar, with the percent the current book was at by the end of each day. A day
  you didn't read keeps the day before's percent; the days still to come are empty. From
  0.56.0 a small bar under the day number marks every day you read, in any book;
- from 0.56.0 a line with your **streak** (days in a row up to today or yesterday, and the best
  one) and the number of books you **finished**. A book counts as finished when your last session
  in it ended at 98% or more.

<p><img src="images/vaultink/sleep-stats.png" width="240" alt="The reading statistics sleep screen"></p>

Reading time is counted from 0.51.0 on, while a book is open and pages turn (a page left open for
more than 30 minutes counts as 30). It's kept in `/.vaultink/reading-log.tsv` on the SD card, one
line per reading session; delete the file to start over. The clock has to be set (Wi-Fi time or
Settings → System → Clock), or the screen asks for it, since undated reading can't be put on a day.

## Battery percent on the sleep screen

While the device sleeps, the battery percent shows at the bottom right, black on a small white
patch so it stays readable over a cover or a custom picture. It is the charge at the moment the
device went to sleep: the screen isn't updated while it sleeps.

On the default dark or light sleep screen it sits centred above the VaultInk logo (0.24.0); on
covers and pictures it stays in the corner. Turn it off under **Settings → Display → Battery on
Sleep Screen**. It shows on the dark and light
screens, the blank screen, covers and custom pictures. Quick Resume (which keeps the last page)
and the transparent overlay pictures don't get it.

## Line spacing, 0 to 10

Line spacing has eleven levels, shown as numbers. **0** (from 0.30.0) leaves no space between the
lines: descenders and the accents on the line below can touch. **1** packs them tight, so they nearly
touch. **10** is the former Extra wide. The old four steps are now levels 5 (Tight), 6 (Normal), 8
(Wide) and 10 (Extra wide). A setting saved by an older version loads as the same spacing.

Change it under **Settings → Reader → Text Settings → Layout → Line Spacing**, or inside a book or
note: tap the middle of the screen, open the Text panel, third row. Inside the reader it applies
at once.

SD-card fonts and the built-in font have separate scales (SD fonts 0.70× to 1.20× of the font's
line height, built-in 0.65× to 1.05×), because they measure their line height differently. With
some fonts, accents on capitals can touch the line above at levels 0 and 1.

## Advanced Typography (0.66.0, renamed from Experimental in 0.66.1)

**Settings → Reader → Advanced Typography** (right after Search word), and in a book **Text → Advanced Typography** (the last row), have five switches for how a book is laid out (kos25k #30). Changing one lays the book out again once.

- **Ligatures (fi, fl)**: on by default. The font's ligatures for fi, fl, ff and so on. They come from SD-card and TTF fonts; the built-in fonts may not have them.
- **Kerning**: on by default. The pair spacing from the font (the "AV" and "To" kind of fix).
- **Widow/orphan control**: on by default. No single line of a paragraph is left alone at the bottom or the top of a page.
- **Keep headings with text**: on by default. A heading is moved to the next page when none of the text after it would fit.
- **Hanging punctuation**: off by default, new. An opening quote or bracket at the start of a line hangs into the left margin, and a closing mark at the end of a line (period, comma, closing quote, the hyphen of a split word and so on, also the Greek « » and ano teleia) hangs into the right margin, so the letters line up on both edges. The hang is at most 12 px, and it needs some page margin: with Screen Margin at 0 the hanging mark is cut at the screen edge.

While a book is open the kerning and ligature switches also apply to the menus drawn over it; when you leave the book the menus are back to normal. Greek hyphenation, including polytonic, and the Greek letters in the built-in fonts are not switches, they are always on. Advanced Typography has been confirmed on a real X4 Pro.

## Typography Engine (0.76.0)

**Settings → Reader → Typography Engine** (right after Advanced Typography), and in a book **Text → Typography Engine** (the last row), have nine settings for how justified lines are filled, how wide the word gaps are and how words are hyphenated (kos25k #30; seven in 0.76.0, and Space after punctuation and Optical spacing after it, unreleased). All of them are off by default, so a book looks as it did until you change one; changing one lays the book out again once. In Settings a row opens the list of its choices. In the book the row opens the settings with their values; picking one opens the list of its choices too (Locked space and Optical spacing, switches, just flip). The row can be moved or hidden in Book menu options like the others, and Reading presets keep all of them.

<p>
  <img src="images/vaultink/settings-reader-typography-row-0.76.0.png" width="190" alt="Settings, Reader: Typography Engine after Advanced Typography">
  <img src="images/vaultink/typography-engine-popup-0.76.0.png" width="190" alt="The Typography Engine popup in a book with all seven settings and their values">
  <img src="images/vaultink/typography-engine-condense-choices-0.76.0.png" width="190" alt="The choices of Space condensing">
  <img src="images/vaultink/typography-engine-languages-0.76.0.png" width="190" alt="The Hyphenation language list by name">
</p>

**How far it was tested**: the layout arithmetic and the hyphenation rules are checked by tests on a computer. It was run once on a real X4 Pro (2026-11-15, a developer build): the settings screen, the Text panel row with its two choice popups, the language names, and a justified English and a Greek page with space condensing and Medium letter spacing worked, and every setting went back to Off cleanly. Condensing at 50% is too strong (the gaps nearly vanish); at 70 and 80% the pages I looked at did not change, and 60% fit one more word on a Greek line. Soft hyphens only, the minimum letters and the language override were tried on the device and worked; Locked space worked on a dialogue test page: the gap after a leading dash stays narrow instead of stretching (screenshot: docs/images/vaultink/typography-engine-locked-space-off-on.png). On that run the book's first popup cut long rows ("Hyphenation mode: Patt…"); a row now wraps to as many as three lines so its name and value are whole, which has not been seen on a reader yet.

- **Space condensing**: Off, 90%, 80%, 70%, 60% or 50%. On a justified line the word gaps may shrink down to this share of a normal space when that lets one more word, or one more syllable of a hyphenated word, fit on the line. The line is then justified as usual, so it still ends at the right edge. With a small font the space is only a few pixels wide and 90% may round to no change at all. **A word gap never ends under 60% of the font's space** (0.77.1, computer tests only, not run on a reader): with Space condensing at 50% together with Optical spacing, a gap that Optical spacing had already narrowed lost half of what was left, and words looked stuck together. Now the two together stop at 60% of a space, rounded up to a whole pixel (8 px of a 12 px space), in the line breaker and in the line builder alike. 60% is what Optical spacing alone could always reach, and a little under the two thirds of a space that TeX allows a justified gap. So the 50% choice now gives what 60% gives; it is kept so stored settings and presets stay valid. The space after a punctuation mark in Minimal or None is narrower on purpose and is not held to this.
- **Letter spacing on loose lines**: Off, Small, Medium, Large or Max (Large and Max are 0.77.1; seen on an X4 Pro with Fira Sans 16 pt and a Greek test book: the letters spread on loose lines, Large and Max looked about like Medium on that page). When the gaps of a justified line would each grow by more than half a space, the spare room goes between the letters first, at most 1 px (Small), 2 px (Medium), 3 px (Large) or 4 px (Max) between two letters, and the gaps take the rest, so they stay near their normal width. Every letter of the line gets the same whole number of pixels, as many as fit, so on one line Max may do what Medium does. The most is also a third of the font's space (never under 2 px), so letters are not pulled further apart than that: with a small font, whose space is under 9 px, Large and Max do what Medium does. Never on the last line of a paragraph. With Even Word Gaps on, a line that would still be too loose stays ragged with its letters as they are. Why Medium was hard to see up to 0.77.0: only the room over half a space a gap went to the letters, so a line needed gaps of about three times a space before the second pixel was used; below that Medium did what Small does, and the gaps kept most of the stretch. A stored Off, Small or Medium means what it did. A number that is not one of the five choices in a file edited by hand means Off.
- **Loose line balancing** (0.77.1, no setting of its own; computer tests, and the build with it ran on an X4 Pro; I did not compare the breaks one by one): with Hyphenation on, a line is filled as far as it goes, so a long word that can not be split leaves the line before it with few words and wide gaps. When the gaps of such a justified line would each grow by more than a space, the line above gives it its last word (two at most), if that leaves the looser of the two lines less loose. Only whole words move, never a part of a hyphenated word, and never from or to the last line of a paragraph. It runs only while Space condensing or Letter spacing on loose lines is on, so a book with the engine off breaks its lines as before. This is the careful version: it looks at two lines at a time and does not lay the whole paragraph out again. With Hyphenation off the other line breaker is used, which already weighs the spare room of every line of the paragraph; it is not changed. In the tests a paragraph of about 2,400 long words with a loose line every few lines asked the font for a space 10% more often with the balancing than without.
- **Even gaps with Hyphenation on: the paragraph is weighed as a whole** (unreleased, written 2026-11-16, no setting of its own; computer tests and builds, not run on a reader). Until now, with Hyphenation on, each line was filled as far as it went and the word that ran over was split wherever a part of it fit. That gives hyphens that were not needed, several hyphenated lines in a row, and a loose line next to a tight one. Justified text with Hyphenation on is now broken the way TeX does it (after Knuth and Plass): a line may end at a word gap or at any hyphenation point of a word, every line gets a cost from how far its gaps have to stretch or shrink (100 for gaps that each grow by half a space, growing with the square, so evenly loose lines beat one loose line), a line that ends in a hyphen costs as much as a line whose gaps each grow by a whole space, each further hyphenated line in a row costs a quarter of that more, a line whose gaps grow by more than a space costs extra, and the breaks with the lowest sum are taken. **The paragraph never takes more lines than filling line by line gave it**: the breaks with the fewest lines are found first and the costs only choose among those, so no line is added however loose a line is (a first version added a large cost for every line instead, and a line with one gap and much room could still buy another line), and the last line costs by its width, so the text is not pushed down into it and the gaps are on average not wider than before. For that reason there is no limit on hyphenated lines in a row (a first version allowed two at most: such a paragraph then took one more line or a longer last line, and its gaps were wider than in 0.77.2). A paragraph that would end in only the tail of a hyphenated word costs extra. A line is never wider than its gaps can give up: the same allowance as before, so Space condensing still stops at 60% of a space, and Letter spacing on loose lines counts as room a loose line has. Words are measured in parts without being split; only the chosen breaks split a word. It applies with the engine on or off, to justified left-to-right text with Hyphenation on. The line-by-line breaker (with Loose line balancing) still lays out: text that is left-aligned, centred or right-aligned; a paragraph of more than 400 words, or one whose words have more than 1600 hyphenation points together (the tables grow with the paragraph: 16 bytes a word and 16 bytes a possible break; the table of breaks starts with room for one hyphenation point a word and grows as they are found, 16 kB for 400 words with 600 points, 32 kB at the limit of 1600 points, with 6.4 kB for the words; a paragraph is laid out with all of its hyphenation points or handed over, never with the points of its first words only); a paragraph with a word wider than the line that no hyphenation point makes fit; text laid out a few lines at a time; right-to-left, Chinese, Japanese, Korean and ruby paragraphs; and any paragraph for which the memory is not there (the tables, 4 kB and 16 bytes a word of room before it starts, 4 kB of room before the hyphenator runs on each word, the place for the first part of each split word, or room for the list of breaks and the longer word lists, which are then grown in one step before the first split): the paragraph is then handed over with its words exactly as they were, never with some of the chosen splits made. The room is checked just before it is used, which is a margin and not a promise; the word list itself still grows by a small block now and then while the splits are made, as it does in the line-by-line breaker. A first line that hangs out to the left (a negative text-indent) and gaps narrower than nothing (kerning between two parts of a word) no longer make the search miss a line that fits. Measured on simulator pages (Fira Sans 16 pt, a 480 px page, word gaps counted from the screenshots; not on a reader) against 0.77.2: Greek prose of 16 paragraphs: widest gap 48 px against 94, mean gap 19.16 against 19.19 px, 22 lines with a gap over two spaces against 27, 63 hyphenated lines in both, the same 141 lines; with Letter spacing on loose lines at Medium 41 against 80 px, 15.31 against 15.41 px, 3 against 2 such lines, 42 against 63 hyphenated lines. English prose of 16 paragraphs: 65 against 134 px, 22.86 against 23.52 px, 52 against 51 such lines and 23 against 15 hyphenated lines (the hyphens it adds are what cut the widest gaps); with Letter spacing 69 against 94 px, 17.43 against 17.62 px, 16 in both, 14 against 15. The longest run of hyphenated lines on these texts is the same as in 0.77.2 (7 in the Greek, 2 in the English), and with Letter spacing 3 against 7 in the Greek and 2 in both in the English. On a computer it takes about twice the time of filling line by line for a paragraph of 400 words; the time on a reader is not measured. Chapters already opened are laid out again once, since their saved pages have the old breaks: the saved pages of every chapter now carry the revision of the layout code, with the engine on or off, and for a book that names no language also which patterns its words took, so they are built again when the interface language changes those.
- **Locked space after quote or dash**: a switch. The space after a word that is only an opening quote or a dash (`—`, `–`, `-`, `«`, `“`, `„`, `‘`, `‹`), as in a line of dialogue that starts with a dash, keeps its normal width: it is not stretched when the line is justified and not shrunk by Space condensing. A no-break space there counts too.
- **Space after punctuation** (0.77.0; tried on an X4 Pro with Fira Sans 16 pt, a Greek test book): Normal (as before), Minimal or None. It is about the space after a comma, a full stop, a semicolon (also the Greek question mark `;`), a colon, the Greek ano teleia `·`, `!`, `?`, a closing quote (`»`, `”`, `›`) and a closing bracket (`)`, `]`, `}`). Minimal makes that space half a normal space, and it keeps that width: a justified line does not stretch it and Space condensing does not shrink it, so the spare room of the line goes to the other gaps. None leaves no space: the next word starts right after the mark. The line can still break after the mark, as before. It applies to every alignment, not only to justified text. An apostrophe (`’`) and an ellipsis character (`…`) are not in the list; three full stops are, as the last one is a full stop.
- **Optical spacing** (0.77.0; tried on an X4 Pro with Fira Sans 16 pt, a Greek test book): a switch. Two word gaps of the same width do not look the same: how wide a gap looks also depends on the empty room the font leaves beside the last letter of one word and the first letter of the next. With the switch on, each gap is made narrower or wider by how far that side room is from the average of the paragraph, so the gaps of a line look the same width; a justified line then shares its spare room among the gaps as usual. One gap changes by at most 40% of a space and is never left under 30% of one. The side room comes from the font's own glyph measures (the advance, the left offset and the width of the glyph's picture), for built-in fonts and SD card fonts. What it does not see: white inside the glyph's box, as beside the top of `ς` or in the corners of a round `ο`. So a pair of round letters that looks wide to the eye may stay as it is; whether the letter pairs of the request (α-φ, ς-ο, ο-ο and the others) improve on a reader has not been checked. A glyph the font has no measures for in memory keeps its gap.
- **Hyphenation mode**: Patterns (as before), Soft hyphens only, or Off. Soft hyphens only breaks a word only where the book itself put a soft hyphen or where the word has a visible hyphen. A single word wider than the whole line is still cut, or it would run off the page. Off is the same as the Hyphenation switch off: the Hyphenation checkbox then shows as off, in the Text settings, in the book and on the web settings page, and switching it on there switches hyphenation on again with Patterns. Switching it off never changes the mode. (The web settings page reads the list again after a save, so it shows the new mode.) The mode only matters while Hyphenation is on.
- **Letters before a hyphen** and **Letters after a hyphen**: Default, or 1 to 5. The fewest letters left at the end of the line and carried to the next one. Default is the language's own minimum, as before. They apply to the pattern breaks, not to soft hyphens.
- **Hyphenation language**: Book language (as before), or one of the 13 pattern sets, each shown by its own name: English, Français, Deutsch, Русский, Español, Italiano, Polski, Svenska, Українська, Suomi, Português, Ελληνικά and Ελληνικά (πολυτονικά), which is polytonic Greek. A chosen language is used for every word of the book. With Book language, Greek words keep using the Greek patterns whatever the book says, as before; with a chosen language they do not. **A book that names no language** (unreleased, written 2026-11-16; computer tests and builds, not run on a reader) had no hyphenation at all except in its Greek words. With Book language its words now take patterns by their letters: Cyrillic words the Russian patterns (the Ukrainian ones when the interface is in Ukrainian), Latin words the patterns of the interface language when it is one of the 13, else the English ones, and Greek words the Greek ones as always. A word that mixes Latin and Cyrillic letters is not broken. "No language" means an empty language in the book, `und`, `mul`, `zxx` or `mis`, or something that is not a two- or three-letter code. A book that names a language the reader has no patterns for (Dutch, Bulgarian) is left as before, without hyphenation in its Latin and Cyrillic words, since patterns of another language would break them wrongly; choose a Hyphenation language to hyphenate it anyway.

Space condensing, letter spacing, the locked space, Space after punctuation and Optical spacing apply to left-to-right text only. A paragraph with right-to-left words, with Chinese, Japanese or Korean text (which breaks without spaces) or with ruby is laid out as before. Pictures are their own blocks, never part of a text line.

The engine is for the book's own text. A dictionary definition, the description on a book's details page and the sample in Text settings are laid out without it, also while a book that uses it is open. A Space condensing number outside 50 to 100 in a settings file or a preset edited by hand (0, for example) means Off. After the update to 0.77.1 a book that uses the engine is laid out again once, as the same settings now give other lines.

## Reading presets (0.70.0)

**Settings → Reader → Reading presets**, and the last row of the book menu → **More**, keep ten sets of your Text settings (kos25k #12). **Save preset** asks which slot and then for a name (it starts as the slot's own name, "Preset 1" and so on). A preset holds font, size, line spacing, alignment, hyphenation, Focus Reading, Even Word Gaps, word and character spacing, screen margin, paragraph indent, the five Advanced Typography switches and (0.76.0) the [Typography Engine](#typography-engine-0760) settings. In a book, press a slot and its settings apply at once and the page is laid out again; the slot that matches your current settings shows "In use". They are kept in `/.crosspoint/reading-presets.json`.

### Gestures in a preset

On a touch board, **Save preset** in Settings → Reader → Reading presets asks one more thing after the slot: **Include gestures**, No or Yes. No is the default and gives a preset like before, layout only. Yes also keeps the nine touches and the six Quick Menu rows of [Gestures](#gestures-and-the-quick-menu) as they are now, so a preset can be a whole profile (say, one for reading in bed with the corners doing other things). Such a slot shows "With gestures" in the list.

Applying a preset with gestures sets them too, and a short message says so ("Gestures set from the preset"). Applying any other preset leaves your gestures alone, and so do all presets saved before this. A preset with gestures only shows "In use" when both the layout and the gestures match. Saving over a slot from Settings takes the new answer, so No drops the gestures the slot had. **Save preset** in the book menu does not ask: the slot keeps its choice (a preset with gestures is saved with the current ones, any other stays layout only).

In the file each such preset has a `"gestures"` block with two lists, `slots` (nine numbers) and `quick` (six). A block that is damaged or has another shape is ignored and that preset works as layout only; the older settings (Next and Previous Page Gesture, Tap Zones, Show Reader Menu) are not part of a preset. Computer tests only, not tried on a device.

## Book menu options (0.73.0)

**Settings → Reader → Book menu options** (the last row) arranges the reader's toolbar panels (kos25k #15). The first row picks the panel, **More** or **Text**. The second says what a tap on an entry does: **moves it** (tap an entry to pick it up, then tap where it goes) or **shows or hides it** (the switch on each row). The last row puts the panel back to the default. In More, **Back** (in a note) and **Go home** can't be hidden, and a panel is never left empty. An entry that only exists sometimes (Footnotes, Bookmarks, a note's Edit) keeps the place you gave it for when it shows up. **Contents** is the chapter list of the book, so there is nothing to arrange there. The classic list menu is not changed. Every row is listed here, also one the open book's format does not show (see [Options by book format](#options-by-book-format)).

## Options by book format

0.76.1. Contents being left out was seen on a real X4 Pro with a PDF and a one-chapter EPUB; the rest (Embedded Style, Book's style) is computer tests only. The book menu shows only what the open book's format can use (asked for by kos25k). An option that would change nothing in that kind of book is left out.

| Format | Contents (chapter list) | Embedded Style row | Alignment: Book's Style | Hidden chapters, Book map |
| --- | --- | --- | --- | --- |
| EPUB | shown when the book lists two or more chapters | shown | offered | yes |
| MOBI, PRC, AZW, AZW3 | not shown | shown | offered | no |
| FB2, RTF | not shown | shown | offered | no |
| HTML, CHM | not shown | shown | offered | no |
| PDF (read as text) | not shown | shown | not offered | no |
| TXT | not shown | not shown | not offered | no |
| Markdown note | not shown | not shown | not offered | no |
| DOC | not shown | not shown | not offered | no |

Why:

- **Contents.** The tool in the toolbar menu, and **Select Chapter** in the classic list menu, show only when the table of contents has two or more entries. The reader opens every format except EPUB as one long chapter with one entry (the title), so a list would have a single row. An EPUB with one entry or none gets no Contents either. With Contents left out, the toolbar has two tools, **Text** and **More**.
- **Embedded Style** (Text panel). An EPUB has style sheets. MOBI, HTML and CHM keep a paragraph's alignment (the `align` attribute), FB2 and RTF write an alignment for the paragraphs that have one, and a PDF's text has heading, bold and italic marks: the row switches those. TXT, Markdown notes and DOC are converted to plain paragraphs with nothing to switch, so the row is not there.
- **Alignment: Book's Style** (Text panel, the last choice of Alignment). It follows the alignment the book gives each paragraph. TXT, Markdown notes, DOC and a PDF's text give none, and the choice would lay the text out exactly as **Justify** does, so the list ends at **Right** there. If Book's Style is what you have set, such a book is justified and the list marks Justify.
- **Hidden chapters and Book map** were EPUB only already.

What does not change:

- The setting itself. Embedded Style and Alignment are one setting for all books; a row that is not shown keeps its value for the next EPUB.
- **Settings → Reader → Book menu options** lists every row, so a row can be moved or hidden even while the open book does not show it. A saved order stays as it is.
- **Reading presets** store every layout field and apply to every format.
- The settings screens outside a book (Settings → Reader, and **Text Settings** of the classic list menu) show everything.
- Everything else in the Text panel and in More works the same in every format: font, size, spacing, hyphenation, Typography Engine, continuous scrolling, bookmarks, clippings, dictionary, KOReader sync.
- Comics (CBZ) and XTC books have their own screens without this menu.

One thing to know: a TXT, a Markdown note and a PDF's text carry no language, so the reader takes them as English. In the Typography Engine, **Hyphenation language: Book language** means English for them (Greek words still get the Greek patterns, as in any book). For another language, pick it in that setting.

## Continuous scrolling (0.75.0)

**Settings → Reader → Continuous scrolling** (kos25k #30) makes an EPUB, and anything else the EPUB reader shows (vault notes among them), scroll instead of turning pages. It is off by default, and with it off nothing changes. The same switch is a checkbox at the bottom of the book's **Text** panel, and **Settings → Reader → Book menu options → Text** can move or hide it like the other rows (an order you saved before keeps its order; the new row comes last).

**Tried once on a real X4 Pro** (2026-11-14, a developer build): it works, and a step took about 1.4 seconds against about 0.6 for a page turn. The position math is host-tested. How much ghosting the steps leave over a long session was not judged.

How it works:

- The text is laid out exactly as for pages: justified text, hyphenation, word spacing, fonts and margins are the same, and the page cache is not rebuilt. The screen shows a view that starts at any line and runs on into the next page's lines until it is full. Only whole lines are shown.
- **The whole screen is redrawn on every step.** The panel has no partial refresh, so there is no smooth scrolling: a step is a fast full-frame refresh, and a cleaning (half) refresh comes every N steps. **Clean screen every N scrolls** sets N (1 to 30, default 8). A view with a picture cleans the screen on the next step, as a page with a picture does.
- **Scroll step**: 3, 5 or 10 lines, half the screen (default), two thirds, or the screen less one line. A step never passes a line that was not on screen.
- Buttons, taps and the Bluetooth page turner: whatever turned a page scrolls one step, forward or back. The tap zones are the ones of your page-turn settings (they are not top and bottom zones). Automatic page turn scrolls a step each time.
- Touch: a swipe up or down the page scrolls by about the swipe's length, one line at least. Swipes from the screen edges keep their meaning, and a gesture you set on swipe up or down in Settings → Reader → Gestures wins over scrolling.
- A chapter does not join the next one. The last screen of a chapter ends with its last line; the next step opens the next chapter at its top, and a step back from a chapter's top opens the last screen of the one before. A hold for the chapter skip works as before (back goes to the chapter's top first).
- The place in the book is the page that holds the top line. Progress, bookmarks, KOReader sync, the book map, Go to page, hidden chapters and the status bar's page number all go by that page, so they work the same in both modes, and a book synced with a device that turns pages opens at the same page. Any jump (a bookmark, the contents, a search hit, a link) starts at the top of its page. The top line itself is kept in `scroll.bin` next to the book's progress, so the book reopens on the same line.

Limits:

- A long press (highlight, dictionary) opens the usual selection screen, which shows a whole page: the page of the line you pressed. The Footnotes list is that of the page holding the top line.
- Where a paragraph ends exactly at a page's end, the gap after it is not drawn between the two pages. A box with a border or a drop cap that is cut by the top of the view is drawn cut.
- XTC/XTCH and comics are not text pages and don't scroll. Changing the switch does not move you: the view starts at the top of the open page.
- Every scroll step is counted as a page turn by the reading log.
- A jump that lands on the page already at the top of the screen (a search hit, a footnote return or a bookmark on that page) does not move the view if the target is a few lines above the top line. Turn to another page and back, or scroll up. The last screen of a book saves the page that holds its top line, so the book-end percentage can stay just under 100. Each scroll step writes a small position file (`scroll.bin`) next to the reading position. The Footnotes list is built from the first page on screen only. These are known limits from the review, not yet fixed.

## The More menu in a book (0.70.0)

Book menu → More starts with **Search in Book**, **Go to %**, **Go to page** and (in an EPUB, 0.74.0) **Book map**, and ends with the favourite toggle, **Take screenshot**, **Show page as QR**, **Delete Book Cache**, **Go Home** and **Reading presets**. Frontlight and Night Mode are not in it any more: they are in the quick settings (swipe down) and in Settings.

## Screenshots

Hold **Power** and press **Down** together, on any screen, and the reader saves the whole screen as a BMP in `/screenshots/` on the SD card. Down is the right-hand side button on the X4 Pro, where the side buttons sit on the edges. It works in menus, the lock screen and the home screen too, and no setting turns it off. It does not work while USB Drive mode has the SD card.

In a book the file goes in `/screenshots/<book title>/`, named with the chapter (EPUB only), page and percent. Anywhere else it is `/screenshots/screenshot-<number>.bmp`. A frame flashes around the screen for a second after it is saved; the frame is not in the picture. In a book the same thing is in the book menu, under More, as **Take screenshot**. Holding Down and Power while the device starts is something else: it starts the recovery firmware.

## Go to page (0.68.0)

Book menu → **More → Go to page** (under Go to %) opens a slider that counts pages the way the number in brackets in the status bar does (kos25k #29). It opens on the page the bar shows and ends on the estimated last page; the **-** and **+** step one page, the side buttons jump by a twentieth of the book, and dragging the slider goes anywhere. It's an estimate, like the bracket number: the pages of the other chapters are worked out from the chapter you're in, so it changes with the font and spacing. It isn't in vault notes.

![Go to page: 1216 of an estimated 8108](images/vaultink/go-to-page-068.png)

## Hidden chapters (left out of the page count)

Released in 0.74.0, tested on a computer only. In an EPUB you can hide chapters you don't want counted, such as a long list of notes, an index or a preview of another book at the end (KOReader calls this hidden flows). In the chapter list (**Select Chapter**, or **Contents** in the toolbar menu), **long-press a chapter**, or hold Confirm on it for a second with the buttons. The row then says **Hidden**; the same press shows it again. In Select Chapter the header says **Hold: hide** as a reminder.

A hidden chapter is left out of:

- the book percent and the progress bar, in the book, on the home card and in the Library,
- the book page number in brackets and the last page of **Go to page**,
- **Go to %** and **Go to page**, which never land in a hidden chapter, and the random page.

The chapter is still in the book. You can open it from the list and turn pages into it; while you read it the percent and the book page number stand still at the point where it was cut out. Each chapter's own page count (12/40) does not change.

The details:

- A contents entry hides its own file and the files after it up to the next entry. Sub-headings that point into the same file hide and show together, so one part of a file can't be hidden on its own.
- If you hide everything, nothing is left to count, and the numbers go back to the whole book.
- The choice is kept per book in `hidden.bin` in the book's cache folder, as file names from the book, so it survives a rebuilt cache. It moves with the book when you rename or move it. **Delete Book Cache** in the book menu keeps it. **Clear Reading Cache** in Settings and replacing the book file by an upload remove it, as they remove the reading position.
- KOReader sync still sends the percent of the whole book, so other devices agree; bookmarks and highlights are by position and don't change. The reading log records the percent the book shows.
- Not there: syncing the list or showing it in the companion app, hiding by the book's own guide (cover, notes) automatically, and other formats (TXT, Markdown, MOBI, FB2, HTML, RTF, PDF, comics).

## Book map (and page numbers in the chapter list)

Released in 0.74.0, tested on a computer only: it has not run on a device or in the simulator. In an EPUB, book menu → **More → Book map** (after Go to page) shows the whole book as one strip across the screen. It is what KOReader calls the skim widget and the book map, in one screen and without page thumbnails.

- **One segment per chapter**, from the contents list, as wide as the chapter is long. A book without a contents list gets one segment per file. A very short chapter is still 3 pixels wide, and a finger hits it from 12 pixels either side.
- **Hidden chapters** (above) are narrow hatched slivers that take no part in the scale, so the strip shows the same book the percent counts.
- **Marks**: a thick mark above the strip for each bookmark, a thin one below it for each clipping, and a small box with a dotted line where you were when you opened the map.
- **The marker** (an arrow and a bar) follows your finger. Above the strip you see the chapter's title, the percent and the estimated book page of that spot.

**Let go and the book jumps there.** A tap right on a bookmark's mark (within 12 pixels) opens that bookmark exactly, as the Bookmarks list does; a tap on a clipping's mark goes to its page. A tap on a hidden sliver opens that chapter at its start. With the buttons: left and right move 1%, the side buttons go a chapter at a time, Confirm jumps and Back returns to the menu without moving.

The details:

- The screen has no way to refresh only a part of the panel, so while you drag the whole screen is redrawn with a fast refresh at most about five times a second, and the positions in between are skipped. The first frame is a clean (half) refresh.
- The page number is the same estimate as the number in brackets in the status bar, so it changes with the font. The jump is by position in the book's text, like Go to %.
- A strip has room for one chapter per 6 pixels (about 74 on an upright X4 Pro). A book with more chapters than that gets neighbours drawn as one segment.
- A bookmark or clipping inside a hidden chapter is marked on that chapter's sliver. At most 256 bookmarks are marked, and clippings that fall on the same 1/512 of the book share one mark.
- Like Go to page, it isn't in vault notes or in other formats, and it can be hidden or moved in **Settings → Reader → Book menu options**.

**Page numbers in the chapter list.** Instead of a grid of page thumbnails, **Select Chapter** and **Contents** in the toolbar menu now show, at the right of each chapter, the estimated book page it starts on. A hidden chapter says **Hidden** there instead. It's the same estimate as above, worked out from the chapter you are reading.

## Hide Status Bar and the book page number

Since 0.65.0 this is the first row of **Settings → Reader → Customise Status Bar**, with the other status bar options. It hides the whole status bar at the bottom of a book or
note, and the text uses that room. Your choices under Customise Status Bar are kept for when you
turn it back on.

Two more rows there (0.65.0, kos25k #12): **Book page number (37)** shows the page in brackets next to the battery, counted from the first chapter (page 1 is the first page of the first chapter; a book that starts before its first chapter shows 1 there, and a comic shows its page number exactly). For books it is an **estimate**: pages of the other chapters are worked out from this chapter's pages and its share of the book, so it changes when you change the font or spacing. **Page number when bar is hidden** keeps just that number on a bar that is otherwise hidden.

Since 0.66.0 there is also **Hide Status Bar** in the book menu under **More** (below Night Mode), so you can hide or show it without going to Settings; the book is laid out again, because the text takes the room.

There is no tap to show and hide it inside a book. A different page height means the chapter
has to be laid out again, which takes a few seconds each time. The bottom of the screen also
already turns the page.

## The book card in quick settings (0.26.0)

When quick settings (swipe down from the top) is opened over a book or note, the card at the top
with its title and progress can be tapped: a **tap** opens the library (for a note: the note's
folder in the vault), a **long press** goes to the home screen. The whole card is the target.

## Quick settings over the book menu (0.77.1)

Written for 0.77.1. Tried on an X4 Pro (2026-11-16): a swipe over the bottom bar and over the Text panel opened quick settings with no ghost, and a swipe in the middle of a panel did not. Not tried on the reader: the classic list menu, a popup, and the last fixes to the wait (computer tests only).

With the book menu open (the toolbar, one of its Contents, Text or More panels, or the classic
list menu), a swipe down that starts in the top 14 % of the screen closes the menu and opens quick
settings in one move. Before, the swipe did nothing there and you had to tap the page first
(kos25k #15). Still one menu at a time: the menu closes, the page is drawn again, and only then
does the panel open, so the two are never on the screen together.

- A swipe that starts lower, inside the menu, still scrolls or pages the list.
- While a popup is open over the menu (an option picker, the Quick Menu) the swipe is left to the
  popup, and also after you changed the orientation in the classic menu.
- If the page takes more than 3 seconds to come back, the panel doesn't open; swipe again.
- A key press or a touch before the panel is up goes to the book and calls the panel off.
- The other way round is not there: from quick settings a swipe up closes the panel as before and
  does not open the book menu.

## Tap Zones: corners only (0.25.0)

**Settings → Controls → Tap Zones** chooses where a tap turns the page. **Whole page** (the
default) is as before: the left third goes back, the rest forward, and the middle opens the menu.
**Corners only** turns pages only from a tap in one of the four corners (a square about a sixth
of the screen's short side): the right corners go forward, the left ones back (the other way round
for right-to-left books and Inverted Tap). Taps anywhere else do nothing, so resting a finger or
tapping by mistake while reading doesn't turn the page. Swipes and the buttons work as always. The
status bar strip at the very bottom still opens quick settings, also in the bottom corners. Taps
only turn pages when the page gestures (Settings → Controls) allow taps.

## Gestures and the Quick Menu

Released in 0.74.0. Computer tests only: not built for a device and not tried on one.

**Settings → Reader → Gestures** (touch boards) chooses what the reader does on nine touches inside a book or note: a tap in each of the four corners, a tap in the centre, and a swipe left, right, up or down in the page. A tap on a row opens the list of actions:

- **Default**: what the older settings say (Next Page, Previous Page, Tap Zones, Show Reader Menu). Every row starts here, so nothing changes until you edit one, and nothing is written to the settings file before that.
- **None**, **Next Page**, **Previous Page**, **Next Chapter**, **Previous Chapter**, **Reader Menu**, **Quick Menu**, **Night Mode**, **Frontlight** (on or off), **Light panel**, **Toggle Bookmark**, **Refresh screen**, **Go Home**, **Take screenshot**.

What the rows cover:

- The **corner** rows only work with **Tap Zones** on **Corners only** (the row says so while they don't). A corner is the same square as there, a sixth of the screen's short side.
- The **centre** is the middle third of the screen both ways. Left at Default it opens the reader menu as before (when Show Reader Menu is Tap).
- A tap anywhere else follows the page gestures, as before.
- A **swipe** counts when it starts away from the edges: not in the top or bottom 14% of the screen moving away from that edge, and for a swipe right not in the left quarter. Those belong to the fixed gestures below. Up and down swipes did nothing before, so they are free to use.
- A link, a task box, a long press (text selection) and the search bar come first, as before.

What can't be changed, so no choice here can lock you out of the reader: the hardware buttons, the swipe down from the top edge (light panel), the swipe from the left edge, the swipe up from the bottom edge, the header's back and home targets and the long press. Setting every row to None is allowed: the buttons still turn pages and open the menu. **Reset gestures**, the last row, puts every row and the Quick Menu back. With **Touch Reader Controls** off (Settings → Controls) the whole list is ignored.

The **Quick Menu** is a short list drawn over the page, opened by the gesture you give the **Quick Menu** action. The rows **Quick Menu 1** to **6** choose its entries; an empty one is skipped. With all six empty it shows Night Mode, Frontlight, Light panel, Toggle Bookmark, Refresh screen and Go Home. On a board without a frontlight the two light entries are left out. A tap outside it, or Back, closes it.

Limits: EPUB books and notes only for now (the TXT, XTC and comic readers keep the older settings). A [Reading preset](#gestures-in-a-preset) can carry the gestures and the Quick Menu. Brightness and warmth steps are not actions; the Light panel action opens the sliders.

## Even Word Gaps (0.24.0, levels in 0.27.0)

**Settings → Reader → Even Word Gaps (justified)** keeps justified text from stretching word gaps
much. **Slight**: a line is justified when its gaps grow by up to half a space. **Medium**: up to
one space, so more lines are filled to the right edge. A line that would need more stays ragged,
with normal gaps. **Off** (the default) justifies every line, as before. A change lays the open
chapter out again.

## In the book: the Text panel (0.27.0)

Inside a book or note, the Text panel (tap the middle, then Text) has every layout setting now:
font, size, line spacing, alignment, hyphenation, focus reading, **Even Word Gaps, word spacing,
character spacing, screen margin and paragraph indentation**. Each change applies at once to the
page you're on. The panel scrolls.

## Favourites (0.31.0)

The Library has a fourth tab, **Favourites**, next to Author. It lists the books you marked, the
newest first (up to 50).

- **Add or remove a book** from inside it: tap the middle of the screen, **More**, then **Add to
  Favourites** (or **Remove from Favourites**). Notes don't have this entry.
- Or in the Library's **Recent** tab: long-press a book, and the last entry adds or removes it.
- In the Favourites tab, tap a book to open it. Long-press (or swipe left) for **Remove from
  Favourites**: only the list entry goes, the book stays on the card.
- Books renamed or moved with the file browser, the reading menu or the web page keep their place.
  A book deleted from the Library or the web page leaves the list. If a favourite's file is gone
  some other way (or its folder was renamed), opening it says so and offers to remove it.
- Search from the Favourites tab searches the whole library, on the Title tab.

The four tabs are as wide as their names (in Greek too) instead of four equal quarters.

The list is kept in `/.crosspoint/favourites.json`. If that file can't be read, it's kept as
`favourites.json.bad` instead of being overwritten.

## Going back from a note (0.33.1)

In a vault note, a swipe from the left edge to the right goes back, the same as the arrow at the
top: to the note you came from if you opened it through a link, otherwise to its folder. Before
0.33.1 this swipe turned to the previous page in notes opened from a folder, so a one-page note
seemed stuck (kos25k #15). In a note, the previous page is the left tap zone now. In books the
swipe still turns to the previous page.

## Book info (0.35.0)

Long-press a book to see what it is without opening it: title, author, file name, size, how far
you've read and whether it's a favourite (fields the book doesn't have are left out). Since 0.64.0 the
file name is left out when it only repeats the title and author ("Title - Author.epub"), so the same words are not
shown twice; it is still shown when it says something the title does not.

- **Browse Files**: long-press a file or folder, the last entry is **Info**: for a book its title, size and read percent, for any other file or folder its name, size and the date and time it was last changed (0.59.0).
- **Library**: long-press a book in Recent, Title or Author (last entry), or in Favourites.
- **Home**: long-press the Continue card, or on the CrossPoint home styles with a row of covers,
  long-press a cover or hold Confirm on it; on the Cover grid, hold Confirm (0.35.2).

## Books only in the Library (0.35.0)

The Library never lists what is in `/Vaults`: Obsidian vaults are not books, so their notes (and any
other file in a vault) are opened from **Vaults**, **Search** or **Browse Files**, and they don't show
on the Continue Reading card, in Recent, in Favourites or in Random page!. Only the folders in `/Vaults`
are vaults; a folder with `.obsidian` anywhere else is an ordinary folder. (0.77.0; checked
with tests on a computer, not on a device.)

Since 0.79.1 there's one exception on the **VaultInk** home layout: when the last thing you opened
was a vault note (after any book), the Continue Reading card shows that note, with its name, no cover
and no percent, and opens it on the page you left. It is still not added to Recent or Favourites.
(Tested on a computer only.)

### Notes in a vault (0.79.1)

- **Home** (the menu entry or the Home gesture) inside a note in `/Vaults` opens the vault's home note
  instead of the device's home screen: the note set in the Homepage plugin
  (`.obsidian/plugins/homepage/data.json`, its path from the top of the vault; a path that leads out
  of the vault is ignored), else `Home.md` or `index.md` at the top of the vault. When there's none,
  or you're already on it, it opens the vault's folder. Back from the home note returns to your note;
  Back from the folder doesn't. Books and notes outside `/Vaults` still go to the home screen.
- **Bases and Dataview blocks** (code blocks of type `base`, `dataview`, `dataviewjs`, `tasks` or
  `query`) can't run on the reader, so each shows as one line: "Obsidian Bases view (open it in
  Obsidian)" or "Dataview query (open it in Obsidian)". Other code blocks, Mermaid too, still show as code.
  Known limits: such a block inside a quote or callout still shows as code; a block that is never
  closed hides the rest of the note (Obsidian does the same); the line keeps the language the note was
  first shown in until the note is rebuilt.
- **Emoji in names**: file and folder names show without their emoji (U+1F000-1FAFF, and symbols such
  as ⚔ only when written as emoji) and without letters the menu font can't draw (a Korean ㅡ, for
  example); plain symbols like ★ and ✓ stay. The real name is kept, so
  everything still opens. Known limit: a drop cap doesn't skip the invisible emoji marks.

(Tested on a computer only.)

Under the Library's tabs there's a switch, **All** | **Books only**. Books only leaves the notes
and text files that are not in a vault (and canvases) out of Recent, Title and Author, so the list is just your books. Search still
works with it on, and finds only books. The choice is remembered. Favourites only ever hold books,
so the switch isn't shown there. With buttons (0.80.0), press Down once from the tabs and Confirm switches it.

## Folders tab (0.56.0)

The Library has a fifth tab, **Folders** (after Favourites): one row per folder on the card that
holds books, with its book count. Tap a folder to see its books, Back to return. The tab always
shows the Title order; Search from it jumps to the Title tab. In Greek the tab names are
shortened (Πρόσφ., Συγγρ., Αγαπ.) so all five fit.

## MOBI, AZW and AZW3 books (0.67.0, 0.67.1)

`.mobi` and `.prc` books open like a text book (kos25k #26): the text is read from the file a record at a
time, so a big book doesn't fill the memory. Title, author and language come from the book. Bold, italic,
headings, lists, tables and the pictures inside the book show; links don't, and there are no chapters yet,
the whole book is one chapter (like a .txt). A picture next to the file with the same name, or called `cover`, works as its cover, as for .txt.
A MOBI with DRM is refused with a message. MOBI files with Huffman compression (the kind many Kindle-store downloads use) open too since 0.67.1.
`.azw` and `.azw3` (since 0.67.1) open the same way, only when they have no DRM. For the newer AZW3/KF8 files the text reads in order, but pictures, links and chapters don't work yet, and a heading can sit apart from its paragraph. Tick or untick **MOBI / AZW** in Book formats. Tried
with a Project Gutenberg MOBI in the simulator, and kos25k opened a MOBI, an AZW3 and an AZW on his X4 Pro.

## Format filter (0.58.0)

In the file browser a folder name too long for the space left of the header's buttons ends with
"..." (unreleased; before, it ran on under the refresh and gear buttons).

A **gear** button in the Library header (left of search and refresh, on touch screens) opens a short
list of formats: EPUB, PDF, TXT, Markdown, XTC / XTCH, CBZ and (0.67.0) MOBI / PRC (kos25k #18). Untick the ones you
don't want in the Recent, Title and Author lists; at least one stays on. The Folders tab still
shows everything. The same list is under **Settings → Library → Book formats**, and
**Format filter button** there hides the gear. PDFs are listed in the Library from 0.58.0 (the
first start after the update rebuilds the list once); opening one converts it to text as before.

## Long-press in the Library, Authors as folders (0.36.0)

A long press on any book in the Library (every tab, and in search results) opens the same menu:
Open, Delete, Refresh library, Add to/Remove from Favourites, Info. On the Title tab the last
entry is **Group by letter**, on the Author tab **Group by author**: the list folds into one row
per letter or author; tap one to jump to its books, Back unfolds it.

**Settings → Library → Authors as folders** (off by default, kos25k #18) makes the Author tab
open folded every time: an author with two or more books is a folder showing how many, and an
author with one book shows as that book. Tap a folder to see only that author's books (the
author's name is in the header); Back returns to the authors. The same person written two ways
("Jane Austen", "jane austen", "Austen, Jane") is one author, because the library merges the
spellings when it's built. A search shows the plain list; Books only works with folders too.

## Search settings (0.33.0)

**Settings → Search settings** (the first row) finds a setting by name. Type part of it and press
OK; capitals and Greek accents don't matter. Each result says which section it's in. Tap one and
that section opens with the setting selected. Settings that live in **Text Settings** (line spacing,
word spacing, fonts and so on) open the Reader section on its Text Settings row, one tap away.

The last row, **Search notes for "…"**, searches your vault notes for the same words, the same as
**Home → Search**. Back from there comes back to the settings results. Tap the top row to search
again. It doesn't search other files on the card: there's no index of them, and reading the whole
card on every search would be far too slow.

## Home screen rows (0.32.0)

Since 0.68.0 (kos25k #14) every launcher tile on the VaultInk home is the same height with the same gap, the Books icon is a little bigger than the rest, and the Books tile counts books only: not notes, text files or canvases, and only the formats ticked in Book formats.

**Settings → Display → Home Screen Rows** sets the order of the rows on the VaultInk home (Books,
Vaults, Search, Files, Gallery, Transfer, Plugins, Settings). Tap a row to pick it up, then tap
where it should go; tap it again to put it back. **Reset to default order** at the end undoes it
all. The order is saved when you leave the screen. The Continue card always stays on top, and the
Plugins row keeps its place even while it's hidden. This is for the VaultInk home style only; the
CrossPoint styles keep their own menus.

Since 0.44.0 the home also has a **Favourites** row (after Vaults), which opens the Library on its
Favourites tab. **Settings → Display → Home Screen Items** has a switch for each row: untick the
ones you don't want on the home (kos25k #14). Books and Settings always stay.

With every row switched on (10 with Random page) the tiles get shorter and closer together so that
all of them fit under the Continue card. If that is still not enough, Books and Vaults drop to the
same text size and icon as the other tiles, and after that the small status line under each name is
left out. A tile is never shorter than 44 px. On a screen turned sideways 10 rows can still be more
than fits: hide a few there.

## Battery page (0.44.0)

**Settings → System → Battery** shows what the battery chip reports: the charge, the voltage,
whether it's charging, whether the charger is plugged in, and the battery temperature when the chip
gives a believable value (kos25k #20). Since 0.58.0 it also shows the **drain per hour asleep**
and **awake**, worked out from the battery level written at each sleep and each wake (a few days
of use before it shows a number). Whole percent steps only, so short stretches are not shown. The
"awake" figure includes reading, the light, Wi-Fi and PDF conversion. How much each app uses is not
measured: the firmware has no way to know, and the page says so. The X4 Pro's gauge (Cellwise CW2017) keeps no charge-cycle
count or battery health, and the firmware can't stop charging at a set level, so those aren't
there.

Since 0.80.3, on the X3 (BQ27220 gauge) the page also shows the **current in mA**, the instant reading updated every second (0 under 5 mA with the gauge's default settings)
from the gauge, while the page is open (kos25k #40, #45). Nothing can be read while the reader
sleeps, and the gauge counts in 1 mA steps, so there is no µA figure.

## Lock screen (0.49.0)

**Settings → System → Lock Screen** (kos25k #22):

- **4-digit PIN**: you type a new PIN twice. From then on the reader asks for it on a keypad when
  it wakes after sleeping 30 minutes or more (the default; see Lock After Sleeping below), and after a restart or a flat battery. Shorter naps
  don't ask. A wrong PIN just clears the dots.
- **Hold a corner**: the same times, the reader shows "Locked" and opens after a long press on any
  of the four corners. It keeps a stray tap in a bag from opening a book, but it's no protection.
- **Change the PIN** shows up once a PIN is set; **Off** turns the lock off and deletes the PIN.
- (0.52.0) **Lock After Sleeping**: always, or after 5, 10, 15, 30 minutes (the default), 1, 2 or
  3 hours asleep. **Unlock Corner**: any corner, or only one. **Corner Hold**:
  how long to hold it, from 0 (a single touch) to 10 seconds.
- The lock options moved onto their own page, **Settings → System → Lock Screen**:
  **Lockscreen Type** (off, PIN, corner, change the PIN) comes first, then the three above. The same
  page holds **Owner's Name** and **Owner's Phone**: they show at the top of the lock screen, so
  whoever finds the reader knows whom to call. **Settings → Display → Owner on Sleep Screen** puts the
  same two lines on the sleep screen, bottom left next to the battery percent.

- The owner's name and phone sit under the PIN dots (under the word "Locked" in corner mode), no longer at the very top. From 0.57.0 the corner lock screen shows only "Locked" and the owner lines: no hint text and no corner marks (kos25k #22). While the lock screen is up, the swipe down from the top edge no longer opens the frontlight panel, so nobody gets past the lock through it (kos25k #22).

Forgot the PIN? Take the SD card out and delete `/.vaultink/lock-pin.txt` on a computer: the PIN
lock is then off. That's also why the PIN stops someone picking the reader up and reading, not
someone who takes the card out; the notes on the card aren't encrypted.

If the reader goes to sleep while the lock screen is up, it asks again on the next wake, however
short the sleep.

The lock needs a touch screen. On the X3 and X4 the page has only **Owner's Name** and **Owner's Phone**.

## Library in quick settings (0.27.0)

When quick settings is opened anywhere except over a book, the second row has a **Library** tile
next to the paper tile. Over a book that place keeps the **Home** tile, and the book card at the
top opens the library instead.

## Word gaps and hyphenation

Justified text spreads the room left on a line over its word gaps. Without hyphenation, a long
word that doesn't fit leaves a lot of room, so some lines get big gaps. From 0.20.0 hyphenation
is **on by default**. Greek, English and the other languages in [hyphenation](hyphenation-trie-format.md)
are split at real syllables.

A setting you saved before stays as it was. Turn hyphenation on inside the reader (Text panel →
Hyphenation) or under Settings → Reader → Text Settings. Left alignment has no stretched gaps at
all, if you prefer a ragged right edge.

## Sorting, icons and stars in Browse Files (0.69.0)

Three changes to the file browser and the lists (kos25k #6, #14, #15):

- **File types** (0.71.0): the gear opens a short menu, **Sort files** and **File types**. File types has a switch for EPUB, PDF, TXT, Markdown, XTC / XTCH, CBZ and MOBI / AZW (which also covers FB2, HTML and RTF, 0.74.0, and DOC and CHM, 0.75.0), and since 0.72.0 for Pictures, Drawings (canvas and Excalidraw) and ZIP files, with **All** on top to tick them all; the ones you switch off don't show in Browse Files or in its search. Folders always show. A **refresh** button left of the gear reads the folder again. The Library's own format list has an All row too.
- **Sort gear**: a gear left of the magnifier opens **Sort files**: name A to Z or Z to A, newest or oldest first, largest or smallest first. Date means when the file was added to the card or last changed (the later of its created and modified time), the same time Info shows. Folders always come first. It applies in every folder, and it is kept until you change it. Folders have no size, so for size they stay in name order.
- **File type inside the icon**: books show a page icon with their type written in it (EPUB, PDF, MOBI, AZW, TXT, MD, XTC, CBZ, FB2, HTM, RTF since 0.74.0, and DOC, CHM, 0.75.0), and a folder shows a folder icon with the type that most of its files have (counted the first time you see it, up to 300 files). The icons are bigger than before, in Browse Files and in the Library lists.
- **Favourites star**: a book that is in your favourites has a ★ before its file type in Browse Files, at the right of the Continue Reading card on the home screen, and at the right of the book card in the quick settings (swipe down in a book).

## Wi-Fi and Bluetooth marks (0.69.0)

The home button at the top (0.71.0) is a house, a slash and a crescent moon side by side: tap it for the home screen, long-press it to put the device to sleep. It shows on the home screen too, where a tap does nothing. The Bluetooth mark stays for as long as the Bluetooth Page Turner is on, with a ! until a remote is connected.

A small Wi-Fi mark appears in the top strip, left of the battery, as soon as Wi-Fi is switched on, with a **!** next to it until it is connected to a network (a hotspot you started counts as connected). The same for the Bluetooth page turner. Both are gone when the radio is off (kos25k #17).

## File browser: Move, Copy, New folder, Rename

In **Browse Files**, long-press a file or a folder for:

| Action | What it does |
|---|---|
| Open | Opens the book, note or picture, or goes into the folder. |
| Delete | Asks first, then deletes (a folder with everything in it). |
| Rename | Types a new name. Files keep their extension. Folders can be renamed too. |
| Move | Opens a folder picker. Go to the target folder and tap **« Put it in this folder**. |
| Copy | The same picker. Files and whole folders can be copied. |
| New folder | Makes a folder inside the folder you're looking at. |

Books keep where you were when you rename or move them, and so do the books inside a folder you
rename or move (0.35.1): reading position, bookmarks, highlights, the Recent and Favourites
entries. The same goes for renames and moves from the web page, WebDAV and the companion app,
which used to start the book over from page 1.

In an empty folder, tap anywhere (or press Confirm) for **New folder** (0.45.0).

A **.zip** has one more action, **Extract here** (0.24.0), and tapping it offers the same menu.
The zip is unpacked into a new folder with the zip's name next to it. Nothing outside that folder
is written: entries with `..` or an absolute path, names the card can't hold, and macOS
`__MACOSX` leftovers are skipped. If that folder already exists you get a message; if the card
fills up, the half-made folder is removed. A **folder** has one more action, **Open as gallery**.

The details:

- Nothing is ever overwritten. If the target folder already has that name, you get a message
  and nothing changes.
- A folder can't be moved or copied into itself.
- A copy is written as `name.part` and renamed when it's complete. If the card fills up or a read
  fails, the part file is removed, and for a folder the half-made copy is removed too.
- Moving or renaming a **book** takes its reading position, bookmarks, clippings, hidden chapters and
  recent-books entry with it.
- Moving or renaming a **folder** is one rename on the card. Books inside it start again from the
  beginning (their caches are rebuilt), and a vault's search index is built again the next time
  you search it or open backlinks. Carrying their state along is on the roadmap.
- Copying doesn't copy reading positions. The copy is a new book.
- A new folder's name can't contain `/` or `\`, or be `.` or `..`. If the SD card refuses
  the name, you get "Could not create the folder".

## Gallery (0.24.0)

**Home → Gallery** (in every home style with a menu list; from 0.30.0 also the CrossPoint styles)
shows every picture on the card (PNG, JPEG, and BMP/GIF by name), nine to a
page, from all folders except hidden ones. In Browse Files, long-press a folder → **Open as
gallery** for just that folder and its subfolders. Swipe left or right (or the page buttons) to
turn pages. Tap a picture for:

- **View**: the picture full screen; swipe for the next one in its folder, Back returns to the grid.
- **Delete** (asks first), **Move** and **Copy** (a folder picker, nothing overwritten).

The first time a page is shown its thumbnails are decoded, which takes a moment per picture; they
are kept in `/.crosspoint/thumbs`, so the page comes back fast. Up to 2000 pictures are listed.
Since 0.75.0 the page appears at once with the thumbnails it already has and a named frame for the
others, which then fill in (the screen follows about every two seconds). Interlaced PNGs and PNGs
with 16 bits per channel, which used to stay an empty frame, are shown too; they take longer the
first time. This is tried on a computer only, not yet on a device.

At the top right (kos25k #8):

- The **refresh** arrows (0.48.0) look through the folders again, for pictures added or removed
  while the Gallery is open.
- The **gear** (0.45.0) picks what to show: **All pictures**, **PNG only**, **Pictures in vaults
  (notes)**, or (0.48.0) **Chosen folders**. **Add a folder** picks a folder to add to that list
  and switches to it; **Clear chosen folders** empties the list. The list is kept in
  `/.vaultink/gallery-folders.txt`, one folder per line. A gallery opened on one folder (Open as
  gallery) always shows that folder.

Phone photos: since 0.48.0 JPEGs up to 50 megapixels are shown (before, anything over 8 MP, so most
phone photos, showed only its name). The first draw of a big photo takes longer; after that its
thumbnail comes from the cache. PNG stopped at 8 MP until 0.53.0, now 24 MP (and 3072 pixels wide with
transparency, 4096 without).

## What's New after an update (0.24.0)

After an update, the first start opens a note with what changed since the version you had before
(the release notes, from `CHANGELOG.md` in this repository). Back leaves it. **Settings → System →
What's New** opens the last twelve releases any time, and **Show What's New After Updates** turns
the note after updates off. Updating from 0.23.0 or older shows only the newest release's notes,
because older versions didn't remember which version they were.

## PDF as text

A `.pdf` in **Browse Files** (or a `[[Rules.pdf]]` link in a note) opens as text: the first time, VaultInk reads the
PDF's text and writes it to a text file on the card (`/.vaultink/pdf/<id>/<name>.txt`, with a progress bar), then
opens that file in the book reader. So it reflows, hyphenates, and keeps your place like any book. Opening it again
is instant until the PDF changes.

What it reads: the text of every page, in the order the PDF draws it, with Greek and other scripts when the PDF carries
its text properly (most do), and the filled-in values of form fields (a character sheet's name, clan and so on, after the
page's text). It checked out on 30 real PDFs (character sheets, notes saved from a phone, print exports): all opened, and
the word count matched the desktop tool `pdftotext` within a few percent on 28 of them.

A tinted (filled) box around text, such as a callout or a code block, shows as a line of twelve em dashes above and below
that text (0.72.5). Chart frames, table borders, page backgrounds and pages with many boxes get none.

**Style (0.73.0, kos25k #29).** The converted text keeps a PDF's headings (a short line in a clearly larger font than the body), bold and italic (from the font's name and flags). They show when **Style** is on, and the plain text shows when it is off: Settings → Reader → Text settings → Style, or the **Style** checkbox at the bottom of the book's Text panel (it applies at once). A PDF opened before 0.73.0 is converted again the first time you open it. It is the PDF's structure, not its layout: pictures, tables, columns' positions and page breaks are still not kept.

What it doesn't: pictures, tables as tables, more than four columns, page numbers as pages, and
scans without a text layer. Two, three or four columns (0.56.0) are read column by column when the page has clear gutters (a title across all of them is kept in place). A file whose fonts carry no text map (so the letters can't be told) says the text can't be read, instead of showing garbage (0.56.0). A scan says "This PDF has no text to read". A PDF locked with a password you need to open it says so (PDFs that are only locked against copying or printing, with no password to open, are read: RC4, AES-128 and, from 0.56.0, AES-256). A PDF you have read
shows in Recent and on the Continue card (opening it from there goes straight to the text). Since 0.58.0 PDFs are also listed in the Library (the PDF row in Book formats), and you can still find one in Browse Files or by its link.

Big books: a PDF whose pages are drawn as forms inside forms (many layout programs write them so) reset the reader while it was being opened, up to 0.76.0. Fixed after 0.76.0 (the reader ran out of stack), together with limits on the memory a long book's fonts take. Tried on the computer with a 25 MB and a 58 MB book, not yet on the reader.

Memory: on an X4 Pro the 25 MB book converted, but it left 140 bytes of the reader's internal memory free while it ran. After 0.76.0 the PDF reader keeps its tables in far fewer and larger pieces, uses the extra memory (PSRAM) of boards that have it for nearly everything while a PDF is read, and watches the internal memory: when little is left it drops what it can read again, and if that is not enough it stops and says **This PDF needs more memory than the reader has**, where it would have restarted. The text it writes is the same as before (compared on both books). Tried on the computer only, not yet on the reader.

## Highlights to a vault note

In a book that has clippings, the reading menu has **Highlights to a Vault Note**. It writes them to
`Highlights/<book title>.md` in your vault (the one you used last, when you have several): the title, the author, then each
clipping as a block quote under a heading for its chapter, in reading order. Export again after more highlighting and the same
note is rewritten. A note of that name that VaultInk didn't write is never touched: the export goes to `<title> (highlights).md`
instead. The note counts as changed on the reader, so LiveSync Sync now sends it and it shows up in Obsidian.

## Search in a book

In a book's reading menu, **Search in Book** (above Toggle Bookmark) asks for a word or a short
phrase with the keyboard, then reads the chapters' text and lists what it finds: a few words around
each hit and, under it, the chapter and where in it ("Chapter 12 · 40%"; the page, "Chapter 12 · p. 9",
once that chapter has been laid out before). Tap a result to go to that spot; tap the top row to
search again. EPUB books only: notes have the vault search.

<p>
  <img src="images/vaultink/search-gear-keyboard.png" width="190" alt="The keyboard screen of Search in Book, with the gear at the top right">
  <img src="images/vaultink/search-results-wide.png" width="190" alt="Search results: lines starting with two dots and running to the edge, the gear at the right of the header">
  <img src="images/vaultink/search-highlight.png" width="190" alt="A page with the searched word shaded and the bar at the bottom">
</p>

**What matches.** Capital letters and accents never matter ("ΚΑΛΗΜΕΡΑ" finds "καλημέρα"). The
**search type** is either *Partial match* (a part of a word matches: "read" finds "reading") or *Exact
match* (whole words only: "read" does not find "reading" or "unread"). A space in the phrase matches
any run of white space, also across a paragraph; a phrase split by a page break is still found.

**The gear.** On touch screens a gear sits at the right of the header, on the keyboard screen and on
the results screen. It opens **Partial match**, **Exact match** and **Search range** (the whole book,
or the start up to where you are). The type applies at once (a search on screen runs again); the
range applies to the next search you start. The same settings, plus the switch that shows Search in
Book in the More menu and the book index, are in **Settings → Reader → Search word**.

**Where it starts.** It starts at the chapter you are in, goes on to the end, then wraps to the
chapters before it, so the hits near you come first. With the range "start to reading point" it goes
through the book in order, up to where you are. Typing the same words again (same type and range)
shows the last finished result at once, without reading the book again.

**While it works.** The top row shows how far it is, hits appear as chapters finish, and **Back**
stops it at once and keeps what was found. At most 100 results are listed, and at most 3 close
together, so one page full of the word does not push the rest away. The result lines start with two
dots where the text was cut and run to the right edge of the row, with no dots at the end.

**On the page.** After you pick a result the searched words are shaded on the page, and a bar at the
bottom steps through the hits: the counter ("6 / 8 Stay here"), previous, next, and the white arrow at
the bottom right that goes back to exactly where you were before the search. Tap the counter to keep
the page you are on instead. Back also returns. While you look at hits the reading position, the
reading log and the sync are left alone, so closing the book reopens it where you left it.

**Index books (off by default).** *Settings → Reader → Search word → Index books* makes each search
remember what it read: a small filter of the three-letter pieces of each chapter's text is saved in
the book's cache (`search.idx`, 8 KB per chapter, removed by Clear cache). Later searches skip a
chapter whose filter shows it cannot contain the words, and fill in the chapters they read. The hits
are the same with the index and without it; words of fewer than three letters are never skipped. It
grows with use, so there is no waiting to build it. The speed on a long book on the device has not
been measured yet.

## Dice (0.61.0)

Home → Plugins → **Dice**. The top row picks the system (tap < or >, or Left/Right); the rows under it are that system's numbers and switches; **Roll** rolls (Confirm on the buttons). The dice show as tiles: Hunger dice black, criticals with a thick border, a dot on a die a rule added or rerolled, a crossed die was dropped by keep-highest. What you set is kept for next time, and the last results are listed at the bottom.

- **D&D / polyhedral**: number of dice (1 to 20), die (d4, d6, d8, d10, d12, d20, d100), modifier, keep the highest N, Advantage or Disadvantage (one d20), Exploding (a top face adds a die, at most 20 extra).
- **World of Darkness (classic)**: pool, difficulty (target number), Specialty (10s add a die), Willpower (one automatic success, never a botch), Mage rerolls. 1s cancel successes; no successes and a 1 is a botch.
- **Vampire V5**: pool, Hunger (the last dice), difficulty (successes needed). Pairs of 10s are worth 4; messy critical when the pair has a Hunger 10; bestial failure when a failed roll has a Hunger 1. **Willpower reroll** rerolls up to three normal dice that failed, once. **Rouse check** rolls one Hunger die and raises your Hunger on a failure (at Hunger 5 it says frenzy test).
- **Chronicles of Darkness** (pool, 10/9/8-again, rote, a pool of 0 is a chance die), **Fate**, **Powered by the Apocalypse**, **Blades in the Dark**, **Call of Cthulhu** (skill, bonus and penalty dice), **Shadowrun** (hits and glitches), **Savage Worlds** (trait and wild die, raises), **Year Zero** (with Push), **Cyberpunk Red** (exploding d10, DV).

SD plugins cannot run code on the reader, so the roller is built into the firmware like Sudoku.

## Excalidraw drawings (0.63.0)

<p><img src="images/vaultink/excalidraw.png" width="190" alt="An Excalidraw drawing in the viewer, with the zoom panel"></p>

A `.excalidraw` file (or the Obsidian Excalidraw plugin's `.excalidraw.md`) opens in a viewer like the canvas one: the whole drawing fitted to the screen, pan with swipes or the buttons, zoom with the **« + − Fit** panel at the bottom right (or Confirm), Back returns. Rectangles, ellipses, diamonds, lines, arrows (with arrowheads), free drawing and text are drawn, dashed and dotted lines as such, a rotated shape rotated; colours are not shown (a filled shape is drawn plain), pictures are skipped and counted. Text is shown in the nearest of the reader's sizes and left out when it would be too small to read. A drawing the plugin saved **compressed** (`compressed-json`, the plugin's default) is read too: the block is decoded (lz-string) before parsing, up to 512 KB of compressed text; a damaged block shows a message. Large drawings are cut at 1,500 shapes, 12,000 points and 24 KB of text. Read only. Not yet tried on a drawing exported from the real plugin: only on hand-written samples.

## Bluetooth keyboard typing (0.63.0)

*Settings → Connectivity → Bluetooth Page Turner* has **Bluetooth keyboard typing** (off by default, and only while the page turner switch is on). With it on, a paired Bluetooth keyboard types into the on-screen keyboard's line (a note line in the editor, a search): letters, digits and punctuation of a US keyboard, Backspace, Delete, the arrows, Home, End, Enter (finishes the line) and Escape (cancels). With the Greek layout selected on the on-screen keyboard the same keys type Greek (the key at the US `;` position is the tonos dead key: it accents the next vowel). Keys with Ctrl, Alt or Gui held type nothing. While a text screen is open the keyboard does not turn pages. On a text screen every paired device is tried in turn, and the radio stops after two minutes without a link; the next text screen tries again. **Not tried with a real keyboard yet:** pairing, the passkey, reconnecting and how it behaves next to a page-turner remote are untested.

## Library: sort by progress, tab order (0.60.0, 0.61.0)

<p>
  <img src="images/vaultink/library-sort.png" width="190" alt="The Library with the Recent, up-percent and down-percent bar">
</p>

- **Sort by how far you have read.** With the **Recent** tab open, a small bar under the tabs offers
  **Recent** (the usual order), **↑%** (the most read first) and **↓%** (the least read first). A book
  you never opened counts as 0%. Percent sorting leaves out the pinned recent books that sit on top of the
  normal Recent list. The first time you pick it takes a few seconds on a big library while it looks at each
  book's saved place; the numbers are remembered until you open a book. With buttons (0.80.0), press Down
  from the tabs past All | Books only to reach the bar; Confirm goes through the three.
- **The percent on every book.** Each book row shows its percent after the author ("Jane Austen  37%"),
  with no progress bar. In the Author tab, where the author is the heading, the percent is on its own
  under the title. Comics and XTC books show theirs too; a file with no saved place shows nothing.
- **Open on tab.** *Settings → Library → Open on tab* picks the tab the Library opens on (Recent, Title,
  Author, Favourites or Folders). The Favourites row on the Home still opens Favourites.
- **Tab order.** *Settings → Library → Tab order*: tap a tab, then tap the place it goes to. The last row puts
  the default order back. The tab bar, the left/right keys and "Open on tab" all follow the order.

## Search in Browse Files (0.64.0)

A magnifier at the top right of **Browse Files** (on button boards: "Search files" in the menu) asks for a name and then walks the card from the folder you are in, down through every sub folder, and lists everything whose **name contains what you typed**: files of **any extension** and folders, capitals and Greek accents ignored. There is no index of the card, so it works in small steps like Search in Book: results appear as it goes, the top row says how many folders it has looked in, **Back stops it** (keeping what was found) and Back again leaves. Hidden folders (names starting with a dot) and `System Volume Information` are skipped; it looks at most 12 folders deep and lists at most 200 hits.

Each result shows the name and, under it, its folder. **Tap** a result: Browse Files opens that folder with the file selected and scrolled to about the middle of the screen, so it is easy to spot (a file of a kind the browser does not normally list, such as a `.bin`, is shown too for this). **Long press** a result for **Info** (size, last changed), **Copy**, **Move** (both choose the folder with the usual picker and never overwrite a name that exists) and **Show in folder**. A moved file disappears from the list. The magnifier is on touch boards; on buttons a long press of Confirm opens the same menu.

## Random page! (0.60.0, 0.61.0, 0.64.0)

<p>
  <img src="images/vaultink/random-page.png" width="190" alt="A book opened on a random page, with the bar at the bottom to go back">
</p>

A Home item that opens a random page of a random book from your library: EPUB, text, PDF, comics (CBZ)
and XTC books. Only real book files are picked (0.64.0): not notes, not the changelog, not crash logs or other texts in `/debug` or in the reader's own dot-folders. The book does **not** show up on the Home's Continue Reading card or in the Library's Recent list because of a random page; it does once you open it yourself from the Library, like any book. It is **off by default**: *Settings → Display → Home screen items →
Random page!* (VaultInk home only). With all ten Home items on, the rows are a little tighter so Settings
still fits. The dice on its row is an icon: the reading fonts have no dice character.

Nothing is saved while you look. In an EPUB or text book the bar at the bottom is the one from Search
in Book: the white arrow goes back to where you were, the counter ("Stay here") keeps the page. In a
comic or XTC book your saved place is simply left alone, and Back leaves. Tap the Home item again for another page.

## Paper contrast (0.60.0)

<p>
  <img src="images/vaultink/paper-cycle.png" width="190" alt="Settings, Paper Button Cycle, with the Paper contrast row on top">
  <img src="images/vaultink/paper-contrast.png" width="190" alt="The contrast slider with a tile of every page background above it">
</p>

The first row of *Settings → Reader → Paper Button Cycle* is **Paper contrast**. It opens a slider from
0 to 100: how many of the dots of the paper backgrounds are drawn (100 is the pattern as designed, the
default; 0 draws none). Above the slider is a small tile of every background that changes while you move
it: drag the slider, tap - or +, or use the buttons (Left/Right one step, Up/Down ten). Confirm keeps the
value and Back leaves the old one. The setting applies to every page background in the reader.

## Sudoku (0.59.0)

**Home → Plugins → Sudoku** (the first row) is a built-in game, not an SD-card plugin: SD plugins can't
run code on the device. Pick a cell, then a digit. **Notes** switches to pencil marks, **Erase** clears the
cell, **Undo** takes back the last 64 changes, **Hint** fills the next easiest cell, **New** starts another
puzzle and the last button cycles **Easy / Medium / Hard**. A wrong digit gets a box around it, a finished
digit is blanked on the pad, and the timer stops when it is solved (tap for a new one). On the buttons:
Up/Left and Down/Right move the cursor, Confirm adds one to the digit in the cell, a long Confirm turns
notes on or off, Back leaves. The game is saved to `/.vaultink/sudoku.sav` when you leave, change
something or the device sleeps, and carries on where you left it.

## Certificate checks

Released in 0.74.0: tested on a computer only, not on a reader.

An `https://` address is always encrypted. Whether the reader also checks *who* it is talking to
depends on the server:

| Where | Checked? |
| --- | --- |
| GitHub: the update check, firmware downloads, the font list | On the X4 Pro: always, against root certificates built into the firmware, with no off switch (unreleased, after 0.78.0; up to 0.78.0 it was encrypted only). An X4 Pro did the update check, the font list and a firmware download with the check on in a developer build on 2026-11-14 and 15. With the check on the reader needs the date: with none it syncs the time first, and if that fails the screen says "Date not set: can't check the server" and nothing is downloaded (that case has not been tried on a reader). If an update over Wi-Fi ever fails for this reason, the [web installer](https://somnius.github.io/VaultInk/) and an update from the SD card still work. Builds for other boards: not checked (encrypted only), no device has run the test. (The font files themselves come over plain http after GitHub's redirect and are checked by their CRC.) |
| Wikipedia (the lookup in the [dictionary](dictionary.md#wikipedia-when-the-dictionary-has-no-entry)) | Always, the same way. |
| KOReader sync and clipping sync | Only with **Check certificate** on (Settings → Connectivity → CrossPoint Sync, or the web settings page). Off by default, so a setup that worked before still works. |
| Readwise ([highlight exports](exports.md)) | Always, against all the built-in root certificates. Not tried on a device yet. |
| A Memos server ([highlight exports](exports.md)) | Only with **Memos: Check Certificate** on (Settings → Connectivity → Highlight Exports). Off by default. |
| OPDS catalogs, plugin servers | Not checked (encrypted only), as before. |
| LiveSync | Checked by default, with its own switch and file: see [livesync.md](livesync.md#certificates). |

With **Check certificate** on for KOReader sync:

- A server with a certificate from a public authority (Let's Encrypt, Google Trust Services,
  DigiCert, Amazon, Sectigo, GlobalSign R3) works with nothing more to set up. The name in the
  certificate has to match the server address.
- For a self-signed server or your own authority, put its certificate (PEM) at
  `/.crosspoint/ca.pem` on the card. It replaces the built-in roots for the servers you set up.
  If the file is there but can't be read, the sync stops; it never falls back to the built-in
  roots. The file is read once after power-on, so restart the reader after changing it.
- A failed check shows as the usual network error of the sync.

Certificates have dates, so a checked connection needs the real date. A reader whose clock was
never set asks the network for the time first (up to 8 seconds); if that fails the request is not
sent. For the update check this means: no date, no update check, until the network gives the time.

Pinning one exact certificate is not possible yet; it needs a change in the SDK's TLS client.
