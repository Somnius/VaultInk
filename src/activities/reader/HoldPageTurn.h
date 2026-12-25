#pragma once

#include <cstdint>

// Pages that keep turning while a page button is held (Long-Press Button Behavior: Turn Pages, kos25k #43).
// The press turns the first page; this gives the turns after it. No Arduino here: host-tested (test/hold_page_turn).
class HoldPageTurn {
 public:
  static constexpr uint32_t START_MS = 500;  // held this long before the first repeat, as in the menus (#35)

  struct Buttons {
    bool prevPressed = false;  // went down in this frame
    bool nextPressed = false;
    bool prevHeld = false;  // is down now
    bool nextHeld = false;
    uint32_t heldMs = 0;  // how long the button has been down
  };

  // -1 previous page, 1 next page, 0 nothing. `busy`: a page is still being drawn; that turn is left out, not queued,
  // so the pages stop as soon as the button is let go. Only a press seen here starts a run: a button that was already
  // down when the book opened, or went down under a menu, never does.
  int update(const Buttons& b, const uint32_t now, const uint32_t intervalMs, const bool busy) {
    if (b.prevPressed || b.nextPressed) {
      direction = b.prevPressed == b.nextPressed ? 0 : (b.nextPressed ? 1 : -1);
      pressedAt = lastTurn = now;
      run = runs;
      return 0;
    }
    if (direction == 0) return 0;
    const bool held = direction > 0 ? b.nextHeld && !b.prevHeld : b.prevHeld && !b.nextHeld;
    // Held for less than the time since our press: it was let go and pressed again while nobody asked here.
    if (!held || run != runs || b.heldMs + SLACK_MS < now - pressedAt) {
      direction = 0;
      return 0;
    }
    if (busy || now - pressedAt < START_MS || now - lastTurn < intervalMs) return 0;
    lastTurn = lastRepeat = now;
    return direction;
  }

  void stop() { direction = 0; }

  // Ends any run from outside the reader: the button belongs to something else now (the screenshot combo).
  static void cancelAll() { ++runs; }

  // Pages are being turned by a held button right now. A held button sends no events, so without this the main loop
  // would drop to its idle CPU speed after 3 s. It runs out by itself: nothing has to be reset when a book closes.
  // cppcheck-suppress knownConditionTrueFalse ; update() sets lastRepeat, in another file
  static bool running(const uint32_t now) { return lastRepeat != 0 && now - lastRepeat < RUNNING_MS; }

 private:
  static constexpr uint32_t SLACK_MS = 100;
  static constexpr uint32_t RUNNING_MS = 2000;  // longer than the longest interval and a page draw
  static inline uint32_t lastRepeat = 0;        // main loop only
  static inline uint32_t runs = 0;              // raised by cancelAll(); main loop only
  uint32_t run = 0;
  int8_t direction = 0;
  uint32_t pressedAt = 0;
  uint32_t lastTurn = 0;
};
