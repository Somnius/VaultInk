#pragma once

#include <Epub.h>
#include <Epub/FootnoteEntry.h>
#include <Epub/PageLink.h>
#include <Epub/Section.h>
#include <Gestures.h>
#include <ScrollView.h>

#include <atomic>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "BookmarkEntry.h"
#include "ChapterPosition.h"
#include "ClipSelectionActivity.h"
#include "EpubReaderMenuActivity.h"
#include "FormatFeatures.h"
#include "LinkNoteTitle.h"
#include "ProgressMapper.h"
#include "ReaderActivity.h"
#include "ReaderToolbarUi.h"
#include "SearchSession.h"
#include "components/OptionPopup.h"

namespace linkupdate {
struct Plan;
}
class PageLine;

class EpubReaderActivity final : public ReaderActivity {
  std::shared_ptr<Epub> epub;
  std::unique_ptr<Section> section = nullptr;
  int currentSpineIndex = 0;
  int nextPageNumber = 0;
  std::optional<uint16_t> pendingPageJump;
  std::string pendingAnchor;
  int cachedSpineIndex = 0;
  int cachedChapterTotalPageCount = 0;
  std::optional<uint32_t> cachedVisibleTextOffset;
  std::optional<uint32_t> currentPageVisibleOffset;
  std::optional<uint32_t> pendingOffsetJump;
  unsigned long lastPageTurnTime = 0UL;
  unsigned long pageTurnDuration = 0UL;
  int8_t pendingManualTurn = 0;
  bool pendingManualTurnTouch = false;
  bool pendingPercentJump = false;
  float pendingSpineProgress = 0.0f;
  bool pendingScreenshot = false;
  bool pendingSyncSaveError = false;
  uint8_t pageLoadRetryCount = 0;
  static constexpr uint8_t MAX_PAGE_LOAD_RETRIES = 3;
  bool skipNextButtonCheck = false;
  bool automaticPageTurnActive = false;
  bool showBookmarkMessage = false;
  bool showDictionaryMessage = false;
  unsigned long dictionaryMessageTime = 0UL;
  bool showFontDamagedMessage = false;
  unsigned long fontDamagedMessageTime = 0UL;
  bool showClippingMessage = false;
  StrId clippingMessage = StrId::STR_CLIPPING_SAVED;
  unsigned long clippingMessageTime = 0UL;
  bool currentPageBookmarked = false;
  int idlePrewarmSpine = -1;
  int idlePrewarmPage = -1;
  unsigned long lastRenderCompleteMs = 0;
  bool bookmarkRemoved = false;
  std::vector<BookmarkEntry> cachedBookmarks;
  bool bookmarksLoaded = false;  // false: the card has a bookmark file that could not be read
  bool recentsEntryRemoved = false;
  unsigned long bookmarkMessageTime = 0UL;
  bool pendingReadFolderMove = false;

  // Toolbar reader menu (SETTINGS.readerMenuStyle == READER_MENU_TOOLBAR): drawn
  // over the page instead of pushing the full-screen list menu. Select opens the
  // Toolbar; its tools open the Contents/Text/More bottom-sheet panels.
  enum class Overlay { None, Toolbar, Contents, Text, More };
  Overlay overlay = Overlay::None;
  int focusedTool = 0;  // toolbar tool focus: 0=Contents, 1=Text, 2=More
  int panelIndex = 0;   // selected row within the active panel
  // Panel list navigation: a tap steps one row, a hold jumps PANEL_HOLD_STEP rows in one go
  // (a contents list runs to hundreds of chapters). One jump per hold, not a repeat -- every
  // step repaints the panel, so repeating is bounded by the e-ink refresh anyway and reads as
  // sluggish. True once a hold has jumped, so the release that ends it is swallowed.
  static constexpr unsigned long PANEL_HOLD_MS = 1500;
  static constexpr int PANEL_HOLD_STEP = 10;
  static constexpr unsigned long PANEL_HIDE_HOLD_MS = 1000;  // Confirm held on a chapter: hidden flows
  bool panelHoldJumped = false;
  // Whether the panel draws its cursor row. Button boards always do; touch
  // boards only once a button has moved it, so a tapped row is not left inverted.
  bool panelCursorShown = false;
  // FreeInkUI chrome + tap targets for the overlay; created when it opens,
  // released when it closes.
  std::unique_ptr<ReaderToolbarUi> toolbarUi;
  // Modal option picker over the panel (same component the Settings screens
  // use), for enum rows: font size / line spacing / alignment / orientation /
  // auto page turn. Toggle rows stay one-tap toggles, as in Settings.
  OptionPopup overlayPopup;
  // Set when a pick opened another picker (Typography Engine's list of seven, then one setting's choices): the first
  // one has to be erased before the second is drawn.
  bool overlayPopupReplaced = false;
  // True while a clean-page snapshot (renderer.storeBwBuffer) backs the open
  // overlay, letting panel->toolbar steps restore the page without a full
  // re-render. Discarded on close / whenever the page under the overlay changes.
  bool overlayPageStored = false;
  // A background build step lent the framebuffer: it came back white while the panel still shows the
  // page. Until renderBook() redraws, nothing may be painted straight onto it. Set by the loop task,
  // cleared by the render task.
  std::atomic<bool> pageBufferStale{false};
  // True while a deferred overlay chrome refresh (pushOverlayRefresh) may still
  // be running on the panel. settleOverlayRefresh() must run before the
  // framebuffer is touched or another differential refresh is pushed.
  bool overlayRefreshPending = false;
  void pushOverlayRefresh();
  void settleOverlayRefresh();
  int autoTurnOption = 0;  // current auto page-turn rate index (More panel)
  std::vector<EpubReaderMenuActivity::MenuItem> moreItems;
  bool pdfStyledLoaded = true;  // the Style setting the PDF's text was last built with (kos25k #29)
  std::vector<int> textRows;    // the Text panel's rows, in the reader's own order (kos25k #15)

  // Scroll mode (Settings > Reader > Continuous scrolling, kos25k #30, lib/ScrollView). The page cache stays as
  // it is; the screen shows a view that starts at row scrollRow of section->currentPage and runs on into the
  // pages after it. Everything that goes by page (progress, bookmarks, KOReader sync, the book map, hidden
  // chapters) sees section->currentPage: the page that holds the view's top line. A scroll stops at the
  // chapter's end, as a page turn does; the next step opens the next chapter.
  bool scrollModeActive() const;
  // Builds the view for this draw as one Page (lines moved to their place on screen), after applying the
  // queued scroll. nullptr: draw the plain page instead; scrollBuildError says when that was a failed build.
  std::unique_ptr<Page> composeScrollView(const ReaderRenderSpec& spec, int viewHeight);
  bool scrollBuildThrough(int page, const ReaderRenderSpec& spec);
  void resetScrollView();
  void saveScrollRow();
  bool chapterHasClippings() const;
  uint16_t clippingWordCount(const PageLine& line, int fontId) const;
  int scrollRow = 0;                  // the view's top row in section->currentPage
  int scrollAnchorSpine = -1;         // the chapter and page scrollRow belongs to: after any jump the page differs
  int scrollAnchorPage = -1;          // and the view starts at the new page's top
  std::atomic<int> pendingScroll{0};  // steps queued by pageTurn() for the next draw (+ = forward)
  std::atomic<int> pendingScrollPixels{0};    // a swipe's length for that scroll, 0 = the Scroll step setting
  int pendingTurnPixels = 0;                  // the same, held with a turn that waits for the turn guard
  int scrollEndOfSpine = -1;                  // going back into this chapter: open it on its last screen
  std::atomic<bool> scrollEndVisible{false};  // the view drawn last shows the chapter's last line
  enum class ScrollBuildError : uint8_t { None, Failed, Refused };
  ScrollBuildError scrollBuildError = ScrollBuildError::None;
  bool scrollLoadFailed = false;
  // Rows of the chapter's pages seen so far (a page load each), dropped with the section.
  std::map<int, std::vector<scrollview::Row>> scrollRowsCache;
  // The view on screen: which page each part came from (a long press is given to its page), and for every
  // element of the composed Page its page and the index of its first word there (highlights go by both).
  struct ScrollSegment {
    int page;
    int yShift;
    int top;
    int bottom;
  };
  std::vector<ScrollSegment> scrollSegments;
  std::vector<uint16_t> scrollElementPage;
  std::vector<uint16_t> scrollElementWordStart;
  // <cache>/scroll.bin: chapter, page and row (u16 LE each), so a book reopens on the same line.
  int scrollSavedSpine = -1;
  int scrollSavedPage = -1;
  int scrollSavedRow = -1;
  bool scrollFileExists = false;

  // Footnote support
  std::vector<FootnoteEntry> currentPageFootnotes;
  std::vector<PageLink> currentPageLinks;
  int currentPageLinkMarginLeft = 0;
  int currentPageLinkMarginTop = 0;
  struct SavedPosition {
    int spineIndex;
    int pageNumber;
  };
  static constexpr int MAX_FOOTNOTE_DEPTH = 3;
  SavedPosition savedPositions[MAX_FOOTNOTE_DEPTH] = {};
  int footnoteDepth = 0;
  // The back-stack outlives the reader (sleep, home) in links.bin so Back
  // still returns to where a followed link was tapped.
  void saveLinkStack() const;
  void loadLinkStack();

  uint16_t buildViewportWidth = 0;
  uint16_t buildViewportHeight = 0;
  bool partialRebuildStartFailed = false;

  int lastSavedSpineIndex = -1;
  int lastSavedPage = -1;
  int lastSavedPageCount = -1;

  static constexpr int BUILD_PAGES_PER_CHUNK = 8;
  static constexpr int BACKGROUND_BUILD_PAGES_PER_TICK = 2;
  static constexpr size_t BACKGROUND_BUILD_MIN_FREE_HEAP = 32 * 1024;
  static constexpr size_t BACKGROUND_BUILD_MIN_MAX_ALLOC = 16 * 1024;
  // Requires the render lock; heap admission is checked separately by the build tick.
  bool backgroundBuildWanted() const;
  bool buildTickHeapGate();
  bool buildHeapPaused = false;
  // One bounded build step on the loop task, in a frame whose input did nothing. Lays out about
  // BACKGROUND_BUILD_PAGES_PER_TICK pages (one 1 KB parse step may add more) and hands the loop
  // back as soon as a button is down, so a short press is seen before more pages are built.
  void backgroundBuildTick();
  bool anyButtonPressed() const;
  // A background build failed in this spine. The error would likely recur, so from then on the
  // spine is built only as far as the reader goes; pages from earlier build steps stay readable.
  int backgroundBuildFailedSpine = -1;
  // Bluetooth page turner: every chapter build stops the radio until the chapter is built and its
  // page is shown. False: the radio still holds or is taking the heap, and the build must not run.
  std::atomic<bool> radioReleasedForBuild{false};
  bool makeRoomForChapterBuild();
  static constexpr uint32_t BUILD_ROOM_WAIT_MS = 5000;
  static constexpr uint32_t BUILD_ROOM_STEP_MS = 50;
  bool inputOverPage() const override {
    return overlay != Overlay::None || quickMenuPopup.isActive() || ReaderActivity::inputOverPage();
  }
  // "Connecting Bluetooth…" or "Bluetooth failed" in place of the status bar title.
  mutable LinkNoteTitle linkNoteTitle;
  static constexpr size_t RENDER_MIN_FREE_HEAP = 24 * 1024;
  static constexpr int PARTIAL_REBUILD_START_MARGIN = 15;
  static constexpr int BUILD_POPUP_PAGE_THRESHOLD = 20;
  static constexpr size_t BUILD_POPUP_BYTE_THRESHOLD = 96 * 1024;
  static constexpr unsigned long BUILD_POPUP_DEADLINE_MS = 1000;
  bool buildPopupPending = false;
  void showBuildPopup(GfxRenderer& renderer, int& pagesUntilFullRefresh);
  bool applyDeferredReposition();
  void clearDeferredReposition();
  void rememberCurrentContentOffset();
  bool saveProgress(int spineIndex, int currentPage, int pageCount);
  // Notes (Phase 4a): tick a task box, new / rename / delete the note.
  void reopenNote(const std::string& path);
  void goHome();
  void toggleTask(const std::string& href);
  void askNoteTitle(bool rename);
  void confirmDeleteNote();
  void askUpdateLinks(const std::shared_ptr<linkupdate::Plan>& links, const std::string& oldPath,
                      const std::string& newPath);
  void jumpToPercent(int percent);
  void jumpToBookFraction(float fraction);  // like jumpToPercent, to a share of the book
  void openGoToPage();
  bool hasBookMap() const;
  void openBookMap();
  bool locateBookSize(size_t targetSize, int& targetSpineIndex);
  void toggleChapterHidden(int tocIndex);  // hidden flows, from the Contents panel
  void beginRandomPeek();
  void onReaderMenuConfirm(EpubReaderMenuActivity::MenuAction action);
  // A menu action that needs the page while the page is being laid out again. The render task drops it when that fails.
  std::atomic<bool> menuActionWaiting{false};
  EpubReaderMenuActivity::MenuAction waitingMenuAction = EpubReaderMenuActivity::MenuAction::TOGGLE_BOOKMARK;
  int currentTocIndex() const;
  // Live section position, or the values cached before a child screen
  // released the section.
  ChapterPosition chapterPosition() const;
  int bookPercentFor(const ChapterPosition& position) const;
  void openReaderMenu();
  // Toolbar reader menu (see Overlay above).
  bool usesToolbarMenu() const;
  void openOverlay(Overlay target);
  void closeOverlayToPage();
  void discardOverlayPage();
  void handleOverlayInput();
  void renderOverlay();
  std::string currentChapterTitle() const;
  // What the open book's format can use (FormatFeatures.h): the menus leave out the rest.
  formatfeatures::BookKind bookKind() const { return formatfeatures::bookKind(bookPath); }
  bool contentsShown() const { return epub && formatfeatures::showContents(epub->getTocItemsCount()); }
  int firstTool() const { return contentsShown() ? 0 : 1; }
  int stepTool(int tool, int step) const;
  // Text panel rows (font, size, line spacing, alignment, focus reading).
  void buildTextRows();
  int textRowAt(int index) const;
  std::string textRowName(int row) const;
  std::string textRowValue(int row) const;
  void showTextRowPopup(int row);
  // Persist + re-paginate + re-render under the open panel (live preview).
  void applyTextSettingLive();
  void paintOverlayPopup();
  // Persist the reader text settings, (re)load the selected SD font, and
  // re-paginate the current chapter so changes apply without re-opening the book.
  void applyReaderTextSettings();
  // More panel rows.
  void buildMoreActions();
  std::string moreRowName(int row) const;
  std::string moreRowValue(int row) const;
  void activateMoreRow(int row);
  // Reading presets (kos25k #12) from the More panel: a popup with Save preset and the ten slots; picking a
  // slot applies it live. Save asks for the slot, then the name on the keyboard screen.
  void showReadingPresetsPopup();
  void saveReadingPresetFromReader(int slot);
  // Reader gestures (Settings > Reader > Gestures, lib/Gestures). runReaderAction does what a gesture slot or a
  // Quick Menu row asks for, through the code the reader menu and the toolbar already use; false when the action
  // is nothing to do. The Quick Menu is a list popup drawn over the page (renderBook paints it); a row picked
  // there runs on the next loop pass, once the popup has let go of the input.
  bool runReaderAction(gestures::Action action);
  void showQuickMenu();
  OptionPopup quickMenuPopup;
  gestures::Action pendingQuickAction = gestures::None;
  void openFootnoteSelect(bool reopenMenuOnCancel);
  void openDictionaryWordSelect();
  void startClipSelection(int initialX = -1, int initialY = -1,
                          ClipSelectionActivity::Mode mode = ClipSelectionActivity::Mode::Clip);
  int clippingAtPoint(const Page& page, int x, int y) const;
  void openClippings();
  void applyProgressChange(const ProgressChangeResult& progress);
  bool launchKOReaderSync();
  // Leaves the book for the Wikipedia lookup of `text` (Wi-Fi on the user's tap); it comes back
  // through the silent restart, like KOReader sync.
  void launchWikipediaLookup(std::string text);
  // The same for the online translation of `text` (lib/Translate): from the book's language into the menu
  // language. What is sent, and the question asked before the first use, are TranslateLookupActivity's.
  void launchTranslateLookup(std::string text);
  // Highlight exports: the vault note as before, or the choice of where to send when Readwise or Memos is set up.
  void exportClippingsToVault();
  void showExportChoice();
  void launchSendHighlights(uint8_t destination);
  // Search in a book (kos25k #24): hits stay on, highlighted, with a bar to step through them.
  struct SearchBar {
    int top = 0, height = 0;
    int prevX = 0, nextX = 0, backX = 0, button = 0;  // left edge of each touch zone, button width
    int backZoneX = 0;                                // the return arrow's touch zone starts here
    int prevCx = 0, nextCx = 0;                       // where the two chevrons are drawn
    int labelX = 0, labelWidth = 0;
  };
  SearchBar searchBarLayout() const;
  void drawSearchBar() const;
  void drawSearchHighlights(const Page& page, int fontId, int orientedMarginTop, int orientedMarginLeft) const;
  bool handleSearchInput();
  void searchStep(int delta);
  void searchReturn();
  void searchStay();
  void setSearchActive(bool active);
  SearchSession search;
  unsigned long confirmLongPressThreshold() const;
  void toggleAutoPageTurn(uint8_t selectedPageTurnOption);
  void loadCachedBookmarks();
  // Marks or unmarks the page. False: nothing changed (a message says when the file was the reason).
  bool addBookmark();
  void updateBookmarkFlag();

  void navigateToHref(const std::string& href, bool savePosition = false);
  void restoreSavedPosition();

  void renderContents(std::unique_ptr<Page> page, int orientedMarginTop, int orientedMarginRight,
                      int orientedMarginBottom, int orientedMarginLeft);
  void drawClippingHighlights(const Page& page, int fontId, int orientedMarginTop, int orientedMarginLeft) const;
  void renderStatusBar() const;
  bool bookPageScale(float chapterPages, float& first, float& scale) const;
  int bookPageNumber(float bookFraction, float chapterPages) const;
  void applyOrientation(uint8_t orientation);
  void applyInitialOrientation() override;
  // The orientation the current layout was built for. The control center's
  // orientation tile can move SETTINGS.orientation while this reader sits on
  // the activity stack, and Pop restores it without onEnter(), so the drift has
  // to be noticed here rather than assumed away.
  uint8_t appliedOrientation = 0;
  uint8_t appliedPaper = 0;  // background of the page last drawn
  uint8_t appliedContrast = 100;
  // A Markdown note (opened from a vault or Files): the menu offers backlinks.
  bool hasOpenMenu() const override {
    return overlay != Overlay::None || overlayPopup.isActive() || quickMenuPopup.isActive();
  }
  // Quick settings pulled down over the toolbar or one of its panels (kos25k #15).
  bool closeMenuForPanel() override;
  bool isVaultNote() const {
    return bookPath.size() > 3 && (bookPath.compare(bookPath.size() - 3, 3, ".md") == 0 ||
                                   bookPath.compare(bookPath.size() - 3, 3, ".MD") == 0);
  }

  // Modal shown when a protected book refuses to open (loan expired /
  // date unverified); OK exits, "Sync time" (when offered) verifies the
  // clock over Wi-Fi and reopens the book.
  OptionPopup loadFailurePopup;
  // Protection error captured by loadBook() for handleLoadFailure(); the
  // failed Epub itself does not outlive loadBook().
  std::string loadProtectionError;

  bool loadBook() override;
  bool handleLoadFailure() override;
  // Wi-Fi join + SNTP for a loan whose date could not be verified, then a
  // clean re-open of the book.
  void beginLoanTimeSync();
  std::string getBookTitle() const override { return epub ? epub->getTitle() : ""; }
  std::string getBookAuthor() const override { return epub ? epub->getAuthor() : ""; }
  std::string getBookThumbBmpPath() const override { return epub ? epub->getThumbBmpPath() : ""; }
  int getProgressBasisPoints() const override;
  void renderBook() override;
  void onEndOfBookRendered() override;

 public:
  explicit EpubReaderActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string bookPath,
                              bool allowFastInitialRefresh)
      : ReaderActivity("EpubReader", renderer, mappedInput, std::move(bookPath), allowFastInitialRefresh) {}
  ~EpubReaderActivity() override;

  void loop() override;
  void render(RenderLock&& lock) override;

  bool pageTurn(bool isForward) override;
  bool skipPages(int amount) override;
  bool remoteShortcut(bool readerMenu) override;
  bool remoteAction(uint8_t gestureAction) override;
  bool isAtEndOfBook() const override;
  void onReturnFromEndOfBook() override;

  bool skipLoopDelay() override;

  ScreenshotInfo getScreenshotInfo() const override;
  CrossPointPosition getCurrentPosition() const;
};
