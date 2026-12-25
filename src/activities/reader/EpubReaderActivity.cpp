#include "EpubReaderActivity.h"

#include <BlePageTurner.h>
#include <BookMap.h>
#include <Epub/Page.h>
#include <Epub/blocks/TextBlock.h>
#include <FontCacheManager.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <HalFrontlight.h>
#include <HalGPIO.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>
#include <ScrollView.h>
#include <Translate.h>
#include <TrustedTime.h>
#include <Txt.h>
#include <TxtToHtml.h>
#include <VaultHome.h>
#include <VaultLink.h>
#include <VaultPaths.h>
#include <VaultSdFs.h>
#include <WiFi.h>
#include <Wikipedia.h>
#include <WordSearch.h>
#include <esp_system.h>

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <limits>

#include "../../util/BookmarkFile.h"
#include "BookmarkEntry.h"
#include "BookmarkJump.h"
#include "ChapterBuildGate.h"
#include "ClipSelectionActivity.h"
#include "ClippingStore.h"
#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "DictionaryWordSelectActivity.h"
#include "EpubReaderBookMapActivity.h"
#include "EpubReaderBookmarksActivity.h"
#include "EpubReaderChapterSelectionActivity.h"
#include "EpubReaderClippingListActivity.h"
#include "EpubReaderFootnoteSelectActivity.h"
#include "EpubReaderPercentSelectionActivity.h"
#include "EpubReaderUtils.h"
#include "EpubSearchActivity.h"
#include "FavouritesStore.h"
#include "HighlightExportStore.h"
#include "KOReaderCredentialStore.h"
#include "KOReaderSyncActivity.h"
#include "MappedInputManager.h"
#include "ProgressMapper.h"
#include "QrDisplayActivity.h"
#include "ReaderActivity.h"
#include "ReaderFontSizes.h"
#include "ReaderToolbarUi.h"
#include "ReaderUtils.h"
#include "ReadingPresetsStore.h"
#include "RecentBooksStore.h"
#include "SdCardFont.h"
#include "SdCardFontSystem.h"
#include "SendHighlightsActivity.h"
#include "SilentRestart.h"
#include "TextPanelRows.h"
#include "TranslateLookupActivity.h"
#include "WikipediaLookupActivity.h"
#include "activities/network/WifiSelectionActivity.h"
#include "activities/settings/ReadingPresetsActivity.h"
#include "activities/settings/TextSettingsActivity.h"
#include "activities/settings/TypographyEngineOptions.h"
#include "activities/util/ConfirmationActivity.h"
#include "activities/util/FrontlightPanelActivity.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "activities/vault/CardReviewActivity.h"
#include "activities/vault/NoteEditorActivity.h"
#include "activities/vault/VaultSearchActivity.h"
#include "clippings/ClippingText.h"
#include "clippings/ClippingsManager.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "util/BookPageNumber.h"
#include "util/BookProgress.h"
#include "util/BookmarkUtil.h"
#include "util/ButtonNavigator.h"
#include "util/CardsDevice.h"
#include "util/ClippingExport.h"
#include "util/GestureLabels.h"
#include "util/LineSpacing.h"
#include "util/LinkUpdate.h"
#include "util/MenuLayout.h"
#include "util/PaperTexture.h"
#include "util/RandomPage.h"
#include "util/ScreenshotUtil.h"
#include "util/TextOptions.h"
#include "util/VaultEdit.h"
#include "util/VaultFiles.h"
#include "util/VaultNavigation.h"

namespace {
// The X4 Pro and X4 Classic carry the X4's panel but sit outside isXteinkDevice()
// (that helper also gates power management). Overlay refresh choices are per-panel:
// this family runs the grayscale anti-aliasing pass, so chrome painted over a
// fresh page needs the HALF ghost-cleanup and closing re-renders the page.
bool xteinkClassPanel() {
  return gpio.isXteinkDevice() || BoardConfig::isX4Pro() || BoardConfig::isX4Classic() || BoardConfig::isEegoA4();
}

constexpr int PAGE_TURN_RATES[] = {1, 1, 3, 6, 12};
constexpr float bookmarkProgressEpsilon = 0.0001f;
constexpr int CLIP_SELECTION_PAGE_WINDOW = 3;

// Word i's font: headings and CSS font-size runs can differ from the section font.
int clippingWordFont(const GfxRenderer& renderer, const int fontId, const TextBlock& block, const uint16_t i) {
  return TextBlock::renderFontId(renderer, block.wordFontId(i, fontId), fontId);
}

Rect clippingWordRect(const GfxRenderer& renderer, const int fontId, const PageLine& line, const uint16_t i,
                      const int top, const int left, const int wordWidth) {
  const auto& block = line.getBlock();
  const int wordFont = clippingWordFont(renderer, fontId, *block, i);
  const char* text = block->wordText(i);
  const auto style = static_cast<EpdFontFamily::Style>(block->wordStyle(i) & ~EpdFontFamily::UNDERLINE);
  const int skipX =
      clippingText::hasEmSpacePrefix(text) ? renderer.getTextAdvanceX(wordFont, "\xe2\x80\x83", style) : 0;
  int width = wordWidth - skipX;
  if (i + 1 < block->wordCount() && block->wordXpos(i + 1) > block->wordXpos(i)) {
    width = std::min(width, static_cast<int>(block->wordXpos(i + 1) - block->wordXpos(i) - skipX));
  }
  const int lineFont = TextBlock::renderFontId(renderer, block->blockFontId(fontId), fontId);
  return Rect{left + line.xPos + block->wordXpos(i) + skipX,
              top + line.yPos + block->getRubyShift(renderer.getFontAscenderSize(lineFont)) +
                  block->wordYOffset(renderer, fontId, i),
              width, renderer.getLineHeight(wordFont)};
}

int clampPercent(int percent) {
  if (percent < 0) {
    return 0;
  }
  if (percent > 100) {
    return 100;
  }
  return percent;
}

constexpr char READ_FOLDER[] = "/read";

bool isInReadFolder(const std::string& path) {
  constexpr size_t n = sizeof(READ_FOLDER) - 1;
  return path.size() > n && path.compare(0, n, READ_FOLDER) == 0 && path[n] == '/';
}

struct ProgressRange {
  float start;
  float end;
};

ProgressRange getPageProgressRange(const std::shared_ptr<Epub>& epub, const int spineIndex, const int page,
                                   const int pageCount) {
  if (pageCount <= 1) {
    return {epub->calculateProgress(spineIndex, 0.0f), epub->calculateProgress(spineIndex, 1.0f)};
  }

  const float step = 1.0f / static_cast<float>(pageCount - 1);
  const float anchor = std::clamp(static_cast<float>(page) * step, 0.0f, 1.0f);
  const float start = std::max(0.0f, anchor - (step * 0.5f));
  const float end = std::min(1.0f, anchor + (step * 0.5f));
  return {epub->calculateProgress(spineIndex, start), epub->calculateProgress(spineIndex, end)};
}

bool bookmarkMatchesProgress(const BookmarkEntry& bookmark, const int spineIndex, const int page, const int pageCount,
                             const ProgressRange& pageRange) {
  if (bookmark.computedSpineIndex == spineIndex && bookmark.computedChapterPageCount == pageCount &&
      bookmark.computedChapterProgress == page) {
    return true;
  }

  const float bookmarkProgress = std::clamp(bookmark.percentage, 0.0f, 1.0f);
  return bookmarkProgress + bookmarkProgressEpsilon >= pageRange.start &&
         bookmarkProgress - bookmarkProgressEpsilon <= pageRange.end;
}

std::string buildReadFolderDestination(const std::string& srcPath) {
  const size_t lastSlash = srcPath.rfind('/');
  const std::string filename = (lastSlash != std::string::npos) ? srcPath.substr(lastSlash + 1) : srcPath;

  Storage.mkdir(READ_FOLDER);
  std::string dstPath = std::string(READ_FOLDER) + "/" + filename;
  if (!Storage.exists(dstPath.c_str())) {
    return dstPath;
  }

  const size_t dotPos = filename.rfind('.');
  const std::string base = (dotPos != std::string::npos) ? filename.substr(0, dotPos) : filename;
  const std::string ext = (dotPos != std::string::npos) ? filename.substr(dotPos) : "";
  int suffix = 2;
  do {
    dstPath = std::string(READ_FOLDER) + "/" + base + " (" + std::to_string(suffix) + ")" + ext;
    suffix++;
  } while (Storage.exists(dstPath.c_str()) && suffix < 100);
  return dstPath;
}

void moveFinishedBookToReadFolder(const std::string& srcPath, const std::string& dstPath,
                                  const std::string& oldCachePath) {
  LOG_INF("ERS", "Moving finished epub: %s -> %s", srcPath.c_str(), dstPath.c_str());
  if (!ClippingStore::moveBook(srcPath, dstPath)) {
    LOG_ERR("ERS", "Failed to move finished book and clippings to '/Read' folder");
    return;
  }

  // Protected-book sidecars travel with the book; a protected book separated
  // from its key no longer opens, so a failed move rolls everything back.
  static constexpr const char* SIDECARS[] = {".key", ".rights"};
  for (size_t i = 0; i < std::size(SIDECARS); i++) {
    const std::string from = srcPath + SIDECARS[i];
    if (!Storage.exists(from.c_str())) continue;
    const std::string to = dstPath + SIDECARS[i];
    if (Storage.rename(from.c_str(), to.c_str())) continue;
    LOG_ERR("ERS", "Failed to move sidecar %s -> %s", from.c_str(), to.c_str());
    for (size_t j = 0; j < i; j++) {
      Storage.rename((dstPath + SIDECARS[j]).c_str(), (srcPath + SIDECARS[j]).c_str());
    }
    if (!Storage.rename(dstPath.c_str(), srcPath.c_str())) {
      LOG_ERR("ERS", "Failed to restore epub after sidecar move failure: %s -> %s", dstPath.c_str(), srcPath.c_str());
    }
    return;
  }

  bool bookmarksMoved = false;
  BookmarkFile::moveFor(srcPath, dstPath, bookmarksMoved);

  const std::string newCachePath = "/.crosspoint/epub_" + std::to_string(std::hash<std::string>{}(dstPath));
  bool cacheMoved = false;
  if (!oldCachePath.empty() && Storage.exists(oldCachePath.c_str())) {
    cacheMoved = Storage.rename(oldCachePath.c_str(), newCachePath.c_str());
    if (!cacheMoved) {
      LOG_ERR("ERS", "Failed to rename cache dir %s -> %s (non-fatal)", oldCachePath.c_str(), newCachePath.c_str());
    }
  }

  RECENT_BOOKS.updatePath(srcPath, dstPath, oldCachePath, cacheMoved ? newCachePath : oldCachePath);
  FAVOURITES.updatePath(srcPath, dstPath);
  if (APP_STATE.openEpubPath == srcPath) {
    APP_STATE.openEpubPath = dstPath;
    APP_STATE.saveToFile();
  }
}

// A button contact is closed right now. Reads the Xteink ADC ladder and power pin only; on other
// boards a press stops the build once the loop has debounced it.
bool buttonContactClosed() { return gpio.rawInputActive(); }

// Rows of the reader menu that do nothing without a laid out page.
bool menuActionNeedsPage(const EpubReaderMenuActivity::MenuAction action) {
  using MA = EpubReaderMenuActivity::MenuAction;
  return action == MA::TOGGLE_BOOKMARK || action == MA::SAVE_CLIPPING || action == MA::DICTIONARY ||
         action == MA::FOOTNOTES || action == MA::GO_TO_PAGE || action == MA::BOOK_MAP || action == MA::DISPLAY_QR;
}

}  // namespace

EpubReaderActivity::~EpubReaderActivity() {
  publishLiveBookProgress(-1);
  ImageBlock::setExtractor(nullptr, nullptr);
  // ActivityManager destroys activities with its RenderLock already held;
  // taking another here self-deadlocks (renderingMutex is non-recursive).
  settleOverlayRefresh();
  discardOverlayPage();  // free the overlay's page snapshot if one is held
  // A radio still stopped for this book's build may start again in the next one.
  if (radioReleasedForBuild.load()) bleturner::afterPaint();

  if (footnoteDepth > 0 && epub) saveLinkStack();

  section.reset();
  CLIPPINGS.unload();
  if (pendingReadFolderMove && epub) {
    const std::string srcPath = epub->getPath();
    const std::string oldCachePath = epub->getCachePath();
    const std::string dstPath = buildReadFolderDestination(srcPath);
    epub.reset();
    moveFinishedBookToReadFolder(srcPath, dstPath, oldCachePath);
  } else {
    epub.reset();
  }
}

bool EpubReaderActivity::loadBook() {
  const bool randomPeek = randompage::take();  // taken first: a book that fails to load must not leave it set
  auto loadedEpub = makeUniqueNoThrow<Epub>(bookPath, "/.crosspoint");
  if (!loadedEpub) {
    LOG_ERR("ERS", "Failed to allocate EPUB object");
    return false;
  }

  const bool uncached = !Storage.exists((loadedEpub->getCachePath() + "/book.bin").c_str());
  if (uncached) {
    disableFastInitialRefresh();
    GUI.drawPopup(renderer, tr(STR_INDEXING));
  }

  bool loaded;
  {
    std::optional<GfxRenderer::FrameBufferLoan> loan;
    if (uncached) loan.emplace(renderer);
    pdfStyledLoaded = SETTINGS.embeddedStyle != 0;
    TxtToHtml::setPdfStyled(pdfStyledLoaded);  // a PDF's text: the style marks show or not (kos25k #29)
    Txt::syncPdfStyle(loadedEpub->getPath(), loadedEpub->getCachePath(), pdfStyledLoaded);
    loaded = loadedEpub->load(true, SETTINGS.embeddedStyle == 0);
  }
  if (!loaded) {
    // Surfaced by handleLoadFailure() as a dialog; loadedEpub dies with this
    // scope, so carry the reason out in a member.
    loadProtectionError = loadedEpub->getProtectionError();
    LOG_ERR("ERS", "Failed to load EPUB%s%s", loadProtectionError.empty() ? "" : ": ", loadProtectionError.c_str());
    return false;
  }
  epub = std::move(loadedEpub);

  ImageBlock::clearRenderFailures();
  ImageBlock::setExtractor(epub.get(), [](void* ctx, const char* src, const char* dest) {
    return static_cast<Epub*>(ctx)->extractItemToFile(src, dest);
  });

  epub->setupCacheDir();
  epub->loadHiddenFlows();  // chapters hidden from the page count (the book's hidden.bin), before any percent is drawn

  HalFile f;
  if (Storage.openFileForRead("ERS", epub->getCachePath() + "/progress.bin", f)) {
    uint8_t data[10];
    int dataSize = f.read(data, sizeof(data));
    if (dataSize == 4 || dataSize == 6 || dataSize == 10) {
      currentSpineIndex = data[0] + (data[1] << 8);
      nextPageNumber = data[2] + (data[3] << 8);
      if (nextPageNumber == UINT16_MAX) {
        LOG_DBG("ERS", "Ignoring stale last-page sentinel from progress cache");
        nextPageNumber = 0;
      }
      cachedSpineIndex = currentSpineIndex;
      LOG_DBG("ERS", "Loaded cache: %d, %d", currentSpineIndex, nextPageNumber);
    }
    if (dataSize == 6) {
      cachedChapterTotalPageCount = data[4] + (data[5] << 8);
    } else if (dataSize == 10) {
      cachedChapterTotalPageCount = data[4] + (data[5] << 8);
      cachedVisibleTextOffset = static_cast<uint32_t>(data[6]) | (static_cast<uint32_t>(data[7]) << 8) |
                                (static_cast<uint32_t>(data[8]) << 16) | (static_cast<uint32_t>(data[9]) << 24);
    }
  }

  // Scroll mode: the row the view started at when the book was last drawn, if it is of the same chapter and page.
  resetScrollView();
  scrollRow = 0;
  scrollAnchorSpine = -1;
  scrollAnchorPage = -1;
  scrollSavedSpine = scrollSavedPage = scrollSavedRow = -1;
  const std::string scrollPath = epub->getCachePath() + "/scroll.bin";
  scrollFileExists = Storage.exists(scrollPath.c_str());
  if (scrollFileExists && SETTINGS.scrollMode) {
    HalFile sf;
    uint8_t d[6];
    if (Storage.openFileForRead("ERS", scrollPath, sf) && sf.read(d, sizeof(d)) == static_cast<int>(sizeof(d))) {
      const int spine = d[0] | (d[1] << 8);
      const int page = d[2] | (d[3] << 8);
      const int row = d[4] | (d[5] << 8);
      if (spine == currentSpineIndex && page == nextPageNumber) {
        scrollRow = row;
        scrollAnchorSpine = spine;
        scrollAnchorPage = page;
        scrollSavedSpine = spine;
        scrollSavedPage = page;
        scrollSavedRow = row;
      }
    }
  }

  if (currentSpineIndex == 0) {
    int textSpineIndex = epub->getSpineIndexForTextReference();
    if (textSpineIndex != 0) {
      currentSpineIndex = textSpineIndex;
      cachedVisibleTextOffset.reset();
      LOG_DBG("ERS", "Opened for first time, navigating to text reference at index %d", textSpineIndex);
    }
  }

  if (randomPeek) {
    skipRecents = true;  // even a book too short to jump in stays off the Home card
    beginRandomPeek();
  }

  loadLinkStack();
  loadCachedBookmarks();
  // Vault notes: keep or reset the note history, and jump to the heading a [[link#heading]] named.
  vaultnav::opened(bookPath);
  if (isVaultNote()) vaultfiles::rememberLastNote(bookPath);
  if (std::string anchor = vaultnav::takeAnchor(); !anchor.empty()) pendingAnchor = std::move(anchor);
  if (!CLIPPINGS.loadForBook(epub->getPath(), epub->getTitle(), epub->getAuthor(), "epub")) {
    LOG_ERR("CLIP", "Failed to load clippings for %s", epub->getPath().c_str());
  }
  return true;
}

ChapterPosition EpubReaderActivity::chapterPosition() const {
  if (section) return {section->currentPage, section->estimatedTotalPages()};
  return {nextPageNumber, cachedChapterTotalPageCount};
}

int EpubReaderActivity::bookPercentFor(const ChapterPosition& position) const {
  if (!epub || epub->getBookSize() == 0 || !position.hasTotal()) return 0;
  // The page index can run past the chapter's estimated total while it is still
  // building, so the fraction is clamped before the cast.
  const float fraction = epub->visibleProgress(currentSpineIndex, position.chapterFraction());
  return static_cast<int>(std::clamp(fraction, 0.0f, 1.0f) * 100.0f + 0.5f);
}

void EpubReaderActivity::openReaderMenu() {
  pendingManualTurn = 0;
  if (usesToolbarMenu()) {
    // Reached from a child activity's result handler (footnotes, bookmarks,
    // go-to-percent... cancelled back to the menu), so the framebuffer holds
    // that screen, not the page: re-render the page and let renderBook() put
    // the toolbar on top. The in-reader fast path is openOverlay().
    overlay = Overlay::Toolbar;
    focusedTool = firstTool();
    panelHoldJumped = false;
    panelCursorShown = !mappedInput.hasTouch();
    if (!toolbarUi) toolbarUi = std::make_unique<ReaderToolbarUi>(renderer);
    toolbarUi->begin();
    discardOverlayPage();
    requestUpdate();
    return;
  }
  // Child screens (chapter list, text settings) release the section to free its
  // pagination buffers; chapterPosition() covers that with the cached position.
  const ChapterPosition position = chapterPosition();
  const int bookProgressPercent = bookPercentFor(position);

  startActivityForResult(
      std::make_unique<EpubReaderMenuActivity>(
          renderer, mappedInput, epub->getTitle(), position.displayPage(), position.totalPages, bookProgressPercent,
          SETTINGS.orientation, !currentPageFootnotes.empty(), !cachedBookmarks.empty(), CLIPPINGS.hasClippings(),
          isVaultNote(), FAVOURITES.contains(epub->getPath()), hasBookMap(), contentsShown()),
      [this](const ActivityResult& result) {
        const auto& menu = std::get<MenuResult>(result.data);

        if (SETTINGS.orientation != menu.orientation) {
          applyOrientation(menu.orientation);
        }

        toggleAutoPageTurn(menu.pageTurnOption);
        if (!result.isCancelled) {
          onReaderMenuConfirm(static_cast<EpubReaderMenuActivity::MenuAction>(menu.action));
        }
      });
}

// Runs on the render task, under its lock, right before every chapter build. The page turner's
// radio holds about 50 KB while it runs, and no heap figure taken before a build tells whether the
// build fits next to it (X3: with the radio up, 55 KB free and a 47 KB block, a 6 KB chapter ran
// out of memory). So the radio stops for every build and starts again once the chapter is built
// and its page is shown. A radio that did not stop within the module's 3 s, or a start still
// settling, usually lets go soon after: the build waits up to BUILD_ROOM_WAIT_MS more, then is
// refused rather than run next to it. The stop finishes on the main loop (the module's tick) and
// the start on its own task; neither needs the render lock this task holds.
bool EpubReaderActivity::makeRoomForChapterBuild() {
  bool asked = false;
  const auto roomMade = [this, &asked] {
    // The first ask stops the radio. A later one asks again only once a start that was still
    // settling has left the radio up.
    if (!radioReleasedForBuild.load() && (!asked || !bleturner::status().starting)) {
      radioReleasedForBuild = bleturner::beforeChapterBuild() != bleturner::BuildRelease::NotHeld;
    }
    asked = true;
    return chapterBuildMayRun(bleturner::status());
  };
  const auto nowMs = [] { return static_cast<uint32_t>(millis()); };
  const auto nap = [](const uint32_t ms) { delay(ms); };
  if (waitForBuildRoom(roomMade, nowMs, nap, BUILD_ROOM_WAIT_MS, BUILD_ROOM_STEP_MS)) return true;
  LOG_ERR("ERS", "Bluetooth radio still holds the heap after %u ms; chapter build refused",
          static_cast<unsigned>(BUILD_ROOM_WAIT_MS));
  return false;
}

bool EpubReaderActivity::buildTickHeapGate() {
  const size_t freeHeap = ESP.getFreeHeap();
  const size_t maxBlock = ESP.getMaxAllocHeap();
  buildHeapPaused = freeHeap < BACKGROUND_BUILD_MIN_FREE_HEAP || maxBlock < BACKGROUND_BUILD_MIN_MAX_ALLOC;
  return !buildHeapPaused;
}

void EpubReaderActivity::showBuildPopup(GfxRenderer& renderer, int& pagesUntilFullRefresh) {
  if (!buildPopupPending || !renderer.hasFrameBuffer()) return;
  GUI.drawPopup(renderer, tr(STR_INDEXING));
  pagesUntilFullRefresh = 1;
  buildPopupPending = false;
}

// Debounced state of every button. Covers the frame between a raw release and its debounced
// release edge, which would otherwise run a build step before the page turn.
bool EpubReaderActivity::anyButtonPressed() const {
  using Button = MappedInputManager::Button;
  for (const Button button :
       {Button::Back, Button::Confirm, Button::Left, Button::Right, Button::Up, Button::Down, Button::Power}) {
    if (mappedInput.isPressed(button)) return true;
  }
  return false;
}

void EpubReaderActivity::backgroundBuildTick() {
  RenderLock lock(RenderLock::Mode::Try);
  // Not under an open toolbar or panel: those repaint straight onto the page in the framebuffer.
  if (!lock.ownsLock() || overlay != Overlay::None || !backgroundBuildWanted()) return;
  // A button is down or a page turn is queued: the next loop frames act on it first.
  if (buttonContactClosed() || anyButtonPressed() || pendingManualTurn != 0 || !buildTickHeapGate()) return;
  // A build step can lend the framebuffer (image probes), which hands it back white while the
  // panel still shows the page; redraw so nothing is later painted over the blank buffer.
  const uint32_t loansBefore = renderer.frameBufferLoanCount();
  const bool built = section->buildSomeMore(BACKGROUND_BUILD_PAGES_PER_TICK, &buttonContactClosed);
  if (renderer.frameBufferLoanCount() != loansBefore) {
    pageBufferStale = true;
    requestUpdate();
  }
  if (!built) {
    LOG_ERR("ERS", "Background section build failed");
    backgroundBuildFailedSpine = currentSpineIndex;
    nextPageNumber = section->currentPage;
    section.reset();
    requestUpdate();
  } else if (section->isBuildComplete() && applyDeferredReposition()) {
    requestUpdate();
  }
}

void EpubReaderActivity::openDictionaryWordSelect() {
  if (SETTINGS.dictionaryName[0] == '\0') {
    showDictionaryMessage = true;
    dictionaryMessageTime = millis();
    requestUpdate();
    return;
  }
  startClipSelection(-1, -1, ClipSelectionActivity::Mode::Lookup);
}

void EpubReaderActivity::startClipSelection(const int initialX, int initialY, const ClipSelectionActivity::Mode mode) {
  if (!section || !epub || section->currentPage < 0 || section->currentPage >= section->pageCount) return;

  int pageNumber = section->currentPage;
  // Scroll mode: the selection screen shows a whole page. A long press goes to the page its line came from,
  // at that line's place in the page; without a touch it is the page of the view's top line.
  if (initialX >= 0 && scrollModeActive() && !scrollSegments.empty()) {
    int viewTop, viewRight, viewBottom, viewLeft;
    renderer.getOrientedViewableTRBL(&viewTop, &viewRight, &viewBottom, &viewLeft);
    const int viewY = initialY - viewTop - SETTINGS.screenMargin;
    const ScrollSegment* hit = nullptr;
    for (const auto& segment : scrollSegments) {
      if (viewY >= segment.top) hit = &segment;
    }
    if (hit && hit->page >= 0 && hit->page < section->pageCount) {
      pageNumber = hit->page;
      initialY -= hit->yShift;
    }
  }
  const uint16_t pageCount = section->pageCount;
  const uint16_t spineIndex = static_cast<uint16_t>(currentSpineIndex);
  std::vector<std::unique_ptr<Page>> pages;
  pages.reserve(CLIP_SELECTION_PAGE_WINDOW);
  for (int pageOffset = 0; pageOffset < CLIP_SELECTION_PAGE_WINDOW && pageNumber + pageOffset < pageCount;
       ++pageOffset) {
    auto page = section->loadPage(pageNumber + pageOffset);
    if (!page) break;
    if (pageOffset == 0 && initialX >= 0 && CLIPPINGS.hasClippings()) {
      RenderLock lock;
      const int clippingIndex = clippingAtPoint(*page, initialX, initialY);
      if (clippingIndex >= 0) {
        const bool removed = CLIPPINGS.removeClippingAt(static_cast<size_t>(clippingIndex));
        if (!removed) LOG_ERR("CLIP", "Failed to delete highlighted clipping %d", clippingIndex);
        clippingMessage = removed ? StrId::STR_CLIPPING_REMOVED : StrId::STR_CLIPPING_DELETE_FAILED;
        showClippingMessage = true;
        clippingMessageTime = millis();
        requestUpdate();
        return;
      }
    }
    pages.push_back(std::move(page));
  }
  if (pages.empty()) {
    LOG_ERR("CLIP", "Failed to load page %d for clipping selection", pageNumber);
    requestUpdate();
    return;
  }

  if (buildViewportWidth == 0 || buildViewportHeight == 0) {
    LOG_ERR("CLIP", "Cannot anchor clipping before the reader viewport is initialized");
    requestUpdate();
    return;
  }
  const uint32_t layoutSignature =
      readerRenderSpecSignature(SETTINGS.readerRenderSpec(buildViewportWidth, buildViewportHeight));

  int marginTop, marginRight, marginBottom, marginLeft;
  renderer.getOrientedViewableTRBL(&marginTop, &marginRight, &marginBottom, &marginLeft);
  marginTop += SETTINGS.screenMargin;
  marginLeft += SETTINGS.screenMargin;

  std::string chapterTitle;
  const int tocIndex = epub->getTocIndexForSpineIndex(currentSpineIndex);
  if (tocIndex >= 0) chapterTitle = epub->getTocItem(tocIndex).title;
  std::string bookTitle = epub->getTitle();
  std::string author = epub->getAuthor();

  auto activity = makeUniqueNoThrow<ClipSelectionActivity>(renderer, mappedInput, std::move(pages), marginLeft,
                                                           marginTop, initialX, initialY, mode);
  if (!activity) {
    LOG_ERR("CLIP", "Failed to allocate clipping selection activity");
    requestUpdate();
    return;
  }
  startActivityForResult(std::move(activity), [this, spineIndex, pageNumber, pageCount, layoutSignature,
                                               bookTitle = std::move(bookTitle), author = std::move(author),
                                               chapterTitle = std::move(chapterTitle)](const ActivityResult& result) {
    if (result.isCancelled) {
      requestUpdate();
      return;
    }
    const auto& clipping = std::get<ClippingResult>(result.data);
    const uint16_t startPage = static_cast<uint16_t>(pageNumber + clipping.startPageOffset);
    const uint16_t endPage = static_cast<uint16_t>(pageNumber + clipping.endPageOffset);
    if (section && currentSpineIndex == spineIndex && endPage < section->pageCount) {
      section->currentPage = endPage;
      currentPageVisibleOffset = section->getVisibleTextOffsetForPage(endPage);
    }
    if (clipping.action == ClippingResult::Action::Bookmark) {
      showBookmarkMessage = addBookmark();
      bookmarkMessageTime = millis();
      requestUpdate();
      return;
    }
    if (clipping.action == ClippingResult::Action::Lookup) {
      auto page = section ? section->loadPage(section->currentPage) : nullptr;
      if (!page) {
        LOG_ERR("CLIP", "Failed to load lookup page");
        requestUpdate();
        return;
      }
      int top, right, bottom, left;
      renderer.getOrientedViewableTRBL(&top, &right, &bottom, &left);
      auto lookup = makeUniqueNoThrow<DictionaryWordSelectActivity>(renderer, mappedInput, std::move(page),
                                                                    left + SETTINGS.screenMargin,
                                                                    top + SETTINGS.screenMargin, clipping.text);
      if (!lookup) {
        LOG_ERR("CLIP", "OOM: dictionary lookup activity");
        requestUpdate();
        return;
      }
      // Offered only when the dictionary has no entry, and only acted on by a tap.
      lookup->setWikipediaHandler([this](std::string text) { launchWikipediaLookup(std::move(text)); });
      lookup->setTranslateHandler([this](std::string text) { launchTranslateLookup(std::move(text)); });
      startActivityForResult(std::move(lookup), [this](const ActivityResult& result) {
        if (!result.isCancelled) openDictionaryWordSelect();
      });
      return;
    }
    const uint16_t paragraphIndex =
        section ? section->getParagraphIndexForPage(startPage).value_or(UINT16_MAX) : UINT16_MAX;
    const auto addResult = CLIPPINGS.addClipping(
        spineIndex, startPage, endPage, pageCount, clipping.startWordIndex, clipping.endWordIndex, clipping.wordCount,
        chapterTitle.c_str(), paragraphIndex, clipping.text, layoutSignature, clipping.startOffset, clipping.endOffset);
    bool exported = false;
    if (addResult == ClippingStore::AddResult::Added) {
      exported = ClippingsManager::saveClipping(bookTitle, author, chapterTitle, startPage + 1, clipping.text);
    }
    clippingMessage = addResult == ClippingStore::AddResult::LimitReached ? StrId::STR_CLIPPING_LIMIT_REACHED
                      : exported                                          ? StrId::STR_CLIPPING_SAVED
                      : addResult == ClippingStore::AddResult::Added      ? StrId::STR_CLIPPING_EXPORT_FAILED
                                                                          : StrId::STR_CLIPPING_FAILED;
    showClippingMessage = true;
    clippingMessageTime = millis();
    requestUpdate();
  });
}

void EpubReaderActivity::openFootnoteSelect(const bool reopenMenuOnCancel) {
  if (!section || currentPageFootnotes.empty()) return;
  if (currentPageFootnotes.size() == 1) {
    navigateToHref(currentPageFootnotes[0].href, true);
    return;
  }

  auto page = section->loadPage(section->currentPage);
  if (!page) return;

  int orientedMarginTop, orientedMarginRight, orientedMarginBottom, orientedMarginLeft;
  renderer.getOrientedViewableTRBL(&orientedMarginTop, &orientedMarginRight, &orientedMarginBottom,
                                   &orientedMarginLeft);
  orientedMarginTop += SETTINGS.screenMargin;
  orientedMarginLeft += SETTINGS.screenMargin;
  auto selector = makeUniqueNoThrow<EpubReaderFootnoteSelectActivity>(renderer, mappedInput, std::move(page),
                                                                      orientedMarginLeft, orientedMarginTop);
  if (!selector) {
    LOG_ERR("ERA", "OOM: EpubReaderFootnoteSelectActivity");
    return;
  }
  startActivityForResult(std::move(selector), [this, reopenMenuOnCancel](const ActivityResult& result) {
    if (result.isCancelled) {
      if (reopenMenuOnCancel) {
        openReaderMenu();
      } else {
        requestUpdate();
      }
      return;
    }
    const auto& footnoteResult = std::get<FootnoteResult>(result.data);
    navigateToHref(footnoteResult.href, true);
    requestUpdate();
  });
}

void EpubReaderActivity::openClippings() {
  if (!CLIPPINGS.hasClippings()) {
    requestUpdate();
    return;
  }
  auto list = makeUniqueNoThrow<EpubReaderClippingListActivity>(renderer, mappedInput);
  if (!list) {
    LOG_ERR("CLIP", "OOM: clipping list");
    return;
  }
  startActivityForResult(std::move(list), [this](const ActivityResult& result) {
    if (!result.isCancelled) {
      if (const auto* progress = std::get_if<ProgressChangeResult>(&result.data)) {
        applyProgressChange(*progress);
        return;
      }
      if (const auto* send = std::get_if<SendHighlightsResult>(&result.data)) {
        launchSendHighlights(send->destination);
        return;
      }
    }
    requestUpdate();
  });
}

void EpubReaderActivity::loop() {
  // A screen change asked for on an earlier pass is still waiting (for the Bluetooth radio to stop): this book is on
  // its way out, and a KOReader sync has already released it.
  if (!activityManager.isForegroundReader()) return;
  if (loadFailurePopup.isActive()) {
    loadFailurePopup.handleInput(mappedInput, [this] { requestUpdate(); });
    return;
  }
  if (!epub) {
    finish();
    return;
  }

  rememberBookOnceRendered();

  // A tilt under a menu drawn over the page must not turn it once the menu closes.
  if (hasOpenMenu()) halTiltSensor.clearPendingEvents();

  // The Quick Menu owns all input while it is up; the row picked there runs on the pass after it closed.
  if (quickMenuPopup.isActive()) {
    quickMenuPopup.handleInput(mappedInput, [this] { requestUpdate(); });
    return;
  }
  if (pendingQuickAction != gestures::None) {
    const gestures::Action picked = pendingQuickAction;
    pendingQuickAction = gestures::None;
    if (runReaderAction(picked)) return;
  }

  // A row of the list menu that needs the page, picked while the page was not laid out.
  if (menuActionWaiting.load()) {
    bool ready = false;
    {
      RenderLock lock(RenderLock::Mode::Try);
      ready = lock.ownsLock() && section;
    }
    if (ready) {
      onReaderMenuConfirm(waitingMenuAction);
      return;
    }
  }

  // The radio stopped for a chapter build: once the render task has let go of the lock, that page
  // is on screen; once the build tick below has finished the chapter, no parser is left alive and
  // the radio may start again.
  if (radioReleasedForBuild.load()) {
    RenderLock lock(RenderLock::Mode::Try);
    if (lock.ownsLock() && !(section && section->isBuilding())) {
      radioReleasedForBuild = false;
      bleturner::afterPaint();
    }
  }

  // The remote linked, or failed to, after the status bar showed its note: paint the page again.
  {
    RenderLock lock(RenderLock::Mode::Try);
    if (lock.ownsLock() && linkNoteTitle.repaint(bleturner::linkNote())) requestUpdate();
  }

  // Someone else turned the screen while this reader was stacked (the control
  // center's orientation tile). Reflow before the next render, or the page
  // would be drawn with a layout built for the previous frame size.
  if (appliedOrientation != SETTINGS.orientation) {
    applyOrientation(SETTINGS.orientation);
    requestUpdate();
    return;
  }
  // Same for the paper tile: the page in the framebuffer has the old background.
  if (appliedPaper != SETTINGS.readingPaper || appliedContrast != SETTINGS.paperContrast) {
    appliedPaper = SETTINGS.readingPaper;
    appliedContrast = SETTINGS.paperContrast;
    pageBufferStale = true;
    overlayPageStored = false;
    requestUpdate();
    return;
  }

  constexpr unsigned long IDLE_PREWARM_DEBOUNCE_MS = 400;
  {
    RenderLock lock(RenderLock::Mode::Try);
    if (lock.ownsLock() && section && !section->isBuilding() && renderer.hasFrameBuffer() &&
        lastRenderCompleteMs != 0 && millis() - lastRenderCompleteMs > IDLE_PREWARM_DEBOUNCE_MS &&
        ESP.getFreeHeap() > RENDER_MIN_FREE_HEAP && ESP.getMaxAllocHeap() > BACKGROUND_BUILD_MIN_MAX_ALLOC &&
        (idlePrewarmSpine != currentSpineIndex || idlePrewarmPage != section->currentPage)) {
      idlePrewarmSpine = currentSpineIndex;
      idlePrewarmPage = section->currentPage;
      const int nextPage = section->currentPage + 1;
      if (nextPage < static_cast<int>(section->pageCount)) {
        if (const auto p = section->loadPage(nextPage)) {
          if (auto* fcm = renderer.getFontCacheManager()) {
            const auto t0 = millis();
            auto scope = fcm->createPrewarmScope();
            p->render(renderer, SETTINGS.getReaderFontId(), 0, 0);
            scope.endScanAndPrewarm();
            LOG_DBG("ERS", "Idle prewarm: page %d in %lums", nextPage, millis() - t0);
          }
        }
      }
    }
  }

  {
    RenderLock lock(RenderLock::Mode::Try);
    // Never next to the radio: once the reader reaches the watermark, the build starts in
    // renderBook(), which stops the radio first.
    if (lock.ownsLock() && section && !section->isBuilding() && section->isPartial() && buildViewportWidth > 0 &&
        !partialRebuildStartFailed && !bleturner::holdsHeap() &&
        section->currentPage + PARTIAL_REBUILD_START_MARGIN >= static_cast<int>(section->pageCount)) {
      const ReaderRenderSpec buildSpec = SETTINGS.readerRenderSpec(buildViewportWidth, buildViewportHeight);
      if (!section->startBuild(buildSpec)) {
        partialRebuildStartFailed = true;
        LOG_ERR("ERS", "Failed to start deferred partial extension build");
      } else {
        LOG_DBG("ERS", "Reader near partial watermark (%d/%d), resuming extension build", section->currentPage,
                section->pageCount);
      }
    }
  }

  const bool atEndOfBook = currentSpineIndex > 0 && currentSpineIndex >= epub->getSpineItemsCount();
  clearEndOfBookOptionsIfNeeded();

  if (SETTINGS.removeReadBooksFromRecents) {
    if (atEndOfBook && !recentsEntryRemoved) {
      recentsEntryRemoved = RECENT_BOOKS.removeByPath(epub->getPath());
    } else if (!atEndOfBook && recentsEntryRemoved) {
      RECENT_BOOKS.addBook(epub->getPath(), epub->getTitle(), epub->getAuthor(), epub->getThumbBmpPath());
      recentsEntryRemoved = false;
    }
  }

  if (atEndOfBook) {
    // Books only: a note, or anything else in a vault, stays there, and of a PDF only the converted text is open.
    const std::string& path = epub->getPath();
    pendingReadFolderMove = SETTINGS.moveFinishedToReadFolder && !isInReadFolder(path) && !isVaultNote() &&
                            !vaultpaths::isUnderVaults(path) && !TxtToHtml::isPdfText(path);
  } else {
    pendingReadFolderMove = false;
  }

  if (handleSearchInput()) return;

  // Touch: with every gesture slot at Default the page-turn zones are decoded as they always were. Once a slot is
  // changed, the gesture table decodes taps and swipes instead: page turns go on as `touch`, anything else is
  // `gestureAction` and runs below, after the link taps.
  const bool rtlBook = ReaderUtils::isRtlBookLanguage(epub->getLanguage());
  const bool customGestures = ReaderUtils::gesturesCustomised(mappedInput);
  ReaderUtils::TouchPageTurn touch{false, false, 0};
  gestures::Action gestureAction = gestures::None;
  if (customGestures) {
    const auto gesture = ReaderUtils::detectTouchGesture(renderer, mappedInput, rtlBook);
    if (gesture.action == gestures::NextPage) {
      touch = {false, true, gesture.heldMs};
    } else if (gesture.action == gestures::PrevPage) {
      touch = {true, false, gesture.heldMs};
    } else {
      gestureAction = gesture.action;
    }
  } else {
    touch = ReaderUtils::detectTouchPageTurn(renderer, mappedInput, rtlBook);
  }
  // Scroll mode: a swipe up or down the page scrolls by its length (a step at least). The edge swipes keep their
  // own meaning (menu, light panel, Home), and a gesture set on swipe up or down in Settings > Gestures wins.
  int swipeScrollPixels = 0;
  if (scrollModeActive() && SETTINGS.touchReaderControls && mappedInput.hasTouch() && !touch.prev && !touch.next &&
      gestureAction == gestures::None && !mappedInput.wasGlobalEdgeSwipe() &&
      !ReaderUtils::isTouchMenuGesture(renderer, mappedInput, false)) {
    int startX = 0;
    int startY = 0;
    int endX = 0;
    int endY = 0;
    const auto dir = mappedInput.wasSwipe(&startX, &startY, &endX, &endY);
    if (dir == MappedInputManager::SwipeDir::Up || dir == MappedInputManager::SwipeDir::Down) {
      // A finger moving up pulls the text up: forward.
      touch = {dir == MappedInputManager::SwipeDir::Down, dir == MappedInputManager::SwipeDir::Up, 0};
      swipeScrollPixels = std::max(1, std::abs(endY - startY));
    }
  }

  if (showBookmarkMessage && (millis() - bookmarkMessageTime) >= ReaderUtils::BOOKMARK_MESSAGE_DURATION_MS) {
    showBookmarkMessage = false;
    requestUpdate();
  }

  if (showDictionaryMessage && (millis() - dictionaryMessageTime) >= ReaderUtils::BOOKMARK_MESSAGE_DURATION_MS) {
    showDictionaryMessage = false;
    requestUpdate();
  }

  if (showFontDamagedMessage && (millis() - fontDamagedMessageTime) >= ReaderUtils::BOOKMARK_MESSAGE_DURATION_MS) {
    showFontDamagedMessage = false;
    requestUpdate();
  }

  // The toolbar reader menu owns all input while shown, ahead of the automatic page turn
  // below: the More panel's rate popup switches automatic turning on and leaves the panel
  // open, so the timer must neither flip the page under it nor eat the panel's next
  // Confirm/Back release.
  if (overlay != Overlay::None) {
    if (usesToolbarMenu()) {
      // Hold the interval at zero elapsed so closing the panel starts a fresh one.
      lastPageTurnTime = millis();
      handleOverlayInput();
      return;
    }
    // The style was switched off while an overlay was up (Settings reached via
    // the More panel); fall back to the clean page.
    overlay = Overlay::None;
    discardOverlayPage();
    requestUpdate();
    return;
  }

  int selectionX = 0;
  int selectionY = 0;
  if (!atEndOfBook && SETTINGS.touchReaderControls && mappedInput.wasScreenLongPress(selectionX, selectionY)) {
    automaticPageTurnActive = false;
    pendingManualTurn = 0;
    startClipSelection(selectionX, selectionY);
    return;
  }

  switch (mappedInput.homeButtonAction()) {
    case HomeButtonAction::ReaderMenu:
    case HomeButtonAction::Bookmark:
    case HomeButtonAction::Sync:
    case HomeButtonAction::Dictionary:
    case HomeButtonAction::Footnotes:
    case HomeButtonAction::CreateClipping:
      automaticPageTurnActive = false;
      break;
    default:
      break;
  }

  if (automaticPageTurnActive) {
    // Any gesture that is not a page turn stops it, as the menu tap always did, and does nothing else.
    const bool touchStopsAutoTurn =
        ReaderUtils::isTouchMenuGesture(renderer, mappedInput, !customGestures) || gestureAction != gestures::None;
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm) ||
        mappedInput.wasReleased(MappedInputManager::Button::Back) || touchStopsAutoTurn) {
      automaticPageTurnActive = false;
      if (touchStopsAutoTurn) haptic_feedback::touchAction();
      requestUpdate();
      return;
    }

    if (!section) {
      requestUpdate();
      return;
    }

    if (RenderLock::peek()) {
      lastPageTurnTime = millis();
      return;
    }

    if ((millis() - lastPageTurnTime) >= pageTurnDuration) {
      const bool succeeded = pageTurn(true);
      notePageTurn(true, succeeded);
      requestUpdate();
      return;
    }
  }

  if (showClippingMessage && (millis() - clippingMessageTime) >= ReaderUtils::BOOKMARK_MESSAGE_DURATION_MS) {
    showClippingMessage = false;
    requestUpdate();
  }

  // While the end-of-book suggestion menu is up it owns Confirm/Back/navigation, so it
  // gets this tick's input first and the long-press shortcuts below stay inert behind it
  // -- a hold there must not drop a bookmark onto the suggestion screen or paint the
  // dictionary word picker over it. Anything the menu does not handle (long-press Back to
  // the file browser, say) still falls through to the regular handlers.
  if (handleEndOfBookMenu()) {
    return;
  }
  const bool endOfBookMenuOpen = endOfBookMenuActive();

  const unsigned long confirmHoldMs = confirmLongPressThreshold();
  // wasLongPressed() suppresses the release that follows it, so leave it unpolled while
  // the end-of-book menu owns Confirm -- otherwise the menu never sees that release.
  const bool confirmLongPressed = !endOfBookMenuOpen && confirmHoldMs != 0 &&
                                  mappedInput.wasLongPressed(MappedInputManager::Button::Confirm, confirmHoldMs);
  const bool confirmReleased = mappedInput.wasReleased(MappedInputManager::Button::Confirm);
  if (confirmLongPressed) {
    switch (SETTINGS.longPressMenuFunction) {
      case CrossPointSettings::LP_MENU_BOOKMARK:
        showBookmarkMessage = addBookmark();
        bookmarkMessageTime = millis();
        requestUpdate();
        break;
      case CrossPointSettings::LP_MENU_KOSYNC:
        if (launchKOReaderSync()) {
          return;
        }
        break;
      case CrossPointSettings::LP_MENU_DICTIONARY:
        openDictionaryWordSelect();
        return;
      case CrossPointSettings::LP_MENU_CREATE_CLIPPING:
        startClipSelection();
        return;
      case CrossPointSettings::LP_MENU_FOOTNOTES:
        if (footnoteDepth > 0) {
          restoreSavedPosition();
        } else {
          openFootnoteSelect(false);
        }
        return;
      case CrossPointSettings::LP_MENU_READER_MENU:
      case CrossPointSettings::LP_MENU_DISABLED:
      default:
        break;
    }
  }

  if (!endOfBookMenuOpen) {
    switch (mappedInput.homeButtonAction()) {
      case HomeButtonAction::Bookmark:
        if (!showBookmarkMessage) {
          showBookmarkMessage = addBookmark();
          bookmarkMessageTime = millis();
          requestUpdate();
        }
        return;
      case HomeButtonAction::Sync:
        launchKOReaderSync();
        return;
      case HomeButtonAction::Dictionary:
        if (!showDictionaryMessage) openDictionaryWordSelect();
        return;
      case HomeButtonAction::CreateClipping:
        startClipSelection();
        return;
      case HomeButtonAction::ReaderMenu:
        if (usesToolbarMenu() && section)
          openOverlay(Overlay::Toolbar);
        else
          openReaderMenu();
        return;
      default:
        break;
    }
  }

  // Link taps take priority over the reader-menu and page-turn zones. Task boxes answer even with
  // touch reader controls off: ticking one is not a page turn.
  if (!atEndOfBook && !currentPageLinks.empty() && mappedInput.hasTouch()) {
    int touchX = 0;
    int touchY = 0;
    if (mappedInput.wasScreenTapped(touchX, touchY)) {
      const auto* link = EpubReaderUtils::linkAtPoint(currentPageLinks, touchX, touchY, currentPageLinkMarginLeft,
                                                      currentPageLinkMarginTop);
      // "[ ]" is narrow: a box also answers a finger up to 48 px to its right or left.
      if (!link) {
        for (const auto& l : currentPageLinks) {
          if (strncmp(l.href, "task:", 5) != 0) continue;
          const int x = touchX - currentPageLinkMarginLeft;
          const int y = touchY - currentPageLinkMarginTop;
          if (x >= l.x - 48 && x < l.x + l.width + 48 && y >= l.y && y < l.y + l.height) {
            link = &l;
            break;
          }
        }
      }
      if (link && strncmp(link->href, "task:", 5) == 0) {
        haptic_feedback::touchAction();
        toggleTask(link->href);
        return;
      }
      if (link && SETTINGS.touchReaderControls) {
        navigateToHref(link->href, true);
        haptic_feedback::touchAction();
        return;
      }
    }
  }

  // With the gesture table in use the centre tap is the table's: only the edge swipes open the menu from here.
  const bool touchMenu =
      ReaderUtils::isTouchMenuGesture(renderer, mappedInput, !customGestures) || gestureAction == gestures::ReaderMenu;
  if (confirmReleased || touchMenu) {
    if (touchMenu) haptic_feedback::touchAction();
    // Toolbar style: the page is on screen and in the framebuffer, so paint the
    // toolbar over it (one refresh) instead of pushing a full-screen menu.
    if (usesToolbarMenu() && section) {
      pendingManualTurn = 0;
      openOverlay(Overlay::Toolbar);
    } else {
      openReaderMenu();
    }
    return;  // no build step before the menu shows
  }

  if (gestureAction != gestures::None && runReaderAction(gestureAction)) {
    haptic_feedback::touchAction();
    return;
  }

  if (footnoteDepth > 0 && mappedInput.wasReleased(MappedInputManager::Button::Back) &&
      mappedInput.getHeldTime() < ReaderUtils::GO_BACK_OR_HOME_MS) {
    restoreSavedPosition();
    return;
  }

  // In a note the left-edge swipe is Back, the same as the reading menu's Back (kos25k #15): the
  // note before it, else its folder. Without this the reader dropped the gesture and the swipe
  // turned to the previous page, so a one-page note opened from a folder could not be left.
  // Books keep the swipe as previous page.
  if (isVaultNote() && mappedInput.wasBackGesture()) {
    if (!vaultnav::goBack()) activityManager.goToFileBrowser(bookPath);
    return;
  }

  // Back in a note opened from a link returns to the note before it.
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) &&
      mappedInput.getHeldTime() < ReaderUtils::GO_BACK_OR_HOME_MS && vaultnav::goBack()) {
    return;
  }

  if (handleBackNavigation()) {
    return;
  }

  if (SETTINGS.shortPwrBtn == CrossPointSettings::SHORT_PWRBTN::CREATE_CLIPPING &&
      mappedInput.wasReleased(MappedInputManager::Button::Power) &&
      !mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    startClipSelection();
    return;
  }

  if ((!endOfBookMenuOpen && mappedInput.homeButtonAction() == HomeButtonAction::Footnotes) ||
      (SETTINGS.shortPwrBtn == CrossPointSettings::SHORT_PWRBTN::FOOTNOTES &&
       mappedInput.wasReleased(MappedInputManager::Button::Power) &&
       !mappedInput.wasReleased(MappedInputManager::Button::Down))) {
    if (footnoteDepth > 0) {
      restoreSavedPosition();
    } else {
      openFootnoteSelect(false);
    }
    return;
  }

  constexpr unsigned long kMinManualTurnGapMs = 200;
  const bool turnGuardActive = RenderLock::peek() || (millis() - lastPageTurnTime) < kMinManualTurnGapMs;
  if (pendingManualTurn != 0 && !turnGuardActive) {
    if (!section) {
      pendingManualTurn = 0;
      return;
    }
    const bool forward = pendingManualTurn > 0;
    pendingManualTurn = 0;
    pendingScrollPixels = pendingTurnPixels;
    pendingTurnPixels = 0;
    const bool succeeded = pageTurn(forward);
    notePageTurn(forward, succeeded);
    if (succeeded && pendingManualTurnTouch) haptic_feedback::touchAction();
    pendingManualTurnTouch = false;
    requestUpdate();
    return;
  }

  auto [prevTriggered, nextTriggered, fromTilt, fromHold] = ReaderUtils::detectPageTurn(mappedInput, holdPageTurn);
  prevTriggered = prevTriggered || touch.prev;
  nextTriggered = nextTriggered || touch.next;
  if (!prevTriggered && !nextTriggered) {
    // Nothing to act on in this frame: build more of the chapter.
    backgroundBuildTick();
    return;
  }

  if (fromHold && isAtEndOfBook()) {  // the run ends here: it must not go on to Home or back into the book
    holdPageTurn.stop();
    return;
  }

  if (handleEndOfBookPageTurn(prevTriggered, nextTriggered)) {
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Power) &&
      mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    return;
  }

  const unsigned long heldMs = (touch.prev || touch.next) ? touch.heldMs : mappedInput.getHeldTime();
  const bool longPress = !fromTilt && heldMs >= ReaderUtils::SKIP_HOLD_MS;
  if (longPress && SETTINGS.longPressButtonBehavior == SETTINGS.CHAPTER_SKIP) {
    const bool succeeded = skipPages(nextTriggered ? 1 : -1);
    notePageTurn(false, succeeded);
    if (succeeded && (touch.prev || touch.next)) haptic_feedback::touchAction(true);
    requestUpdate();
    return;
  }

  if (longPress && SETTINGS.longPressButtonBehavior == SETTINGS.ORIENTATION_CHANGE) {
    const uint8_t newOrientation =
        nextTriggered ? (SETTINGS.orientation - 1 + SETTINGS.ORIENTATION_COUNT) % SETTINGS.ORIENTATION_COUNT
                      : (SETTINGS.orientation + 1) % SETTINGS.ORIENTATION_COUNT;
    applyOrientation(newOrientation);
    if (touch.prev || touch.next) haptic_feedback::touchAction(true);
    requestUpdate();
    return;
  }

  if (!section) {
    requestUpdate();
    return;
  }

  // A held button has its own interval, and HoldPageTurn already left out the turns that came during a draw.
  if (turnGuardActive && !fromHold) {
    pendingManualTurn = prevTriggered ? -1 : 1;
    pendingManualTurnTouch = touch.prev || touch.next;
    pendingTurnPixels = swipeScrollPixels;
    return;
  }

  pendingScrollPixels = swipeScrollPixels;
  const bool succeeded = pageTurn(!prevTriggered);
  notePageTurn(!prevTriggered, succeeded);
  if (fromHold && !succeeded) {  // the start of the book: nothing new to draw
    holdPageTurn.stop();
    return;
  }
  if (succeeded && (touch.prev || touch.next)) haptic_feedback::touchAction();
  requestUpdate();
}

// The chapter that holds byte `targetSize` of the book, and how far into it that is (pendingSpineProgress).
// With hidden chapters the bytes are those of Epub::visibleBookSize() and the answer is never a hidden chapter.
bool EpubReaderActivity::locateBookSize(const size_t targetSize, int& targetSpineIndex) {
  const int spineCount = epub->getSpineItemsCount();
  if (spineCount == 0) return false;

  float visibleFraction = 0.0f;
  if (epub->locateVisibleSize(targetSize, targetSpineIndex, visibleFraction)) {
    pendingSpineProgress = std::clamp(visibleFraction, 0.0f, 1.0f);
    return true;
  }

  targetSpineIndex = spineCount - 1;
  size_t prevCumulative = 0;

  const int found = epub->getSpineIndexForSize(targetSize);
  if (found >= 0) {
    targetSpineIndex = found;
    prevCumulative = (found > 0) ? epub->getCumulativeSpineItemSize(found - 1) : 0;
  }

  const size_t cumulative = epub->getCumulativeSpineItemSize(targetSpineIndex);
  const size_t spineSize = (cumulative > prevCumulative) ? (cumulative - prevCumulative) : 0;
  pendingSpineProgress =
      (spineSize == 0) ? 0.0f : static_cast<float>(targetSize - prevCumulative) / static_cast<float>(spineSize);
  pendingSpineProgress = std::clamp(pendingSpineProgress, 0.0f, 1.0f);
  return true;
}

// Opens on a random page without touching the saved place: the search bar's return arrow goes back to it
// and "stay here" keeps the page (kos25k #15).
void EpubReaderActivity::beginRandomPeek() {
  const size_t bookSize = epub->visibleBookSize();  // a random page is never in a hidden chapter
  if (bookSize < 2) return;
  int spine = 0;
  if (!locateBookSize(randompage::random32() % bookSize, spine)) return;
  search.originSpine = currentSpineIndex;
  search.originPage = nextPageNumber;
  search.originOffset = cachedVisibleTextOffset;
  skipRecents = true;
  setSearchActive(true);
  currentSpineIndex = spine;
  nextPageNumber = 0;
  pendingPercentJump = true;
  cachedVisibleTextOffset.reset();
}

void EpubReaderActivity::jumpToPercent(int percent) {
  if (!epub) return;
  const size_t bookSize = epub->visibleBookSize();
  if (bookSize == 0) return;

  percent = clampPercent(percent);

  size_t targetSize =
      (bookSize / 100) * static_cast<size_t>(percent) + (bookSize % 100) * static_cast<size_t>(percent) / 100;
  if (percent >= 100) targetSize = bookSize - 1;

  int targetSpineIndex = 0;
  if (!locateBookSize(targetSize, targetSpineIndex)) return;

  {
    RenderLock lock;
    clearDeferredReposition();
    currentSpineIndex = targetSpineIndex;
    nextPageNumber = 0;
    pendingPercentJump = true;
    section.reset();
  }
  requestUpdate();
}

void EpubReaderActivity::jumpToBookFraction(const float fraction) {
  if (!epub) return;
  const size_t bookSize = epub->visibleBookSize();
  if (bookSize == 0) return;
  const double clamped = std::clamp(static_cast<double>(fraction), 0.0, 1.0);
  size_t targetSize = static_cast<size_t>(static_cast<double>(bookSize) * clamped);
  if (clamped >= 1.0) targetSize = bookSize - 1;

  int targetSpineIndex = 0;
  if (!locateBookSize(targetSize, targetSpineIndex)) return;

  {
    RenderLock lock;
    clearDeferredReposition();
    currentSpineIndex = targetSpineIndex;
    nextPageNumber = 0;
    pendingPercentJump = true;
    section.reset();
  }
  requestUpdate();
}

void EpubReaderActivity::applyProgressChange(const ProgressChangeResult& sync) {
  if (sync.hasVisibleTextOffset && sync.spineIndex >= 0 && sync.spineIndex < epub->getSpineItemsCount()) {
    RenderLock lock;
    clearDeferredReposition();
    const auto page = section && currentSpineIndex == sync.spineIndex
                          ? section->getPageForVisibleTextOffset(sync.visibleTextOffset)
                          : std::nullopt;
    if (page) {
      section->currentPage = *page;
    } else {
      currentSpineIndex = sync.spineIndex;
      pendingOffsetJump = sync.visibleTextOffset;
      nextPageNumber = std::max(0, sync.page);
      section.reset();
    }
    requestUpdate();
    return;
  }

  int targetSpineIndex = sync.spineIndex;
  int targetPage = sync.page;
  const int activeTotalPages = section ? section->estimatedTotalPages() : 0;
  const bool cachedPageMatchesActiveSection = section && sync.totalPages > 0 && currentSpineIndex == sync.spineIndex &&
                                              sync.page >= 0 && sync.page < sync.totalPages &&
                                              activeTotalPages == sync.totalPages;

  if (!cachedPageMatchesActiveSection && sync.hasSavedProgress) {
    const int totalPages = section ? section->estimatedTotalPages() : cachedChapterTotalPageCount;
    CrossPointPosition fallback =
        ProgressMapper::toCrossPoint(epub, {sync.xpath, sync.percentage}, renderer, currentSpineIndex, totalPages);
    targetSpineIndex = fallback.spineIndex;
    targetPage = fallback.pageNumber;
  }

  RenderLock lock;
  clearDeferredReposition();

  if (currentSpineIndex != targetSpineIndex) {
    currentSpineIndex = targetSpineIndex;
    nextPageNumber = targetPage;
    section.reset();
  } else if (section && section->currentPage != targetPage) {
    const int clampedTargetPage = std::max(0, targetPage);
    section->currentPage = clampedTargetPage;
  } else if (!section) {
    nextPageNumber = targetPage;
  }
  requestUpdate();
}

int EpubReaderActivity::currentTocIndex() const {
  if (!epub) return 0;
  if (section) return std::max(0, section->getTocIndexForPage(section->currentPage));
  // Child screens may have released the section; its saved anchor map remains readable.
  Section cachedSection(epub, currentSpineIndex, renderer);
  return std::max(0, cachedSection.getTocIndexForPage(nextPageNumber));
}

void EpubReaderActivity::onReaderMenuConfirm(EpubReaderMenuActivity::MenuAction action) {
  // Any menu action but the search itself ends the look at the hits: the page it lands on is read normally.
  if (search.active && action != EpubReaderMenuActivity::MenuAction::SEARCH_BOOK) setSearchActive(false);
  // The chapter list, Text settings and a turned screen release the page: lay it out again first, loop() then runs
  // the action. The end-of-book screen has no page to wait for.
  menuActionWaiting = !section && menuActionNeedsPage(action) && !isAtEndOfBook();
  if (menuActionWaiting.load()) {
    waitingMenuAction = action;
    requestUpdate();
    return;
  }
  auto progressChangeResultHandler = [this](const ActivityResult& result) {
    loadCachedBookmarks();
    if (result.isCancelled) {
      openReaderMenu();
    } else {
      const auto& sync = std::get<ProgressChangeResult>(result.data);

      applyProgressChange(sync);
    }
  };

  switch (action) {
    case EpubReaderMenuActivity::MenuAction::SELECT_CHAPTER: {
      int tocIndex;
      float pagesPerByte = 0.0f;  // for the page number beside each chapter; 0 = none
      // Release the section while the chapter list is up (mirrors the
      // TEXT_SETTINGS path): picking a chapter resets it anyway, and its
      // tens-of-KB footprint is the difference between the chapter list
      // holding its CJK glyph arena (RAM-only repaints) and re-reading
      // glyphs from SD on every row step. Cancel restores via the same
      // cached-position rebuild TEXT_SETTINGS uses.
      {
        RenderLock lock;
        tocIndex = currentTocIndex();
        float pageFirst = 0.0f, pageScale = 0.0f;
        if (section && !isVaultNote() && bookPageScale(section->estimatedTotalPages(), pageFirst, pageScale)) {
          pagesPerByte = pageScale / static_cast<float>(epub->visibleBookSize());  // not 0: the scale exists
        }
        if (section) {
          rememberCurrentContentOffset();
          cachedSpineIndex = currentSpineIndex;
          cachedChapterTotalPageCount = section->pageCount;
          nextPageNumber = section->currentPage;
        }
        section.reset();
      }
      startActivityForResult(
          std::make_unique<EpubReaderChapterSelectionActivity>(renderer, mappedInput, epub, tocIndex, pagesPerByte),
          [this](const ActivityResult& result) {
            if (result.isCancelled) {
              openReaderMenu();
              return;
            }
            const auto& chapterResult = std::get<ChapterResult>(result.data);
            RenderLock lock;
            clearDeferredReposition();
            currentSpineIndex = chapterResult.spineIndex;
            pendingAnchor = chapterResult.anchor;
            nextPageNumber = 0;
            section.reset();
            requestUpdate();
          });
      break;
    }
    case EpubReaderMenuActivity::MenuAction::FOOTNOTES: {
      openFootnoteSelect(true);
      break;
    }
    case EpubReaderMenuActivity::MenuAction::TEXT_SETTINGS: {
      startActivityForResult(std::make_unique<TextSettingsActivity>(renderer, mappedInput, &sdFontSystem.registry(),
                                                                    TextSettingsActivity::Tab::Family),
                             [this](const ActivityResult&) {
                               {
                                 RenderLock lock;
                                 if (section) {
                                   rememberCurrentContentOffset();
                                   cachedSpineIndex = currentSpineIndex;
                                   cachedChapterTotalPageCount = section->pageCount;
                                   nextPageNumber = section->currentPage;
                                 }
                                 section.reset();
                               }
                               openReaderMenu();
                             });
      break;
    }
    case EpubReaderMenuActivity::MenuAction::READING_PRESETS: {
      // The classic list menu: the Settings screen. A cancelled result means no slot was applied.
      startActivityForResult(std::make_unique<ReadingPresetsActivity>(renderer, mappedInput),
                             [this](const ActivityResult& result) {
                               if (!result.isCancelled) applyReaderTextSettings();
                               requestUpdate();
                             });
      break;
    }
    case EpubReaderMenuActivity::MenuAction::HIDE_STATUS_BAR:
      SETTINGS.statusBarHidden = SETTINGS.statusBarHidden == 0 ? 1 : 0;
      applyTextSettingLive();
      break;
    case EpubReaderMenuActivity::MenuAction::BLUETOOTH:
    case EpubReaderMenuActivity::MenuAction::NIGHT_MODE:
      // Handled in-place by EpubReaderMenuActivity so its On/Off value updates
      // without closing the menu.
      break;
    case EpubReaderMenuActivity::MenuAction::FRONTLIGHT:
      // Handled in-place by EpubReaderMenuActivity using the live frontlight HAL.
      break;
    case EpubReaderMenuActivity::MenuAction::GO_TO_PERCENT: {
      const int initialPercent = bookPercentFor(chapterPosition());
      startActivityForResult(
          std::make_unique<EpubReaderPercentSelectionActivity>(renderer, mappedInput, initialPercent),
          [this](const ActivityResult& result) {
            if (result.isCancelled) {
              openReaderMenu();
            } else {
              jumpToPercent(std::get<PercentResult>(result.data).percent);
            }
          });
      break;
    }
    case EpubReaderMenuActivity::MenuAction::GO_TO_PAGE:
      openGoToPage();
      break;
    case EpubReaderMenuActivity::MenuAction::BOOK_MAP:
      openBookMap();
      break;
    case EpubReaderMenuActivity::MenuAction::BACK: {
      if (!vaultnav::goBack()) activityManager.goToFileBrowser(bookPath);
      return;
    }
    case EpubReaderMenuActivity::MenuAction::EDIT_NOTE:
      if (auto editor = makeUniqueNoThrow<NoteEditorActivity>(renderer, mappedInput, bookPath)) {
        startActivityForResult(std::move(editor), [this](const ActivityResult& result) {
          if (result.isCancelled) {
            requestUpdate();
          } else {
            reopenNote(bookPath);  // saved: lay the note out again, same page
          }
        });
      }
      return;
    case EpubReaderMenuActivity::MenuAction::FLASHCARDS: {
      // This note's own cards (quick self-test); the note's vault gets its card index updated first.
      const auto vaults = vaultfiles::findVaults();
      const auto* vault = vaultfiles::vaultOf(vaults, bookPath);
      if (!vault) {
        requestUpdate();
        return;
      }
      cardsdev::refresh(renderer, *vault);
      auto spec = cardsdev::sessionDefaults();
      spec.onlyNote = bookPath;
      if (auto review = makeUniqueNoThrow<CardReviewActivity>(renderer, mappedInput, *vault, spec,
                                                              std::string(tr(STR_FLASHCARDS)))) {
        startActivityForResult(std::move(review), [this](const ActivityResult&) { requestUpdate(); });
      }
      return;
    }
    case EpubReaderMenuActivity::MenuAction::NEW_NOTE:
      askNoteTitle(false);
      return;
    case EpubReaderMenuActivity::MenuAction::RENAME_NOTE:
      askNoteTitle(true);
      return;
    case EpubReaderMenuActivity::MenuAction::DELETE_NOTE:
      confirmDeleteNote();
      return;
    case EpubReaderMenuActivity::MenuAction::BACKLINKS: {
      startActivityForResult(std::make_unique<VaultSearchActivity>(renderer, mappedInput, bookPath),
                             [this](const ActivityResult&) { requestUpdate(); });
      break;
    }
    case EpubReaderMenuActivity::MenuAction::DICTIONARY: {
      openDictionaryWordSelect();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::DISPLAY_QR: {
      if (section && section->currentPage >= 0 && section->currentPage < section->pageCount) {
        std::string fullText = section->getTextFromSectionFile();
        if (!fullText.empty()) {
          startActivityForResult(std::make_unique<QrDisplayActivity>(renderer, mappedInput, fullText),
                                 [this](const ActivityResult&) { openReaderMenu(); });
          break;
        }
      }
      requestUpdate();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::GO_HOME: {
      goHome();
      return;
    }
    case EpubReaderMenuActivity::MenuAction::DELETE_CACHE: {
      {
        RenderLock lock;
        if (epub) {
          uint16_t backupSpine = currentSpineIndex;
          uint16_t backupPage = section ? section->currentPage : nextPageNumber;
          uint16_t backupPageCount = section ? section->pageCount : cachedChapterTotalPageCount;
          section.reset();
          epub->clearCacheKeepHidden();  // the hidden chapters are the reader's choice, like the place saved below
          if (!saveProgress(backupSpine, backupPage, backupPageCount)) {
            LOG_ERR("ERS", "Failed to save progress before cache clear");
          }
        }
      }
      onGoHome();
      return;
    }
    case EpubReaderMenuActivity::MenuAction::SCREENSHOT: {
      {
        RenderLock lock;
        pendingScreenshot = true;
      }
      requestUpdate();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::SYNC: {
      launchKOReaderSync();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::SEARCH_BOOK: {
      // The search lays out chapters the reader has not built: free this one, and the radio's heap,
      // first. Back from the search returns to the menu, which rebuilds the page from the saved place.
      if (!makeRoomForChapterBuild()) {
        clippingMessage = StrId::STR_BT_BUILD_REFUSED;
        showClippingMessage = true;
        clippingMessageTime = millis();
        break;
      }
      {
        RenderLock lock;
        if (section) {
          rememberCurrentContentOffset();
          cachedSpineIndex = currentSpineIndex;
          cachedChapterTotalPageCount = section->pageCount;
          nextPageNumber = section->currentPage;
        }
        if (!search.active) {
          // Where to come back to; a second search from inside the first keeps the first origin.
          search.originSpine = currentSpineIndex;
          search.originPage = nextPageNumber;
          search.originOffset = cachedVisibleTextOffset;
        }
        section.reset();
      }
      startActivityForResult(
          std::make_unique<EpubSearchActivity>(
              renderer, mappedInput, epub, SETTINGS.readerRenderSpec(buildViewportWidth, buildViewportHeight), &search,
              search.originSpine, search.originOffset.value_or(UINT32_MAX), currentSpineIndex),
          [this](const ActivityResult& result) {
            loadCachedBookmarks();
            const auto* picked = std::get_if<ProgressChangeResult>(&result.data);
            if (result.isCancelled || !picked) {
              openReaderMenu();
              return;
            }
            if (!search.hits.empty() && search.current >= 0) setSearchActive(true);
            applyProgressChange(*picked);
          });
      break;
    }
    case EpubReaderMenuActivity::MenuAction::BOOKMARKS: {
      startActivityForResult(
          std::make_unique<EpubReaderBookmarksActivity>(renderer, mappedInput, epub, epub->getPath()),
          progressChangeResultHandler);
      break;
    }
    case EpubReaderMenuActivity::MenuAction::SAVE_CLIPPING: {
      startClipSelection();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::VIEW_CLIPPINGS: {
      openClippings();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::EXPORT_CLIPPINGS: {
      // With Readwise or Memos set up the row asks where to; otherwise it is the vault note, as before.
      if (EXPORT_STORE.hasReadwise() || EXPORT_STORE.hasMemos()) {
        showExportChoice();
      } else {
        exportClippingsToVault();
      }
      break;
    }
    case EpubReaderMenuActivity::MenuAction::TOGGLE_BOOKMARK: {
      addBookmark();
      break;
    }
    case EpubReaderMenuActivity::MenuAction::TOGGLE_FAVOURITE: {
      const std::string& path = epub->getPath();
      const bool removed = FAVOURITES.remove(path);
      if (!removed) FAVOURITES.add(path, epub->getTitle(), epub->getAuthor());
      clippingMessage = removed ? StrId::STR_FAVOURITE_REMOVED : StrId::STR_FAVOURITE_ADDED;
      showClippingMessage = true;
      clippingMessageTime = millis();
      requestUpdate();
      break;
    }
  }
}

unsigned long EpubReaderActivity::confirmLongPressThreshold() const {
  // The setting is hidden on these boards, so a stale stored value must not act.
  if (BoardConfig::hasTouch()) return 0;
  switch (SETTINGS.longPressMenuFunction) {
    case CrossPointSettings::LP_MENU_BOOKMARK:
    case CrossPointSettings::LP_MENU_DICTIONARY:
    case CrossPointSettings::LP_MENU_CREATE_CLIPPING:
    case CrossPointSettings::LP_MENU_FOOTNOTES:
      return ReaderUtils::BOOKMARK_HOLD_MS;
    case CrossPointSettings::LP_MENU_KOSYNC:
      return KOREADER_STORE.hasCredentials() ? ReaderUtils::GO_HOME_MS : 0;
    case CrossPointSettings::LP_MENU_READER_MENU:
    case CrossPointSettings::LP_MENU_DISABLED:
    default:
      return 0;
  }
}

bool EpubReaderActivity::launchKOReaderSync() {
  if (search.active) return false;  // the position on screen is a search hit, not the reader's place
  flushReaderSession();

  // Without a KOReader server the sync activity only brings the device online
  // and drains that outbox; a failed join exits back to the reader with the
  // events still queued.
  if (!KOREADER_STORE.hasCredentials()) {
    pendingReadFolderMove = false;  // the way back opens the book by this path
    activityManager.replaceActivity(std::make_unique<KOReaderSyncActivity>(
        renderer, mappedInput, epub->getPath(), getCurrentPosition(), SavedProgressPosition{}, "",
        /*pluginEventsOnly=*/true));
    return true;
  }

  RenderLock renderLock;

  const int currentPage = section ? section->currentPage : nextPageNumber;
  const int totalPages = section ? section->estimatedTotalPages() : cachedChapterTotalPageCount;

  CrossPointPosition localPos = getCurrentPosition();
  SavedProgressPosition localKoPos;
  const int tocIdx = epub->getTocIndexForSpineIndex(currentSpineIndex);
  std::string localChapterName = (tocIdx >= 0) ? epub->getTocItem(tocIdx).title : "";
  const std::string savedEpubPath = epub->getPath();

  if (!saveProgress(currentSpineIndex, currentPage, totalPages)) {
    LOG_ERR("KOSync", "Aborting sync because current progress could not be saved");
    pendingSyncSaveError = true;
    requestUpdate();
    return true;
  }

  LOG_DBG("KOSync", "Releasing epub for sync (heap before: %u)", (unsigned)ESP.getFreeHeap());
  {
    if (section) {
      nextPageNumber = section->currentPage;
    }
    discardOverlayPage();
    ImageBlock::releaseRenderCache();
    ImageBlock::setExtractor(nullptr, nullptr);
    section.reset();
    if (auto* fcm = renderer.getFontCacheManager()) {
      fcm->releaseSdFontCaches();
    }
    // No rendering may run while the chapter mapper borrows the framebuffer.
    {
      GfxRenderer::FrameBufferLoan loan(renderer);
      localKoPos = ProgressMapper::toSavedProgress(epub, localPos);
    }
    // The destructor can no longer save the back-stack once epub is gone.
    if (footnoteDepth > 0) saveLinkStack();
    epub.reset();
  }
  LOG_DBG("KOSync", "Epub released (heap after: %u)", (unsigned)ESP.getFreeHeap());

  activityManager.replaceActivity(std::make_unique<KOReaderSyncActivity>(
      renderer, mappedInput, savedEpubPath, localPos, std::move(localKoPos), std::move(localChapterName)));
  return true;
}

void EpubReaderActivity::exportClippingsToVault() {
  std::string notePath;
  switch (clippingexport::exportToVault(notePath)) {
    case clippingexport::Status::Ok:
      clippingMessage = StrId::STR_EXPORT_CLIPPINGS_DONE;
      break;
    case clippingexport::Status::NoVault:
      clippingMessage = StrId::STR_EXPORT_CLIPPINGS_NO_VAULT;
      break;
    case clippingexport::Status::NoClippings:
      clippingMessage = StrId::STR_NO_CLIPPINGS;
      break;
    default:
      clippingMessage = StrId::STR_EXPORT_CLIPPINGS_FAILED;
  }
  // The result was set but never put on the screen before (the flag below was missing).
  showClippingMessage = true;
  clippingMessageTime = millis();
}

void EpubReaderActivity::showExportChoice() {
  // 0 = the vault note, 1 = Readwise, 2 = Memos; only what is set up is offered.
  std::vector<std::string> options;
  std::array<uint8_t, 3> targets{};
  size_t count = 0;
  const auto add = [&](const StrId label, const uint8_t target) {
    options.emplace_back(I18N.get(label));
    targets[count++] = target;
  };
  add(StrId::STR_EXPORT_CLIPPINGS, 0);
  if (EXPORT_STORE.hasReadwise()) add(StrId::STR_SEND_TO_READWISE, 1);
  if (EXPORT_STORE.hasMemos()) add(StrId::STR_SEND_TO_MEMOS, 2);
  // The reader's one full-screen popup (it also carries the load failure messages); Back closes it.
  loadFailurePopup.show(StrId::STR_HIGHLIGHT_EXPORTS, options, 0, [this, targets, count](const int index) {
    if (index < 0 || static_cast<size_t>(index) >= count) return;
    if (targets[index] == 0) {
      exportClippingsToVault();
      requestUpdate();
      return;
    }
    launchSendHighlights(static_cast<uint8_t>(targets[index] - 1));
  });
  requestUpdate();
}

void EpubReaderActivity::launchSendHighlights(const uint8_t destination) {
  if (!epub) return;
  flushReaderSession();
  // The way back is a restart into the book, so the position must be on the card first (as for a KOReader sync).
  if (section && !saveProgress(currentSpineIndex, section->currentPage, section->estimatedTotalPages())) {
    LOG_ERR("EXP", "Position could not be saved before sending highlights");
  }
  auto send = makeUniqueNoThrow<SendHighlightsActivity>(
      renderer, mappedInput, epub->getPath(), epub->getTitle(), epub->getAuthor(),
      destination == 0 ? highlightexport::Destination::Readwise : highlightexport::Destination::Memos);
  if (!send) {
    LOG_ERR("EXP", "OOM: send highlights activity");
    return;
  }
  pendingReadFolderMove = false;  // the send and the way back use the book's present path
  // Replacing the reader frees its memory for Wi-Fi and TLS; the way back is a restart into the book.
  activityManager.replaceActivity(std::move(send));
}

void EpubReaderActivity::launchWikipediaLookup(std::string text) {
  if (!epub) return;
  flushReaderSession();
  // The way back is a restart into the book, so the position must be on the card first (as for a KOReader sync).
  // During a search the page is a hit: the card keeps the place from before it.
  if (!search.active && section &&
      !saveProgress(currentSpineIndex, section->currentPage, section->estimatedTotalPages())) {
    LOG_ERR("WIKI", "Position could not be saved before the lookup");
  }
  // The book's own language picks the Wikipedia; the UI language is next, then English.
  const char* uiCode = LANGUAGE_CODES[static_cast<int>(SETTINGS.language)];
  auto lookup = makeUniqueNoThrow<WikipediaLookupActivity>(
      renderer, mappedInput, epub->getPath(), wikipedia::languageFor(epub->getLanguage(), uiCode ? uiCode : ""),
      std::move(text));
  if (!lookup) {
    LOG_ERR("WIKI", "OOM: Wikipedia lookup activity");
    return;
  }
  pendingReadFolderMove = false;  // the way back opens the book by this path
  // Replacing the reader frees its memory for Wi-Fi and TLS; the way back is a restart into the book.
  activityManager.replaceActivity(std::move(lookup));
}

void EpubReaderActivity::launchTranslateLookup(std::string text) {
  if (!epub) return;
  flushReaderSession();
  // The way back is a restart into the book, so the position must be on the card first (as for a Wikipedia lookup).
  if (!search.active && section &&
      !saveProgress(currentSpineIndex, section->currentPage, section->estimatedTotalPages())) {
    LOG_ERR("TRN", "Position could not be saved before the translation");
  }
  // From the book's own language into the menu language (a book in the menu language: into English).
  const char* uiCode = LANGUAGE_CODES[static_cast<int>(SETTINGS.language)];
  auto lookup = makeUniqueNoThrow<TranslateLookupActivity>(
      renderer, mappedInput, epub->getPath(), translate::languagePair(epub->getLanguage(), uiCode ? uiCode : ""),
      std::move(text));
  if (!lookup) {
    LOG_ERR("TRN", "OOM: translation lookup activity");
    return;
  }
  pendingReadFolderMove = false;  // the way back opens the book by this path
  // Replacing the reader frees its memory for Wi-Fi and TLS; the way back is a restart into the book.
  activityManager.replaceActivity(std::move(lookup));
}

void EpubReaderActivity::applyInitialOrientation() {
  ReaderActivity::applyInitialOrientation();
  appliedOrientation = SETTINGS.orientation;
}

void EpubReaderActivity::applyOrientation(const uint8_t orientation) {
  // Also runs when SETTINGS already holds the new value but this layout was
  // built for the old one — that is what an external change looks like here.
  if (SETTINGS.orientation == orientation && appliedOrientation == orientation) {
    return;
  }

  RenderLock lock(*this);
  if (section) {
    rememberCurrentContentOffset();
    cachedSpineIndex = currentSpineIndex;
    cachedChapterTotalPageCount = section->pageCount;
    nextPageNumber = section->currentPage;
  }

  if (SETTINGS.orientation != orientation) {
    SETTINGS.orientation = orientation;
    SETTINGS.saveToFile();
  }
  ReaderUtils::applyOrientation(renderer, SETTINGS.orientation);
  appliedOrientation = orientation;
  section.reset();
}

void EpubReaderActivity::toggleAutoPageTurn(const uint8_t selectedPageTurnOption) {
  if (selectedPageTurnOption == 0 || selectedPageTurnOption >= std::size(PAGE_TURN_RATES)) {
    automaticPageTurnActive = false;
    return;
  }

  lastPageTurnTime = millis();
  pageTurnDuration = (1UL * 60 * 1000) / PAGE_TURN_RATES[selectedPageTurnOption];
  automaticPageTurnActive = true;

  const uint8_t statusBarHeight = UITheme::getInstance().getStatusBarHeight();
  if (statusBarHeight == 0 || statusBarHeight == UITheme::getInstance().getProgressBarHeight()) {
    RenderLock lock;
    if (section) {
      rememberCurrentContentOffset();
      cachedSpineIndex = currentSpineIndex;
      cachedChapterTotalPageCount = section->pageCount;
      nextPageNumber = section->currentPage;
    }
    section.reset();
  }
}

bool EpubReaderActivity::pageTurn(bool isForwardTurn) {
  // The end-of-book screen: a Bluetooth remote comes straight here, the keys go through handleEndOfBookPageTurn.
  if (isAtEndOfBook()) {
    lastPageTurnTime = millis();
    if (!isForwardTurn) onReturnFromEndOfBook();
    return !isForwardTurn;
  }
  if (!section) return false;
  // A "Bluetooth failed" note has been read: the page this turn paints shows the title again.
  bleturner::acknowledgeLinkNote();
  {
    RenderLock lock;
    clearDeferredReposition();
  }
  // Scroll mode: the turn becomes a scroll that the next draw works out (it needs the pages' lines). Only at
  // the chapter's ends does it fall through to the chapter change below.
  // (Not while the plain page is shown because no view could be made: then it is a page turn as ever.)
  const bool scrolling = scrollModeActive() && !scrollSegments.empty();
  const int swipePixels = pendingScrollPixels.exchange(0);
  if (scrolling && (isForwardTurn ? !scrollEndVisible.load() : (section->currentPage > 0 || scrollRow > 0))) {
    pendingScrollPixels = swipePixels;
    pendingScroll += isForwardTurn ? 1 : -1;
    lastPageTurnTime = millis();
    return true;
  }
  if (isForwardTurn) {
    if (!scrolling && (section->currentPage < section->pageCount - 1 || section->isBuilding())) {
      section->currentPage++;
      lastPageTurnTime = millis();
      return true;
    } else if (currentSpineIndex + 1 < epub->getSpineItemsCount()) {
      RenderLock lock;
      nextPageNumber = 0;
      currentSpineIndex++;
      section.reset();
      lastPageTurnTime = millis();
      return true;
    } else {
      currentSpineIndex = epub->getSpineItemsCount();
      lastPageTurnTime = millis();
      return true;
    }
  } else {
    if (section->currentPage > 0) {
      section->currentPage--;
      lastPageTurnTime = millis();
      return true;
    } else if (currentSpineIndex > 0) {
      RenderLock lock;
      nextPageNumber = 0;
      pendingPageJump = std::numeric_limits<uint16_t>::max();
      currentSpineIndex--;
      scrollEndOfSpine = scrolling ? currentSpineIndex : -1;  // open it on its last screen
      section.reset();
      lastPageTurnTime = millis();
      return true;
    }
  }
  return false;
}

bool EpubReaderActivity::skipPages(int amount) {
  if (isAtEndOfBook()) {
    if (amount <= 0) onReturnFromEndOfBook();
    return amount <= 0;
  }
  if (!section) return false;
  bleturner::acknowledgeLinkNote();
  if (amount > 0) {
    RenderLock lock;
    nextPageNumber = 0;
    currentSpineIndex++;
    section.reset();
    return true;
  } else {
    if (section->currentPage > 0 || (scrollModeActive() && scrollRow > 0)) {
      section->currentPage = 0;
      scrollRow = 0;
      return true;
    } else if (currentSpineIndex > 0) {
      RenderLock lock;
      nextPageNumber = 0;
      currentSpineIndex--;
      section.reset();
      return true;
    }
  }
  return false;
}

// Failed protected open: show the standard option dialog (wrapped message)
// instead of silently falling back to the previous screen. Exact error
// strings are set by openProtectedBook (ContentProtection.cpp).
bool EpubReaderActivity::handleLoadFailure() {
  if (loadProtectionError.empty()) return false;
  const std::string& perr = loadProtectionError;
  StrId msg = StrId::STR_DRM_PROTECTED_FILE;
  bool offerSync = false;
  if (perr == "access expired") {
    msg = StrId::STR_LOAN_EXPIRED;
  } else if (perr == "loan date unverified") {
    msg = StrId::STR_LOAN_TIME_UNVERIFIED;
    offerSync = true;
  }
  const char* options[2] = {I18N.get(offerSync ? StrId::STR_CLOCK_SYNC_NOW : StrId::STR_OK_BUTTON),
                            I18N.get(StrId::STR_OK_BUTTON)};
  loadFailurePopup.showMessage("", I18N.get(msg), options, offerSync ? 2 : 1, 0, [this, offerSync](const int index) {
    if (offerSync && index == 0) {
      beginLoanTimeSync();
      return;
    }
    finish();
  });
  requestUpdate();
  return true;  // stay alive; the popup's Back dismiss lands in loop()'s !epub finish
}

void EpubReaderActivity::beginLoanTimeSync() {
  auto wifi = makeUniqueNoThrow<WifiSelectionActivity>(renderer, mappedInput);
  if (!wifi) {
    LOG_ERR("ERS", "OOM: Wi-Fi selection for loan time sync");
    finish();
    return;
  }
  startActivityForResult(std::move(wifi), [this](const ActivityResult& result) {
    if (result.isCancelled || WiFi.status() != WL_CONNECTED) {
      finish();
      return;
    }
    GUI.drawPopup(renderer, tr(STR_SYNCING_TIME));
    const bool synced = trustedtime::syncNow(5000);
    WiFi.disconnect(false);
    delay(30);
    if (!synced) {
      // Reopening would hit the same unverified-time refusal: offer a retry.
      const char* options[2] = {I18N.get(StrId::STR_RETRY), I18N.get(StrId::STR_OK_BUTTON)};
      loadFailurePopup.showMessage("", I18N.get(StrId::STR_CLOCK_SYNC_FAIL), options, 2, 0, [this](const int index) {
        if (index == 0) {
          beginLoanTimeSync();
          return;
        }
        finish();
      });
      requestUpdate();
      return;
    }
    APP_STATE.openEpubPath = bookPath;
    APP_STATE.saveToFile();
    // Reboot straight back into this book with a clean heap (no-op on touch
    // boards, which fall through to the in-place relaunch below).
    silentRestartToReader();
    activityManager.goToReader(bookPath);
  });
}

void EpubReaderActivity::render(RenderLock&& lock) {
  if (loadFailurePopup.isActive()) {
    renderer.clearScreen();
    loadFailurePopup.processRender(renderer, mappedInput);
    return;
  }
  ReaderActivity::render(std::move(lock));
}

bool EpubReaderActivity::remoteShortcut(const bool readerMenu) {
  if (!section) return false;
  automaticPageTurnActive = false;
  if (!readerMenu) {
    startClipSelection();
  } else if (usesToolbarMenu()) {
    openOverlay(Overlay::Toolbar);
  } else {
    openReaderMenu();
  }
  return true;
}

// A learned gamepad button (lib/Gamepad). It takes the Quick Menu's way in: the action is left for the next loop
// pass, which runs it through runReaderAction like a row picked there, so a button does exactly what the gesture
// or the Quick Menu row of the same name does.
bool EpubReaderActivity::remoteAction(const uint8_t gestureAction) {
  const uint8_t action = gestures::sanitizeSlot(gestureAction);
  if (action == gestures::Default || action == gestures::None) return false;
  if (quickMenuPopup.isActive() || pendingQuickAction != gestures::None) return false;
  automaticPageTurnActive = false;
  pendingQuickAction = static_cast<gestures::Action>(action);
  return true;
}

bool EpubReaderActivity::isAtEndOfBook() const { return epub && currentSpineIndex >= epub->getSpineItemsCount(); }

void EpubReaderActivity::onReturnFromEndOfBook() {
  if (epub && epub->getSpineItemsCount() > 0) {
    currentSpineIndex = epub->getSpineItemsCount() - 1;
    if (section) return;  // the last chapter, still on its last page
    nextPageNumber = 0;
    pendingPageJump = std::numeric_limits<uint16_t>::max();
  }
}

// A started build runs to the end of the chapter, one bounded step per idle loop frame, so the
// parser and its page LUT are freed soon (and a radio stopped for the build comes back with no
// parser alive). Not while the radio holds the heap, and not in a spine whose background build
// failed.
bool EpubReaderActivity::backgroundBuildWanted() const {
  return section && section->isBuilding() && !bleturner::holdsHeap() && currentSpineIndex != backgroundBuildFailedSpine;
}

bool EpubReaderActivity::skipLoopDelay() {
  // The main loop holds the render lock while querying this hint. It keeps yielding while a button
  // is down: a press that starts inside a long build step gets its second debounce sample ~5 ms
  // after the step instead of after a 10 ms sleep.
  return overlay == Overlay::None && !buildHeapPaused && backgroundBuildWanted();
}

bool EpubReaderActivity::scrollModeActive() const { return SETTINGS.scrollMode != 0 && epub != nullptr; }

void EpubReaderActivity::resetScrollView() {
  scrollSegments.clear();
  scrollElementPage.clear();
  scrollElementWordStart.clear();
  scrollEndVisible = false;
  pendingScroll = 0;
  pendingScrollPixels = 0;
  scrollLoadFailed = false;
}

bool EpubReaderActivity::chapterHasClippings() const {
  if (!CLIPPINGS.hasClippings()) return false;
  for (size_t i = 0; i < CLIPPINGS.clippingCount(); ++i) {
    if (CLIPPINGS.clippingAt(i)->spineIndex == currentSpineIndex) return true;
  }
  return false;
}

// The words of a line that the highlight code numbers (the same test as drawClippingHighlights).
uint16_t EpubReaderActivity::clippingWordCount(const PageLine& line, const int fontId) const {
  const auto& block = line.getBlock();
  if (!block || !block->valid()) return 0;
  uint16_t count = 0;
  for (uint16_t i = 0; i < block->wordCount(); ++i) {
    const char* text = block->wordText(i);
    if (!clippingText::hasVisibleText(text)) continue;
    const auto style = static_cast<EpdFontFamily::Style>(block->wordStyle(i) & ~EpdFontFamily::UNDERLINE);
    const int width = renderer.getTextAdvanceX(clippingWordFont(renderer, fontId, *block, i), text, style,
                                               block->getBlockStyle().characterSpacing);
    if (width > 0) ++count;
  }
  return count;
}

// True when `page` can be loaded. A chapter that is still being laid out is built on as far as that page; false
// at the chapter's end, or after a failed build (scrollBuildError says which).
bool EpubReaderActivity::scrollBuildThrough(const int page, const ReaderRenderSpec& spec) {
  if (page < static_cast<int>(section->pageCount)) return true;
  if (scrollBuildError != ScrollBuildError::None) return false;
  if ((!section->isPartial() && !section->isBuilding()) || section->isBuildComplete()) return false;
  if (!makeRoomForChapterBuild()) {
    scrollBuildError = ScrollBuildError::Refused;
    return false;
  }
  if (!section->isBuilding() && !section->startBuild(spec)) {
    scrollBuildError = ScrollBuildError::Failed;
    return false;
  }
  while (!section->isBuildComplete() && page >= static_cast<int>(section->pageCount)) {
    if (!section->buildSomeMore(BUILD_PAGES_PER_CHUNK)) {
      scrollBuildError = ScrollBuildError::Failed;
      return false;
    }
  }
  return page < static_cast<int>(section->pageCount);
}

std::unique_ptr<Page> EpubReaderActivity::composeScrollView(const ReaderRenderSpec& spec, const int viewHeight) {
  const int fontId = SETTINGS.getReaderFontId();
  const int lineHeight = std::max(1, renderer.getLineHeight(fontId, spec.lineCompression));
  const int mergeGap = std::max(2, lineHeight / 3);
  scrollBuildError = ScrollBuildError::None;
  scrollLoadFailed = false;
  // Before the first lookup: the view math keeps pointers into the cache while it runs.
  if (scrollRowsCache.size() > 24) scrollRowsCache.clear();

  // A page's rows: its text lines, images and rules. Drop caps and boxes follow the lines they belong to.
  const auto rowsOf = [&](const int page) -> const std::vector<scrollview::Row>* {
    if (page < 0) return nullptr;
    const auto cached = scrollRowsCache.find(page);
    if (cached != scrollRowsCache.end()) return &cached->second;
    if (!scrollBuildThrough(page, spec)) return nullptr;
    const auto loaded = section->loadPage(page);
    if (!loaded) {
      scrollLoadFailed = true;
      return nullptr;
    }
    std::vector<scrollview::Item> items;
    items.reserve(loaded->elements.size());
    for (const auto& element : loaded->elements) {
      switch (element->getTag()) {
        case TAG_PageLine:
          items.push_back({element->yPos, static_cast<int16_t>(lineHeight)});
          break;
        case TAG_PageImage:
          items.push_back({element->yPos,
                           std::max<int16_t>(1, static_cast<const PageImage&>(*element).getImageBlock().getHeight())});
          break;
        case TAG_PageHorizontalRule:
          items.push_back({element->yPos, 2});
          break;
        default:
          break;
      }
    }
    return &scrollRowsCache.emplace(page, scrollview::buildRows(std::move(items), mergeGap)).first->second;
  };

  scrollview::Pos pos{section->currentPage, 0};
  const bool anchored = scrollAnchorSpine == currentSpineIndex && scrollAnchorPage == section->currentPage;
  const int steps = pendingScroll.exchange(0);
  const int swipePixels = pendingScrollPixels.exchange(0);
  if (anchored) pos.row = scrollRow;
  if (scrollEndOfSpine == currentSpineIndex) {
    // Came back from the next chapter: its last screen, a full one.
    pos = scrollview::endStart({static_cast<int>(section->pageCount) - 1, 0}, viewHeight, rowsOf);
  } else if (anchored && steps != 0) {
    pos = scrollview::scroll(pos, steps, scrollview::stepFor(SETTINGS.scrollStep, viewHeight, lineHeight), swipePixels,
                             viewHeight, rowsOf);
  }
  scrollEndOfSpine = -1;
  const scrollview::View view = scrollview::compose(pos, viewHeight, rowsOf);
  if (scrollBuildError != ScrollBuildError::None || scrollLoadFailed || view.segments.empty()) return nullptr;

  auto composed = makeUniqueNoThrow<Page>();
  if (!composed) {
    LOG_ERR("ERS", "OOM: scroll view page");
    return nullptr;
  }
  std::vector<ScrollSegment> segments;
  std::vector<uint16_t> elementPage;
  std::vector<uint16_t> elementWordStart;
  const bool wantWords = chapterHasClippings();
  for (const scrollview::Segment& segment : view.segments) {
    const std::vector<scrollview::Row>* rows = rowsOf(segment.page);
    auto source = section->loadPage(segment.page);
    if (!rows || !source || rows->empty()) return nullptr;
    const int rowCount = static_cast<int>(rows->size());
    const int lastRow = segment.firstRow + segment.rowCount - 1;
    // What of a box stays: down from the first row kept, up to the end of the last one. A page's first and
    // last rows keep the box's own padding.
    const int cutTop = segment.firstRow > 0 ? (*rows)[static_cast<size_t>(segment.firstRow)].top : INT16_MIN;
    const int cutBottom = lastRow + 1 < rowCount
                              ? (*rows)[static_cast<size_t>(lastRow)].top + (*rows)[static_cast<size_t>(lastRow)].height
                              : INT16_MAX;
    if (segments.empty()) {
      composed->visibleTextOffset = source->visibleTextOffset;
      composed->footnotes = std::move(source->footnotes);
    }
    uint16_t wordIndex = 0;
    for (auto& element : source->elements) {
      const PageElementTag tag = element->getTag();
      const uint16_t wordStart = wordIndex;
      if (wantWords && tag == TAG_PageLine) {
        wordIndex =
            static_cast<uint16_t>(wordIndex + clippingWordCount(static_cast<const PageLine&>(*element), fontId));
      }
      bool keep;
      if (tag == TAG_PageBorderBox) {
        keep = static_cast<PageBorderBox&>(*element).clipVertically(cutTop, cutBottom);
      } else {
        const int row = scrollview::rowAt(*rows, element->yPos);
        keep = row >= segment.firstRow && row <= lastRow;
      }
      if (!keep) continue;
      element->yPos = static_cast<int16_t>(element->yPos + segment.yShift);
      composed->elements.push_back(std::move(element));
      elementPage.push_back(static_cast<uint16_t>(segment.page));
      elementWordStart.push_back(wordStart);
    }
    for (PageLink& link : source->links) {
      const int row = scrollview::rowAt(*rows, link.y + link.height / 2);
      if (row < segment.firstRow || row > lastRow || composed->links.size() >= Page::MAX_LINKS_PER_PAGE) continue;
      link.y = static_cast<int16_t>(link.y + segment.yShift);
      composed->links.push_back(link);
    }
    segments.push_back({segment.page, segment.yShift, segment.top, segment.bottom});
  }

  const scrollview::Segment& first = view.segments.front();
  section->currentPage = first.page;
  scrollRow = first.firstRow;
  scrollAnchorSpine = currentSpineIndex;
  scrollAnchorPage = first.page;
  scrollEndVisible = view.reachesEnd;
  scrollSegments = std::move(segments);
  scrollElementPage = std::move(elementPage);
  scrollElementWordStart = std::move(elementWordStart);
  return composed;
}

// The view's top row, so the book reopens on the same line. Written only when it moved.
void EpubReaderActivity::saveScrollRow() {
  if (!section || !epub) return;
  const int page = section->currentPage;
  if (scrollSavedSpine == currentSpineIndex && scrollSavedPage == page && scrollSavedRow == scrollRow) return;
  if (currentSpineIndex < 0 || currentSpineIndex > 0xFFFF || page < 0 || page > 0xFFFF || scrollRow < 0 ||
      scrollRow > 0xFFFF) {
    return;
  }
  const uint8_t data[6] = {static_cast<uint8_t>(currentSpineIndex & 0xFF),
                           static_cast<uint8_t>(currentSpineIndex >> 8),
                           static_cast<uint8_t>(page & 0xFF),
                           static_cast<uint8_t>(page >> 8),
                           static_cast<uint8_t>(scrollRow & 0xFF),
                           static_cast<uint8_t>(scrollRow >> 8)};
  HalFile f;
  if (!Storage.openFileForWrite("ERS", epub->getCachePath() + "/scroll.bin", f)) return;
  if (f.write(data, sizeof(data)) != sizeof(data)) {
    LOG_ERR("ERS", "Failed to write the scroll row");
    return;
  }
  scrollFileExists = true;
  scrollSavedSpine = currentSpineIndex;
  scrollSavedPage = page;
  scrollSavedRow = scrollRow;
}

void EpubReaderActivity::renderBook() {
  currentPageLinks.clear();
  if (!epub) return;
  // A radio start in flight takes ~50 KB while the stack comes up: the page waits for it rather than
  // take the heap beside it (X3: abort() in a page restore at free 22,676 B). About 20 ms, once a visit.
  bleturner::settleStart();
  // Runs under the render task's RenderLock; catches every requestUpdate()
  // exit from the overlay while its deferred chrome refresh is still pending.
  settleOverlayRefresh();

  const auto showPendingSyncSaveError = [this]() {
    if (!pendingSyncSaveError) return;
    pendingSyncSaveError = false;
    GUI.drawPopup(renderer, tr(STR_SAVE_PROGRESS_FAILED));
  };

  const auto showBuildError = [this](const char* message = nullptr) {
    renderer.clearScreen();
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    GUI.drawPopup(renderer, message ? message : tr(STR_INDEX_FAILED));
    automaticPageTurnActive = false;
    menuActionWaiting = false;
  };

  if (currentSpineIndex < 0) currentSpineIndex = 0;
  if (currentSpineIndex > epub->getSpineItemsCount()) currentSpineIndex = epub->getSpineItemsCount();

  if (currentSpineIndex == epub->getSpineItemsCount()) {
    return;
  }

  int orientedMarginTop, orientedMarginRight, orientedMarginBottom, orientedMarginLeft;
  renderer.getOrientedViewableTRBL(&orientedMarginTop, &orientedMarginRight, &orientedMarginBottom,
                                   &orientedMarginLeft);
  orientedMarginTop += SETTINGS.screenMargin;
  orientedMarginLeft += SETTINGS.screenMargin;
  orientedMarginRight += SETTINGS.screenMargin;

  const uint8_t statusBarHeight = UITheme::getInstance().getStatusBarHeight();

  if (automaticPageTurnActive &&
      (statusBarHeight == 0 || statusBarHeight == UITheme::getInstance().getProgressBarHeight())) {
    orientedMarginBottom +=
        SETTINGS.screenMargin + statusBarHeight + UITheme::getInstance().getMetrics().statusBarVerticalMargin;
  } else {
    orientedMarginBottom += SETTINGS.screenMargin + statusBarHeight;
  }

  const uint16_t viewportWidth = renderer.getScreenWidth() - orientedMarginLeft - orientedMarginRight;
  const uint16_t viewportHeight = renderer.getScreenHeight() - orientedMarginTop - orientedMarginBottom;
  buildViewportWidth = viewportWidth;
  buildViewportHeight = viewportHeight;

  const ReaderRenderSpec renderSpec = SETTINGS.readerRenderSpec(viewportWidth, viewportHeight);

  if (!section) {
    const auto filepath = epub->getSpineItem(currentSpineIndex).href;
    LOG_DBG("ERS", "Loading file: %s, index: %d", filepath.c_str(), currentSpineIndex);
    section = std::unique_ptr<Section>(new Section(epub, currentSpineIndex, renderer));
    partialRebuildStartFailed = false;
    scrollRowsCache.clear();  // rows of the section just replaced

    const bool cacheLoaded = section->loadSectionFile(renderSpec);
    if (cacheLoaded) {
      cachedChapterTotalPageCount = 0;
      cachedVisibleTextOffset.reset();
    }
    const bool cacheComplete = cacheLoaded && !section->isPartial();
    const bool explicitOffsetJump = pendingOffsetJump.has_value();
    const std::optional<uint32_t> offsetJump =
        explicitOffsetJump ? pendingOffsetJump
        : (pendingPageJump.has_value() || !pendingAnchor.empty() || currentSpineIndex != cachedSpineIndex)
            ? std::nullopt
            : cachedVisibleTextOffset;
    if (!cacheComplete) {
      if (section->isPartial()) {
        LOG_DBG("ERS", "Partial cache found (%d pages), resuming build...", section->pageCount);
      } else {
        LOG_DBG("ERS", "Cache not found, building...");
      }

      // After a firmware update changes the cache format, say why the book is slow to open once.
      const bool staleCache = section->hadStaleCache();
      const char* buildMessage = staleCache ? tr(STR_CACHE_UPDATING) : tr(STR_INDEXING);
      const bool needsFullBuild = pendingPercentJump;
      if (needsFullBuild) {
        GUI.drawPopup(renderer, buildMessage);
        pagesUntilFullRefresh = 1;
        const auto popupFn = [this, buildMessage]() {
          if (renderer.hasFrameBuffer()) GUI.drawPopup(renderer, buildMessage);
        };
        if (!makeRoomForChapterBuild()) {
          section.reset();
          showBuildError(tr(STR_BT_BUILD_REFUSED));
          return;
        }
        GfxRenderer::FrameBufferLoan loan(renderer);
        if (!section->createSectionFile(renderSpec, popupFn)) {
          LOG_ERR("ERS", "Failed to persist page data to SD");
          section.reset();
          loan.end();
          showBuildError();
          return;
        }
        loan.end();
      } else {
        const int target = pendingPageJump.has_value() ? *pendingPageJump : (nextPageNumber < 0 ? 0 : nextPageNumber);
        const bool anchorJump = !pendingAnchor.empty();

        if (section->isPartial() &&
            (anchorJump ? section->getPageForAnchor(pendingAnchor).has_value()
                        : target + PARTIAL_REBUILD_START_MARGIN < static_cast<int>(section->pageCount))) {
          LOG_DBG("ERS", "Partial covers target %d of %d; deferring extension build", target, section->pageCount);
        } else {
          const size_t spineBytes =
              epub->getCumulativeSpineItemSize(currentSpineIndex) -
              (currentSpineIndex > 0 ? epub->getCumulativeSpineItemSize(currentSpineIndex - 1) : 0);
          const bool willInflate = !section->hasHtmlCache();
          bool showPopup;
          if (anchorJump) {
            showPopup = !section->findAnchor(pendingAnchor).has_value() && spineBytes > BUILD_POPUP_BYTE_THRESHOLD;
          } else {
            const bool targetAvailable = target < static_cast<int>(section->pageCount);
            showPopup = !targetAvailable && ((spineBytes > BUILD_POPUP_BYTE_THRESHOLD && willInflate) ||
                                             target > BUILD_POPUP_PAGE_THRESHOLD);
          }
          showPopup = showPopup || staleCache;
          if (showPopup) {
            GUI.drawPopup(renderer, buildMessage);
            pagesUntilFullRefresh = 1;
          }
          buildPopupPending = !showPopup;
          // Section (re)builds are the heap-hungriest path (per-word
          // allocations for the whole section). Under TTF heap pressure, shed
          // every rebuildable font cache first — dropped glyphs re-fault on
          // demand after the build. Skipped for cpfont/builtin reading: the
          // release drops the persistent advance table and mini tables, which
          // would force SD metric re-reads on every fresh chapter for no gain.
          if (!renderer.getTtfFonts().empty()) {
            if (auto* fcm = renderer.getFontCacheManager()) {
              fcm->releaseSdFontCaches();
            }
          }
          if (!makeRoomForChapterBuild()) {
            section.reset();
            buildPopupPending = false;
            showBuildError(tr(STR_BT_BUILD_REFUSED));
            return;
          }
          LOG_DBG("ERS", "Heap before section build: %u (max block %u)", (unsigned)ESP.getFreeHeap(),
                  (unsigned)ESP.getMaxAllocHeap());
          const unsigned long buildStartMs = millis();
          bool started;
          {
            GfxRenderer::FrameBufferLoan loan(renderer);
            started = section->startBuild(renderSpec, [this] { showBuildPopup(renderer, pagesUntilFullRefresh); });
          }
          if (!started) {
            LOG_ERR("ERS", "Failed to start section build");
            section.reset();
            buildPopupPending = false;
            showBuildError();
            return;
          }
          while (!section->isBuildComplete() &&
                 (anchorJump               ? !section->findAnchor(pendingAnchor)
                  : offsetJump.has_value() ? !section->buildReachedVisibleTextOffset(*offsetJump)
                                           : static_cast<int>(section->pageCount) <= target)) {
            if (buildPopupPending && millis() - buildStartMs >= BUILD_POPUP_DEADLINE_MS) {
              showBuildPopup(renderer, pagesUntilFullRefresh);
            }
            if (!section->buildSomeMore(BUILD_PAGES_PER_CHUNK)) {
              LOG_ERR("ERS", "Failed during incremental section build");
              section.reset();
              buildPopupPending = false;
              showBuildError();
              return;
            }
          }
          buildPopupPending = false;
        }
      }
    } else {
      LOG_DBG("ERS", "Cache found, skipping build...");
    }

    if (pendingPageJump.has_value()) {
      section->currentPage = *pendingPageJump;
      pendingPageJump.reset();
    } else {
      section->currentPage = nextPageNumber;
      if (section->currentPage < 0) section->currentPage = 0;
    }

    if (offsetJump.has_value()) {
      if (const auto offsetPage = section->getPageForVisibleTextOffset(*offsetJump)) {
        section->currentPage = *offsetPage;
        clearDeferredReposition();
      }
    }
    if (explicitOffsetJump) {
      clearDeferredReposition();
    }
    pendingOffsetJump.reset();

    if (!pendingAnchor.empty()) {
      const auto page = section->findAnchor(pendingAnchor);
      if (page) {
        section->currentPage = *page;
        LOG_DBG("ERS", "Resolved anchor '%s' to page %d", pendingAnchor.c_str(), *page);
      }
      pendingAnchor.clear();
    }

    if (pendingPercentJump && section->pageCount > 0) {
      int newPage = static_cast<int>(pendingSpineProgress * static_cast<float>(section->pageCount));
      if (newPage >= section->pageCount) newPage = section->pageCount - 1;
      section->currentPage = newPage;
      pendingPercentJump = false;
    }
  }

  // The two loops below build on until the page to show exists.
  if ((section->isPartial() || section->isBuilding()) && section->currentPage >= static_cast<int>(section->pageCount) &&
      !makeRoomForChapterBuild()) {
    section.reset();
    showBuildError(tr(STR_BT_BUILD_REFUSED));
    return;
  }
  if (section->isPartial() && section->currentPage >= static_cast<int>(section->pageCount)) {
    GUI.drawPopup(renderer, tr(STR_INDEXING));
    pagesUntilFullRefresh = 1;
  }
  while (section->isPartial() && section->currentPage >= static_cast<int>(section->pageCount)) {
    if (!section->isBuilding() && !section->startBuild(renderSpec)) {
      LOG_ERR("ERS", "Failed to start partial extension build");
      section.reset();
      showBuildError();
      return;
    }
    while (!section->isBuildComplete() && section->currentPage >= static_cast<int>(section->pageCount)) {
      if (!section->buildSomeMore(BUILD_PAGES_PER_CHUNK)) {
        LOG_ERR("ERS", "Failed during incremental section build");
        section.reset();
        showBuildError();
        return;
      }
    }
  }
  if (section->isBuilding()) {
    while (!section->isBuildComplete() && section->currentPage >= static_cast<int>(section->pageCount)) {
      if (!section->buildSomeMore(BUILD_PAGES_PER_CHUNK)) {
        LOG_ERR("ERS", "Failed during incremental section build");
        section.reset();
        showBuildError();
        return;
      }
    }
  }

  if (!section->isBuilding() && section->pageCount > 0 &&
      section->currentPage >= static_cast<int>(section->pageCount)) {
    section->currentPage = section->pageCount - 1;
  }

  applyDeferredReposition();

  // Scroll mode: work out the view before anything is drawn (it may lay out more of the chapter).
  std::unique_ptr<Page> scrollPage;
  if (scrollModeActive() && section->pageCount > 0 && section->currentPage >= 0 &&
      section->currentPage < section->pageCount) {
    scrollPage = composeScrollView(renderSpec, viewportHeight);
    if (scrollBuildError != ScrollBuildError::None) {
      const bool refused = scrollBuildError == ScrollBuildError::Refused;
      scrollBuildError = ScrollBuildError::None;
      LOG_ERR("ERS", "Scroll view: section build %s", refused ? "refused" : "failed");
      resetScrollView();
      section.reset();
      showBuildError(refused ? tr(STR_BT_BUILD_REFUSED) : nullptr);
      return;
    }
    if (!scrollPage) resetScrollView();  // the plain page below
  } else {
    resetScrollView();
    scrollEndOfSpine = -1;
    if (!SETTINGS.scrollMode && scrollFileExists) {
      Storage.remove((epub->getCachePath() + "/scroll.bin").c_str());
      scrollFileExists = false;
      scrollAnchorSpine = scrollAnchorPage = -1;
    }
  }

  renderer.clearScreen();

  if (section->pageCount == 0) {
    LOG_DBG("ERS", "No pages to render");
    renderer.drawCenteredText(UI_12_FONT_ID, 300, tr(STR_EMPTY_CHAPTER), true, EpdFontFamily::BOLD);
    renderStatusBar();
    renderer.displayBuffer();
    pageBufferStale = false;
    automaticPageTurnActive = false;
    showPendingSyncSaveError();
    return;
  }

  if (section->currentPage < 0 || section->currentPage >= section->pageCount) {
    LOG_DBG("ERS", "Page out of bounds: %d (max %d)", section->currentPage, section->pageCount);
    renderer.drawCenteredText(UI_12_FONT_ID, 300, tr(STR_OUT_OF_BOUNDS), true, EpdFontFamily::BOLD);
    renderStatusBar();
    renderer.displayBuffer();
    automaticPageTurnActive = false;
    showPendingSyncSaveError();
    return;
  }

  updateBookmarkFlag();

  {
    const bool scrollView = static_cast<bool>(scrollPage);
    auto p = scrollView ? std::move(scrollPage) : section->loadPage(section->currentPage);
    // A cleaning refresh every N scrolls: the whole frame is redrawn with a fast refresh on every step.
    if (scrollView) {
      pagesUntilFullRefresh =
          scrollview::capRefreshCounter(pagesUntilFullRefresh, std::max<int>(1, SETTINGS.scrollRefreshEvery));
    }
    if (!p) {
      LOG_ERR("ERS", "Failed to load page from SD - clearing section cache");
      automaticPageTurnActive = false;
      const bool giveUp = ++pageLoadRetryCount > MAX_PAGE_LOAD_RETRIES;
      section->abandonBuild();
      section->clearCache();
      section.reset();
      if (giveUp) {
        LOG_ERR("ERS", "Page load retry limit reached, aborting");
        pageLoadRetryCount = 0;
        menuActionWaiting = false;
        renderer.clearScreen();
        renderer.drawCenteredText(UI_12_FONT_ID, 300, tr(STR_PAGE_LOAD_ERROR), true, EpdFontFamily::BOLD);
        renderer.displayBuffer();
        showPendingSyncSaveError();
        return;
      }
      requestUpdate();
      showPendingSyncSaveError();
      return;
    }
    pageLoadRetryCount = 0;

    currentPageVisibleOffset = p->visibleTextOffset;
    currentPageFootnotes = std::move(p->footnotes);
    currentPageLinks = std::move(p->links);
    currentPageLinkMarginLeft = orientedMarginLeft;
    currentPageLinkMarginTop = orientedMarginTop;

    // The overlay and non-tiled grayscale renderer share the renderer's single
    // stored-BW slot. Release the old page snapshot before renderContents()
    // needs that slot, then snapshot the newly rendered page below.
    discardOverlayPage();

    const auto start = millis();
    renderContents(std::move(p), orientedMarginTop, orientedMarginRight, orientedMarginBottom, orientedMarginLeft);
    LOG_DBG("ERS", "Rendered page in %dms", millis() - start);
    lastRenderCompleteMs = millis();
    markPageRendered();
  }

  if (!search.active && (currentSpineIndex != lastSavedSpineIndex || section->currentPage != lastSavedPage ||
                         section->pageCount != lastSavedPageCount)) {
    if (saveProgress(currentSpineIndex, section->currentPage, section->estimatedTotalPages())) {
      lastSavedSpineIndex = currentSpineIndex;
      lastSavedPage = section->currentPage;
      lastSavedPageCount = section->estimatedTotalPages();
    }
  }
  if (!search.active && !scrollSegments.empty()) saveScrollRow();

  showPendingSyncSaveError();

  if (pendingScreenshot) {
    pendingScreenshot = false;
    ScreenshotUtil::takeScreenshot(renderer);
  }

  if (showBookmarkMessage) {
    GUI.drawPopup(renderer, bookmarkRemoved ? tr(STR_BOOKMARK_REMOVED) : tr(STR_BOOKMARK_ADDED));
  }

  if (showDictionaryMessage) {
    GUI.drawPopup(renderer, tr(STR_DICT_NO_DICT_SET));
  }

  // Glyphs of a damaged .cpfont draw as blanks; say why, once per loaded font.
  if (SdCardFont::takeCorruptGlyphNotice()) {
    showFontDamagedMessage = true;
    fontDamagedMessageTime = millis();
  }
  if (showFontDamagedMessage) {
    GUI.drawPopup(renderer, tr(STR_FONT_DAMAGED));
  }

  if (showClippingMessage) {
    GUI.drawPopup(renderer, I18N.get(clippingMessage));
  }

  // The Quick Menu rides on the page, like the messages above.
  if (quickMenuPopup.isActive()) {
    quickMenuPopup.render(renderer);
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }

  pageBufferStale = false;  // the page is back in the framebuffer

  // Toolbar menu: overlay the toolbar / panel on top of the freshly rendered page.
  if (overlay != Overlay::None && usesToolbarMenu()) {
    // The page just re-rendered under the overlay: refresh the snapshot that
    // backs panel->toolbar restores (any previous copy is stale).
    overlayPageStored = renderer.storeBwBuffer();
    renderOverlay();
    // An open option picker rides on top of the freshly drawn panel.
    if (overlayPopup.isActive()) overlayPopup.render(renderer);
    // FAST, same as openOverlay: HALF's inverting pass flashes the sheet
    // (white, in night mode) on every repaint under an open panel. Any AA
    // residue a FAST differential leaves under the chrome has not shown in
    // practice; restore a HALF cleanup here if text ever visibly ghosts
    // through the sheet (see #2190 for the mechanism).
    pushOverlayRefresh();
  }
}

void EpubReaderActivity::onEndOfBookRendered() {
  automaticPageTurnActive = false;
  if (pendingSyncSaveError) {
    pendingSyncSaveError = false;
    GUI.drawPopup(renderer, tr(STR_SAVE_PROGRESS_FAILED));
  }
}

bool EpubReaderActivity::applyDeferredReposition() {
  if ((!cachedVisibleTextOffset.has_value() && cachedChapterTotalPageCount == 0) || !section || section->isBuilding()) {
    return false;
  }
  bool changed = false;
  if (currentSpineIndex == cachedSpineIndex) {
    int newPage = section->currentPage;
    bool mappedOffset = false;
    if (cachedVisibleTextOffset.has_value()) {
      if (const auto offsetPage = section->getPageForVisibleTextOffset(*cachedVisibleTextOffset)) {
        newPage = *offsetPage;
        mappedOffset = true;
      }
    }
    if (!mappedOffset && cachedChapterTotalPageCount > 0 && section->pageCount != cachedChapterTotalPageCount) {
      const float progress = static_cast<float>(section->currentPage) / static_cast<float>(cachedChapterTotalPageCount);
      newPage = static_cast<int>(progress * static_cast<float>(section->pageCount));
    }
    if (newPage < 0) newPage = 0;
    if (section->pageCount > 0 && newPage >= static_cast<int>(section->pageCount)) {
      newPage = section->pageCount - 1;
    }
    if (newPage != section->currentPage) {
      section->currentPage = newPage;
      changed = true;
    }
  }
  clearDeferredReposition();
  return changed;
}

void EpubReaderActivity::clearDeferredReposition() {
  cachedChapterTotalPageCount = 0;
  cachedVisibleTextOffset.reset();
}

bool EpubReaderActivity::saveProgress(int spineIndex, int currentPage, int pageCount) {
  std::optional<uint32_t> offset;
  if (section && spineIndex == currentSpineIndex && currentPage >= 0 && currentPage < section->pageCount) {
    offset = (currentPage == section->currentPage && currentPageVisibleOffset.has_value())
                 ? currentPageVisibleOffset
                 : section->getVisibleTextOffsetForPage(static_cast<uint16_t>(currentPage));
  }
  return EpubReaderUtils::saveProgress(*epub, spineIndex, currentPage, pageCount, offset);
}

void EpubReaderActivity::rememberCurrentContentOffset() {
  cachedVisibleTextOffset.reset();
  if (section && section->currentPage >= 0 && section->currentPage < section->pageCount) {
    cachedVisibleTextOffset = section->getVisibleTextOffsetForPage(static_cast<uint16_t>(section->currentPage));
  }
}

void EpubReaderActivity::renderContents(std::unique_ptr<Page> page, const int orientedMarginTop,
                                        const int orientedMarginRight, const int orientedMarginBottom,
                                        const int orientedMarginLeft) {
  const auto t0 = millis();
  const int fontId = SETTINGS.getReaderFontId();
  ImageBlock::clearRenderFailures();
  TextBlock::highlightStyle = static_cast<TextBlock::HighlightStyle>(
      std::min<uint8_t>(SETTINGS.highlightStyle, static_cast<uint8_t>(TextBlock::HighlightStyle::DarkGray)));

  struct PxcSlotGuard {
    ~PxcSlotGuard() { ImageBlock::releaseRenderCache(); }
  } pxcSlotGuard;

  auto* fcm = renderer.getFontCacheManager();
  auto scope = fcm->createPrewarmScope();
  page->render(renderer, fontId, orientedMarginLeft, orientedMarginTop);
  // Scan the status bar too: a CJK book/chapter title redirected to the SD
  // fallback font joins the page's single batch prewarm instead of triggering
  // its own SD pass after the scope ends.
  renderStatusBar();
  scope.endScanAndPrewarm();
  const auto tPrewarm = millis();

  const bool pageHasImages = page->hasImages();
  const bool pageHasImagesNeedingDecode = pageHasImages && page->hasImagesNeedingDecode();
  const bool manualRefreshPending = forcedRefreshPending;
  forcedRefreshPending = false;
  const bool cleanImageBasePending = manualRefreshPending || pagesUntilFullRefresh <= 1;
  // No text anti-aliasing over a page background: on UC8279 X4 Pro units the AA pass re-drives
  // every pixel with a waveform tuned for white pages, and a dotted page comes out faded, text
  // included (seen by kos25k on 0.8.2; fine with AA off). The dots already texture the page.
  const bool needsTextGrayscale = SETTINGS.textAntiAliasing && SETTINGS.readingPaper == paper_texture::PLAIN;
  const bool needsAnyGrayscale = needsTextGrayscale || (pageHasImages && !BoardConfig::isEegoA4());
  const bool absoluteImageGrayscale = pageHasImages && !gpio.deviceIsX3() &&
                                      display.getController() == HalDisplay::Controller::UC8279 &&
                                      renderer.grayscaleCapabilities(HalDisplay::GrayscaleMode::Absolute).supported();
  const auto grayscale = renderer.grayscaleCapabilities(absoluteImageGrayscale ? HalDisplay::GrayscaleMode::Absolute
                                                                               : HalDisplay::GrayscaleMode::Overlay);
  const bool tiledGrayscale = needsAnyGrayscale && grayscale.stripUploads;
  // Paper Mono only (no other panel combines): defer the B/W base activation so
  // the gray planes join it in a single waveform. Displaying the base
  // separately makes the gray pass re-drive the whole text body — a visible
  // flash on every AA page.
  const bool combinedGrayscaleBase =
      tiledGrayscale && !pageHasImages && grayscale.base == HalDisplay::GrayscaleBase::Combined;
  const bool overlapRefresh = tiledGrayscale && grayscale.asyncBase && !pageHasImages;
  auto renderGrayscalePass = [&]() {
    // A4 gray planes replace the full page, including its clipping highlights.
    if (BoardConfig::isEegoA4()) drawClippingHighlights(*page, fontId, orientedMarginTop, orientedMarginLeft);
    if (absoluteImageGrayscale || needsTextGrayscale) {
      page->render(renderer, fontId, orientedMarginLeft, orientedMarginTop);
    } else {
      page->renderImages(renderer, fontId, orientedMarginLeft, orientedMarginTop);
    }
    // A4 replaces the whole frame with its gray planes, including the status bar.
    if (absoluteImageGrayscale || BoardConfig::isEegoA4()) renderStatusBar();
  };

  if (pageHasImagesNeedingDecode) {
    page->renderWithImagePlaceholders(renderer, fontId, orientedMarginLeft, orientedMarginTop);
    renderStatusBar();
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
    renderer.clearScreen();
  }

  paper_texture::draw(renderer, SETTINGS.readingPaper, SETTINGS.paperContrast);
  appliedPaper = SETTINGS.readingPaper;
  appliedContrast = SETTINGS.paperContrast;
  drawClippingHighlights(*page, fontId, orientedMarginTop, orientedMarginLeft);
  drawSearchHighlights(*page, fontId, orientedMarginTop, orientedMarginLeft);
  page->render(renderer, fontId, orientedMarginLeft, orientedMarginTop);
  renderStatusBar();
  const auto tBwRender = millis();

  if (absoluteImageGrayscale) {
    const auto baseMode = cleanImageBasePending ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH;
    if (!renderer.displayGrayscaleBase(HalDisplay::GrayscaleMode::Absolute, baseMode)) {
      LOG_ERR("ERS", "Could not start absolute image page; displaying B/W");
      ReaderUtils::displayWithRefreshCycle(renderer, pagesUntilFullRefresh);
      return;
    }
    LOG_DBG("ERS", "UC8279 image page: absolute quality waveform");
    pagesUntilFullRefresh = 1;
  } else if (pageHasImages) {
    // Image pages use one base refresh before the grayscale pass. FAST leaves
    // the panel receptive to the gray waveform; pending cleanup still honors
    // the scheduled/manual HALF refresh.
    renderer.displayBuffer(cleanImageBasePending ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
    pagesUntilFullRefresh = 1;
  } else if (combinedGrayscaleBase) {
    // Stash the base without activating; displayGrayBuffer() below commits
    // base + grays as one waveform.
    ReaderUtils::displayBaseWithRefreshCycle(renderer, pagesUntilFullRefresh);
  } else if (needsAnyGrayscale) {
    if (pagesUntilFullRefresh <= 1) {
      // A cleanup refresh settles X3 correctly only when its grayscale
      // preconditioning waveform runs before the gray planes are written.
      renderer.displayBuffer(HalDisplay::HALF_REFRESH);
      renderer.preconditionGrayscale();
      pagesUntilFullRefresh = SETTINGS.getRefreshFrequency();
    } else if (overlapRefresh) {
      ReaderUtils::displayWithRefreshCycle(renderer, pagesUntilFullRefresh, /*async=*/true);
    } else {
      renderer.displayGrayscaleBase(HalDisplay::FAST_REFRESH);
      pagesUntilFullRefresh--;
    }
  } else {
    ReaderUtils::displayWithRefreshCycle(renderer, pagesUntilFullRefresh);
  }
  const auto tDisplay = millis();

  if (tiledGrayscale) {
    constexpr int STRIP_ROWS = 80;
    const int gh = renderer.getDisplayHeight();
    const int gwBytes = renderer.getDisplayWidthBytes();
    const size_t planeBytes = static_cast<size_t>(gwBytes) * gh;

    auto renderPlaneToBuffer = [&](const bool lsbPlane, uint8_t* buf) {
      renderer.setRenderMode(lsbPlane ? GfxRenderer::GRAYSCALE_LSB : GfxRenderer::GRAYSCALE_MSB);
      for (int y = 0; y < gh; y += STRIP_ROWS) {
        const int rows = (gh - y < STRIP_ROWS) ? (gh - y) : STRIP_ROWS;
        renderer.beginStripTarget(buf + static_cast<size_t>(y) * gwBytes, y, rows);
        renderer.clearScreen(0x00);
        renderGrayscalePass();
        renderer.endStripTarget();
      }
    };

    constexpr size_t PLANE_BUF_HEADROOM = 60000;
    constexpr size_t PLANE_BUF_MAX_ALLOC_RESERVE = 16 * 1024;
    const auto planeBufFits = [planeBytes] {
      return ESP.getFreeHeap() >= planeBytes + PLANE_BUF_HEADROOM &&
             ESP.getMaxAllocHeap() >= planeBytes + PLANE_BUF_MAX_ALLOC_RESERVE;
    };
    auto lsbPlaneBuf = (overlapRefresh && planeBufFits()) ? makeUniqueNoThrow<uint8_t[]>(planeBytes) : nullptr;
    auto msbPlaneBuf = (lsbPlaneBuf && planeBufFits()) ? makeUniqueNoThrow<uint8_t[]>(planeBytes) : nullptr;

    if (lsbPlaneBuf) {
      renderPlaneToBuffer(true, lsbPlaneBuf.get());
      if (msbPlaneBuf) renderPlaneToBuffer(false, msbPlaneBuf.get());
      const auto tGrayRender = millis();

      renderer.waitRefreshComplete();
      const auto tWait = millis();

      renderer.writeGrayscalePlaneStrip(true, lsbPlaneBuf.get(), 0, gh);
      if (msbPlaneBuf) {
        renderer.writeGrayscalePlaneStrip(false, msbPlaneBuf.get(), 0, gh);
      } else {
        renderPlaneToBuffer(false, lsbPlaneBuf.get());
        renderer.writeGrayscalePlaneStrip(false, lsbPlaneBuf.get(), 0, gh);
      }
      const auto tGrayWrite = millis();

      renderer.setRenderMode(GfxRenderer::BW);
      renderer.displayGrayBuffer();
      const auto tGrayDisplay = millis();

      renderer.cleanupGrayscaleWithFrameBuffer();
      const auto tEnd = millis();

      LOG_DBG("ERS",
              "Page render (tiled async): prewarm=%lums bw_render=%lums display=%lums gray_render=%lums "
              "wait=%lums gray_write=%lums gray_display=%lums cleanup=%lums total=%lums (planes buffered: %d)",
              tPrewarm - t0, tBwRender - tPrewarm, tDisplay - tBwRender, tGrayRender - tDisplay, tWait - tGrayRender,
              tGrayWrite - tWait, tGrayDisplay - tGrayWrite, tEnd - tGrayDisplay, tEnd - t0, msbPlaneBuf ? 2 : 1);
    } else {
      auto scratch = makeUniqueNoThrow<uint8_t[]>(static_cast<size_t>(gwBytes) * STRIP_ROWS);
      renderer.waitRefreshComplete();
      if (!scratch) {
        LOG_ERR("ERS", "OOM: grayscale strip scratch (%d bytes); skipping AA this page", gwBytes * STRIP_ROWS);
        if (overlapRefresh || combinedGrayscaleBase) {
          // The BW refresh ran the shadow-free async path, so controller RAM's
          // differential baseline was never rebuilt. Even with AA skipped it must
          // be re-synced from the intact BW framebuffer, or the next differential
          // update diffs against stale contents. On the combined-base path the
          // base activation is still deferred; this cleanup commits it so the
          // page reaches the panel even without its grays.
          renderer.cleanupGrayscaleWithFrameBuffer();
        }
      } else {
        renderer.setRenderMode(GfxRenderer::GRAYSCALE_LSB);
        for (int y = 0; y < gh; y += STRIP_ROWS) {
          const int rows = (gh - y < STRIP_ROWS) ? (gh - y) : STRIP_ROWS;
          renderer.beginStripTarget(scratch.get(), y, rows);
          renderer.clearScreen(0x00);
          renderGrayscalePass();
          renderer.endStripTarget();
          renderer.writeGrayscalePlaneStrip(true, scratch.get(), y, rows);
        }
        const auto tGrayLsb = millis();

        renderer.setRenderMode(GfxRenderer::GRAYSCALE_MSB);
        for (int y = 0; y < gh; y += STRIP_ROWS) {
          const int rows = (gh - y < STRIP_ROWS) ? (gh - y) : STRIP_ROWS;
          renderer.beginStripTarget(scratch.get(), y, rows);
          renderer.clearScreen(0x00);
          renderGrayscalePass();
          renderer.endStripTarget();
          renderer.writeGrayscalePlaneStrip(false, scratch.get(), y, rows);
        }
        const auto tGrayMsb = millis();

        renderer.setRenderMode(GfxRenderer::BW);
        renderer.displayGrayBuffer();
        const auto tGrayDisplay = millis();

        renderer.cleanupGrayscaleWithFrameBuffer();
        const auto tCleanup = millis();

        const auto tEnd = millis();
        LOG_DBG("ERS",
                "Page render (tiled): prewarm=%lums bw_render=%lums display=%lums gray_lsb=%lums "
                "gray_msb=%lums gray_display=%lums cleanup=%lums total=%lums",
                tPrewarm - t0, tBwRender - tPrewarm, tDisplay - tBwRender, tGrayLsb - tDisplay, tGrayMsb - tGrayLsb,
                tGrayDisplay - tGrayMsb, tCleanup - tGrayDisplay, tEnd - t0);
      }
    }
  } else {
    if (needsAnyGrayscale) {
      if (!renderer.storeBwBuffer()) {
        LOG_ERR("ERS", "Failed to store BW buffer for grayscale render; skipping grayscale this page");
        if (absoluteImageGrayscale) renderer.setRenderMode(GfxRenderer::BW);
        return;
      }
      const auto tBwStore = millis();

      renderer.clearScreen(absoluteImageGrayscale ? 0xFF : 0x00);
      renderer.setRenderMode(GfxRenderer::GRAYSCALE_LSB);
      renderGrayscalePass();
      renderer.copyGrayscaleLsbBuffers();
      const auto tGrayLsb = millis();

      renderer.clearScreen(absoluteImageGrayscale ? 0xFF : 0x00);
      renderer.setRenderMode(GfxRenderer::GRAYSCALE_MSB);
      renderGrayscalePass();
      renderer.copyGrayscaleMsbBuffers();
      const auto tGrayMsb = millis();

      renderer.displayGrayBuffer();
      const auto tGrayDisplay = millis();
      renderer.setRenderMode(GfxRenderer::BW);
      renderer.restoreBwBuffer();
      const auto tBwRestore = millis();

      const auto tEnd = millis();
      LOG_DBG("ERS",
              "Page render: prewarm=%lums bw_render=%lums display=%lums bw_store=%lums "
              "gray_lsb=%lums gray_msb=%lums gray_display=%lums bw_restore=%lums total=%lums",
              tPrewarm - t0, tBwRender - tPrewarm, tDisplay - tBwRender, tBwStore - tDisplay, tGrayLsb - tBwStore,
              tGrayMsb - tGrayLsb, tGrayDisplay - tGrayMsb, tBwRestore - tGrayDisplay, tEnd - t0);
    } else {
      const auto tEnd = millis();
      LOG_DBG("ERS", "Page render: prewarm=%lums bw_render=%lums display=%lums total=%lums", tPrewarm - t0,
              tBwRender - tPrewarm, tDisplay - tBwRender, tEnd - t0);
    }
  }
}

int EpubReaderActivity::clippingAtPoint(const Page& page, const int x, const int y) const {
  int top, right, bottom, left;
  renderer.getOrientedViewableTRBL(&top, &right, &bottom, &left);
  const int fontId = SETTINGS.getReaderFontId();
  const uint32_t signature =
      readerRenderSpecSignature(SETTINGS.readerRenderSpec(buildViewportWidth, buildViewportHeight));
  uint16_t wordIndex = 0;
  for (const auto& element : page.elements) {
    if (element->getTag() != TAG_PageLine) continue;
    const auto& line = static_cast<const PageLine&>(*element);
    const auto& block = line.getBlock();
    if (!block || !block->valid()) continue;
    for (uint16_t i = 0; i < block->wordCount(); ++i) {
      const char* text = block->wordText(i);
      if (!clippingText::hasVisibleText(text)) continue;
      const auto style = static_cast<EpdFontFamily::Style>(block->wordStyle(i) & ~EpdFontFamily::UNDERLINE);
      const int width = renderer.getTextAdvanceX(clippingWordFont(renderer, fontId, *block, i), text, style,
                                                 block->getBlockStyle().characterSpacing);
      if (width <= 0) continue;
      const uint16_t index = wordIndex++;
      const Rect rect =
          clippingWordRect(renderer, fontId, line, i, top + SETTINGS.screenMargin, left + SETTINGS.screenMargin, width);
      if (x < rect.x || x >= rect.x + rect.width || y < rect.y || y >= rect.y + rect.height) continue;
      const auto range = block->wordSourceRange(i);
      for (size_t j = 0; j < CLIPPINGS.clippingCount(); ++j) {
        if (clippingContainsWord(*CLIPPINGS.clippingAt(j), currentSpineIndex, section->currentPage, section->pageCount,
                                 signature, index, range.start, range.end))
          return static_cast<int>(j);
      }
    }
  }
  return -1;
}

void EpubReaderActivity::drawClippingHighlights(const Page& page, const int fontId, const int orientedMarginTop,
                                                const int orientedMarginLeft) const {
  if (!section || !CLIPPINGS.hasClippings() || section->currentPage < 0 || section->currentPage >= section->pageCount) {
    return;
  }

  size_t chapterClippings = 0;
  for (size_t i = 0; i < CLIPPINGS.clippingCount(); ++i) {
    if (CLIPPINGS.clippingAt(i)->spineIndex == currentSpineIndex) ++chapterClippings;
  }
  if (!chapterClippings) return;

  const auto started = millis();
  size_t highlightedWords = 0;
  uint16_t currentPage = static_cast<uint16_t>(section->currentPage);
  // A scroll view is made of lines of several pages; a highlight is kept by page and word number there.
  const bool scrollView = !scrollElementPage.empty() && scrollElementPage.size() == page.elements.size() &&
                          scrollElementWordStart.size() == page.elements.size();
  const uint32_t layoutSignature =
      readerRenderSpecSignature(SETTINGS.readerRenderSpec(buildViewportWidth, buildViewportHeight));
  const auto isHighlighted = [&](const uint16_t wordIndex, const TextBlock::SourceRange range) {
    // ponytail: scan at most 256 C3 / 1024 S3 clippings per word; index by chapter if this becomes slow.
    for (size_t index = 0; index < CLIPPINGS.clippingCount(); ++index) {
      const Clipping& clipping = *CLIPPINGS.clippingAt(index);
      if (clippingContainsWord(clipping, static_cast<uint16_t>(currentSpineIndex), currentPage, section->pageCount,
                               layoutSignature, wordIndex, range.start, range.end))
        return true;
    }
    return false;
  };

  const auto fillHighlight = [&](const int x, const int y, const int width, const int height) {
    if (BoardConfig::isEegoA4() && renderer.getRenderMode() != GfxRenderer::BW) {
      // Gray planes start at zero and use set bits for ink, opposite to B/W.
      for (int py = y + (y & 1); py < y + height; py += 2) {
        for (int px = x + (x & 1); px < x + width; px += 2) renderer.drawPixel(px, py, false);
      }
    } else {
      renderer.fillRectDither(x, y, width, height, Color::LightGray);
    }
  };

  uint16_t pageWordIndex = 0;
  size_t elementIndex = 0;
  for (const auto& element : page.elements) {
    const size_t thisElement = elementIndex++;
    if (element->getTag() != TAG_PageLine) continue;
    if (scrollView) {
      currentPage = scrollElementPage[thisElement];
      pageWordIndex = scrollElementWordStart[thisElement];
    }
    const auto& line = static_cast<const PageLine&>(*element);
    const auto& block = line.getBlock();
    if (!block || !block->valid()) continue;
    bool hasPreviousHighlight = false;
    int previousHighlightX = 0;
    int previousHighlightWidth = 0;
    for (uint16_t i = 0; i < block->wordCount(); ++i) {
      const char* text = block->wordText(i);
      if (!clippingText::hasVisibleText(text)) continue;
      const auto style = static_cast<EpdFontFamily::Style>(block->wordStyle(i) & ~EpdFontFamily::UNDERLINE);
      int width = renderer.getTextAdvanceX(clippingWordFont(renderer, fontId, *block, i), text, style,
                                           block->getBlockStyle().characterSpacing);
      if (width <= 0) continue;
      const uint16_t wordIndex = pageWordIndex++;
      if (!isHighlighted(wordIndex, block->wordSourceRange(i))) {
        hasPreviousHighlight = false;
        continue;
      }

      const Rect rect = clippingWordRect(renderer, fontId, line, i, orientedMarginTop, orientedMarginLeft, width);
      const int x = rect.x;
      const int y = rect.y;
      width = rect.width;
      if (width > 0) {
        const int highlightRight = x + width;
        const int previousHighlightRight = previousHighlightX + previousHighlightWidth;
        if (hasPreviousHighlight && previousHighlightRight < x) {
          fillHighlight(previousHighlightRight, y, x - previousHighlightRight, renderer.getLineHeight(fontId));
        } else if (hasPreviousHighlight && highlightRight < previousHighlightX) {
          fillHighlight(highlightRight, y, previousHighlightX - highlightRight, renderer.getLineHeight(fontId));
        }
        fillHighlight(x, y, width, renderer.getLineHeight(fontId));
        previousHighlightX = x;
        previousHighlightWidth = width;
        hasPreviousHighlight = true;
        ++highlightedWords;
      } else {
        hasPreviousHighlight = false;
      }
    }
  }
  LOG_DBG("CLIP", "Highlight pass: chapter_clips=%u highlighted_words=%u time=%lums",
          static_cast<unsigned>(chapterClippings), static_cast<unsigned>(highlightedWords), millis() - started);
}

void EpubReaderActivity::renderStatusBar() const {
  const int currentPage = section ? section->currentPage + 1 : 1;
  const float pageCount = section ? section->estimatedTotalPages() : 1;
  const float sectionChapterProg = (pageCount > 0) ? (static_cast<float>(currentPage) / pageCount) : 0;
  const float bookProgress = epub ? (epub->visibleProgress(currentSpineIndex, sectionChapterProg) * 100) : 0;
  publishLiveBookProgress(epub ? clampPercent(static_cast<int>(bookProgress + 0.5f)) : -1);
  if (search.active) {
    drawSearchBar();
    return;
  }

  std::string title;
  int textYOffset = 0;
  const auto sb = SETTINGS.statusBarSpec();

  const auto note = linkNoteTitle.draw(sb.showsTitle(), bleturner::linkNote());
  if (note == bleturner::LinkNote::Connected) {
    const auto peer = bleturner::linked();
    char connected[64];
    snprintf(connected, sizeof(connected), tr(STR_BT_CONNECTED_TO), peer.name[0] != '\0' ? peer.name : peer.addr);
    title = connected;
  } else if (note == bleturner::LinkNote::LowMemory) {
    title = tr(STR_BT_LOW_MEMORY);
  } else if (note != bleturner::LinkNote::None) {
    title = note == bleturner::LinkNote::Connecting ? tr(STR_BT_CONNECTING) : tr(STR_BT_FAILED);
  } else if (automaticPageTurnActive) {
    title = tr(STR_AUTO_TURN_ENABLED) + std::to_string(60 * 1000 / pageTurnDuration);
    const uint8_t statusBarHeight = UITheme::getInstance().getStatusBarHeight();
    if (statusBarHeight == 0 || statusBarHeight == UITheme::getInstance().getProgressBarHeight()) {
      textYOffset += UITheme::getInstance().getMetrics().statusBarVerticalMargin;
    }
  } else if (sb.titleMode == CrossPointSettings::STATUS_BAR_TITLE::CHAPTER_TITLE) {
    title = tr(STR_UNNAMED);
    if (epub) {
      const int tocIndex = epub->getTocIndexForSpineIndex(currentSpineIndex);
      if (tocIndex != -1) {
        const auto tocItem = epub->getTocItem(tocIndex);
        title = tocItem.title;
      }
    }
  } else if (sb.titleMode == CrossPointSettings::STATUS_BAR_TITLE::BOOK_TITLE) {
    title = epub ? epub->getTitle() : "";
  }

  bookpage::set(sb.showBookPage ? bookPageNumber(bookProgress / 100.0f, pageCount) : 0);
  GUI.drawStatusBar(renderer, bookProgress, currentPage, pageCount, title, 0, textYOffset, true, currentPageBookmarked,
                    section ? section->isBuilding() : false);
}

// An estimate of the page number counted from the first chapter (kos25k #12): the book is laid out one chapter at a
// time, so the pages of the other chapters are worked out from this chapter's pages per share of the book. It
// changes with the font and spacing, and a book that starts before its first chapter shows 1 there.
bool EpubReaderActivity::bookPageScale(const float chapterPages, float& first, float& scale) const {
  if (!epub || !section || chapterPages <= 0) return false;
  // This chapter's share of the counted book (hidden chapters are left out of the book, so the total gets
  // smaller). The chapter's own bytes are used even when it is hidden itself, so the scale stays usable there.
  const size_t bookSize = epub->visibleBookSize();
  if (bookSize == 0) return false;
  const size_t chapterEnd = epub->getCumulativeSpineItemSize(currentSpineIndex);
  const size_t chapterStart = currentSpineIndex > 0 ? epub->getCumulativeSpineItemSize(currentSpineIndex - 1) : 0;
  if (chapterEnd <= chapterStart) return false;
  const float share = static_cast<float>(chapterEnd - chapterStart) / static_cast<float>(bookSize);
  if (share <= 0.0f) return false;
  first = 0.0f;  // where chapter 1 starts; when it can't be found, the start of the book
  if (epub->getTocItemsCount() > 0) {
    const int firstSpine = epub->getSpineIndexForTocIndex(0);
    if (firstSpine >= 0) first = epub->visibleProgress(firstSpine, 0.0f);
  }
  scale = chapterPages / share;  // pages of the whole book per unit of book progress
  return true;
}

int EpubReaderActivity::bookPageNumber(const float bookFraction, const float chapterPages) const {
  float first = 0.0f, scale = 0.0f;
  if (!bookPageScale(chapterPages, first, scale)) return 0;
  const float pages = (bookFraction - first) * scale;
  return std::max(1, static_cast<int>(pages + 0.5f));  // the fraction already counts the page you are on
}

// Hidden flows: hides the chapter of contents entry `tocIndex` from the book's page count and percent, or shows
// it again. The chapter can still be opened and read.
void EpubReaderActivity::toggleChapterHidden(const int tocIndex) {
  if (!epub || !epub->supportsHiddenFlows()) return;
  RenderLock lock;  // the render task reads the same flags and the book's cache file
  int first = 0, last = 0;
  if (!epub->getTocSpineRange(tocIndex, first, last)) return;
  if (!epub->setSpineRangeHidden(first, last, !epub->isSpineHidden(first))) {
    LOG_ERR("ERS", "Hidden chapters could not be saved");
  }
}

// Book map: EPUB only, and only when the book has a size to draw.
bool EpubReaderActivity::hasBookMap() const {
  return epub && !isVaultNote() && epub->supportsHiddenFlows() && epub->getSpineItemsCount() > 0 &&
         epub->visibleBookSize() > 0;
}

// Book map (KOReader's skim widget and book map, without thumbnails): the screen gets plain numbers, worked out
// here once, and answers with a share of the book, a chapter, or a bookmark.
void EpubReaderActivity::openBookMap() {
  if (!hasBookMap() || !section) return;
  BookMapData data;
  {
    RenderLock lock;  // the book's cache file is read below
    const float pagesHere = section->estimatedTotalPages();
    // The middle of the page, not its end: on a chapter's last page the end is the next chapter's first byte.
    const float chapterProgress = pagesHere > 0 ? (static_cast<float>(section->currentPage) + 0.5f) / pagesHere : 0.0f;
    data.currentSpine = currentSpineIndex;
    data.currentFraction = epub->visibleProgress(currentSpineIndex, chapterProgress);
    if (!bookPageScale(pagesHere, data.pageFirst, data.pageScale)) data.pageScale = 0.0f;
    data.ticks.reserve(256);  // one allocation for the usual book; more only for a book full of marks

    const int spineCount = std::min(epub->getSpineItemsCount(), 32767);
    const int tocCount = std::min(epub->getTocItemsCount(), 32767);
    std::vector<uint32_t> cumulative(static_cast<size_t>(spineCount));
    std::vector<uint8_t> hidden;
    if (epub->hasHiddenFlows()) hidden.assign(static_cast<size_t>(spineCount), 0);
    for (int i = 0; i < spineCount; i++) {
      cumulative[static_cast<size_t>(i)] =
          static_cast<uint32_t>(std::min<size_t>(epub->getCumulativeSpineItemSize(i), UINT32_MAX));
      if (!hidden.empty() && epub->isSpineHidden(i)) hidden[static_cast<size_t>(i)] = 1;
    }
    std::vector<int16_t> tocSpine(static_cast<size_t>(tocCount));
    for (int i = 0; i < tocCount; i++) {
      tocSpine[static_cast<size_t>(i)] =
          static_cast<int16_t>(std::clamp<int>(epub->getTocItem(i).spineIndex, -1, spineCount - 1));
    }
    data.groups = bookmap::mergeGroups(bookmap::groupChapters(cumulative, hidden, tocSpine),
                                       EpubReaderBookMapActivity::maxGroups(renderer));

    // Marks: where a bookmark or a clipping is, by its chapter and how far into it (the stored percent is of
    // the raw book and would be off with hidden chapters).
    const auto addTick = [&](const int spine, const int page, const int pageCount, const uint8_t kind, const int ref) {
      if (spine < 0 || spine >= spineCount) return;
      const float within =
          pageCount > 0 ? std::clamp(static_cast<float>(page) / static_cast<float>(pageCount), 0.0f, 1.0f) : 0.0f;
      bookmap::Tick tick;
      tick.fraction = std::clamp(epub->visibleProgress(spine, within), 0.0f, 1.0f);
      tick.spineIndex = static_cast<int16_t>(spine);
      tick.ref = static_cast<int16_t>(ref);
      tick.kind = kind;
      data.ticks.push_back(tick);
    };
    const size_t bookmarkCount = std::min<size_t>(cachedBookmarks.size(), BookMapData::MAX_BOOKMARK_TICKS);
    for (size_t i = 0; i < bookmarkCount; i++) {
      const BookmarkEntry& bookmark = cachedBookmarks[i];
      addTick(bookmark.computedSpineIndex, bookmark.computedChapterProgress, bookmark.computedChapterPageCount,
              BookMapData::TICK_BOOKMARK, static_cast<int>(i));
    }
    // Clippings are already in memory (loaded with the book). Many of them fall on the same pixel, so one per
    // 1/512 of the book is kept.
    std::bitset<BookMapData::CLIPPING_SLOTS> taken;
    for (size_t i = 0; i < CLIPPINGS.clippingCount(); i++) {
      const Clipping* clipping = CLIPPINGS.clippingAt(i);
      if (!clipping || clipping->spineIndex >= spineCount) continue;
      const float within =
          clipping->pageCount > 0
              ? std::clamp((static_cast<float>(clipping->startPage) + 0.5f) / static_cast<float>(clipping->pageCount),
                           0.0f, 1.0f)  // the middle of its page, so the jump opens that page, not the one before
              : 0.0f;
      const float fraction = std::clamp(epub->visibleProgress(clipping->spineIndex, within), 0.0f, 1.0f);
      const size_t slot = std::min<size_t>(static_cast<size_t>(fraction * BookMapData::CLIPPING_SLOTS),
                                           BookMapData::CLIPPING_SLOTS - 1);
      if (taken.test(slot)) continue;
      taken.set(slot);
      addTick(clipping->spineIndex, clipping->startPage, clipping->pageCount, BookMapData::TICK_CLIPPING,
              static_cast<int>(i));
    }
  }
  // The title of one contents entry at a time, read when the screen needs it (a list of them all would cost
  // tens of KB in a long book).
  data.chapterTitle = [book = epub](const int tocIndex) {
    return tocIndex >= 0 && tocIndex < book->getTocItemsCount() ? book->getTocItem(tocIndex).title : std::string();
  };
  auto screen = makeUniqueNoThrow<EpubReaderBookMapActivity>(renderer, mappedInput, std::move(data));
  if (!screen) {
    LOG_ERR("ERS", "OOM: book map");
    return;
  }
  startActivityForResult(std::move(screen), [this](const ActivityResult& result) {
    if (result.isCancelled) {
      openReaderMenu();
      return;
    }
    const auto* picked = std::get_if<BookMapResult>(&result.data);
    if (!picked) return;
    if (picked->bookmarkIndex >= 0 && picked->bookmarkIndex < static_cast<int>(cachedBookmarks.size())) {
      // The bookmark itself, by its exact place, as the bookmarks screen opens it.
      applyProgressChange(bookmarkjump::resultFor(cachedBookmarks[static_cast<size_t>(picked->bookmarkIndex)],
                                                  epub->getSpineItemsCount()));
      return;
    }
    if (picked->spineIndex >= 0 && picked->spineIndex < epub->getSpineItemsCount()) {
      // A hidden chapter has no place in the counted book: open it at its start, as the chapter list does.
      RenderLock lock;
      clearDeferredReposition();
      currentSpineIndex = picked->spineIndex;
      nextPageNumber = 0;
      section.reset();
      requestUpdate();
      return;
    }
    jumpToBookFraction(picked->fraction);
  });
}

// Go to page (kos25k #29): the number is the estimate the status bar shows, so the jump goes the other way,
// from the page to the share of the book.
void EpubReaderActivity::openGoToPage() {
  if (!epub || !section) return;
  // The same numbers the status bar uses, so the dialog opens on the page the bar shows.
  const float pagesHere = section->estimatedTotalPages();
  if (pagesHere <= 0) return;
  const float chapterProgress = static_cast<float>(section->currentPage + 1) / pagesHere;
  const float fraction = epub->visibleProgress(currentSpineIndex, chapterProgress);
  float first = 0.0f, scale = 0.0f;
  if (!bookPageScale(pagesHere, first, scale)) return;
  const int total = std::max(1, bookPageNumber(1.0f, pagesHere));
  const int current = std::clamp(bookPageNumber(fraction, pagesHere), 1, total);
  startActivityForResult(
      std::make_unique<EpubReaderPercentSelectionActivity>(renderer, mappedInput, current, total),
      [this, first, scale, total](const ActivityResult& result) {
        if (result.isCancelled) {
          openReaderMenu();
          return;
        }
        const int page = std::clamp(std::get<PercentResult>(result.data).percent, 1, total);
        // The middle of the page, so the estimate maps back to the same number.
        jumpToBookFraction(std::clamp(first + (static_cast<float>(page) - 0.5f) / scale, 0.0f, 1.0f));
      });
}

// ---- Search in a book (kos25k #24) ----

void EpubReaderActivity::setSearchActive(const bool active) {
  sessionFrozen = active;  // no reading time or turns are logged while only looking at hits
  if (active) {
    search.active = true;
  } else {
    search.clear();
  }
}

EpubReaderActivity::SearchBar EpubReaderActivity::searchBarLayout() const {
  SearchBar bar;
  // As tall as the strip the page leaves for the status bar, so the bar covers no text line.
  int marginTop = 0, marginRight = 0, marginBottom = 0, marginLeft = 0;
  renderer.getOrientedViewableTRBL(&marginTop, &marginRight, &marginBottom, &marginLeft);
  const int reserved = marginBottom + SETTINGS.screenMargin + UITheme::getInstance().getStatusBarHeight();  // #4444
  bar.height = std::max(30, reserved);
  bar.top = renderer.getScreenHeight() - bar.height;
  bar.button = bar.height + 16;
  bar.backX = renderer.getScreenWidth() - bar.button;
  // The chevrons sit apart and left of the return arrow (kos25k #24); each touch zone runs to the
  // midpoint between neighbours, so there is no dead strip.
  const int stride = bar.button * 8 / 5;
  bar.nextCx = bar.backX - stride;
  bar.prevCx = bar.nextCx - stride;
  bar.backZoneX = (bar.nextCx + bar.backX + bar.button / 2) / 2;  // midway between the next chevron and the arrow
  bar.nextX = bar.nextCx - stride / 2;
  bar.prevX = bar.prevCx - stride / 2;
  bar.labelX = 8;
  bar.labelWidth = bar.prevX - bar.labelX;
  return bar;
}

// Previous hit, next hit, and the return arrow at the bottom right; the counter doubles as "stay here".
void EpubReaderActivity::drawSearchBar() const {
  const SearchBar bar = searchBarLayout();
  const int width = renderer.getScreenWidth();
  renderer.fillRect(0, bar.top, width, bar.height, false);
  renderer.drawLine(0, bar.top, width - 1, bar.top, 2, true);

  char label[64];
  snprintf(label, sizeof(label), "%d / %d  %s", search.current + 1, static_cast<int>(search.hits.size()),
           tr(STR_SEARCH_STAY_HERE));
  if (search.hits.empty()) {  // a random page, not a search
    snprintf(label, sizeof(label), "%s", tr(STR_SEARCH_STAY_HERE));
  } else if (renderer.getTextWidth(UI_12_FONT_ID, label) > bar.labelWidth) {
    snprintf(label, sizeof(label), "%d / %d", search.current + 1, static_cast<int>(search.hits.size()));
  }
  renderer.drawText(UI_12_FONT_ID, bar.labelX, bar.top + (bar.height - renderer.getLineHeight(UI_12_FONT_ID)) / 2,
                    label, true);

  const int cy = bar.top + bar.height / 2;
  const int prevCx = bar.prevCx;
  const int nextCx = bar.nextCx;
  renderer.drawLine(prevCx + 6, cy - 12, prevCx - 6, cy, 3, true);
  renderer.drawLine(prevCx - 6, cy, prevCx + 6, cy + 12, 3, true);
  renderer.drawLine(nextCx - 6, cy - 12, nextCx + 6, cy, 3, true);
  renderer.drawLine(nextCx + 6, cy, nextCx - 6, cy + 12, 3, true);

  // The return arrow is white on black so it cannot be mistaken for the previous-hit chevron.
  renderer.fillRect(bar.backX, bar.top + 2, bar.button, bar.height - 2, true);
  const int backCx = bar.backX + bar.button / 2;
  renderer.drawLine(backCx + 11, cy, backCx - 11, cy, 3, false);
  renderer.drawLine(backCx - 11, cy, backCx - 2, cy - 9, 3, false);
  renderer.drawLine(backCx - 11, cy, backCx - 2, cy + 9, 3, false);
}

// The searched words on the page, shaded like a saved clipping. All of them, not only the current hit.
void EpubReaderActivity::drawSearchHighlights(const Page& page, const int fontId, const int orientedMarginTop,
                                              const int orientedMarginLeft) const {
  if (!search.active || search.query.empty() || !section) return;
  struct WordRef {
    const PageLine* line;
    uint16_t index;
    int width;
    size_t group;
  };
  // Words that touch in the book (an <i> or a hyphenation break inside one word) are one group, so
  // "zephy" + "rine" still matches "zephyrine".
  std::vector<std::string> groups;
  std::vector<WordRef> refs;
  const PageLine* previousLine = nullptr;
  uint32_t previousEnd = 0;
  for (const auto& element : page.elements) {
    if (element->getTag() != TAG_PageLine) continue;
    const auto& line = static_cast<const PageLine&>(*element);
    const auto& block = line.getBlock();
    if (!block || !block->valid()) continue;
    for (uint16_t i = 0; i < block->wordCount(); ++i) {
      const char* text = block->wordText(i);
      if (!clippingText::hasVisibleText(text)) continue;
      const auto style = static_cast<EpdFontFamily::Style>(block->wordStyle(i) & ~EpdFontFamily::UNDERLINE);
      const int width = renderer.getTextAdvanceX(clippingWordFont(renderer, fontId, *block, i), text, style,
                                                 block->getBlockStyle().characterSpacing);
      if (width <= 0) continue;
      const auto range = block->wordSourceRange(i);
      const bool touches = !groups.empty() && range.end > range.start && range.start == previousEnd;
      if (touches) {
        std::string& group = groups.back();
        // A hyphen the layout added at a line break is not part of the word.
        if (previousLine != &line && !group.empty() && group.back() == '-') group.pop_back();
        group += text;
      } else {
        groups.emplace_back(text);
      }
      refs.push_back({&line, i, width, groups.size() - 1});
      previousLine = &line;
      previousEnd = range.end;
    }
  }
  const size_t tokens = static_cast<size_t>(std::count(search.query.begin(), search.query.end(), ' ')) + 1;
  for (const size_t start : wordsearch::find(groups, search.query, 64, SETTINGS.searchType == 1)) {
    for (const auto& ref : refs) {
      if (ref.group < start || ref.group >= start + tokens) continue;
      const Rect rect =
          clippingWordRect(renderer, fontId, *ref.line, ref.index, orientedMarginTop, orientedMarginLeft, ref.width);
      if (rect.width > 0) {
        renderer.fillRectDither(rect.x, rect.y, rect.width, renderer.getLineHeight(fontId), Color::LightGray);
      }
    }
  }
}

void EpubReaderActivity::searchStep(const int delta) {
  const int count = static_cast<int>(search.hits.size());
  if (count == 0) return;
  search.current = ((search.current + delta) % count + count) % count;
  ProgressChangeResult jump{};
  jump.spineIndex = search.hits[search.current].spine;
  jump.hasVisibleTextOffset = true;
  jump.visibleTextOffset = search.hits[search.current].offset;
  applyProgressChange(jump);
}

// Back to the place the reader left; nothing was saved on the way.
void EpubReaderActivity::searchReturn() {
  ProgressChangeResult back{};
  back.spineIndex = search.originSpine;
  back.page = search.originPage;
  if (search.originOffset) {
    back.hasVisibleTextOffset = true;
    back.visibleTextOffset = *search.originOffset;
  }
  setSearchActive(false);  // before the jump, so the landing page counts as reading again
  applyProgressChange(back);
}

// Keep the page the search ended on as the new reading point.
void EpubReaderActivity::searchStay() {
  setSearchActive(false);
  requestUpdate();
}

bool EpubReaderActivity::handleSearchInput() {
  if (!search.active || overlay != Overlay::None) return false;
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) &&
      mappedInput.getHeldTime() < ReaderUtils::GO_BACK_OR_HOME_MS) {
    searchReturn();
    return true;
  }
  int x = 0;
  int y = 0;
  if (!mappedInput.hasTouch() || !mappedInput.wasScreenTapped(x, y)) return false;
  const SearchBar bar = searchBarLayout();
  if (y < bar.top - 14) return false;  // a thin bar: a finger just above it counts
  haptic_feedback::touchAction();
  if (x >= bar.backZoneX) {
    searchReturn();
  } else if (x >= bar.nextX) {
    searchStep(1);
  } else if (x >= bar.prevX) {
    searchStep(-1);
  } else {
    searchStay();
  }
  return true;
}

// ---------------------------------------------------------------------------
// Toolbar reader menu
// ---------------------------------------------------------------------------

namespace {
// Rows 6-10 (kos25k #12), row 11 Experimental (kos25k #30): the rest of the layout settings, so they change while
// reading too.
constexpr const StrId (&kSpacingIds)[CrossPointSettings::LINE_COMPRESSION_COUNT] = LINE_SPACING_IDS;
constexpr StrId kGapIds[] = {StrId::STR_STATE_OFF, StrId::STR_GAPS_SLIGHT, StrId::STR_GAPS_MEDIUM};
constexpr StrId kAlignIds[] = {StrId::STR_JUSTIFY, StrId::STR_ALIGN_LEFT, StrId::STR_CENTER, StrId::STR_ALIGN_RIGHT,
                               StrId::STR_BOOK_S_STYLE};
constexpr int kTextRowCount = textpanel::COUNT;
static_assert(std::size(kSpacingIds) == CrossPointSettings::LINE_COMPRESSION_COUNT, "line spacing labels");
static_assert(std::size(kAlignIds) == CrossPointSettings::PARAGRAPH_ALIGNMENT_COUNT, "alignment labels");
static_assert(formatfeatures::ALIGNMENT_CHOICES == CrossPointSettings::PARAGRAPH_ALIGNMENT_COUNT &&
                  CrossPointSettings::BOOK_STYLE == CrossPointSettings::PARAGRAPH_ALIGNMENT_COUNT - 1,
              "Book's style is the last alignment choice");
}  // namespace

bool EpubReaderActivity::usesToolbarMenu() const {
  // Both board classes drive the same chrome: touch through the FreeInkUI tap
  // targets, buttons through the focused-tool pill and the panel cursor.
  return SETTINGS.readerMenuStyle == CrossPointSettings::READER_MENU_TOOLBAR;
}

std::string EpubReaderActivity::currentChapterTitle() const {
  if (!epub) return "";
  const int tocIndex = epub->getTocIndexForSpineIndex(currentSpineIndex);
  if (tocIndex != -1) {
    return epub->getTocItem(tocIndex).title;
  }
  return tr(STR_UNNAMED);
}

// The Text panel's rows as the reader arranged them in Settings > Reader > Book menu options (kos25k #15): the
// rows' own numbers, in order, without the hidden ones.
void EpubReaderActivity::buildTextRows() {
  // Only the rows the open book's format can use (FormatFeatures.h); the rows keep their numbers, and a stored
  // order that names a row left out here just skips it.
  const formatfeatures::BookKind kind = bookKind();
  std::vector<int> defaults;
  defaults.reserve(static_cast<size_t>(kTextRowCount));
  for (int i = 0; i < kTextRowCount; ++i) {
    if (formatfeatures::showsTextRow(kind, i)) defaults.push_back(i);
  }
  textRows = menulayout::arrange(defaults, SETTINGS.textMenuOrder, SETTINGS.textMenuHidden, 0);
}

// The next tool to the left (-1) or right (+1), past Contents when the book has no chapter list to show.
int EpubReaderActivity::stepTool(const int tool, const int step) const {
  int next = (tool + 3 + step) % 3;
  if (next == 0 && !contentsShown()) next = (next + 3 + step) % 3;
  return next;
}

int EpubReaderActivity::textRowAt(const int index) const {
  return index >= 0 && index < static_cast<int>(textRows.size()) ? textRows[static_cast<size_t>(index)] : -1;
}

std::string EpubReaderActivity::textRowName(int row) const {
  return row >= 0 && row < kTextRowCount ? I18N.get(textpanel::ROWS[row]) : "";
}

std::string EpubReaderActivity::textRowValue(int row) const {
  static constexpr StrId kFamily[] = {StrId::STR_NOTO_SANS};
  switch (row) {
    case 0:
      if (SETTINGS.sdFontFamilyName[0] != '\0') return SETTINGS.sdFontFamilyName;
      return I18N.get(kFamily[SETTINGS.fontFamily % CrossPointSettings::FONT_FAMILY_COUNT]);
    case 1:
      return std::to_string(SETTINGS.fontPointSize) + " pt";
    case 2:
      return I18N.get(kSpacingIds[SETTINGS.lineSpacing % CrossPointSettings::LINE_COMPRESSION_COUNT]);
    case 3:
      // The label follows what the page is laid out with: a stored "Book's style" a format cannot follow reads Justify.
      return I18N.get(kAlignIds[formatfeatures::alignmentChoiceShown(
          bookKind(), SETTINGS.paragraphAlignment % CrossPointSettings::PARAGRAPH_ALIGNMENT_COUNT)]);
    case 6:
      return I18N.get(kGapIds[SETTINGS.evenWordGaps % std::size(kGapIds)]);
    case 7:
      return std::to_string(SETTINGS.wordSpacing) + "%";
    case 8:
      return I18N.get(textoptions::CHARACTER_SPACING_IDS[SETTINGS.characterSpacing %
                                                         std::size(textoptions::CHARACTER_SPACING_IDS)]);
    case 9:
      return std::to_string(SETTINGS.screenMargin);
    case 10:
      return SETTINGS.paragraphIndentSpaces == 0 ? tr(STR_STATE_OFF) : std::to_string(SETTINGS.paragraphIndentSpaces);
    default:
      return "";
  }
}

// Live apply: persist, re-paginate, and let renderBook() redraw the page with
// the open panel back on top -- the book itself is the preview.
void EpubReaderActivity::applyTextSettingLive() {
  applyReaderTextSettings();
  discardOverlayPage();  // the stored page is laid out with the old settings
  requestUpdate();
}

// Settings-style option pickers for the Text panel's enum rows. Every
// selection applies immediately to the page under the sheet.
void EpubReaderActivity::showTextRowPopup(const int row) {
  switch (row) {
    case 1: {
      // The point sizes the active family actually ships.
      const auto sizes = readerFontPointSizes(&sdFontSystem.registry(), SETTINGS.sdFontFamilyName);
      if (sizes.empty()) return;
      std::vector<std::string> labels;
      labels.reserve(sizes.size());
      for (const uint8_t size : sizes) labels.push_back(std::to_string(size) + " pt");
      const uint8_t cur = snapToNearestPointSize(sizes, SETTINGS.fontPointSize);
      int curIdx = 0;
      for (size_t i = 0; i < sizes.size(); ++i) {
        if (sizes[i] == cur) curIdx = static_cast<int>(i);
      }
      overlayPopup.show(StrId::STR_FONT_SIZE, labels, curIdx, [this, sizes](int idx) {
        if (idx < 0 || idx >= static_cast<int>(sizes.size())) return;
        SETTINGS.fontPointSize = sizes[idx];
        applyTextSettingLive();
      });
      break;
    }
    case 2:
      overlayPopup.show(StrId::STR_LINE_SPACING, kSpacingIds, static_cast<int>(std::size(kSpacingIds)),
                        SETTINGS.lineSpacing % CrossPointSettings::LINE_COMPRESSION_COUNT, [this](int idx) {
                          SETTINGS.lineSpacing = static_cast<uint8_t>(idx);
                          applyTextSettingLive();
                        });
      break;
    case 3:
      // "Book's style" is left out for a format with no alignment of its own to follow (FormatFeatures.h).
      overlayPopup.show(StrId::STR_PARA_ALIGNMENT, kAlignIds, formatfeatures::alignmentChoiceCount(bookKind()),
                        formatfeatures::alignmentChoiceShown(
                            bookKind(), SETTINGS.paragraphAlignment % CrossPointSettings::PARAGRAPH_ALIGNMENT_COUNT),
                        [this](int idx) {
                          SETTINGS.paragraphAlignment = static_cast<uint8_t>(idx);
                          applyTextSettingLive();
                        });
      break;
    case 6:
      overlayPopup.show(StrId::STR_EVEN_WORD_GAPS, kGapIds, static_cast<int>(std::size(kGapIds)),
                        SETTINGS.evenWordGaps % std::size(kGapIds), [this](int idx) {
                          SETTINGS.evenWordGaps = static_cast<uint8_t>(idx);
                          applyTextSettingLive();
                        });
      break;
    case 7: {
      constexpr int MIN = CrossPointSettings::WORD_SPACING_MIN;
      constexpr int STEP = CrossPointSettings::WORD_SPACING_STEP;
      const int cur = (std::clamp<int>(SETTINGS.wordSpacing, MIN, CrossPointSettings::WORD_SPACING_MAX) - MIN) / STEP;
      overlayPopup.show(StrId::STR_WORD_SPACING, textoptions::WORD_SPACING_IDS,
                        static_cast<int>(std::size(textoptions::WORD_SPACING_IDS)), cur, [this](int idx) {
                          SETTINGS.wordSpacing = static_cast<uint8_t>(MIN + idx * STEP);
                          applyTextSettingLive();
                        });
      break;
    }
    case 8:
      overlayPopup.show(StrId::STR_CHARACTER_SPACING, textoptions::CHARACTER_SPACING_IDS,
                        static_cast<int>(std::size(textoptions::CHARACTER_SPACING_IDS)),
                        SETTINGS.characterSpacing % std::size(textoptions::CHARACTER_SPACING_IDS), [this](int idx) {
                          SETTINGS.characterSpacing = static_cast<uint8_t>(idx);
                          applyTextSettingLive();
                        });
      break;
    case 9: {
      std::vector<std::string> options;
      int cur = 0;
      for (size_t i = 0; i < std::size(textoptions::MARGINS); ++i) {
        options.push_back(std::to_string(textoptions::MARGINS[i]));
        if (textoptions::MARGINS[i] <= SETTINGS.screenMargin) cur = static_cast<int>(i);
      }
      overlayPopup.show(StrId::STR_SCREEN_MARGIN, options, cur, [this](int idx) {
        SETTINGS.screenMargin = textoptions::MARGINS[idx];
        applyTextSettingLive();
      });
      break;
    }
    case 10: {
      std::vector<std::string> options{tr(STR_STATE_OFF)};
      for (int spaces = 1; spaces <= textoptions::MAX_INDENT; ++spaces) options.push_back(std::to_string(spaces));
      overlayPopup.show(StrId::STR_PARAGRAPH_INDENTATION, options,
                        std::min<int>(SETTINGS.paragraphIndentSpaces, textoptions::MAX_INDENT), [this](int idx) {
                          SETTINGS.paragraphIndentSpaces = static_cast<uint8_t>(idx);
                          applyTextSettingLive();
                        });
      break;
    }
    case 11: {
      // The switches of Settings > Reader > Experimental; picking one flips it and lays the book out again.
      static constexpr StrId kNames[] = {StrId::STR_TEXT_LIGATURES, StrId::STR_TEXT_KERNING,
                                         StrId::STR_TEXT_WIDOW_ORPHAN, StrId::STR_TEXT_KEEP_HEADINGS,
                                         StrId::STR_TEXT_HANGING};
      uint8_t* const fields[] = {&SETTINGS.textLigatures, &SETTINGS.textKerning, &SETTINGS.textWidowOrphan,
                                 &SETTINGS.textKeepHeadings, &SETTINGS.textHanging};
      std::vector<std::string> options;
      for (size_t i = 0; i < std::size(kNames); ++i) {
        options.push_back(std::string(I18N.get(kNames[i])) + ": " +
                          (*fields[i] ? tr(STR_STATE_ON) : tr(STR_STATE_OFF)));
      }
      overlayPopup.show(StrId::STR_EXPERIMENTAL, options, 0, [this](int idx) {
        uint8_t* const toggled[] = {&SETTINGS.textLigatures, &SETTINGS.textKerning, &SETTINGS.textWidowOrphan,
                                    &SETTINGS.textKeepHeadings, &SETTINGS.textHanging};
        if (idx < 0 || idx >= static_cast<int>(std::size(toggled))) return;
        *toggled[idx] = *toggled[idx] ? 0 : 1;
        applyTextSettingLive();
      });
      break;
    }
    case 14: {
      // The rows of Settings > Reader > Typography Engine with their values. Picking a switch flips it; picking
      // one of the others opens the list of its choices, as in Settings. Either way the book is laid out again.
      // A name with its value is wider than the popup (seen on the X4 Pro: "Hyphenation mode: Patt…"), so a row
      // wraps to as many as three lines and both are always whole.
      std::vector<std::string> options;
      for (int i = 0; i < typooptions::COUNT; ++i) {
        options.push_back(std::string(I18N.get(typooptions::NAMES[i])) + ": " + typooptions::valueText(i));
      }
      overlayPopup.showWrapped(StrId::STR_TYPOGRAPHY_ENGINE, options, 3, 0, [this](int idx) {
        if (idx < 0 || idx >= typooptions::COUNT) return;
        if (typooptions::isSwitch(idx)) {
          typooptions::step(idx);
          applyTextSettingLive();
          return;
        }
        {
          RenderLock lock(*this);  // the list this opens from can still be drawing
          overlayPopup.show(typooptions::NAMES[idx], typooptions::choices(idx), typooptions::choice(idx),
                            [this, idx](int picked) {
                              typooptions::setChoice(idx, picked);
                              applyTextSettingLive();
                            });
        }
        overlayPopupReplaced = true;  // the list of seven is still on the screen under the new one
      });
      break;
    }
    default:
      return;
  }
  paintOverlayPopup();
}

void EpubReaderActivity::discardOverlayPage() {
  if (!overlayPageStored) return;
  renderer.discardStoredBwBuffer();
  overlayPageStored = false;
}

// Push freshly painted overlay chrome. Where the panel supports it the refresh
// is fired deferred: the loop keeps polling input while the waveform runs, so
// the chrome answers taps and buttons the moment it is visible instead of only
// after a blocking displayBuffer() returns. Caller must hold the RenderLock.
void EpubReaderActivity::pushOverlayRefresh() {
  if (renderer.supportsAsyncRefresh()) {
    renderer.displayBufferAsync(HalDisplay::FAST_REFRESH);
    overlayRefreshPending = true;
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}

// Wait out a pending deferred overlay refresh and reseed the panel's
// differential baseline from the framebuffer: the shadow-free async path skips
// the post-refresh resync, so without this the next FAST diff would run
// against the frame from before the chrome and leave stale pixels on the
// glass. Caller must hold the RenderLock.
void EpubReaderActivity::settleOverlayRefresh() {
  if (!overlayRefreshPending) return;
  overlayRefreshPending = false;
  renderer.cleanupGrayscaleWithFrameBuffer();  // waits, then reseeds the baseline
}

void EpubReaderActivity::openOverlay(Overlay target) {
  mappedInput.resetHomeButtonInput();
  const Overlay previous = overlay;
  overlay = target;
  if (!toolbarUi) toolbarUi = std::make_unique<ReaderToolbarUi>(renderer);
  if (previous == Overlay::None) toolbarUi->begin();
  // Buttons show a cursor from the start; touch boards only once a button moves it.
  panelCursorShown = !mappedInput.hasTouch();
  switch (target) {
    case Overlay::Toolbar:
      focusedTool = firstTool();
      break;
    case Overlay::Contents: {
      RenderLock lock;
      panelIndex = currentTocIndex();
      // Fresh viewport opening on the current chapter, cursor shown or not.
      toolbarUi->nav().reset(panelIndex);
      toolbarUi->nav().top = panelIndex;
      break;
    }
    case Overlay::Text:
      panelIndex = 0;
      buildTextRows();
      toolbarUi->nav().reset();
      break;
    case Overlay::More:
      panelIndex = 0;
      buildMoreActions();
      toolbarUi->nav().reset();
      break;
    default:
      break;
  }
  panelHoldJumped = false;

  // The page is already on screen and still in the framebuffer, so paint the
  // chrome straight onto it and push one refresh. requestUpdate() would
  // re-render the whole page first: slow, and visibly wrong, since that repaint
  // lands before the overlay does.
  //
  // Refresh mode: FAST for every overlay paint, first open included. The AA
  // pass only grays glyph edges, and residue a FAST differential leaves under
  // the sheet has not shown in practice; it also self-heals on the
  // Xteink-class panels, whose close path re-renders the page. If text or
  // images ever visibly ghost through the chrome, restore a HALF cleanup on
  // the first open (see #2190 for the mechanism).
  if (section && !pageBufferStale) {
    // Serialize against the render task: renderBook may be mid-page (status
    // bar included) in the shared framebuffer, and painting the chrome from
    // the loop task at the same time interleaves the two frames.
    RenderLock lock;
    settleOverlayRefresh();
    if (previous == Overlay::None) {
      // Snapshot the clean page so stepping back from a panel to the toolbar
      // (and closing, where supported) can restore it without a re-render.
      overlayPageStored = renderer.storeBwBuffer();
    } else if (overlayPageStored) {
      // Overlay -> overlay: wipe the previous chrome (toolbar header, sheet,
      // progress row) back to the clean page so none of it shows around or
      // through the new sheet; re-store for the next transition. No baseline
      // resync: the glass still shows the old chrome, and the differential
      // must keep diffing against it to erase it.
      renderer.restoreBwBuffer(/*resyncPanelBaseline=*/false);
      overlayPageStored = renderer.storeBwBuffer();
    }
    renderOverlay();
    pushOverlayRefresh();
  } else {
    requestUpdate();  // no page in the framebuffer: renderBook() draws the overlay once it is
  }
}

// Grayscale panels re-render to restore AA; other boards restore the B/W snapshot.
void EpubReaderActivity::closeOverlayToPage() {
  mappedInput.resetHomeButtonInput();
  overlay = Overlay::None;
  overlayPopup.dismiss();  // an option picker cannot outlive its panel
  toolbarUi.reset();       // ~1 KB of interaction table + props, only needed while open
  if (BoardConfig::isEegoA4()) pagesUntilFullRefresh = 1;
  if (!xteinkClassPanel() && overlayPageStored) {
    RenderLock lock;  // the render task shares the framebuffer
    settleOverlayRefresh();
    // No baseline resync: the glass shows the chrome, and erasing it needs
    // the differential to keep diffing against the last pushed frame.
    renderer.restoreBwBuffer(/*resyncPanelBaseline=*/false);
    overlayPageStored = false;
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
    return;
  }
  // UC8279 X4 Pro: the fast repaint left a faint copy of the toolbar on the glass (kos25k's
  // video); a Half cleanup clears it without the black flash.
  if (display.getController() == HalDisplay::Controller::UC8279) renderer.promoteNextRefresh(HalDisplay::HALF_REFRESH);
  discardOverlayPage();
  requestUpdate();  // redraw the clean page
}

// Quick settings pulled down over the toolbar or a panel (kos25k #15): back to the clean page, and the
// panel opens once that page is painted. A popup (an option picker, the quick menu) keeps the swipe.
bool EpubReaderActivity::closeMenuForPanel() {
  if (overlay == Overlay::None || !usesToolbarMenu() || overlayPopup.isActive() || quickMenuPopup.isActive()) {
    return false;
  }
  closeOverlayToPage();
  // Boards that put the stored page back at once paint it once more: the panel waits for a frame
  // finished after the menu closed.
  requestUpdate();
  return true;
}

void EpubReaderActivity::renderOverlay() {
  if (!epub || !section || !toolbarUi) return;

  ReaderToolbarUi::Model model;
  // The toolbar's tool pill is the button-navigation cursor: tap-first (same
  // convention as the panel lists), it only shows once a button has moved it.
  // Panels override below: there the pill marks the open panel on every board.
  model.activeTool = (overlay == Overlay::Toolbar && !panelCursorShown) ? -1 : focusedTool;
  model.contentsTool = contentsShown();
  // Strings the model points at live here until render() returns.
  std::string chapterTitle, pageInfo;

  if (overlay == Overlay::Toolbar) {
    chapterTitle = currentChapterTitle();
    const int pageCount = section->estimatedTotalPages();
    const float chapterProgress =
        pageCount > 0 ? static_cast<float>(section->currentPage + 1) / static_cast<float>(pageCount) : 0.0f;
    const float bookProgress = epub->visibleProgress(currentSpineIndex, chapterProgress);
    pageInfo = std::to_string(section->currentPage + 1) + "/" + std::to_string(pageCount) + "   " +
               std::to_string(clampPercent(static_cast<int>(bookProgress * 100.0f + 0.5f))) + "%";
    model.chapterTitle = chapterTitle.c_str();
    model.pageInfo = pageInfo.c_str();
    model.progressPermille = static_cast<int>(bookProgress * 1000.0f + 0.5f);
    toolbarUi->setModel(model);
    toolbarUi->render();
    return;
  }

  // Panels (Contents / Text / More): a bottom sheet over the page.
  model.panel = true;
  if (!mappedInput.hasTouch()) {
    model.denseRows = true;
  }
  // Tap-first: the cursor is only drawn once a button has moved it, so a
  // tapped row does not stay inverted after its action.
  model.selectedIndex = panelCursorShown ? panelIndex : -1;
  if (overlay == Overlay::Contents) {
    model.panelTitle = tr(STR_TOOL_CONTENTS);
    model.itemCount = epub->getTocItemsCount();
    model.rowText = [this](int i) {
      const auto item = epub->getTocItem(i);
      const int depth = item.level > 1 ? (item.level - 1) * 2 : 0;
      return std::string(depth, ' ') + item.title;
    };
    // Hidden flows: a chapter left out of the page count says so; a long press on the row changes it.
    if (epub->supportsHiddenFlows()) model.rowLongPress = true;
    // The other rows show the estimated book page the chapter starts on (the page browser of the book map).
    float pageFirst = 0.0f, pageScale = 0.0f;
    if (isVaultNote() || !bookPageScale(section->estimatedTotalPages(), pageFirst, pageScale)) pageScale = 0.0f;
    if (pageScale > 0.0f || epub->hasAnyHiddenSpine()) {
      model.rowValue = [this, pageFirst, pageScale](int i) {
        const int spine = epub->getTocItem(i).spineIndex;
        if (spine < 0) return std::string();
        if (epub->isSpineHidden(spine)) return std::string(tr(STR_CHAPTER_HIDDEN));
        const int page = bookmap::chapterStartPage(epub->visibleProgress(spine, 0.0f), pageFirst, pageScale);
        return page > 0 ? std::to_string(page) : std::string();
      };
    }
  } else if (overlay == Overlay::Text) {
    model.panelTitle = tr(STR_TOOL_TEXT);
    model.itemCount = static_cast<int>(textRows.size());
    model.rowText = [this](int i) { return textRowName(textRowAt(i)); };
    model.rowValue = [this](int i) { return textRowValue(textRowAt(i)); };
    model.rowCheckboxContext = this;
    model.rowCheckbox = [](void* ctx, int i, freeink::ui::ListItem& item) {
      const auto* self = static_cast<EpubReaderActivity*>(ctx);
      const int row = self->textRowAt(i);
      if (row == 4) GUI.setCheckboxRow(item, SETTINGS.hyphenationOn());
      if (row == 5) GUI.setCheckboxRow(item, SETTINGS.focusReadingEnabled);
      if (row == 12) GUI.setCheckboxRow(item, SETTINGS.embeddedStyle != 0);
      if (row == 13) GUI.setCheckboxRow(item, SETTINGS.scrollMode != 0);
    };
  } else {
    model.panelTitle = tr(STR_TOOL_MORE);
    model.itemCount = static_cast<int>(moreItems.size());
    model.rowText = [this](int i) { return moreRowName(i); };
    model.rowValue = [this](int i) { return moreRowValue(i); };
    model.rowCheckboxContext = this;
    model.rowCheckbox = [](void* ctx, int i, freeink::ui::ListItem& item) {
      const auto* self = static_cast<EpubReaderActivity*>(ctx);
      using MA = EpubReaderMenuActivity::MenuAction;
      const auto action = self->moreItems[i].action;
      if (action == MA::NIGHT_MODE) GUI.setCheckboxRow(item, SETTINGS.screenInverted);
      if (action == MA::HIDE_STATUS_BAR) GUI.setCheckboxRow(item, SETTINGS.statusBarHidden);
      if (action == MA::BLUETOOTH) GUI.setCheckboxRow(item, SETTINGS.ble.enabled);
      if (action == MA::FRONTLIGHT) GUI.setCheckboxRow(item, Frontlight.isOn());
    };
  }
  toolbarUi->setModel(model);
  toolbarUi->render();
}

void EpubReaderActivity::handleOverlayInput() {
  if (!toolbarUi) return;

  // A modal option picker over the panel owns all input while open.
  if (overlayPopup.isActive()) {
    overlayPopup.handleInput(mappedInput, [this] {
      if (overlayPopup.isActive() && !overlayPopupReplaced) {
        paintOverlayPopup();  // highlight moved
        return;
      }
      overlayPopupReplaced = false;
      // Dismissed or selected: erase the dialog -- clean page back, then the
      // panel over it (the dialog can overhang the sheet onto the page). A pick
      // that opened the next picker erases the same way, then draws the new one.
      RenderLock lock;
      settleOverlayRefresh();
      if (overlayPageStored) {
        renderer.restoreBwBuffer(/*resyncPanelBaseline=*/false);
        overlayPageStored = renderer.storeBwBuffer();
        renderOverlay();
        if (overlayPopup.isActive()) overlayPopup.render(renderer);
        pushOverlayRefresh();
      } else {
        requestUpdate();
      }
    });
    return;
  }
  const auto fastRedraw = [this] {
    RenderLock lock;  // the render task shares the framebuffer
    settleOverlayRefresh();
    renderOverlay();
    pushOverlayRefresh();
  };

  // Jump to another spine item (chapter scrub). The overlay stays up and is
  // re-drawn over the new page by renderBook().
  const auto gotoSpine = [this](int target) {
    const int spineCount = epub->getSpineItemsCount();
    target = std::clamp(target, 0, spineCount - 1);
    if (target != currentSpineIndex) {
      RenderLock lock;
      clearDeferredReposition();
      nextPageNumber = 0;
      currentSpineIndex = target;
      section.reset();
    }
    requestUpdate();
  };
  const auto toolOverlay = [](int tool) {
    return tool == 0 ? Overlay::Contents : (tool == 1 ? Overlay::Text : Overlay::More);
  };

  // Touch first: FreeInkUI routes the frame against the tap targets the last
  // render registered and hands back the action it mapped to.
  const auto routed = toolbarUi->route(mappedInput);

  // --- Toolbar ---
  if (overlay == Overlay::Toolbar) {
    switch (routed.event) {
      case ReaderToolbarUi::Event::Dismiss:
        closeOverlayToPage();
        return;
      case ReaderToolbarUi::Event::Tool:
        focusedTool = routed.value;
        openOverlay(toolOverlay(focusedTool));
        return;
      case ReaderToolbarUi::Event::PrevChapter:
        gotoSpine(currentSpineIndex - 1);
        return;
      case ReaderToolbarUi::Event::NextChapter:
        gotoSpine(currentSpineIndex + 1);
        return;
      case ReaderToolbarUi::Event::Scrub:
        gotoSpine(static_cast<int>((static_cast<float>(routed.permille) / 1000.0f) *
                                       static_cast<float>(epub->getSpineItemsCount() - 1) +
                                   0.5f));
        return;
      default:
        break;
    }
    if (routed.routed) return;  // a touch frame the chrome consumed (or dead space)

    if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
      closeOverlayToPage();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Left)) {
      focusedTool = stepTool(focusedTool, -1);
      panelCursorShown = true;
      fastRedraw();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Right)) {
      focusedTool = stepTool(focusedTool, 1);
      panelCursorShown = true;
      fastRedraw();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
      openOverlay(toolOverlay(focusedTool));
      return;
    }
    const bool prev = mappedInput.wasReleased(MappedInputManager::Button::Up);
    const bool next = mappedInput.wasReleased(MappedInputManager::Button::Down);
    if (prev || next) {
      gotoSpine(currentSpineIndex + (next ? 1 : -1));
    }
    return;
  }

  // --- Panels (Contents / Text / More) ---
  const int count = overlay == Overlay::Contents ? epub->getTocItemsCount()
                    : overlay == Overlay::Text   ? static_cast<int>(textRows.size())
                                                 : static_cast<int>(moreItems.size());
  const int pageRows = std::max(1, toolbarUi->visibleRows());

  // Activate the highlighted row: change a value / jump to a chapter / run an
  // action. Shared by the Confirm button and a row tap.
  const auto activateRow = [this, count, &fastRedraw] {
    if (panelIndex < 0 || panelIndex >= count) return;
    if (overlay == Overlay::Text) {
      const int textRow = textRowAt(panelIndex);  // the row's own number, wherever it sits in the panel now
      if (textRow == 0) {
        // Full font picker (built-in + SD fonts, live preview) -- the same
        // screen Settings uses; a popup cannot scroll a long font list.
        overlay = Overlay::None;
        overlayPopup.dismiss();
        discardOverlayPage();
        {
          RenderLock lock;  // the picker paints the framebuffer next
          settleOverlayRefresh();
        }
        startActivityForResult(std::make_unique<TextSettingsActivity>(renderer, mappedInput, &sdFontSystem.registry(),
                                                                      TextSettingsActivity::Tab::Family),
                               [this](const ActivityResult&) {
                                 applyReaderTextSettings();
                                 overlay = Overlay::Text;  // back to the Text panel
                                 panelIndex = 0;
                                 if (toolbarUi) toolbarUi->begin();  // the picker drew its own FUI screen
                                 requestUpdate();                    // re-render page + Text panel
                               });
      } else if (textRow == 4) {
        // Hyphenation is an on/off that can change while reading (kos25k); the chapter re-paginates.
        SETTINGS.toggleHyphenation();
        applyTextSettingLive();
      } else if (textRow == 5) {
        // Focus Reading is a genuine on/off: a tap toggles and applies live.
        SETTINGS.focusReadingEnabled = SETTINGS.focusReadingEnabled ? 0 : 1;
        applyTextSettingLive();
      } else if (textRow == 12) {
        // Style (kos25k #29): a book's own styling on or off; for a PDF's text, its headings, bold and italic.
        SETTINGS.embeddedStyle = SETTINGS.embeddedStyle ? 0 : 1;
        applyTextSettingLive();
      } else if (textRow == 13) {
        // Continuous scrolling (kos25k #30): the same pages either way, so nothing is laid out again; the view
        // starts at the top of the page that is open.
        SETTINGS.scrollMode = SETTINGS.scrollMode ? 0 : 1;
        SETTINGS.saveToFile();
        scrollRow = 0;
        pendingScroll = 0;
        discardOverlayPage();
        requestUpdate();
      } else {
        // Enum rows open the Settings-style option picker.
        showTextRowPopup(textRow);
      }
    } else if (overlay == Overlay::Contents) {
      const auto item = epub->getTocItem(panelIndex);
      if (item.spineIndex != -1) {
        RenderLock lock;
        clearDeferredReposition();
        currentSpineIndex = item.spineIndex;
        pendingAnchor = item.anchor;
        nextPageNumber = 0;
        section.reset();
      }
      overlay = Overlay::None;
      discardOverlayPage();
      requestUpdate();
    } else if (overlay == Overlay::More) {
      activateMoreRow(panelIndex);
    }
  };

  // Steps up to the toolbar -- the Back button and a tap on the page above
  // the sheet.
  const auto dismissPanel = [this, &fastRedraw] {
    overlay = Overlay::Toolbar;
    // Restore the snapshotted page under the toolbar instead of re-rendering
    // it (2+ refreshes -> one FAST). Re-store right away so another panel
    // round-trip can restore again.
    if (overlayPageStored) {
      {
        RenderLock lock;  // the render task shares the framebuffer
        settleOverlayRefresh();
        // No baseline resync: the glass shows the panel, and erasing it needs
        // the differential to keep diffing against the last pushed frame.
        renderer.restoreBwBuffer(/*resyncPanelBaseline=*/false);
        overlayPageStored = renderer.storeBwBuffer();
      }
      fastRedraw();  // takes its own RenderLock
      return;
    }
    requestUpdate();
  };

  // Pages the list by one screen of rows through the nav (measured page size,
  // no-op at the ends). A shown cursor rides along so the buttons continue
  // from what is visible; on touch boards only the viewport moves.
  const auto pageList = [this, count, pageRows, &fastRedraw](int direction) {
    if (count <= 0) return;
    const bool moved = toolbarUi->nav().scrollBy(direction * pageRows, count);
    if (panelCursorShown) {
      panelIndex = std::clamp(panelIndex + direction * pageRows, 0, count - 1);
      fastRedraw();
      return;
    }
    if (moved) fastRedraw();
  };

  switch (routed.event) {
    case ReaderToolbarUi::Event::Dismiss:
      dismissPanel();
      return;
    case ReaderToolbarUi::Event::Tool: {
      // Sheet-bottom tool switcher: hop straight to another panel.
      const Overlay target = toolOverlay(routed.value);
      if (target != overlay) {
        focusedTool = routed.value;
        openOverlay(target);
      }
      return;
    }
    case ReaderToolbarUi::Event::Row:
      // A tap on the right-edge strip pages the sheet instead (upper half =
      // previous page, lower half = next): swipes are unreliable on etched
      // glass, and a long contents list needs a fast way through.
      if (routed.x >= renderer.getScreenWidth() - 44) {
        pageList(routed.y >= renderer.getScreenHeight() - (renderer.getScreenHeight() * 62) / 200 ? 1 : -1);
        return;
      }
      panelIndex = routed.value;
      panelCursorShown = false;
      if (routed.longPress && overlay == Overlay::Contents) {
        toggleChapterHidden(panelIndex);
        fastRedraw();
        return;
      }
      activateRow();
      return;
    default:
      break;
  }
  // Swipe up/down pages the list. Checked before the routed-frame return:
  // FUI routes every touch frame over the sheet, so a swipe's frames count as
  // routed (without dispatching -- too much travel for a tap) and the gesture
  // would otherwise never be seen.
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up || swipe == MappedInputManager::SwipeDir::Down) {
    pageList(swipe == MappedInputManager::SwipeDir::Up ? 1 : -1);
    return;
  }
  if (routed.routed) return;  // consumed by the chrome (title band, dead space)

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    dismissPanel();
    return;
  }

  // Buttons: holding Confirm on a chapter hides it from the page count or shows it again (the release that
  // follows is swallowed by wasLongPressed, so it does not also open the chapter).
  if (overlay == Overlay::Contents && panelCursorShown && epub->supportsHiddenFlows() &&
      mappedInput.wasLongPressed(MappedInputManager::Button::Confirm, PANEL_HIDE_HOLD_MS)) {
    toggleChapterHidden(panelIndex);
    fastRedraw();
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    activateRow();
    return;
  }

  // Up/Down (side) and Left/Right (front) move the cursor: a tap steps one
  // row, holding past PANEL_HOLD_MS jumps PANEL_HOLD_STEP rows in one go, which
  // is how you cross a hundreds-of-chapters contents list without a press per
  // row. The jump fires once on the hold and swallows the release that ends it,
  // so it never doubles up with the tap step.
  if (count > 0) {
    const bool up = mappedInput.isPressed(MappedInputManager::Button::Up) ||
                    mappedInput.isPressed(MappedInputManager::Button::Left);
    const bool down = mappedInput.isPressed(MappedInputManager::Button::Down) ||
                      mappedInput.isPressed(MappedInputManager::Button::Right);
    if (!panelHoldJumped && (up || down) && mappedInput.getHeldTime() >= PANEL_HOLD_MS) {
      const int step = down ? PANEL_HOLD_STEP : -PANEL_HOLD_STEP;
      panelIndex = std::clamp(panelIndex + step, 0, count - 1);
      panelHoldJumped = true;
      panelCursorShown = true;
      fastRedraw();
      return;
    }

    const bool releasedUp = mappedInput.wasReleased(MappedInputManager::Button::Up) ||
                            mappedInput.wasReleased(MappedInputManager::Button::Left);
    const bool releasedDown = mappedInput.wasReleased(MappedInputManager::Button::Down) ||
                              mappedInput.wasReleased(MappedInputManager::Button::Right);
    if (releasedUp || releasedDown) {
      if (!panelHoldJumped) {
        panelIndex = releasedUp ? ButtonNavigator::previousIndex(panelIndex, count)
                                : ButtonNavigator::nextIndex(panelIndex, count);
        panelCursorShown = true;
        fastRedraw();
      }
      panelHoldJumped = false;
    }
  }
}

// First paint of the option picker over the panel (and highlight repaints).
// The dialog draws over the current framebuffer without clearing; erasing it
// on dismissal is the popup gate's restore in handleOverlayInput().
void EpubReaderActivity::paintOverlayPopup() {
  RenderLock lock;
  settleOverlayRefresh();
  overlayPopup.render(renderer);
  pushOverlayRefresh();
}

void EpubReaderActivity::applyReaderTextSettings() {
  {
    RenderLock lock;
    if (section) {
      rememberCurrentContentOffset();
      cachedSpineIndex = currentSpineIndex;
      cachedChapterTotalPageCount = section->pageCount;
      nextPageNumber = section->currentPage;
    }
    // Release the old parser and page table before settings serialization needs heap.
    section.reset();  // force re-pagination with the new settings
  }
  // A PDF's text carries its headings, bold and italic as style marks: the Style setting turns them into tags or drops
  // them when the book's HTML is made, so a change throws that HTML (and the pages built from it) away.
  if (epub && TxtToHtml::isPdfText(epub->getPath()) && pdfStyledLoaded != (SETTINGS.embeddedStyle != 0)) {
    pdfStyledLoaded = SETTINGS.embeddedStyle != 0;
    TxtToHtml::setPdfStyled(pdfStyledLoaded);
    Txt::syncPdfStyle(epub->getPath(), epub->getCachePath(), pdfStyledLoaded);
  }
  SETTINGS.saveToFile();
  // (Re)load or unload the selected SD-card font for the current family/size.
  // The reader otherwise only loads SD fonts on book open, so without this an
  // in-reader font change wouldn't take effect until re-opening the book.
  // Locked because the render task can load or unload SD font variants too.
  RenderLock lock;
  sdFontSystem.ensureLoaded(renderer);
}

// The More panel carries everything the classic list menu offers except the
// two entries that have their own tool (chapters -> Contents, text -> Text).
void EpubReaderActivity::buildMoreActions() {
  using MA = EpubReaderMenuActivity::MenuAction;
  EpubReaderMenuActivity::buildMenuItems(moreItems, !currentPageFootnotes.empty(), !cachedBookmarks.empty(),
                                         CLIPPINGS.hasClippings(), isVaultNote(), FAVOURITES.contains(epub->getPath()),
                                         hasBookMap(), contentsShown());
  EpubReaderMenuActivity::arrangeMoreItems(moreItems);

  // The reader's own arrangement (kos25k #15): the stored order, without what they hid. Back and Go home stay.
  std::vector<int> defaults;
  defaults.reserve(moreItems.size());
  for (const auto& item : moreItems) defaults.push_back(EpubReaderMenuActivity::layoutId(item.action));
  static_assert(static_cast<int>(MA::READING_PRESETS) < menulayout::MAX_ID, "menu actions fit the layout mask");
  static_assert(static_cast<int>(MA::BOOK_MAP) == static_cast<int>(MA::READING_PRESETS) + 1 &&
                    EpubReaderMenuActivity::layoutId(MA::BOOK_MAP) < menulayout::MAX_ID,
                "the last action has a layout id inside the mask");
  const uint32_t locked =
      menulayout::maskOf(static_cast<int>(MA::BACK)) | menulayout::maskOf(static_cast<int>(MA::GO_HOME));
  const std::vector<int> shown = menulayout::arrange(defaults, SETTINGS.moreMenuOrder, SETTINGS.moreMenuHidden, locked);
  std::vector<EpubReaderMenuActivity::MenuItem> arranged;
  arranged.reserve(shown.size());
  for (const int id : shown) {
    const auto it = std::find_if(moreItems.begin(), moreItems.end(), [id](const auto& item) {
      return EpubReaderMenuActivity::layoutId(item.action) == id;
    });
    if (it != moreItems.end()) arranged.push_back(*it);
  }
  moreItems = std::move(arranged);
}

std::string EpubReaderActivity::moreRowName(int row) const {
  return row >= 0 && row < static_cast<int>(moreItems.size()) ? I18N.get(moreItems[row].labelId) : "";
}

std::string EpubReaderActivity::moreRowValue(int row) const {
  using MA = EpubReaderMenuActivity::MenuAction;
  static constexpr StrId kOrient[] = {StrId::STR_PORTRAIT, StrId::STR_LANDSCAPE_CW, StrId::STR_ORIENTATION_INVERTED,
                                      StrId::STR_LANDSCAPE_CCW};
  static_assert(std::size(kOrient) == CrossPointSettings::ORIENTATION_COUNT, "orientation labels");
  if (row < 0 || row >= static_cast<int>(moreItems.size())) return "";
  switch (moreItems[row].action) {
    case MA::ROTATE_SCREEN:
      return I18N.get(kOrient[SETTINGS.orientation % CrossPointSettings::ORIENTATION_COUNT]);
    case MA::AUTO_PAGE_TURN:
      return (autoTurnOption == 0 || autoTurnOption >= static_cast<int>(std::size(PAGE_TURN_RATES)))
                 ? std::string(tr(STR_STATE_OFF))
                 : std::to_string(PAGE_TURN_RATES[autoTurnOption]);
    default:
      return "";
  }
}

void EpubReaderActivity::activateMoreRow(int row) {
  using MA = EpubReaderMenuActivity::MenuAction;
  if (row < 0 || row >= static_cast<int>(moreItems.size())) return;
  {
    RenderLock lock;  // several actions launch screens that paint the framebuffer
    settleOverlayRefresh();
  }
  const auto action = moreItems[row].action;
  // In-place toggles keep the panel open and re-render the page beneath it.
  switch (action) {
    case MA::ROTATE_SCREEN: {
      static constexpr StrId kOrientIds[] = {StrId::STR_PORTRAIT, StrId::STR_LANDSCAPE_CW,
                                             StrId::STR_ORIENTATION_INVERTED, StrId::STR_LANDSCAPE_CCW};
      static_assert(std::size(kOrientIds) == CrossPointSettings::ORIENTATION_COUNT, "orientation options");
      overlayPopup.show(StrId::STR_ORIENTATION, kOrientIds, static_cast<int>(std::size(kOrientIds)),
                        SETTINGS.orientation % CrossPointSettings::ORIENTATION_COUNT, [this](int idx) {
                          if (idx == SETTINGS.orientation) return;
                          applyOrientation(static_cast<uint8_t>(idx));
                          // The stored page is laid out for the old orientation.
                          discardOverlayPage();
                          requestUpdate();
                        });
      paintOverlayPopup();
      return;
    }
    case MA::AUTO_PAGE_TURN: {
      std::vector<std::string> labels;
      labels.reserve(std::size(PAGE_TURN_RATES));
      labels.emplace_back(tr(STR_STATE_OFF));
      for (size_t i = 1; i < std::size(PAGE_TURN_RATES); ++i) labels.push_back(std::to_string(PAGE_TURN_RATES[i]));
      overlayPopup.show(StrId::STR_AUTO_TURN_PAGES_PER_MIN, labels, autoTurnOption, [this](int idx) {
        autoTurnOption = idx;
        toggleAutoPageTurn(static_cast<uint8_t>(idx));
      });
      paintOverlayPopup();
      return;
    }
    case MA::READING_PRESETS:
      showReadingPresetsPopup();
      return;
    case MA::BLUETOOTH:
      EpubReaderMenuActivity::toggleBluetooth();
      {
        RenderLock lock;
        renderOverlay();
        pushOverlayRefresh();
      }
      return;
    case MA::HIDE_STATUS_BAR:
      SETTINGS.statusBarHidden = SETTINGS.statusBarHidden == 0 ? 1 : 0;
      applyTextSettingLive();  // the text takes (or gives back) the room, so the book is laid out again
      return;
    case MA::NIGHT_MODE:
      SETTINGS.screenInverted = SETTINGS.screenInverted == 0 ? 1 : 0;
      SETTINGS.saveToFile();
      discardOverlayPage();
      requestUpdate();
      return;
    case MA::FRONTLIGHT: {
      const bool lightOn = !Frontlight.isOn();
      Frontlight.setOn(lightOn);
      SETTINGS.frontlightOn = lightOn ? 1 : 0;
      SETTINGS.saveToFile();
      {
        RenderLock lock;  // the render task shares the framebuffer
        renderOverlay();
        renderer.displayBuffer(HalDisplay::FAST_REFRESH);
      }
      return;
    }
    default:
      break;
  }
  // Leaf actions open their own screen / perform the action; close the overlay first.
  overlay = Overlay::None;
  if ((action == MA::GO_TO_PERCENT || action == MA::GO_TO_PAGE) && overlayPageStored) {
    // The percent dialog is a popup over the current frame: wipe the toolbar
    // chrome back to the clean page first so the dialog draws over the page,
    // not the sheet. No refresh push — the dialog's first frame carries it.
    RenderLock lock;
    settleOverlayRefresh();
    renderer.restoreBwBuffer(/*resyncPanelBaseline=*/false);
    overlayPageStored = false;
  } else {
    discardOverlayPage();
  }
  if (action == MA::TOGGLE_BOOKMARK) {
    // No child activity here to trigger the re-render the list menu relies on:
    // show the same confirmation popup the long-press path does.
    showBookmarkMessage = addBookmark();
    bookmarkMessageTime = millis();
    requestUpdate();
    return;
  }
  onReaderMenuConfirm(action);
  // Child screens re-render the reader on Pop; GO_HOME/DELETE_CACHE leave the
  // reader entirely. In-place actions would otherwise leave the closed panel
  // on screen.
  if (action != MA::GO_HOME && action != MA::DELETE_CACHE) requestUpdate();
}

namespace {
// The ten slot names for a picker; unused slots say so.
std::vector<std::string> readingPresetSlotLabels(const int current) {
  std::vector<std::string> labels;
  labels.reserve(ReadingPresetsStore::SLOTS);
  for (int i = 0; i < ReadingPresetsStore::SLOTS; ++i) {
    const auto& preset = READING_PRESET_STORE.slot(i);
    std::string label = preset.name;
    if (!preset.saved) {
      label += std::string(" (") + tr(STR_PRESET_EMPTY) + ")";
    } else if (i == current) {
      label += std::string(" (") + tr(STR_PRESET_IN_USE) + ")";
    }
    labels.push_back(std::move(label));
  }
  return labels;
}
}  // namespace

void EpubReaderActivity::showReadingPresetsPopup() {
  READING_PRESET_STORE.ensureLoaded();
  const int current = READING_PRESET_STORE.currentSlot();
  std::vector<std::string> options = readingPresetSlotLabels(current);
  options.insert(options.begin(), tr(STR_SAVE_PRESET));
  overlayPopup.show(StrId::STR_READING_PRESETS, options, current < 0 ? 0 : current + 1, [this](int idx) {
    if (idx == 0) {
      // Which slot to save into. handleInput moved the running callback out of the popup, so showing the
      // next picker from here is safe; the panel loop paints it (the popup is active again).
      const int cur = READING_PRESET_STORE.currentSlot();
      RenderLock lock(*this);  // the list this opens from can still be drawing
      overlayPopup.show(StrId::STR_SAVE_PRESET, readingPresetSlotLabels(cur), cur < 0 ? 0 : cur,
                        [this](int slot) { saveReadingPresetFromReader(slot); });
      return;
    }
    bool gesturesSet = false;
    if (READING_PRESET_STORE.apply(idx - 1, &gesturesSet)) applyTextSettingLive();
    if (gesturesSet) {  // a preset saved with "Include gestures": say that the touches changed too
      clippingMessage = StrId::STR_PRESET_GESTURES_SET;
      showClippingMessage = true;
      clippingMessageTime = millis();
    }
  });
  paintOverlayPopup();
}

// The Quick Menu: the actions chosen in Settings > Reader > Gestures, or the default six. The light entries are
// left out on a board without a frontlight.
void EpubReaderActivity::showQuickMenu() {
  if (!section || overlay != Overlay::None) return;
  gestures::Action items[gestures::kQuickMenuSize];
  const int count = gestures::quickMenuItems(SETTINGS.quickMenu, items);
  std::vector<gestures::Action> actions;
  std::vector<std::string> labels;
  for (int i = 0; i < count; ++i) {
    const bool light = items[i] == gestures::ToggleFrontlight || items[i] == gestures::LightPanel;
    if (light && !Frontlight.present()) continue;
    actions.push_back(items[i]);
    labels.emplace_back(I18N.get(gesturelabels::action(items[i])));
  }
  if (actions.empty()) return;
  pendingManualTurn = 0;
  quickMenuPopup.show(StrId::STR_QUICK_MENU, labels, 0, [this, actions](const int idx) {
    if (idx >= 0 && idx < static_cast<int>(actions.size())) pendingQuickAction = actions[idx];
  });
  requestUpdate();
}

bool EpubReaderActivity::runReaderAction(const gestures::Action action) {
  // Nothing to act on at the end-of-book screen (no page layout): the page-bound actions do nothing there.
  if (!section && (action == gestures::NextChapter || action == gestures::PrevChapter || action == gestures::Bookmark ||
                   action == gestures::QuickMenu)) {
    return false;
  }
  switch (action) {
    case gestures::NextPage:
    case gestures::PrevPage:
      // From the Quick Menu; a gesture's page turn goes through the loop's own path.
      pendingManualTurn = action == gestures::NextPage ? 1 : -1;
      pendingManualTurnTouch = false;
      return true;
    case gestures::NextChapter:
    case gestures::PrevChapter: {
      const bool succeeded = skipPages(action == gestures::NextChapter ? 1 : -1);
      notePageTurn(false, succeeded);  // a skip is navigation, not reading
      requestUpdate();
      return true;
    }
    case gestures::ReaderMenu:
      if (usesToolbarMenu() && section) {
        pendingManualTurn = 0;
        openOverlay(Overlay::Toolbar);
      } else {
        openReaderMenu();
      }
      return true;
    case gestures::QuickMenu:
      showQuickMenu();
      return true;
    case gestures::ToggleNight:
      SETTINGS.screenInverted = SETTINGS.screenInverted == 0 ? 1 : 0;
      SETTINGS.saveToFile();
      requestUpdate();
      return true;
    case gestures::ToggleFrontlight: {
      if (!Frontlight.present()) return true;
      const bool lightOn = !Frontlight.isOn();
      Frontlight.setOn(lightOn);
      SETTINGS.frontlightOn = lightOn ? 1 : 0;
      SETTINGS.saveToFile();
      return true;
    }
    case gestures::LightPanel:
      // The same screen the swipe down from the top edge opens (ActivityManager).
      if (Frontlight.present()) {
        activityManager.pushActivity(std::make_unique<FrontlightPanelActivity>(renderer, mappedInput));
      }
      return true;
    case gestures::Bookmark:
      if (!section) return true;  // the end-of-book page has nothing to mark
      showBookmarkMessage = addBookmark();
      bookmarkMessageTime = millis();
      requestUpdate();
      return true;
    case gestures::Refresh:
      pagesUntilFullRefresh = 1;  // the next page paint is the cleaning one
      requestUpdate();
      return true;
    case gestures::GoHome:
      goHome();
      return true;
    case gestures::Screenshot: {
      {
        RenderLock lock;
        pendingScreenshot = true;
      }
      requestUpdate();
      return true;
    }
    case gestures::Default:
    case gestures::None:
    default:
      return false;
  }
}

void EpubReaderActivity::saveReadingPresetFromReader(const int slot) {
  if (slot < 0 || slot >= ReadingPresetsStore::SLOTS) return;
  // The keyboard screen paints the whole framebuffer: close the panel first, as the font picker does.
  overlay = Overlay::None;
  overlayPopup.dismiss();
  discardOverlayPage();
  {
    RenderLock lock;
    settleOverlayRefresh();
  }
  auto keyboard = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_PRESET_NAME),
                                                           READING_PRESET_STORE.slot(slot).name,
                                                           readingpresets::kNameCapacity - 1, InputType::Text);
  if (!keyboard) {
    requestUpdate();
    return;
  }
  startActivityForResult(std::move(keyboard), [this, slot](const ActivityResult& result) {
    // From the book the slot keeps its choice: a preset that carries gestures is saved with the current ones, any
    // other stays layout only ("Include gestures" is asked in Settings > Reader > Reading presets).
    if (!result.isCancelled) {
      const auto& existing = READING_PRESET_STORE.slot(slot);
      READING_PRESET_STORE.saveCurrent(slot, std::get<KeyboardResult>(result.data).text,
                                       existing.saved && existing.hasGestures);
    }
    requestUpdate();
  });
}

// Saves the place, drops this note's converted copy and page cache, and opens `path` again: after
// a task was ticked, the page comes back with the new box.
void EpubReaderActivity::reopenNote(const std::string& path) {
  {
    RenderLock lock;
    if (epub && section) {
      if (!saveProgress(currentSpineIndex, section->currentPage, section->pageCount)) {
        LOG_ERR("ERS", "Failed to save progress before reopening the note");
      }
      section.reset();
    }
    if (epub) {
      // clearCache() removes the whole cache folder, progress.bin with it: keep the place just saved.
      const std::string progressPath = epub->getCachePath() + "/progress.bin";
      std::string progress;
      const bool kept = Storage.exists(progressPath.c_str()) &&
                        Storage.readFileToString("ERS", progressPath, 64, progress) && !progress.empty();
      epub->clearCache();
      if (kept) {
        epub->setupCacheDir();
        HalFile f;
        if (!Storage.openFileForWrite("ERS", progressPath, f) ||
            f.write(reinterpret_cast<const uint8_t*>(progress.data()), progress.size()) != progress.size()) {
          LOG_ERR("ERS", "Failed to keep the note's place");
        }
      }
    }
  }
  activityManager.goToReader(path);
}

// Home in a vault note opens the vault's home note (Homepage plugin, Home.md or index.md), or its top
// folder when there is none or it is open already. Books, and notes outside a vault, go to the Home screen.
void EpubReaderActivity::goHome() {
  if (!isVaultNote() || !vaultpaths::isUnderVaults(bookPath)) {
    onGoHome();
    return;
  }
  const auto fs = vaultsd::fs();
  const std::string root = vaultlink::vaultRoot(bookPath, fs);
  const std::string home = vaulthome::resolve(root, fs);
  if (!home.empty() && !vaultlink::sameName(home, bookPath)) {
    vaultnav::openFrom(bookPath, home);  // Back returns to this note
    return;
  }
  activityManager.goToFileBrowser(root);
}

void EpubReaderActivity::toggleTask(const std::string& href) {
  const auto result = vaultedit::toggleTask(bookPath, href);
  if (result == vaultedit::Result::Failed) {
    RenderLock lock;
    GUI.drawPopup(renderer, tr(STR_NOTE_SAVE_FAILED));
    return;
  }
  // Changed: the file is not what this page was made from; showing it again is the answer.
  reopenNote(bookPath);
}

void EpubReaderActivity::askNoteTitle(const bool rename) {
  const std::string current = FsHelpers::getFileNameWithoutExtension(bookPath);
  auto keyboard = makeUniqueNoThrow<KeyboardEntryActivity>(
      renderer, mappedInput, I18N.get(rename ? StrId::STR_RENAME_NOTE : StrId::STR_NEW_NOTE), rename ? current : "",
      100, InputType::Text);
  if (!keyboard) return;
  startActivityForResult(std::move(keyboard), [this, rename](const ActivityResult& result) {
    if (result.isCancelled) {
      requestUpdate();
      return;
    }
    const std::string title = std::get<KeyboardResult>(result.data).text;
    std::string path;
    // The links to a renamed note are found while they still lead to its old name.
    auto links = std::make_shared<linkupdate::Plan>();
    const std::string oldPath = bookPath;
    if (rename && vaultedit::validTitle(title)) {
      RenderLock lock;
      GUI.drawPopup(renderer, tr(STR_FINDING_LINKS));
      *links = linkupdate::plan(oldPath);
    }
    const auto r = rename ? vaultedit::renameNote(bookPath, title, path)
                          : vaultedit::createNote(FsHelpers::extractFolderPath(bookPath), title, path);
    if (r == vaultedit::Result::Ok) {
      if (rename && links->links > 0) {
        askUpdateLinks(links, oldPath, path);
      } else if (rename) {
        reopenNote(path);
      } else {
        activityManager.goToReader(path);
      }
      return;
    }
    RenderLock lock;
    GUI.drawPopup(renderer, I18N.get(r == vaultedit::Result::Exists    ? StrId::STR_NOTE_EXISTS
                                     : r == vaultedit::Result::BadName ? StrId::STR_NOTE_BAD_NAME
                                                                       : StrId::STR_NOTE_SAVE_FAILED));
  });
}

// After a rename: asks before changing the notes that link to it (Phase 4), then reports.
void EpubReaderActivity::askUpdateLinks(const std::shared_ptr<linkupdate::Plan>& links, const std::string& oldPath,
                                        const std::string& newPath) {
  char body[96];
  snprintf(body, sizeof(body), tr(STR_UPDATE_LINKS_BODY), static_cast<unsigned>(links->links),
           static_cast<unsigned>(links->notes.size()));
  auto dialog = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_UPDATE_LINKS), body,
                                                        tr(STR_LEAVE_LINKS), tr(STR_UPDATE_LINKS_YES));
  if (!dialog) {
    reopenNote(newPath);
    return;
  }
  startActivityForResult(std::move(dialog), [this, links, oldPath, newPath](const ActivityResult& result) {
    if (result.isCancelled) {
      reopenNote(newPath);
      return;
    }
    linkupdate::Outcome outcome;
    {
      RenderLock lock;
      GUI.drawPopup(renderer, tr(STR_UPDATING_LINKS));
      outcome = linkupdate::apply(*links, oldPath, newPath, FsHelpers::getFileNameWithoutExtension(newPath));
    }
    char text[128];
    snprintf(text, sizeof(text), tr(STR_LINKS_UPDATED), static_cast<unsigned>(outcome.links),
             static_cast<unsigned>(outcome.notes));
    std::string message = text;
    if (outcome.failed + links->skipped > 0) {
      snprintf(text, sizeof(text), tr(STR_LINKS_NOT_UPDATED), static_cast<unsigned>(outcome.failed + links->skipped));
      message += " ";
      message += text;
    }
    const std::string ok = tr(STR_OK_BUTTON);
    auto report = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_UPDATE_LINKS), message, ok, ok);
    if (!report) {
      reopenNote(newPath);
      return;
    }
    startActivityForResult(std::move(report), [this, newPath](const ActivityResult&) { reopenNote(newPath); });
  });
}

void EpubReaderActivity::confirmDeleteNote() {
  auto dialog = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_DELETE_NOTE_CONFIRM),
                                                        FsHelpers::getFileNameWithoutExtension(bookPath));
  if (!dialog) return;
  startActivityForResult(std::move(dialog), [this](const ActivityResult& result) {
    if (result.isCancelled) {
      requestUpdate();
      return;
    }
    const std::string folder = FsHelpers::extractFolderPath(bookPath);
    {
      RenderLock lock;
      section.reset();
    }
    if (vaultedit::trashNote(bookPath) != vaultedit::Result::Ok) {
      RenderLock lock;
      GUI.drawPopup(renderer, tr(STR_NOTE_SAVE_FAILED));
      return;
    }
    activityManager.goToFileBrowser(folder);
  });
}

void EpubReaderActivity::navigateToHref(const std::string& hrefStr, const bool savePosition) {
  if (!epub) return;

  // [[Links]] in vault notes open another note in a new reader.
  std::string sameNoteAnchor;
  if (const auto followed = vaultnav::follow(bookPath, hrefStr, &sameNoteAnchor);
      followed != vaultnav::Follow::NotVaultLink) {
    if (followed == vaultnav::Follow::SameNote) {
      // [[ThisNote#Heading]]: jump inside the note, like [[#Heading]].
      if (!sameNoteAnchor.empty()) navigateToHref("#" + sameNoteAnchor, savePosition);
      return;
    }
    if (followed == vaultnav::Follow::NotFound) {
      RenderLock lock;
      GUI.drawPopup(renderer, tr(STR_NOTE_NOT_FOUND));
    }
    return;
  }

  std::string anchor;
  const auto hashPos = hrefStr.find('#');
  if (hashPos != std::string::npos && hashPos + 1 < hrefStr.size()) {
    anchor = hrefStr.substr(hashPos + 1);
  }

  bool sameFile = !hrefStr.empty() && hrefStr[0] == '#';
  int targetSpineIndex = sameFile ? currentSpineIndex : epub->resolveHrefToSpineIndex(hrefStr);

  if (targetSpineIndex < 0) {
    LOG_DBG("ERS", "Could not resolve href: %s", hrefStr.c_str());
    return;
  }

  if (savePosition) {
    // Full: drop the oldest entry so Back always returns from the newest jump.
    if (footnoteDepth == MAX_FOOTNOTE_DEPTH) {
      std::copy(savedPositions + 1, savedPositions + MAX_FOOTNOTE_DEPTH, savedPositions);
      footnoteDepth--;
    }
    // A child screen (menu, footnote list) may have released the section;
    // nextPageNumber then holds the page it was on.
    const int page = section ? section->currentPage : nextPageNumber;
    savedPositions[footnoteDepth] = {currentSpineIndex, page};
    footnoteDepth++;
    LOG_DBG("ERS", "Saved position [%d]: spine %d, page %d", footnoteDepth, currentSpineIndex, page);
  }

  {
    RenderLock lock;
    clearDeferredReposition();
    pendingAnchor = std::move(anchor);
    currentSpineIndex = targetSpineIndex;
    nextPageNumber = 0;
    section.reset();
  }
  requestUpdate();
  LOG_DBG("ERS", "Navigated to spine %d for href: %s", targetSpineIndex, hrefStr.c_str());
}

void EpubReaderActivity::saveLinkStack() const {
  // [depth] then depth x (spine u16 LE, page u16 LE)
  uint8_t data[1 + MAX_FOOTNOTE_DEPTH * 4];
  size_t size = 0;
  data[size++] = static_cast<uint8_t>(footnoteDepth);
  for (int i = 0; i < footnoteDepth; i++) {
    const SavedPosition& pos = savedPositions[i];
    data[size++] = pos.spineIndex & 0xFF;
    data[size++] = (pos.spineIndex >> 8) & 0xFF;
    data[size++] = pos.pageNumber & 0xFF;
    data[size++] = (pos.pageNumber >> 8) & 0xFF;
  }
  HalFile f;
  if (!Storage.openFileForWrite("ERS", epub->getCachePath() + "/links.bin", f)) return;
  if (f.write(data, size) != size) LOG_ERR("ERS", "Failed to write link stack");
}

void EpubReaderActivity::loadLinkStack() {
  const std::string path = epub->getCachePath() + "/links.bin";
  if (!Storage.exists(path.c_str())) return;
  {
    HalFile f;
    uint8_t data[1 + MAX_FOOTNOTE_DEPTH * 4];
    if (Storage.openFileForRead("ERS", path, f)) {
      const int size = f.read(data, sizeof(data));
      const int depth = size > 0 ? data[0] : 0;
      if (depth >= 1 && depth <= MAX_FOOTNOTE_DEPTH && size == 1 + depth * 4) {
        const int spineCount = epub->getSpineItemsCount();
        bool valid = true;
        for (int i = 0; i < depth; i++) {
          const uint8_t* p = data + 1 + i * 4;
          savedPositions[i] = {p[0] | (p[1] << 8), p[2] | (p[3] << 8)};
          valid = valid && savedPositions[i].spineIndex < spineCount;
        }
        if (valid) {
          footnoteDepth = depth;
          LOG_DBG("ERS", "Loaded link stack, depth %d", depth);
        }
      }
    }
  }
  // Consumed once: a later exit rewrites it, and an unclean shutdown must not
  // resurrect a stale stack.
  Storage.remove(path.c_str());
}

void EpubReaderActivity::restoreSavedPosition() {
  if (footnoteDepth <= 0) return;
  footnoteDepth--;
  const auto& pos = savedPositions[footnoteDepth];
  LOG_DBG("ERS", "Restoring position [%d]: spine %d, page %d", footnoteDepth, pos.spineIndex, pos.pageNumber);

  {
    RenderLock lock;
    clearDeferredReposition();
    currentSpineIndex = pos.spineIndex;
    nextPageNumber = pos.pageNumber;
    section.reset();
  }
  requestUpdate();
}

void EpubReaderActivity::loadCachedBookmarks() {
  cachedBookmarks.clear();
  if (!epub) {
    currentPageBookmarked = false;
    return;
  }

  bookmarksLoaded = BookmarkFile::load(epub->getPath(), cachedBookmarks);
  updateBookmarkFlag();
}

bool EpubReaderActivity::addBookmark() {
  if (!section || !epub) return false;
  const auto fail = [this] {
    clippingMessage = StrId::STR_REMOTE_ERR_FILE;
    showClippingMessage = true;
    clippingMessageTime = millis();
    requestUpdate();
    return false;
  };
  // Saving a list that was not read would erase the bookmarks on the card.
  if (!bookmarksLoaded) loadCachedBookmarks();
  if (!bookmarksLoaded) return fail();
  LOG_DBG("ERS", "Toggle bookmark at spine %d, page %d", currentSpineIndex, section ? section->currentPage : -1);
  int currentPage;
  int pageCount;
  {
    RenderLock lock;
    pageCount = section->estimatedTotalPages();
    currentPage = section->currentPage;
  }

  SavedProgressPosition progress = ProgressMapper::toSavedProgress(epub, getCurrentPosition());
  const ProgressRange pageRange = getPageProgressRange(epub, currentSpineIndex, currentPage, pageCount);

  const size_t bookmarkCountBeforeToggle = cachedBookmarks.size();
  cachedBookmarks.erase(std::remove_if(cachedBookmarks.begin(), cachedBookmarks.end(),
                                       [&](const BookmarkEntry& b) {
                                         return bookmarkMatchesProgress(b, currentSpineIndex, currentPage, pageCount,
                                                                        pageRange);
                                       }),
                        cachedBookmarks.end());
  if (cachedBookmarks.size() != bookmarkCountBeforeToggle) {
    bookmarkRemoved = true;
    currentPageBookmarked = false;
  } else {
    std::string pageText;
    if (currentPage >= 0 && currentPage < pageCount) {
      pageText = section->getTextFromSectionFile();
    }
    BookmarkEntry entry;
    entry.percentage = progress.percentage;
    entry.xpath = progress.xpath;
    entry.summary = BookmarkUtil::sanitizeBookmarkSummary(pageText);
    entry.computedSpineIndex = currentSpineIndex;
    entry.computedChapterPageCount = pageCount;
    entry.computedChapterProgress = currentPage;
    const std::optional<uint32_t> offset =
        currentPageVisibleOffset.has_value() ? currentPageVisibleOffset
        : (currentPage >= 0 && currentPage < section->pageCount)
            ? section->getVisibleTextOffsetForPage(static_cast<uint16_t>(currentPage))
            : std::nullopt;
    if (offset.has_value()) {
      entry.visibleTextOffset = *offset;
      entry.hasVisibleTextOffset = true;
    }
    cachedBookmarks.insert(cachedBookmarks.begin(), entry);
    bookmarkRemoved = false;
    currentPageBookmarked = true;
  }

  if (!BookmarkFile::save(epub->getPath(), cachedBookmarks)) {
    LOG_ERR("ERS", "Failed to save bookmarks");
    loadCachedBookmarks();  // back to what the card holds
    return fail();
  }
  requestUpdate();
  return true;
}

void EpubReaderActivity::updateBookmarkFlag() {
  if (!section || !epub || cachedBookmarks.empty()) {
    currentPageBookmarked = false;
    return;
  }
  const int pageCount = section->estimatedTotalPages();
  const ProgressRange pageRange = getPageProgressRange(epub, currentSpineIndex, section->currentPage, pageCount);
  currentPageBookmarked = std::any_of(cachedBookmarks.begin(), cachedBookmarks.end(), [&](const BookmarkEntry& b) {
    return bookmarkMatchesProgress(b, currentSpineIndex, section->currentPage, pageCount, pageRange);
  });
}

ScreenshotInfo EpubReaderActivity::getScreenshotInfo() const {
  ScreenshotInfo info;
  info.readerType = ScreenshotInfo::ReaderType::Epub;
  if (epub) {
    snprintf(info.title, sizeof(info.title), "%s", epub->getTitle().c_str());
    info.spineIndex = currentSpineIndex;
  }
  if (section) {
    info.currentPage = section->currentPage + 1;
    info.totalPages = section->estimatedTotalPages();
    if (epub && epub->getBookSize() > 0 && info.totalPages > 0) {
      const float chapterProgress = static_cast<float>(section->currentPage) / static_cast<float>(info.totalPages);
      int pct = static_cast<int>(epub->visibleProgress(currentSpineIndex, chapterProgress) * 100.0f + 0.5f);
      if (pct < 0) pct = 0;
      if (pct > 100) pct = 100;
      info.progressPercent = pct;
    }
  }
  return info;
}

int EpubReaderActivity::getProgressBasisPoints() const {
  if (isAtEndOfBook()) return 10000;
  if (!epub || !section || epub->getBookSize() == 0) return getProgressPercent() * 100;
  const int totalPages = section->estimatedTotalPages();
  if (totalPages <= 0) return getProgressPercent() * 100;
  const float chapterProgress = static_cast<float>(section->currentPage) / static_cast<float>(totalPages);
  // Raw, not visible: the reading log counts what was read, and hiding a chapter mid-session must not jump it.
  const int basisPoints =
      static_cast<int>(epub->calculateProgress(currentSpineIndex, chapterProgress) * 10000.0f + 0.5f);
  return std::clamp(basisPoints, 0, 10000);
}

CrossPointPosition EpubReaderActivity::getCurrentPosition() const {
  const int currentPage = section ? section->currentPage : nextPageNumber;
  const int totalPages = section ? section->estimatedTotalPages() : cachedChapterTotalPageCount;
  std::optional<uint16_t> paragraphIndex;
  if (section && currentPage >= 0 && currentPage < section->pageCount) {
    const uint16_t paragraphPage =
        currentPage > 0 ? static_cast<uint16_t>(currentPage - 1) : static_cast<uint16_t>(currentPage);
    if (const auto pIdx = section->getParagraphIndexForPage(paragraphPage)) {
      paragraphIndex = *pIdx;
    }
  }

  CrossPointPosition localPos = {currentSpineIndex, currentPage, totalPages};
  localPos.hasResolvedSpineIndex = true;
  localPos.hasMappedPage = true;
  if (section && currentPage >= 0 && currentPage < section->pageCount) {
    if (const auto offset = section->getVisibleTextOffsetForPage(static_cast<uint16_t>(currentPage))) {
      localPos.visibleTextOffset = *offset;
      localPos.hasVisibleTextOffset = true;
    }
  }
  if (paragraphIndex.has_value()) {
    localPos.paragraphIndex = *paragraphIndex;
    localPos.hasParagraphIndex = true;
  }
  return localPos;
}
