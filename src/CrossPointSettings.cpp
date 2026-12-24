#include "CrossPointSettings.h"

#include <BlePageTurnerJson.h>
#include <GamepadJson.h>
#include <I18n.h>
#include <Logging.h>
#include <ObfuscationUtils.h>
#include <SshTermFont.h>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <limits>
#include <string>

#include "I18nKeys.h"
#include "ReaderFontSizes.h"
#include "SettingsList.h"
#include "fontIds.h"
#include "util/BatteryCurrent.h"
#include "util/ParagraphIndentMigration.h"
#include "util/PluginLocations.h"

namespace {

// Stack buffer for "<key>_obf" key construction — avoids a std::string
// allocation per obfuscated setting on every save and load.
constexpr size_t OBF_KEY_BUF = 64;

// Null-terminated copy into a fixed-size settings field.
void copyToField(char* dest, const char* src, const size_t maxLen) {
  strncpy(dest, src, maxLen - 1);
  dest[maxLen - 1] = '\0';
}

}  // namespace

void CrossPointSettings::validateFrontButtonMapping(CrossPointSettings& settings) {
  const uint8_t mapping[] = {settings.frontButtonBack, settings.frontButtonConfirm, settings.frontButtonLeft,
                             settings.frontButtonRight};
  for (size_t i = 0; i < 4; i++) {
    for (size_t j = i + 1; j < 4; j++) {
      if (mapping[i] == mapping[j]) {
        settings.frontButtonBack = FRONT_HW_BACK;
        settings.frontButtonConfirm = FRONT_HW_CONFIRM;
        settings.frontButtonLeft = FRONT_HW_LEFT;
        settings.frontButtonRight = FRONT_HW_RIGHT;
        return;
      }
    }
  }
}

uint8_t CrossPointSettings::sleepTimeoutEnumToMinutes(const uint8_t legacyValue) {
  switch (legacyValue) {
    case SLEEP_1_MIN:
      return 1;
    case SLEEP_5_MIN:
      return 5;
    case SLEEP_15_MIN:
      return 15;
    case SLEEP_30_MIN:
      return 30;
    case SLEEP_10_MIN:
    default:
      return 10;
  }
}

void CrossPointSettings::toJson(JsonDocument& doc) const {
  const CrossPointSettings& s = *this;

  auto visit = [&](const SettingInfo& info) {
    if (!info.key) return;
    // Dynamic entries (KOReader etc.) are stored in their own files — skip.
    if (!info.valuePtr && !info.stringOffset) return;

    if (info.stringOffset) {
      const char* strPtr = (const char*)&s + info.stringOffset;
      if (info.obfuscated) {
        char obfKey[OBF_KEY_BUF];
        snprintf(obfKey, sizeof(obfKey), "%s_obf", info.key);
        doc[obfKey] = obfuscation::obfuscateToBase64(strPtr);
      } else {
        doc[info.key] = strPtr;
      }
    } else {
      doc[info.key] = s.*(info.valuePtr);
    }
  };
  forEachBaseSetting(visit);

  // Front button remap — managed by RemapFrontButtons sub-activity, not in SettingsList.
  doc["frontButtonBack"] = frontButtonBack;
  doc["frontButtonConfirm"] = frontButtonConfirm;
  doc["frontButtonLeft"] = frontButtonLeft;
  doc["frontButtonRight"] = frontButtonRight;
  // Font family and size — both use dynamic getter/setters in SettingsList (the
  // option lists depend on the SD font registry), so the generic loop skips them.
  doc["fontFamily"] = STORED_NOTOSANS;
  doc["fontSize"] = fontPointSize;
  // SD card font family name — not in SettingsList, save manually
  if (sdFontFamilyName[0] != '\0') {
    doc["sdFontFamilyName"] = sdFontFamilyName;
  }
  // Dictionary folder name — uses dynamic getter/setter in SettingsList, save manually
  if (dictionaryName[0] != '\0') {
    doc["dictionaryName"] = dictionaryName;
  }
  // The displayed option list varies by board, so this setting uses a dynamic
  // display-index mapping and is skipped by the generic persistence loop.
  doc["longPressMenuFunction"] = longPressMenuFunction;
  doc["shortPwrBtn"] = shortPwrBtn;

  // Language -- managed by LanguageSelectActivity, not in SettingsList.
  // Stored as ISO code string ("EN", "DE", ...) for stability across enum reorders.
  doc["language"] = (language < getLanguageCount()) ? LANGUAGE_CODES[language] : "EN";

  // A uint16_t mask, so it does not fit the uint8_t generic loop. Omitted while
  // unconfigured, so the default keeps following the UI language.
  if (paperCycle != 0) doc["paperCycle"] = paperCycle;
  if (paperContrast != 100) doc["paperContrast"] = paperContrast;
  if (homeRowOrder != 0) doc["homeRowOrder"] = homeRowOrder;
  if (libraryTabOrder != 0) doc["libraryTabOrder"] = libraryTabOrder;
  if (homeRowsHidden != 0) doc["homeRowsHidden"] = homeRowsHidden;
  if (moreMenuOrder[0] != '\0') doc["moreMenuOrder"] = moreMenuOrder;
  if (moreMenuHidden != 0) doc["moreMenuHidden"] = moreMenuHidden;
  if (textMenuOrder[0] != '\0') doc["textMenuOrder"] = textMenuOrder;
  if (textMenuHidden != 0) doc["textMenuHidden"] = textMenuHidden;
  // Reader gestures: a slot at Default and an empty Quick Menu place are not written.
  for (int i = 0; i < gestures::kSlotCount; ++i) {
    if (gestureAction[i] != gestures::Default) doc[gestures::slotKey(i)] = gestureAction[i];
  }
  for (int i = 0; i < gestures::kQuickMenuSize; ++i) {
    if (quickMenu[i] != gestures::Default) doc[gestures::quickMenuKey(i)] = quickMenu[i];
  }
  if (galleryFilter != 0) doc["galleryFilter"] = galleryFilter;
  if (lockMode != 0) doc["lockMode"] = lockMode;
  if (libraryBooksOnly != 0) doc["libraryBooksOnly"] = libraryBooksOnly;
  if (fileSort != 0) doc["fileSort"] = fileSort;
  if (browserFormatMask != 1023) {
    doc["browserFormatMask"] = browserFormatMask;
    doc["browserFormatMaskV"] = 2;  // 2 = pictures, drawings and zips have switches (0.72.0)
  }
  if (libraryFormatMask != 127) {
    doc["libraryFormatMask"] = libraryFormatMask;
    doc["libraryFormatMaskV"] = 2;  // 2 = has the MOBI bit (0.67.0)
  }
  if (keyboardLayouts != 0) {
    doc["keyboardLayouts"] = keyboardLayouts;
  }

  bleturner::writeJson(ble, doc);
  gamepad::writeJson(gamepad, doc);
}

bool CrossPointSettings::fromJson(JsonVariantConst doc) {
  CrossPointSettings& s = *this;
  bool needsResave = false;

  auto clamp = [](uint8_t val, uint8_t maxVal, uint8_t def) -> uint8_t { return val < maxVal ? val : def; };

  auto visit = [&](const SettingInfo& info) {
    if (!info.key) return;
    // Dynamic entries (KOReader etc.) are stored in their own files — skip.
    if (!info.valuePtr && !info.stringOffset) return;

    if (info.stringOffset) {
      // destPtr starts out holding the struct-initializer default; it stays that
      // way unless the document actually carries a value for this key.
      char* destPtr = (char*)&s + info.stringOffset;
      if (info.stringMaxLen == 0) {
        LOG_ERR("CPS", "Misconfigured SettingInfo: stringMaxLen is 0 for key '%s'", info.key);
        destPtr[0] = '\0';
        needsResave = true;
        return;
      }

      bool loaded = false;
      if (info.obfuscated) {
        char obfKey[OBF_KEY_BUF];
        snprintf(obfKey, sizeof(obfKey), "%s_obf", info.key);
        bool ok = false;
        bool tooLong = false;
        const std::string decoded =
            obfuscation::deobfuscateFromBase64(doc[obfKey] | "", info.stringMaxLen - 1, &ok, &tooLong);
        if (tooLong) {
          LOG_ERR("CPS", "Oversized obfuscated value for key '%s'", info.key);
          needsResave = true;
        }
        if (ok && !decoded.empty()) {
          copyToField(destPtr, decoded.c_str(), info.stringMaxLen);
          loaded = true;
        }
      }
      if (!loaded) {
        // Read as const char*, never `| std::string(...)`: ArduinoJson's
        // std::string converter drags a per-TU copy of the serializer into
        // flash. See the note in PersistableStore.h.
        const char* raw = doc[info.key].is<const char*>() ? doc[info.key].as<const char*>() : nullptr;
        if (raw) {
          // Obfuscated field recovered from a legacy plaintext value -> resave.
          if (info.obfuscated && strcmp(raw, destPtr) != 0) needsResave = true;
          copyToField(destPtr, raw, info.stringMaxLen);
        }
      }
    } else {
      const uint8_t fieldDefault = s.*(info.valuePtr);  // struct-initializer default, read before we overwrite it
      uint8_t v = doc[info.key] | fieldDefault;
      if (info.type == SettingType::ENUM) {
        v = clamp(v, (uint8_t)info.enumLabels().size(), fieldDefault);
      } else if (info.type == SettingType::TOGGLE) {
        v = clamp(v, (uint8_t)2, fieldDefault);
      } else if (info.type == SettingType::VALUE) {
        if (v < info.valueRange.min)
          v = info.valueRange.min;
        else if (v > info.valueRange.max)
          v = info.valueRange.max;
      }
      s.*(info.valuePtr) = v;
    }
  };
  forEachBaseSetting(visit);

  // Space condensing is 50..100 %. The list above moves a smaller number up to 50, the strongest; a number outside
  // the range (0 in a file edited by hand) is read again here and means off.
  typoCondense = typoengine::sanitizeCondensePercent(doc["typoCondense"] | static_cast<uint8_t>(100));

  // The terminal's text size is one of four cell heights: a value between them (a file edited by
  // hand) is moved to one, so the SSH servers list always shows and cycles a real size.
  if (sshTextSize != sshfont::snapHeight(sshTextSize)) {
    sshTextSize = sshfont::snapHeight(sshTextSize);
    needsResave = true;
  }

  // Plugin System did not exist in older settings files. Preserve the behavior
  // of users who already have SD plugins installed, while keeping the new
  // default disabled on clean installs.
  if (doc["pluginsEnabled"].isNull()) {
    pluginsEnabled = PluginLocations::anyPluginInstalledOnDisk() ? 1 : 0;
    needsResave = true;
  }

  const auto indentSpaces = doc["paragraphIndentSpaces"];
  const bool hasSavedWidth = indentSpaces.is<int>();
  const int savedWidth = hasSavedWidth ? indentSpaces.as<int>() : 0;
  paragraphIndentSpaces = migrateParagraphIndentSpaces(hasSavedWidth, savedWidth, extraParagraphSpacing != 0);
  if (!hasSavedWidth || savedWidth < 0 || savedWidth > 5) needsResave = true;

  // Older files stored one combined touch mode under "touchReaderControls":
  // 0=off, 1=tap, 2=swipe, 3=inverted tap. Split it into the master toggle
  // plus the per-direction gesture pair (the generic loop above already folded
  // out-of-range toggle values back to the On default).
  if (doc["pageTurnGesture"].isNull() && doc["previousPageGesture"].isNull() &&
      doc["touchReaderControls"].is<uint8_t>()) {
    const uint8_t mode = doc["touchReaderControls"].as<uint8_t>();
    if (mode >= 1 && mode <= 3) {
      touchReaderControls = TOUCH_READER_ON;
      pageTurnGesture = mode == 1 ? TAP_ONLY : mode == 2 ? SWIPE_ONLY : INVERTED_TAP;
      previousPageGesture = pageTurnGesture;
      needsResave = true;
    }
  }

  if (doc["sleepTimeoutMinutes"].isNull() && !doc["sleepTimeout"].isNull()) {
    const uint8_t legacyValue =
        clamp(doc["sleepTimeout"] | (uint8_t)SLEEP_10_MIN, SLEEP_TIMEOUT_COUNT, (uint8_t)SLEEP_10_MIN);
    sleepTimeoutMinutes = sleepTimeoutEnumToMinutes(legacyValue);
    needsResave = true;
  }
  // Front button remap — managed by RemapFrontButtons sub-activity, not in SettingsList.
  frontButtonBack = clamp(doc["frontButtonBack"] | (uint8_t)FRONT_HW_BACK, FRONT_BUTTON_HARDWARE_COUNT, FRONT_HW_BACK);
  frontButtonConfirm =
      clamp(doc["frontButtonConfirm"] | (uint8_t)FRONT_HW_CONFIRM, FRONT_BUTTON_HARDWARE_COUNT, FRONT_HW_CONFIRM);
  frontButtonLeft = clamp(doc["frontButtonLeft"] | (uint8_t)FRONT_HW_LEFT, FRONT_BUTTON_HARDWARE_COUNT, FRONT_HW_LEFT);
  frontButtonRight =
      clamp(doc["frontButtonRight"] | (uint8_t)FRONT_HW_RIGHT, FRONT_BUTTON_HARDWARE_COUNT, FRONT_HW_RIGHT);
  validateFrontButtonMapping(s);

  // Reader font size — an actual point size since 1.5. Files written by 1.4 and
  // earlier hold the old SMALL/MEDIUM/LARGE/EXTRA_LARGE slot in 0..3; no font is
  // renderable at those sizes, so the range is unambiguous and folds to the
  // point sizes those slots used to mean. Drop this once 1.4 upgrades are done.
  uint8_t storedFontSize = doc["fontSize"] | DEFAULT_FONT_POINT_SIZE;
  if (storedFontSize <= LEGACY_FONT_SIZE_MAX) {
    storedFontSize = 12 + storedFontSize * 2;  // 0,1,2,3 -> 12,14,16,18
    needsResave = true;
  }
  fontPointSize = storedFontSize;

  // Font family — uses dynamic getter/setter in SettingsList so the generic loop skips it.
  const uint8_t storedFontFamily = doc["fontFamily"] | STORED_NOTOSANS;
  fontFamily = NOTOSANS;
  // These controls use board-specific display-index mappings and are skipped by
  // the generic settings loop. Persisted action IDs remain stable across boards.
  longPressMenuFunction = clamp(doc["longPressMenuFunction"] | (uint8_t)LP_MENU_DISABLED,
                                (uint8_t)LONG_PRESS_MENU_FUNCTION_COUNT, (uint8_t)LP_MENU_DISABLED);
  shortPwrBtn = clamp(doc["shortPwrBtn"] | (uint8_t)IGNORE, (uint8_t)SHORT_PWRBTN_COUNT, (uint8_t)IGNORE);
  if (BoardConfig::hasHomeKey() && doc["homeButtonLongPressAction"].isNull() &&
      !doc["longPressMenuFunction"].isNull()) {
    static constexpr HomeButtonAction LEGACY[] = {HomeButtonAction::Sync,       HomeButtonAction::Ignore,
                                                  HomeButtonAction::Bookmark,   HomeButtonAction::Dictionary,
                                                  HomeButtonAction::ReaderMenu, HomeButtonAction::CreateClipping};
    if (s.longPressMenuFunction < sizeof(LEGACY) / sizeof(LEGACY[0])) {
      s.homeButtonLongPressAction = static_cast<uint8_t>(LEGACY[s.longPressMenuFunction]);
      needsResave = true;
    }
  }

  // SD card font family name — not in SettingsList, load manually
  const char* sfn = doc["sdFontFamilyName"] | "";
  strncpy(sdFontFamilyName, sfn, sizeof(sdFontFamilyName) - 1);
  sdFontFamilyName[sizeof(sdFontFamilyName) - 1] = '\0';
  if (sdFontFamilyName[0] == '\0') {
    switch (storedFontFamily) {
      case LEGACY_NOTOSERIF:
        copyToField(sdFontFamilyName, "NotoSerif", sizeof(sdFontFamilyName));
        break;
      case LEGACY_OPENDYSLEXIC:
        copyToField(sdFontFamilyName, "OpenDyslexic", sizeof(sdFontFamilyName));
        break;
    }
  }
  if (storedFontFamily != STORED_NOTOSANS) needsResave = true;
  // Dictionary folder name — uses dynamic getter/setter in SettingsList, load manually
  copyToField(dictionaryName, doc["dictionaryName"] | "", sizeof(dictionaryName));
  // Language -- stored as code string for stability across enum reorders.
  if (doc["language"].is<const char*>()) {
    language = static_cast<uint8_t>(I18n::languageFromCode(doc["language"].as<const char*>()));
  }

  // Line spacing saved by older versions: 0.20.0-0.29.0 stored levels 1..10 as 0..9, before that
  // four levels under "lineSpacing".
  if (!doc["lineSpacingStep"].is<uint8_t>()) {
    if (doc["lineSpacingLevel"].is<uint8_t>()) {
      lineSpacing = static_cast<uint8_t>(std::min<uint8_t>(doc["lineSpacingLevel"].as<uint8_t>(), 9) + 1);
      needsResave = true;
    } else if (doc["lineSpacing"].is<uint8_t>()) {
      lineSpacing = LEGACY_LINE_SPACING[std::min<uint8_t>(doc["lineSpacing"].as<uint8_t>(), 3)];
      needsResave = true;
    }
  }
  if (lineSpacing >= LINE_COMPRESSION_COUNT) lineSpacing = LINE_SPACING_DEFAULT;
  if (doc["paperCycle"].is<uint16_t>()) paperCycle = doc["paperCycle"].as<uint16_t>();
  if (doc["paperContrast"].is<uint8_t>()) paperContrast = std::min<uint8_t>(doc["paperContrast"].as<uint8_t>(), 100);
  if (doc["libraryTabOrder"].is<uint32_t>()) libraryTabOrder = doc["libraryTabOrder"].as<uint32_t>();
  if (doc["homeRowOrder"].is<uint64_t>()) homeRowOrder = doc["homeRowOrder"].as<uint64_t>();
  if (doc["homeRowsHidden"].is<uint16_t>()) homeRowsHidden = doc["homeRowsHidden"].as<uint16_t>();
  copyToField(moreMenuOrder, doc["moreMenuOrder"] | "", sizeof(moreMenuOrder));
  if (doc["moreMenuHidden"].is<uint32_t>()) moreMenuHidden = doc["moreMenuHidden"].as<uint32_t>();
  copyToField(textMenuOrder, doc["textMenuOrder"] | "", sizeof(textMenuOrder));
  if (doc["textMenuHidden"].is<uint32_t>()) textMenuHidden = doc["textMenuHidden"].as<uint32_t>();
  // Reader gestures: a missing key is Default, and so is an action this version does not know.
  for (int i = 0; i < gestures::kSlotCount; ++i) {
    const char* key = gestures::slotKey(i);
    gestureAction[i] = gestures::sanitizeSlot(doc[key].is<uint8_t>() ? doc[key].as<uint8_t>() : uint8_t{0});
  }
  for (int i = 0; i < gestures::kQuickMenuSize; ++i) {
    const char* key = gestures::quickMenuKey(i);
    quickMenu[i] = gestures::sanitizeQuick(doc[key].is<uint8_t>() ? doc[key].as<uint8_t>() : uint8_t{0});
  }
  if (doc["galleryFilter"].is<uint8_t>()) galleryFilter = doc["galleryFilter"].as<uint8_t>() % 4;
  if (doc["lockMode"].is<uint8_t>()) lockMode = doc["lockMode"].as<uint8_t>() % 3;
  if (doc["libraryBooksOnly"].is<uint8_t>()) libraryBooksOnly = doc["libraryBooksOnly"].as<uint8_t>() ? 1 : 0;
  if (doc["browserFormatMask"].is<uint16_t>()) browserFormatMask = doc["browserFormatMask"].as<uint16_t>() & 1023;
  // A mask saved by 0.71.0 only knew the seven book formats: the new switches start on.
  if (!doc["browserFormatMaskV"].is<uint8_t>()) browserFormatMask |= 896;
  if ((browserFormatMask & 127) == 0) browserFormatMask = 1023;
  if (doc["fileSort"].is<uint8_t>())
    fileSort = doc["fileSort"].as<uint8_t>() % 6;  // 6 was Recently opened, taken out (kos25k #6)
  if (doc["libraryFormatMask"].is<uint8_t>()) libraryFormatMask = doc["libraryFormatMask"].as<uint8_t>() & 127;
  if (libraryFormatMask == 0) libraryFormatMask = 127;  // nothing ticked would be an empty Library
  // A mask saved before 0.67.0 knows nothing of MOBI: list it, the user can untick it.
  if (!doc["libraryFormatMaskV"].is<uint8_t>()) libraryFormatMask |= 64;  // FMT_MOBI
  if (doc["keyboardLayouts"].is<uint16_t>()) {
    keyboardLayouts = doc["keyboardLayouts"].as<uint16_t>();
  }

  gamepad::readJson(gamepad, doc);
  if (!bleturner::readJson(ble, doc)) {
    needsResave = true;
  }

  if (needsResave) {
    LOG_DBG("CPS", "Resaving settings to update format");
    requestResave();
  }

  LOG_DBG("CPS", "Settings loaded from file");

  return true;
}

CrossPointSettings::StatusBarSpec CrossPointSettings::statusBarSpec() const {
  StatusBarSpec spec;
  if (statusBarHidden) {
    spec.showBookPage = statusBarBookPage != 0 && statusBarPageWhenHidden != 0;  // only the page number stays
    return spec;
  }
  spec.showBookPage = statusBarBookPage != 0;
  spec.showChapterPageCount = statusBarChapterPageCount != 0;
  spec.showBookProgressPercent = statusBarBookProgressPercentage != 0;
  spec.titleMode = statusBarTitle;
  spec.showBattery = statusBarBattery != 0;
  spec.showCurrent = statusBarCurrent != 0 && batterycurrent::available();
  spec.showBatteryPercent = hideBatteryPercentage == HIDE_NEVER;
  spec.clockMode = statusBarClock;
  spec.clock12h = clockFormat == 1;
  spec.progressBarMode = statusBarProgressBar;
  spec.progressBarHeightPx =
      statusBarProgressBar != HIDE_PROGRESS ? static_cast<uint8_t>((statusBarProgressBarThickness + 1) * 2) : 0;
  spec.xtcMode = xtcStatusBarMode;
  return spec;
}

ReaderRenderSpec CrossPointSettings::readerRenderSpec(const uint16_t viewportWidth,
                                                      const uint16_t viewportHeight) const {
  ReaderRenderSpec spec;
  spec.fontId = getReaderFontId();
  spec.lineCompression = getReaderLineCompression();
  spec.characterSpacing = getCharacterSpacing();
  spec.wordSpacingPercent = wordSpacing;
  spec.evenWordGaps = evenWordGaps;
  spec.textFeatures = static_cast<uint8_t>(
      (textLigatures ? textfeatures::LIGATURES : 0) | (textKerning ? textfeatures::KERNING : 0) |
      (textWidowOrphan ? textfeatures::WIDOW_ORPHAN : 0) | (textKeepHeadings ? textfeatures::KEEP_HEADINGS : 0) |
      (textHanging ? textfeatures::HANGING : 0));
  spec.extraParagraphSpacing = extraParagraphSpacing != 0;
  spec.paragraphIndentSpaces = paragraphIndentSpaces;
  spec.paragraphAlignment = paragraphAlignment;
  spec.viewportWidth = viewportWidth;
  spec.viewportHeight = viewportHeight;
  spec.hyphenationEnabled = hyphenationOn();  // Hyphenation mode Off is the Hyphenation switch off
  spec.embeddedStyle = embeddedStyle != 0;
  spec.imageRendering = imageRendering;
  spec.focusReadingEnabled = focusReadingEnabled != 0;
  typoengine::Config typo;
  typo.condensePercent = typoCondense;
  typo.letterSpacing = typoLetterSpacing;
  typo.lockedSpace = typoLockedSpace != 0;
  typo.hyphenMode = typoHyphenMode;
  typo.minLeft = typoMinLeft;
  typo.minRight = typoMinRight;
  typo.language = typoHyphenLang;
  typo.punctSpace = typoPunctSpace;
  typo.opticalSpacing = typoOptical != 0;
  spec.typographyEngine = typoengine::pack(typo);
  return spec;
}

float CrossPointSettings::getReaderLineCompression() const {
  // One scale for all SD card fonts, whatever their format: .cpfont and vector fonts both take
  // their line height from FreeType's size metrics. Levels 5, 6, 8 and 10 are the former tight,
  // normal, wide and extra wide; level 0 (0.30.0) is the tightest that still keeps lines apart.
  // The built-in font keeps its own, tighter scale.
  static constexpr float SD_FONT[LINE_COMPRESSION_COUNT] = {0.70f, 0.75f, 0.80f, 0.85f, 0.90f, 0.95f,
                                                            1.00f, 1.05f, 1.10f, 1.15f, 1.20f};
  static constexpr float BUILT_IN[LINE_COMPRESSION_COUNT] = {0.65f, 0.70f,  0.75f, 0.80f,  0.85f, 0.90f,
                                                             0.95f, 0.975f, 1.00f, 1.025f, 1.05f};
  const uint8_t level = lineSpacing < LINE_COMPRESSION_COUNT ? lineSpacing : LINE_SPACING_DEFAULT;
  return sdFontFamilyName[0] != '\0' ? SD_FONT[level] : BUILT_IN[level];
}

unsigned long CrossPointSettings::getSleepTimeoutMs() const {
  if (sleepTimeoutMinutes >= SLEEP_TIMEOUT_NEVER_MINUTES) return 0UL;
  const uint8_t minutes =
      std::clamp(sleepTimeoutMinutes, MIN_SLEEP_TIMEOUT_MINUTES, static_cast<uint8_t>(SLEEP_TIMEOUT_NEVER_MINUTES - 1));
  return static_cast<unsigned long>(minutes) * 60UL * 1000UL;
}

int CrossPointSettings::getRefreshFrequency() const {
  switch (refreshFrequency) {
    case REFRESH_1:
      return 1;
    case REFRESH_5:
      return 5;
    case REFRESH_10:
      return 10;
    case REFRESH_15:
    default:
      return 15;
    case REFRESH_30:
      return 30;
    case REFRESH_NEVER:
      // Effectively disables the periodic full refresh; the page counter
      // counts down from here and never reaches the threshold in practice.
      return std::numeric_limits<int>::max();
  }
}

void CrossPointSettings::clearSdFontFamily() {
  sdFontFamilyName[0] = '\0';
  fontPointSize =
      snapToNearestPointSize(BUILTIN_READER_POINT_SIZES, std::size(BUILTIN_READER_POINT_SIZES), fontPointSize);
  saveToFile();
}

int CrossPointSettings::getReaderFontId() const {
  // Check SD card font first
  if (sdFontFamilyName[0] != '\0' && sdFontIdResolver) {
    int id = sdFontIdResolver(sdFontResolverCtx, sdFontFamilyName, fontPointSize);
    if (id != 0) return id;
    // Fall through to built-in if SD font not found
  }

  // A built-in family only exists at BUILTIN_READER_POINT_SIZES, so a size
  // carried over from an SD family may not be one of them. ensureLoaded()
  // normally persists the snap; snap again here (without allocating — this runs
  // in the page render loop) so rendering is correct even before it has run.
  const uint8_t pt =
      snapToNearestPointSize(BUILTIN_READER_POINT_SIZES, std::size(BUILTIN_READER_POINT_SIZES), fontPointSize);
  switch (pt) {
    case 12:
      return NOTOSANS_12_FONT_ID;
    case 16:
      return NOTOSANS_16_FONT_ID;
    case 18:
      return NOTOSANS_18_FONT_ID;
    case 14:
    default:
      return NOTOSANS_14_FONT_ID;
  }
}
