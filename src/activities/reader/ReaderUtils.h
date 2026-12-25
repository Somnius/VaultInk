#pragma once

#include <CrossPointSettings.h>
#include <Gestures.h>
#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <HalTiltSensor.h>
#include <Logging.h>

#include <algorithm>
#include <cctype>
#include <string_view>

#include "HapticFeedback.h"
#include "HoldPageTurn.h"
#include "MappedInputManager.h"
#include "activities/ActivityManager.h"
#include "activities/RenderLock.h"

namespace ReaderUtils {

constexpr unsigned long GO_HOME_MS = 1000;
constexpr unsigned long GO_BACK_OR_HOME_MS = GO_HOME_MS;
constexpr unsigned long SKIP_HOLD_MS = 700;
constexpr unsigned long BOOKMARK_HOLD_MS = 400;
constexpr unsigned long BOOKMARK_MESSAGE_DURATION_MS = 2500;

inline bool gestureAllowsSwipe(const uint8_t gesture) {
  return gesture == CrossPointSettings::TAP_AND_SWIPE || gesture == CrossPointSettings::SWIPE_ONLY;
}

inline bool gestureAllowsTap(const uint8_t gesture) {
  return gesture == CrossPointSettings::TAP_AND_SWIPE || gesture == CrossPointSettings::TAP_ONLY ||
         gesture == CrossPointSettings::INVERTED_TAP;
}

inline bool isRtlBookLanguage(std::string_view tag) {
  if (tag.size() < 2 || (tag.size() > 2 && tag[2] != '-' && tag[2] != '_')) return false;
  const auto first = std::tolower(static_cast<unsigned char>(tag[0]));
  const auto second = std::tolower(static_cast<unsigned char>(tag[1]));
  return (first == 'h' && second == 'e') || (first == 'i' && second == 'w') || (first == 'a' && second == 'r') ||
         (first == 'f' && second == 'a');
}

inline void applyOrientation(GfxRenderer& renderer, const uint8_t orientation) {
  switch (orientation) {
    case CrossPointSettings::ORIENTATION::PORTRAIT:
      renderer.setOrientation(GfxRenderer::Orientation::Portrait);
      break;
    case CrossPointSettings::ORIENTATION::LANDSCAPE_CW:
      renderer.setOrientation(GfxRenderer::Orientation::LandscapeClockwise);
      break;
    case CrossPointSettings::ORIENTATION::INVERTED:
      renderer.setOrientation(GfxRenderer::Orientation::PortraitInverted);
      break;
    case CrossPointSettings::ORIENTATION::LANDSCAPE_CCW:
      renderer.setOrientation(GfxRenderer::Orientation::LandscapeCounterClockwise);
      break;
    default:
      break;
  }
}

// A page button turns the page as it goes down, unless holding it does something else than turning pages.
inline bool pageButtonsTurnOnPress() {
  return SETTINGS.longPressButtonBehavior == CrossPointSettings::OFF ||
         SETTINGS.longPressButtonBehavior == CrossPointSettings::TURN_PAGES;
}

struct FrontPageTurnButtons {
  MappedInputManager::Button previous;
  MappedInputManager::Button next;
};

inline FrontPageTurnButtons getFrontPageTurnButtons(const MappedInputManager& input) {
  const bool swapped = input.isNavDirectionSwapped();
  return {swapped ? MappedInputManager::Button::Right : MappedInputManager::Button::Left,
          swapped ? MappedInputManager::Button::Left : MappedInputManager::Button::Right};
}

struct PageTurnResult {
  bool prev;
  bool next;
  bool fromTilt;
  bool fromHold;  // a page after the first one, the button is still down
};

inline PageTurnResult detectPageTurn(const MappedInputManager& input, HoldPageTurn& hold) {
  const bool usePress = pageButtonsTurnOnPress();
  // Read both events every time so a direction that is switched off doesn't keep a stale one (kos25k #46).
  const bool tiltNext = SETTINGS.tiltPageTurn && halTiltSensor.wasTiltedForward() && SETTINGS.tiltDirection != 2;
  const bool tiltPrev = SETTINGS.tiltPageTurn && halTiltSensor.wasTiltedBack() && SETTINGS.tiltDirection != 1;
  const auto frontButtons = getFrontPageTurnButtons(input);
  const auto pageButtonTriggered = [&](const MappedInputManager::Button button) {
    if (usePress) return input.wasPressed(button);
    return input.wasLongPressed(button, SKIP_HOLD_MS) || input.wasReleased(button);
  };
  const bool prev = tiltPrev || (pageButtonTriggered(MappedInputManager::Button::PageBack) ||
                                 pageButtonTriggered(frontButtons.previous));
  const bool powerTurn = SETTINGS.shortPwrBtn == CrossPointSettings::SHORT_PWRBTN::PAGE_TURN &&
                         input.wasReleased(MappedInputManager::Button::Power);
  const bool next = input.homeButtonAction() == HomeButtonAction::NextPage || tiltNext ||
                    pageButtonTriggered(MappedInputManager::Button::PageForward) || powerTurn ||
                    pageButtonTriggered(frontButtons.next);
  if (SETTINGS.longPressButtonBehavior == CrossPointSettings::TURN_PAGES) {
    const auto pageBack = MappedInputManager::Button::PageBack;
    const auto pageForward = MappedInputManager::Button::PageForward;
    const int turn = hold.update({input.wasPressed(pageBack) || input.wasPressed(frontButtons.previous),
                                  input.wasPressed(pageForward) || input.wasPressed(frontButtons.next),
                                  input.isPressed(pageBack) || input.isPressed(frontButtons.previous),
                                  input.isPressed(pageForward) || input.isPressed(frontButtons.next),
                                  static_cast<uint32_t>(input.getHeldTime())},
                                 millis(), SETTINGS.holdTurnInterval * 100u, RenderLock::peek());
    if (turn != 0 && !prev && !next) return {turn < 0, turn > 0, false, true};
  }
  return {prev, next, tiltPrev || tiltNext, false};
}

struct TouchPageTurn {
  bool prev;
  bool next;
  unsigned long heldMs;
};

inline TouchPageTurn detectTouchPageTurn(const GfxRenderer& renderer, const MappedInputManager& input,
                                         const bool rtlBook = false) {
  TouchPageTurn result{false, false, 0};
  if (!SETTINGS.touchReaderControls || !input.hasTouch()) {
    return result;
  }

  // A slow swipe never becomes a long-press chapter skip.
  const auto dir = input.wasSwipe();
  if (dir != MappedInputManager::SwipeDir::None) {
    result.next = dir == (rtlBook ? MappedInputManager::SwipeDir::Right : MappedInputManager::SwipeDir::Left) &&
                  gestureAllowsSwipe(SETTINGS.pageTurnGesture);
    result.prev = dir == (rtlBook ? MappedInputManager::SwipeDir::Left : MappedInputManager::SwipeDir::Right) &&
                  gestureAllowsSwipe(SETTINGS.previousPageGesture);
    return result;
  }

  const bool nextTaps = gestureAllowsTap(SETTINGS.pageTurnGesture);
  const bool prevTaps = gestureAllowsTap(SETTINGS.previousPageGesture);
  if (!nextTaps && !prevTaps) {
    return result;
  }

  int x = 0;
  int y = 0;
  if (!input.wasScreenTapped(x, y)) {
    return result;
  }

  const int width = renderer.getScreenWidth();
  const int height = renderer.getScreenHeight();
  // The centered reader-menu tap target (isTouchMenuTap below) keeps priority
  // over the page-turn zones.
  if (SETTINGS.showReaderMenu == CrossPointSettings::READER_MENU_TAP && x >= width / 3 && x < width - width / 3 &&
      y >= height / 3 && y < height - height / 3) {
    return result;
  }

  // Corners only: a tap turns the page only in a corner square (a sixth of the short side), so
  // taps elsewhere while reading do nothing. Left corners go one way, right corners the other.
  if (SETTINGS.tapZones == 1) {
    const int corner = std::min(width, height) / 6;
    const bool left = x < corner;
    const bool right = x >= width - corner;
    const bool topOrBottom = y < corner || y >= height - corner;
    if (!topOrBottom || (!left && !right)) return result;
  }

  // Give the whole page to the sole tap-enabled direction. When both accept
  // taps, split at the left third. RTL books and Inverted Tap each reverse
  // the shared zones.
  const bool inverted = (SETTINGS.pageTurnGesture == CrossPointSettings::INVERTED_TAP ||
                         SETTINGS.previousPageGesture == CrossPointSettings::INVERTED_TAP) != rtlBook;
  const bool nextZone = inverted ? x < (width * 2) / 3 : x >= width / 3;
  result.next = nextTaps && (!prevTaps || nextZone);
  result.prev = prevTaps && (!nextTaps || !nextZone);
  result.heldMs = gpio.lastTouchHeldMs();
  return result;
}

// lib/Gestures copies these values so it stays free of the settings header.
static_assert(gestures::kTapAndSwipe == CrossPointSettings::TAP_AND_SWIPE, "gesture values");
static_assert(gestures::kTapOnly == CrossPointSettings::TAP_ONLY, "gesture values");
static_assert(gestures::kSwipeOnly == CrossPointSettings::SWIPE_ONLY, "gesture values");
static_assert(gestures::kInvertedTap == CrossPointSettings::INVERTED_TAP, "gesture values");
static_assert(gestures::kMenuTap == CrossPointSettings::READER_MENU_TAP, "gesture values");

// True when Settings > Reader > Gestures has at least one slot off Default and touch reader controls are on. Only
// then does the reader decode touches through the gesture table (detectTouchGesture); otherwise
// detectTouchPageTurn and isTouchMenuTap run as they always did.
inline bool gesturesCustomised(const MappedInputManager& input) {
  return SETTINGS.touchReaderControls && input.hasTouch() && gestures::anyCustom(SETTINGS.gestureAction);
}

struct TouchGesture {
  gestures::Action action = gestures::None;
  unsigned long heldMs = 0;  // of a tap, so a held tap on a page-turn action still skips a chapter
};

// The action of this frame's tap or swipe through the gesture table. A slot at Default, and any touch that belongs
// to no slot (a tap outside the centre and the corners, a swipe from the top, left or bottom edge), gives what the
// older settings give, the centre tap's reader menu included: with the table in use it is the only owner of taps
// and swipes (call isTouchMenuGesture with includeTap = false).
inline TouchGesture detectTouchGesture(const GfxRenderer& renderer, const MappedInputManager& input,
                                       const bool rtlBook = false) {
  TouchGesture result;
  if (!SETTINGS.touchReaderControls || !input.hasTouch()) return result;
  gestures::Legacy legacy;
  legacy.nextGesture = SETTINGS.pageTurnGesture;
  legacy.prevGesture = SETTINGS.previousPageGesture;
  legacy.tapZones = SETTINGS.tapZones;
  legacy.showReaderMenu = SETTINGS.showReaderMenu;
  legacy.rtlBook = rtlBook;

  const auto dir = input.wasSwipe();
  if (dir != MappedInputManager::SwipeDir::None) {
    gestures::Swipe swipe = gestures::Swipe::None;
    switch (dir) {
      case MappedInputManager::SwipeDir::Left:
        swipe = gestures::Swipe::Left;
        break;
      case MappedInputManager::SwipeDir::Right:
        swipe = gestures::Swipe::Right;
        break;
      case MappedInputManager::SwipeDir::Up:
        swipe = gestures::Swipe::Up;
        break;
      case MappedInputManager::SwipeDir::Down:
        swipe = gestures::Swipe::Down;
        break;
      default:
        break;
    }
    result.action = gestures::swipeAction(SETTINGS.gestureAction, legacy, swipe, input.wasGlobalEdgeSwipe());
    return result;
  }

  int x = 0;
  int y = 0;
  if (!input.wasScreenTapped(x, y)) return result;
  result.action =
      gestures::tapAction(SETTINGS.gestureAction, legacy, x, y, renderer.getScreenWidth(), renderer.getScreenHeight());
  result.heldMs = gpio.lastTouchHeldMs();
  return result;
}

// Tap in the center third of the screen: the tap path into the reader menu on
// every touch board. detectTouchPageTurn() excludes this centered rectangle,
// so it remains free in tap mode. The Off/Swipe Up
// alternatives are only surfaced on home-key boards (SettingsList), where the
// menu stays reachable through the key's long-press function.
inline bool isTouchMenuTap(const GfxRenderer& renderer, const MappedInputManager& input) {
  if (!input.hasTouch()) return false;
  if (SETTINGS.showReaderMenu != CrossPointSettings::READER_MENU_TAP) return false;
  int x = 0;
  int y = 0;
  if (!input.wasScreenTapped(x, y)) return false;
  const int width = renderer.getScreenWidth();
  const int height = renderer.getScreenHeight();
  const int zoneWidth = width / 3;
  const int zoneHeight = height / 3;
  return x >= zoneWidth && x < width - zoneWidth && y >= zoneHeight && y < height - zoneHeight;
}

// Reader menu opens on the menu edge-swipe or a center-third tap. Home-key
// actions are configured separately from screen gestures.
// Menu gestures honor showReaderMenu independently of touchReaderControls,
// which only gates page-turn touch zones in detectTouchPageTurn().
// includeTap = false leaves the centre tap out: the gesture table owns it (detectTouchGesture).
inline bool isTouchMenuGesture(const GfxRenderer& renderer, const MappedInputManager& input,
                               const bool includeTap = true) {
  if (!input.hasTouch()) return false;
  if (input.wasMenuGesture()) return true;
  // Bottom-edge up-swipe variant: only selectable on home-key boards, where
  // Home is the capacitive key and the bottom edge is otherwise unused.
  if (SETTINGS.showReaderMenu == CrossPointSettings::READER_MENU_SWIPE_UP && input.wasReaderMenuSwipeUp()) {
    return true;
  }
  return includeTap && isTouchMenuTap(renderer, input);
}

// One helper, blocking or deferred: the async form starts the refresh and
// returns so the caller can overlap CPU work with the panel's refresh time.
// Async callers must not touch the framebuffer until
// renderer.waitRefreshComplete() and must rebuild the differential baseline
// before the next page turn (the tiled grayscale cleanup does).
inline void displayWithRefreshCycle(const GfxRenderer& renderer, int& pagesUntilFullRefresh, bool async = false) {
  const auto mode = (pagesUntilFullRefresh <= 1) ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH;
  if (async) {
    renderer.displayBufferAsync(mode);
  } else {
    renderer.displayBuffer(mode);
  }
  if (pagesUntilFullRefresh <= 1) {
    pagesUntilFullRefresh = SETTINGS.getRefreshFrequency();
  } else {
    pagesUntilFullRefresh--;
  }
}

// Display the B/W base of a page whose grayscale pass follows. Panels that
// combine the base (Paper Mono) defer the activation so base + gray planes go
// out as one waveform — displaying the base separately makes the gray pass
// re-drive the whole text body (a visible flash). Other panels display
// normally. Same refresh-cadence bookkeeping as displayWithRefreshCycle.
inline void displayBaseWithRefreshCycle(const GfxRenderer& renderer, int& pagesUntilFullRefresh) {
  if (renderer.grayscaleCapabilities().base != HalDisplay::GrayscaleBase::Combined) {
    displayWithRefreshCycle(renderer, pagesUntilFullRefresh);
    return;
  }
  const auto mode = (pagesUntilFullRefresh <= 1) ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH;
  renderer.displayGrayscaleBase(mode);
  if (pagesUntilFullRefresh <= 1) {
    pagesUntilFullRefresh = SETTINGS.getRefreshFrequency();
  } else {
    pagesUntilFullRefresh--;
  }
}

// Grayscale anti-aliasing pass. Renders content twice (LSB + MSB) to build
// the grayscale buffer. Only the content callback is re-rendered — status bars
// and other overlays should be drawn before calling this.
// Kept as a template to avoid std::function overhead; instantiated once per reader type.
template <typename RenderFn>
void renderAntiAliased(GfxRenderer& renderer, RenderFn&& renderFn) {
  if (!renderer.storeBwBuffer()) {
    LOG_ERR("READER", "Failed to store BW buffer for anti-aliasing");
    // A combined-base panel may still hold a deferred B/W activation; flush it
    // so the page reaches the panel even without its grays.
    if (renderer.grayscaleCapabilities().base == HalDisplay::GrayscaleBase::Combined)
      renderer.cleanupGrayscaleWithFrameBuffer();
    return;
  }

  renderer.clearScreen(0x00);
  renderer.setRenderMode(GfxRenderer::GRAYSCALE_LSB);
  renderFn();
  renderer.copyGrayscaleLsbBuffers();

  renderer.clearScreen(0x00);
  renderer.setRenderMode(GfxRenderer::GRAYSCALE_MSB);
  renderFn();
  renderer.copyGrayscaleMsbBuffers();

  renderer.displayGrayBuffer();
  renderer.setRenderMode(GfxRenderer::BW);

  renderer.restoreBwBuffer();
}

struct BackNavCallback {
  void* ctx;
  void (*fn)(void*);
};

// Returns true if the back button was consumed (caller should return).
// Short press (< GO_BACK_OR_HOME_MS) goes where backShortToFileBrowser says: 0 home, 1 file browser,
// 2 library (kos25k #37). Long press goes to the file browser when the short press goes home, else home.
inline bool handleBackNavigation(const MappedInputManager& mappedInput, ActivityManager& activityManager,
                                 const char* filePath, BackNavCallback goHome) {
  // The reading surface deliberately has no left-edge swipe-to-exit path: in
  // swipe page-turn mode a right swipe must page back instead. Home remains
  // available through the board's dedicated Home gesture/key. Back swipes stay
  // available in menus and other activities; only this reader-surface handler
  // ignores them. Physical Back buttons are unaffected: isPressed() is
  // button-only, and this guard skips just the gesture's own release frame.
  if (mappedInput.wasBackGesture()) {
    return false;
  }

  const bool backTriggered = mappedInput.wasLongPressed(MappedInputManager::Button::Back, GO_BACK_OR_HOME_MS) ||
                             mappedInput.wasReleased(MappedInputManager::Button::Back);
  if (!backTriggered) return false;

  const bool longPress = mappedInput.getHeldTime() >= GO_BACK_OR_HOME_MS;
  const uint8_t shortTarget = SETTINGS.backShortToFileBrowser;
  if (longPress ? shortTarget == 0 : shortTarget == 1) {
    activityManager.goToFileBrowser(filePath);
  } else if (!longPress && shortTarget == 2) {
    activityManager.goToLibrary();
  } else {
    goHome.fn(goHome.ctx);
  }
  return true;
}

}  // namespace ReaderUtils
