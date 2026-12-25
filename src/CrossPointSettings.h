#pragma once

#include <ArduinoJson.h>
#include <BlePageTurner.h>
#include <Epub/ReaderRenderSpec.h>
#include <Gamepad.h>
#include <Gestures.h>
#include <PersistableStore.h>

#include <cstdint>

#include "util/HomeButtonInput.h"

class CrossPointSettings : public PersistableStore<CrossPointSettings> {
 private:
  // Private constructor for singleton
  CrossPointSettings() = default;

  friend class PersistableStore<CrossPointSettings>;

 public:
  enum SLEEP_SCREEN_MODE {
    DARK = 0,
    LIGHT = 1,
    CUSTOM = 2,
    COVER = 3,
    COVER_CUSTOM = 4,
    BLANK = 5,
    QUICK_RESUME = 6,
    TRANSPARENT_CUSTOM = 7,
    COVER_TRANSPARENT = 8,
    READING_STATS = 9,  // kos25k #23
    SLEEP_SCREEN_MODE_COUNT
  };
  enum SLEEP_SCREEN_COVER_MODE { FIT = 0, CROP = 1, SLEEP_SCREEN_COVER_MODE_COUNT };
  enum SLEEP_SCREEN_COVER_FILTER {
    NO_FILTER = 0,
    BLACK_AND_WHITE = 1,
    INVERTED_BLACK_AND_WHITE = 2,
    SLEEP_SCREEN_COVER_FILTER_COUNT
  };
  enum STATUS_BAR_PROGRESS_BAR {
    BOOK_PROGRESS = 0,
    CHAPTER_PROGRESS = 1,
    HIDE_PROGRESS = 2,
    STATUS_BAR_PROGRESS_BAR_COUNT
  };
  enum STATUS_BAR_PROGRESS_BAR_THICKNESS {
    PROGRESS_BAR_THIN = 0,
    PROGRESS_BAR_NORMAL = 1,
    PROGRESS_BAR_THICK = 2,
    STATUS_BAR_PROGRESS_BAR_THICKNESS_COUNT
  };
  enum STATUS_BAR_TITLE { BOOK_TITLE = 0, CHAPTER_TITLE = 1, HIDE_TITLE = 2, STATUS_BAR_TITLE_COUNT };
  enum XTC_STATUS_BAR_MODE {
    XTC_STATUS_BAR_HIDE = 0,
    XTC_STATUS_BAR_BOTTOM = 1,
    XTC_STATUS_BAR_TOP = 2,
    XTC_STATUS_BAR_MODE_COUNT
  };

  enum STATUS_BAR_CLOCK_MODE {
    STATUS_BAR_CLOCK_HIDE = 0,
    STATUS_BAR_CLOCK_RIGHT = 1,
    STATUS_BAR_CLOCK_LEFT = 2,
    STATUS_BAR_CLOCK_MODE_COUNT
  };

  // Auto follows the timezone's baked DST rule; On/Off override it — the
  // escape hatch for a zone whose law changed before the firmware caught up.
  enum CLOCK_DST_MODE { CLOCK_DST_AUTO = 0, CLOCK_DST_ON = 1, CLOCK_DST_OFF = 2, CLOCK_DST_MODE_COUNT };

  enum ORIENTATION {
    PORTRAIT = 0,       // 480x800 logical coordinates (current default)
    LANDSCAPE_CW = 1,   // 800x480 logical coordinates, rotated 180° (swap top/bottom)
    INVERTED = 2,       // 480x800 logical coordinates, inverted
    LANDSCAPE_CCW = 3,  // 800x480 logical coordinates, native panel orientation
    ORIENTATION_COUNT
  };

  // Front button layout options (legacy)
  // Default: Back, Confirm, Left, Right
  // Swapped: Left, Right, Back, Confirm
  enum FRONT_BUTTON_LAYOUT {
    BACK_CONFIRM_LEFT_RIGHT = 0,
    LEFT_RIGHT_BACK_CONFIRM = 1,
    LEFT_BACK_CONFIRM_RIGHT = 2,
    BACK_CONFIRM_RIGHT_LEFT = 3,
    FRONT_BUTTON_LAYOUT_COUNT
  };

  // Front button hardware identifiers (for remapping)
  enum FRONT_BUTTON_HARDWARE {
    FRONT_HW_BACK = 0,
    FRONT_HW_CONFIRM = 1,
    FRONT_HW_LEFT = 2,
    FRONT_HW_RIGHT = 3,
    FRONT_BUTTON_HARDWARE_COUNT
  };

  // Side button layout options
  // Default: Up = Previous, Down = Next. NEXT_NEXT / PREV_PREV assign both
  // buttons to the same direction for one-handed reading.
  enum SIDE_BUTTON_LAYOUT {
    PREV_NEXT = 0,
    NEXT_PREV = 1,
    SIDE_BUTTONS_DISABLED = 2,
    NEXT_NEXT = 3,
    PREV_PREV = 4,
    SIDE_BUTTON_LAYOUT_COUNT
  };

  // Font family options (built-in fonts only; SD card fonts use sdFontFamilyName)
  enum FONT_FAMILY { NOTOSANS = 0, FONT_FAMILY_COUNT };
  static constexpr uint8_t LEGACY_NOTOSERIF = 0;
  // Persisted IDs stay stable even though the built-in menu now starts at zero.
  static constexpr uint8_t STORED_NOTOSANS = 1;
  static constexpr uint8_t LEGACY_OPENDYSLEXIC = 2;
  static constexpr uint8_t BUILTIN_FONT_COUNT = FONT_FAMILY_COUNT;
  // Reader font size is a point size, not an enum slot — see fontPointSize.
  // Legacy 1.4-and-earlier files stored a 0..3 SMALL/MEDIUM/LARGE/EXTRA_LARGE
  // slot; fromJson() folds that range up (see LEGACY_FONT_SIZE_MAX).
  static constexpr uint8_t LEGACY_FONT_SIZE_MAX = 3;
  static constexpr uint8_t DEFAULT_FONT_POINT_SIZE = 14;
  // Line spacing levels 0..10, stored as the level under "lineSpacingStep" (0.30.0). 0.20.0-0.29.0 had
  // levels 1..10 stored 0..9 as "lineSpacingLevel" (they load one up, the same spacing); before
  // 0.20.0 there were four, saved as "lineSpacing" 0..3, which load as levels 5, 6, 8 and 10.
  enum LINE_COMPRESSION : uint8_t { LINE_SPACING_DEFAULT = 6, LINE_COMPRESSION_COUNT = 11 };
  static constexpr uint8_t LEGACY_LINE_SPACING[4] = {5, 6, 8, 10};
  enum PARAGRAPH_ALIGNMENT {
    JUSTIFIED = 0,
    LEFT_ALIGN = 1,
    CENTER_ALIGN = 2,
    RIGHT_ALIGN = 3,
    BOOK_STYLE = 4,
    PARAGRAPH_ALIGNMENT_COUNT
  };

  // Auto-sleep timeout options (in minutes)
  enum SLEEP_TIMEOUT {
    SLEEP_1_MIN = 0,
    SLEEP_5_MIN = 1,
    SLEEP_10_MIN = 2,
    SLEEP_15_MIN = 3,
    SLEEP_30_MIN = 4,
    SLEEP_TIMEOUT_COUNT
  };

  // E-ink refresh frequency (pages between full refreshes).
  enum REFRESH_FREQUENCY {
    REFRESH_1 = 0,
    REFRESH_5 = 1,
    REFRESH_10 = 2,
    REFRESH_15 = 3,
    REFRESH_30 = 4,
    REFRESH_NEVER = 5,
    REFRESH_FREQUENCY_COUNT
  };

  // Short power button press actions. Touch boards get PWR_CONFIRM in place of
  // CREATE_CLIPPING; touch boards without a home key also get the reader
  // shortcuts (see SettingsList.h). Persisted by index: append only.
  enum SHORT_PWRBTN {
    IGNORE = 0,
    SLEEP = 1,
    PAGE_TURN = 2,
    FORCE_REFRESH = 3,
    FOOTNOTES = 4,
    PWR_CONFIRM = 5,
    CREATE_CLIPPING = 6,
    PWR_BOOKMARK = 7,
    PWR_SYNC = 8,
    PWR_READER_MENU = 9,
    SHORT_PWRBTN_COUNT
  };

  // Long-press Confirm action while reading an EPUB. Persisted values are stable;
  // SettingsList maps them to the device-specific option list shown to the user.
  enum LONG_PRESS_MENU_FUNCTION {
    LP_MENU_KOSYNC = 0,
    LP_MENU_DISABLED = 1,
    LP_MENU_BOOKMARK = 2,
    LP_MENU_DICTIONARY = 3,
    LP_MENU_READER_MENU = 4,
    LP_MENU_CREATE_CLIPPING = 5,
    LP_MENU_FOOTNOTES = 6,
    LONG_PRESS_MENU_FUNCTION_COUNT
  };

  // Hide battery percentage
  enum HIDE_BATTERY_PERCENTAGE { HIDE_NEVER = 0, HIDE_READER = 1, HIDE_ALWAYS = 2, HIDE_BATTERY_PERCENTAGE_COUNT };

  // Page turn button long press behavior
  enum LONG_PRESS_BUTTON_BEHAVIOR {
    OFF = 0,
    CHAPTER_SKIP = 1,
    ORIENTATION_CHANGE = 2,
    TURN_PAGES = 3,  // pages keep turning while the button is held (kos25k #43)
    LONG_PRESS_BUTTON_BEHAVIOR_COUNT
  };

  // UI Theme
  enum UI_THEME { CLASSIC = 0, LYRA = 1, LYRA_3_COVERS = 2, ROUNDEDRAFF = 3, COVER_GRID = 4, VAULTINK = 5 };

  // Image rendering in EPUB reader
  enum IMAGE_RENDERING { IMAGES_DISPLAY = 0, IMAGES_PLACEHOLDER = 1, IMAGES_SUPPRESS = 2, IMAGE_RENDERING_COUNT };

  // How Select opens the reader menu: the classic full-screen list, or a toolbar
  // overlay (top/bottom bars with Contents / Text / More bottom-sheet panels)
  // painted over the page.
  enum READER_MENU_STYLE { READER_MENU_LIST = 0, READER_MENU_TOOLBAR = 1, READER_MENU_STYLE_COUNT };

  enum TILT_PAGE_TURN { TILT_OFF = 0, TILT_NORMAL = 1, TILT_NVERTED = 2, TILT_PAGE_TURN_COUNT };
  enum VIBRATION { VIBRATION_TOUCH = 0, VIBRATION_TOUCH_PAGE = 1, VIBRATION_OFF = 2 };
  uint8_t vibration = VIBRATION_OFF;
  enum HAPTIC_INTENSITY { HAPTIC_LOW = 0, HAPTIC_MEDIUM = 1, HAPTIC_HIGH = 2 };
  uint8_t hapticIntensity = HAPTIC_HIGH;

  enum TOUCH_READER_CONTROLS { TOUCH_READER_OFF = 0, TOUCH_READER_ON = 1, TOUCH_READER_CONTROLS_COUNT };

  // Per-direction reader page-turn gestures. INVERTED_TAP is tap-only; either
  // direction set to it swaps both directions' shared tap zones (see
  // ReaderUtils::detectTouchPageTurn).
  enum PAGE_TURN_GESTURE {
    TAP_AND_SWIPE = 0,
    TAP_ONLY = 1,
    SWIPE_ONLY = 2,
    INVERTED_TAP = 3,
    PAGE_TURN_GESTURE_DISABLED = 4,
    PAGE_TURN_GESTURE_COUNT
  };

  // How the reader menu opens on touch boards. Persisted under the legacy
  // "tapForReaderMenu" key: 0/1 keep their old Off/Tap meaning.
  enum SHOW_READER_MENU { READER_MENU_OFF = 0, READER_MENU_TAP = 1, READER_MENU_SWIPE_UP = 2, SHOW_READER_MENU_COUNT };

  enum QUICK_RESUME_SLEEP_SCREEN {
    QUICK_RESUME_NEVER = 0,
    QUICK_RESUME_AFTER_TIMEOUT = 1,
    QUICK_RESUME_SLEEP_SCREEN_COUNT
  };

  // Sleep screen settings
  uint8_t sleepScreen = DARK;
  // Night mode: inverted output polarity, applied to every activity per
  // render by ActivityManager. The sleep screen opts out itself.
  uint8_t screenInverted = 0;
  // Reader page background, a paper_texture::Style.
  uint8_t readingPaper = 0;
  // Opening a vault lands on the note read last there (1) or on the vault's top folder (0).
  uint8_t vaultOpenLastNote = 1;
  // Flashcards (Phase 10): new cards and reviews per session, and the longest interval in months.
  uint8_t cardsNewPerSession = 20;
  uint8_t cardsMaxReviews = 100;
  uint8_t cardsMaxIntervalMonths = 12;
  uint8_t highlightStyle = 0;  // TextBlock::HighlightStyle: gray, inverted, dark gray
  uint8_t sleepBattery = 1;    // battery percent on the sleep screen
  uint8_t sleepOwner = 0;      // owner's name and phone on the sleep screen (kos25k #21)
  char ownerName[32] = "";     // also shown on the lock screen (kos25k #22)
  char ownerPhone[24] = "";
  uint8_t debugLogs = 0;            // log lines to /debug on the SD card (util/DebugLog.h)
  uint8_t whatsNewAfterUpdate = 1;  // the changelog note on the first boot after an update
  // Sleep screen cover mode settings
  uint8_t sleepScreenCoverMode = FIT;
  // Sleep screen cover filter
  uint8_t sleepScreenCoverFilter = NO_FILTER;
  // Status bar settings
  uint8_t statusBarChapterPageCount = 1;
  uint8_t statusBarBookProgressPercentage = 1;
  uint8_t statusBarProgressBar = HIDE_PROGRESS;
  uint8_t statusBarProgressBarThickness = PROGRESS_BAR_NORMAL;
  uint8_t statusBarTitle = CHAPTER_TITLE;
  uint8_t statusBarBattery = 1;
  uint8_t statusBarCurrent = 0;  // battery current in mA, boards whose gauge measures it (kos25k #49)
  uint8_t xtcStatusBarMode = XTC_STATUS_BAR_HIDE;
  // Clock display in status bar (any board whose RTC probe succeeds)
  uint8_t statusBarClock = STATUS_BAR_CLOCK_HIDE;
  // Hides the whole reader status bar (the items above keep their choices); the text takes the room.
  uint8_t statusBarHidden = 0;
  // The book page number in brackets, "(37)", counted from the first chapter (kos25k #12), and whether it stays
  // when the status bar is hidden.
  uint8_t statusBarBookPage = 0;
  uint8_t statusBarPageWhenHidden = 0;
  // LEGACY, kept for migration only: quarter-hour UTC offset biased by 48
  // (48 = UTC+0). Superseded by clockTimezone; read once by
  // timezones::activeIndex() when clockTimezone is unset.
  uint8_t clockUtcOffsetQ = 48;
  // Clock display format: 0 = 24-hour, 1 = 12-hour
  uint8_t clockFormat = 0;
  // Index into the timezone table (src/util/Timezones.cpp, append-only).
  // 255 = never chosen; falls back to the legacy UTC offset, then UTC.
  uint8_t clockTimezone = 255;
  // CLOCK_DST_MODE: follow the zone's DST rule, or force it on/off.
  uint8_t clockDst = CLOCK_DST_AUTO;
  // Show the clock opposite the battery in every header band that draws one.
  uint8_t clockShowInHeader = 0;
  // House icon at the top centre of headers that goes home (kos25k #17); touch boards only.
  uint8_t headerHomeButton = 1;
  // Set once an NTP sync succeeds. Used to skip re-syncing on every WiFi connect.
  // Resetting to 0 (e.g. via the web UI) forces a re-sync on next WiFi connect.
  uint8_t clockHasBeenSynced = 0;
  // Text rendering settings
  uint8_t extraParagraphSpacing = 1;
  uint8_t paragraphIndentSpaces = 2;
  static constexpr uint8_t WORD_SPACING_MIN = 50;
  static constexpr uint8_t WORD_SPACING_MAX = 200;
  static constexpr uint8_t WORD_SPACING_STEP = 25;
  uint8_t wordSpacing = 100;                              // percent of the font's space advance
  static constexpr uint8_t CHARACTER_SPACING_OFFSET = 2;  // stored 0..4 maps to -2..+2 px
  uint8_t characterSpacing = CHARACTER_SPACING_OFFSET;
  int8_t getCharacterSpacing() const { return static_cast<int8_t>(characterSpacing - CHARACTER_SPACING_OFFSET); }
  uint8_t textAntiAliasing = 1;
  // Short power button click behaviour
  uint8_t shortPwrBtn = IGNORE;
  // X4 Pro: double-click power toggles the frontlight. Disabling frees the
  // power button for shortPwrBtn actions without the double-click wait.
  uint8_t doubleClickPwrLight = 1;
  uint8_t homeButtonTapAction = static_cast<uint8_t>(HomeButtonAction::Home);
  uint8_t homeButtonDoubleTapAction = static_cast<uint8_t>(HomeButtonAction::ToggleFrontlight);
  uint8_t homeButtonLongPressAction = static_cast<uint8_t>(HomeButtonAction::ReaderMenu);
  // EPUB reading orientation settings
  // 0 = portrait (default), 1 = landscape clockwise, 2 = inverted, 3 = landscape counter-clockwise
  uint8_t orientation = PORTRAIT;
  // Button layouts (front layout retained for migration only)
  uint8_t frontButtonLayout = BACK_CONFIRM_LEFT_RIGHT;
  uint8_t sideButtonLayout = PREV_NEXT;
  uint8_t frontButtonFollowOrientation = 0;
  // Front button remap (logical -> hardware)
  // Used by MappedInputManager to translate logical buttons into physical front buttons.
  uint8_t frontButtonBack = FRONT_HW_BACK;
  uint8_t frontButtonConfirm = FRONT_HW_CONFIRM;
  uint8_t frontButtonLeft = FRONT_HW_LEFT;
  uint8_t frontButtonRight = FRONT_HW_RIGHT;
  // Reader font settings
  uint8_t fontFamily = NOTOSANS;
  // Point size of the reader font. Only sizes the active family actually ships
  // are selectable; SdCardFontSystem::ensureLoaded() snaps this to the nearest
  // available size (and persists the snap) whenever the family changes.
  uint8_t fontPointSize = DEFAULT_FONT_POINT_SIZE;
  uint8_t lineSpacing = LINE_SPACING_DEFAULT;
  uint8_t paragraphAlignment = JUSTIFIED;
  // Settings > Reader > Experimental (kos25k #30): ligatures, kerning, widow/orphan control and headings kept with
  // the next paragraph are on by default, hanging punctuation is off.
  uint8_t textLigatures = 1;
  uint8_t textKerning = 1;
  uint8_t textWidowOrphan = 1;
  uint8_t textKeepHeadings = 1;
  uint8_t textHanging = 0;
  uint8_t evenWordGaps = 0;  // justified: 0 off, 1 gaps grow by at most half a space, 2 one space; else ragged
  // Settings > Reader > Typography Engine (kos25k #30), all off by default; see lib/Epub/Epub/TypographyEngine.h.
  uint8_t typoCondense = 100;     // a word gap may shrink to this percentage to fit one more word: 100 (off) .. 50
  uint8_t typoLetterSpacing = 0;  // letter spacing on loose lines: 0 off, 1 small, 2 medium, 3 large, 4 max
  uint8_t typoLockedSpace = 0;    // the gap after an opening quote or dash is not stretched
  uint8_t typoHyphenMode = 0;     // 0 patterns, 1 soft hyphens only, 2 off
  uint8_t typoMinLeft = 0;        // letters before a hyphen: 0 = the language's own, 1..5
  uint8_t typoMinRight = 0;       // letters after it
  uint8_t typoHyphenLang = 0;     // 0 = book language, 1..13 = typoengine::LANGUAGE_TAGS
  uint8_t typoPunctSpace = 0;     // the space after a punctuation mark: 0 normal, 1 minimal (half), 2 none
  uint8_t typoOptical = 0;        // optical spacing: word gaps corrected by the glyphs' side room
  // Auto-sleep timeout setting (default 10 minutes). Legacy sleepTimeout enum values are migration-only.
  uint8_t sleepTimeoutMinutes = 10;
  // E-ink refresh frequency (default 15 pages)
  uint8_t refreshFrequency = REFRESH_15;
  uint8_t hyphenationEnabled = 1;  // on: justified lines without it get wide word gaps
  // Whether words are hyphenated: the switch above, and Typography Engine's Hyphenation mode not Off. The checkboxes,
  // the Text settings sample and the dictionary pages ask this, never the switch alone.
  bool hyphenationOn() const { return typoengine::hyphenationOn(hyphenationEnabled, typoHyphenMode); }
  void toggleHyphenation() { typoengine::toggleHyphenation(hyphenationEnabled, typoHyphenMode); }
  void setHyphenation(const bool on) { typoengine::setHyphenation(hyphenationEnabled, typoHyphenMode, on); }

  // Reader screen margin settings
  static constexpr uint8_t SCREEN_MARGIN_MIN = 0;  // 0..40 in 1 px steps (kos25k: down to 0)
  static constexpr uint8_t SCREEN_MARGIN_MAX = 40;
  static constexpr uint8_t SCREEN_MARGIN_STEP = 1;
  uint8_t screenMargin = 5;
  // OPDS download destination folder ("" = SD root). Global; edited from the
  // OPDS server list. Persisted via a category-less SettingInfo::String in
  // SettingsList.h, so it stays out of the on-device Settings screen.
  char opdsDownloadFolder[64] = "";
  // On-disk filename format for OPDS downloads (0=Author-Title default, 1=Title-Author,
  // 2=Title). See OpdsFilenameFormat. Persisted via a category-less SettingInfo::Enum,
  // edited from the OPDS server list; hidden from the on-device Settings screen.
  uint8_t opdsFilenameFormat = 0;
  // Hide battery percentage
  uint8_t hideBatteryPercentage = HIDE_NEVER;
  // Long-press page turn button behavior
  uint8_t longPressButtonBehavior = OFF;
  // With TURN_PAGES: tenths of a second between two pages, 1-10
  uint8_t holdTurnInterval = 5;
  // Long-press Confirm function in EPUB reader (cycles through LONG_PRESS_MENU_FUNCTION values).
  // Defaults to Disabled so shortcut-based bookmark toggling remains opt-in.
  uint8_t longPressMenuFunction = LP_MENU_DISABLED;
  // UI Theme
  uint8_t uiTheme = VAULTINK;
  // Sunlight fading compensation
  uint8_t fadingFix = 0;
  // Power button return from footnotes (1 = enabled, 0 = disabled)
  uint8_t pwrBtnFootnoteBack = 1;
  // Use book's embedded CSS styles for EPUB rendering (1 = enabled, 0 = disabled)
  uint8_t embeddedStyle = 1;
  // Focus Reading - emphasizes the first part of words with bold
  uint8_t focusReadingEnabled = 0;
  // Scroll mode (kos25k #30, lib/ScrollView): the EPUB reader moves a view over the chapter's lines instead of
  // turning pages. Off by default. scrollStep is a scrollview::StepKind; scrollRefreshEvery is the number of
  // scrolls between two cleaning (HALF) refreshes.
  uint8_t scrollMode = 0;
  uint8_t scrollStep = 3;  // scrollview::kStepHalfScreen
  uint8_t scrollRefreshEvery = 8;
  uint8_t readerMenuStyle = READER_MENU_LIST;
  // SSH terminal (docs/ssh.md): the cell height of the terminal's font in pixels, 12, 14, 16 or 18
  // (sshfont::fontForHeight; anything else is read as 16). Changed in the SSH servers list.
  uint8_t sshTextSize = 16;
  // SD card font family name (empty = use built-in fontFamily)
  char sdFontFamilyName[32] = "";
  // Dictionary folder name under /dictionaries (empty = no dictionary).
  // Sized to DictionaryRegistry::MAX_NAME_BYTES (checked in SettingsList.h):
  // a UTF-8 folder name can take 2 or 3 bytes per character.
  char dictionaryName[128] = "";
  // Master switch for all SD-card plugin discovery/execution. New installs keep
  // this disabled; settings migration enables it when pre-existing plugin files
  // are found so a firmware update never silently disables an existing setup.
  uint8_t pluginsEnabled = 0;
  // User hid the Plugin Hub install row; cleared when plugins are turned back on.
  uint8_t pluginHubPromptHidden = 0;
  // Show hidden files/directories (starting with '.') in the file browser (0 = hidden, 1 = show)
  uint8_t showHiddenFiles = 0;
  // Show the title and author read from inside each book rather than its
  // filename. Users can disable this to make index rebuilds skip EPUB parsing.
  uint8_t libraryUseMetadata = 1;
  // Remove a book from the Recent Books list when its End-of-Book screen is reached (0 = off, 1 = on)
  uint8_t removeReadBooksFromRecents = 0;
  // Move epub to /Read/ folder on SD card when finished (0 = disabled, 1 = enabled)
  uint8_t moveFinishedToReadFolder = 0;
  uint8_t backShortToFileBrowser = 0;  // short Back in a book: 0 home, 1 file browser, 2 library (old key name)
  // Image rendering mode in EPUB reader
  uint8_t imageRendering = IMAGES_DISPLAY;
  // Tilt-based page turning (X3 only — requires QMI8658 IMU)
  uint8_t tiltPageTurn = TILT_OFF;
  // Tilt speed needed to turn (0 low, 1 medium = the old fixed value, 2 high, 3 maximum) and
  // which way turns pages (0 both, 1 next page only, 2 previous page only). kos25k #46.
  uint8_t tiltSensitivity = 1;
  uint8_t tiltDirection = 0;
  uint8_t tiltGesture = 0;  // tiltgesture::Motion: 0 tilt, 1 twist like a steering wheel, 2 both (kos25k #46)
  // Master reader-touch toggle on boards with a touch controller.
  uint8_t touchReaderControls = TOUCH_READER_ON;
  uint8_t tapZones = 0;  // 0 = the whole page turns pages; 1 = only the four corners do
  // Which gestures turn the page in each direction (PAGE_TURN_GESTURE).
  uint8_t pageTurnGesture = SWIPE_ONLY;
  uint8_t previousPageGesture = SWIPE_ONLY;
  // Reader menu open gesture (SHOW_READER_MENU: off / center tap / bottom-edge
  // up-swipe). Only surfaced on home-key boards, where Home is the capacitive
  // key and the bottom edge is free; elsewhere it stays at the Tap default.
  uint8_t showReaderMenu = READER_MENU_TAP;
  // Reader gestures (Settings > Reader > Gestures, lib/Gestures): the action of each touch slot, 0 = Default (what
  // the four settings above say). Saved per slot under gestures::slotKey, only when not Default. The Quick Menu's six
  // places, 0 = empty (all empty: the default six).
  uint8_t gestureAction[gestures::kSlotCount] = {};
  uint8_t quickMenu[gestures::kQuickMenuSize] = {};
  // Show the welcome guide once after an update that changes it (Settings -> System).
  uint8_t welcomeGuideAfterUpdates = 1;
  // Frontlight quick-panel state. Category-less SettingsList entries persist
  // these without adding them to the regular Settings screen.
  uint8_t frontlightBrightness = 60;
  uint8_t frontlightWarmth = 50;  // 0 = cool .. 100 = warm
  uint8_t frontlightOn = 0;
  // Restore the saved on/off state after a normal boot or wake. Brightness and
  // warmth are always remembered even when this is disabled.
  uint8_t frontlightRestoreOnWake = 1;
  // Auto warmth by the clock (KOReader parity): warmer light, and optionally night mode, from the start hour to the
  // end hour. `autoWarmthApplied` remembers which side was applied last (0 day, 1 night), so a manual change in the
  // light panel stays until the next switch.
  uint8_t autoWarmth = 0;
  uint8_t autoWarmthStart = 20;
  uint8_t autoWarmthEnd = 7;
  uint8_t autoWarmthNight = 80;
  uint8_t autoNightMode = 0;
  uint8_t autoWarmthApplied = 0;  // bit 0 night side applied, bit 1 the schedule turned night mode on
  // The night window: the two hours above, or sunset to sunrise at the place below (lib/AutoSchedule/SunTimes.h).
  // Latitude and longitude are text in degrees with one decimal ("37.9", "-122.4"; north and east positive); while
  // either is empty or not a number the hours decide.
  enum AUTO_WARMTH_WINDOW : uint8_t { AUTO_WARMTH_HOURS = 0, AUTO_WARMTH_SUN = 1, AUTO_WARMTH_WINDOW_COUNT };
  uint8_t autoWarmthWindow = AUTO_WARMTH_HOURS;
  char sunLatitude[8] = "";
  char sunLongitude[8] = "";
  // What the slide switch controls (boards with one): frontlight on/off or
  // night mode. The switch's position is applied at boot and on each change.
  enum SLIDE_SWITCH_ACTION : uint8_t {
    SLIDE_SWITCH_FRONTLIGHT = 0,
    SLIDE_SWITCH_NIGHT_MODE = 1,
    SLIDE_SWITCH_TOUCH_CONTROLS = 2,
  };
  uint8_t slideSwitchAction = SLIDE_SWITCH_FRONTLIGHT;
  // Language setting (Language enum index, default 0 = EN)
  uint8_t language = 0;
  // Keyboard layouts the user can reach, using keyboard_layouts::ALL table bits.
  // 0 means "not configured", resolved to the UI language's layout plus English.
  // Any other value is an explicit choice and is used as-is: the language of the
  // books someone reads is not necessarily the language of their UI.
  // See keyboard_layouts:: for the bit assignment and the defaulting rules.
  uint16_t keyboardLayouts = 0;
  // Backgrounds the quick-settings paper tile cycles through, bit = paper_texture::Style; 0 = all.
  uint16_t paperCycle = 0;
  uint8_t paperContrast = 100;  // 0..100, the share of the paper texture's dots that are drawn (kos25k #1)
  // VaultInk home row order (util/HomeRowOrder.h); 0 = default.
  uint64_t homeRowOrder = 0;
  // Home rows hidden from the VaultInk home, bit = VaultInkHomeUi::Row id (kos25k #14); 0 = all shown.
  uint16_t homeRowsHidden = 0;
  // The reader toolbar's More and Text panels (0.73.0, kos25k #15, util/MenuLayout.h): the order as a string of
  // ids and the hidden entries as a bit mask. Empty and 0 = the default order, nothing hidden.
  char moreMenuOrder[40] = "";
  uint32_t moreMenuHidden = 0;
  char textMenuOrder[24] = "";
  uint32_t textMenuHidden = 0;
  // Gallery filter (kos25k #8): 0 all pictures, 1 PNG only, 2 pictures inside a vault (the notes' images).
  uint8_t galleryFilter = 0;
  // Lock screen (kos25k #22): 0 off, 1 a 4-digit PIN, 2 a long press on any corner.
  uint8_t lockMode = 0;
  // Corner mode: 0 any corner, 1 top left, 2 top right, 3 bottom left, 4 bottom right; how long to
  // hold it (0 = one touch, up to 10 s); and the sleep before the lock asks (LOCK_AFTER_MINUTES).
  uint8_t lockCorner = 0;
  uint8_t lockHoldSeconds = 1;
  uint8_t lockAfter = 4;
  static constexpr uint16_t LOCK_AFTER_MINUTES[] = {0, 5, 10, 15, 30, 60, 120, 180};
  // Library: hide vault notes (.md, .canvas) from Recent/Title/Author (kos25k #15). 0 = show all.
  uint8_t libraryBooksOnly = 0;
  // Library Author tab as folders (kos25k #18): 2+ books by one author fold into a folder.
  uint8_t libraryAuthorFolders = 0;
  // Library format filter (kos25k #18): which book types the Library lists (bits of library::FMT_*, 127 = all),
  // and whether the gear button shows in the Library header.
  uint8_t libraryFormatMask = 127;
  // Browse Files order (0.69.0, kos25k #6): FileSort in FileSort.h. Kept until changed, in every folder.
  uint8_t fileSort = 0;
  // Browse Files shows only the ticked book formats (0.71.0, kos25k #6); 127 = all. Folders and other types always
  // show.
  uint16_t browserFormatMask = 1023;  // BROWSE_ALL in LibraryFormats.h
  uint8_t libraryFormatButton = 1;
  uint32_t libraryTabOrder = 0;  // the order of the Library tabs, util/LibraryTabOrder.h; 0 = default
  uint8_t libraryStartTab = 0;   // the tab the Library opens on: 0 Recent, 1 Title, 2 Author, 3 Favourites, 4 Folders
  // Search in book (kos25k #24): show it in the reader's More menu; 0 = search the whole book, 1 = from the
  // start to the reading point.
  uint8_t searchInMoreMenu = 1;
  uint8_t searchScope = 0;
  uint8_t searchIndex = 0;  // 1 = searches build a per-book index so later ones skip chapters (kos25k #24)
  uint8_t searchType = 0;   // 0 = part of a word matches, 1 = whole words only
  // Bluetooth page turner, saved under the keys lib/BlePageTurner reads and writes (BlePageTurnerJson.h).
  bleturner::Config ble;
  // Gamepad scaffold (lib/Gamepad): the buttons of one Bluetooth gamepad mapped to reader actions, learned in
  // Settings > Network > Bluetooth Page Turner > Gamepad Buttons. Empty by default: nothing changes for anyone.
  // Saved under gamepadAddr and gamepadButtons, only while a button is mapped.
  gamepad::Map gamepad;
  // Quick Resume: keep current content visible with moon icon instead of showing a static sleep screen.
  uint8_t quickResumeSleepScreen = QUICK_RESUME_NEVER;

  static constexpr uint8_t MIN_SLEEP_TIMEOUT_MINUTES = 1;
  static constexpr uint8_t SLEEP_TIMEOUT_NEVER_MINUTES = 31;
  static constexpr uint8_t MAX_SLEEP_TIMEOUT_MINUTES = SLEEP_TIMEOUT_NEVER_MINUTES;

  // Callback to resolve SD card font IDs. Set by SdCardFontSystem::begin().
  // Returns font ID or 0 if not found.
  using SdFontIdResolver = int (*)(void* ctx, const char* familyName, uint8_t fontSize);
  SdFontIdResolver sdFontIdResolver = nullptr;
  void* sdFontResolverCtx = nullptr;

  uint16_t getPowerButtonDuration() const {
    return (shortPwrBtn == CrossPointSettings::SHORT_PWRBTN::SLEEP) ? 10 : 400;
  }
  int getReaderFontId() const;

  // Drop the SD font selection and fall back to the built-in family. The reader
  // point size comes back into BUILTIN_READER_POINT_SIZES with it, since that is
  // the only set a built-in family ships — otherwise the settings UI would keep
  // offering a size nothing renders at. Both fields are persisted in one write.
  void clearSdFontFamily();

  // Resolved status-bar composition. Consumers read the spec; only settings
  // editors read the raw fields.
  //
  // Deliberately NOT built under storeMutex: every field it reads is a single
  // byte, so a concurrent settings write can never produce a corrupt value —
  // only a snapshot mixing pre- and post-change fields. That costs at most one
  // e-ink frame drawn with a mixed status bar, which self-corrects on the next
  // refresh. Locking here would instead put a mutex on the render path and
  // stall it behind the SD write inside saveToFile(). Don't add one back.
  struct StatusBarSpec {
    bool showChapterPageCount = false;
    bool showBookProgressPercent = false;
    uint8_t titleMode = HIDE_TITLE;  // STATUS_BAR_TITLE
    bool showBattery = false;
    bool showCurrent = false;  // already false on boards that can't measure it
    bool showBookPage = false;
    bool showBatteryPercent = false;
    uint8_t clockMode = STATUS_BAR_CLOCK_HIDE;  // STATUS_BAR_CLOCK_MODE
    bool clock12h = false;
    uint8_t progressBarMode = HIDE_PROGRESS;  // STATUS_BAR_PROGRESS_BAR
    uint8_t progressBarHeightPx = 0;          // (thickness+1)*2; 0 when the bar is hidden
    uint8_t xtcMode = XTC_STATUS_BAR_HIDE;    // XTC_STATUS_BAR_MODE

    bool showsProgressBar() const { return progressBarMode != HIDE_PROGRESS; }
    bool showsTitle() const { return titleMode != HIDE_TITLE; }
    bool showsClock() const { return clockMode != STATUS_BAR_CLOCK_HIDE; }
    // Visibility of the text lane. Clock hardware presence is the caller's
    // concern: pass halClock.isAvailable(), or true for layout reservation.
    bool textLaneVisible(bool clockAvailable) const {
      return showChapterPageCount || showBookProgressPercent || showsTitle() || showBattery || showCurrent ||
             showBookPage || (showsClock() && clockAvailable);
    }
  };
  StatusBarSpec statusBarSpec() const;

  // Resolved text-rendering configuration for the Epub layout engine. The
  // viewport is renderer/orientation-derived, so the caller supplies it —
  // passing it in keeps a spec from ever existing in a half-filled state.
  // Unlocked for the same reason as statusBarSpec(); see the note above.
  ReaderRenderSpec readerRenderSpec(uint16_t viewportWidth, uint16_t viewportHeight) const;

  static const char* getFilePath() { return "/.crosspoint/settings.json"; }
  void toJson(JsonDocument& doc) const;
  bool fromJson(JsonVariantConst doc);

  static void validateFrontButtonMapping(CrossPointSettings& settings);
  static uint8_t sleepTimeoutEnumToMinutes(uint8_t legacyValue);

  float getReaderLineCompression() const;
  unsigned long getSleepTimeoutMs() const;
  int getRefreshFrequency() const;
};

// Helper macro to access settings
#define SETTINGS CrossPointSettings::getInstance()
