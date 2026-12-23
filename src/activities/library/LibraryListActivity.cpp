#include "LibraryListActivity.h"

#include <BoardConfig.h>
#include <FreeInkUIIcon.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <LibraryBuilder.h>
#include <LibraryFolders.h>
#include <LibraryFormats.h>
#include <LibraryText.h>
#include <Logging.h>
#include <Memory.h>
#include <Utf8.h>

#include <algorithm>
#include <cstdio>

#include "CrossPointSettings.h"
#include "FavouritesStore.h"
#include "MappedInputManager.h"
#include "RecentBooksStore.h"
#include "activities/settings/LibraryFormatsActivity.h"
#include "activities/util/ConfirmationActivity.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "components/UIScale.h"
#include "components/UITheme.h"
#include "components/icons/customListIcons.h"
#include "components/icons/headerIcons.h"
#include "components/icons/listIcons.h"
#include "components/icons/search32.h"
#include "components/themes/BaseTheme.h"
#include "fontIds.h"
#include "util/BookCacheUtils.h"
#include "util/BookInfo.h"
#include "util/BookProgress.h"
#include "util/FileTypeIcons.h"
#include "util/LibraryTabOrder.h"
#include "util/RowFit.h"

namespace fui = freeink::ui;

namespace {
constexpr int SIDE_PADDING = 12;

// Side clearance for the footer text in the panel's bottom corners.
int bottomCornerClearance() {
  const auto& board = BoardConfig::ACTIVE;
  return board.bottomCornerRadius != 0 ? board.bottomCornerRadius : board.cornerRadius;
}

constexpr unsigned long LONG_PRESS_MS = 1000;

constexpr int RECENT_TAB = 0;
constexpr int TITLE_TAB = 1;
constexpr int AUTHOR_TAB = 2;
// Favourites (0.31.0) list FavouritesStore directly, newest first; not a sort of the index.
constexpr int FAVOURITES_TAB = LibraryListActivity::FAVOURITES_TAB_INDEX;
// Folders (0.56.0, kos25k #18) sits after Favourites so FAVOURITES_TAB_INDEX stays 3.
constexpr int FOLDERS_TAB = FAVOURITES_TAB + 1;
constexpr int TAB_SLOTS = FOLDERS_TAB + 1;

constexpr bool isDescending(const library::SortOrder order) {
  return order == library::SortOrder::RecentDesc || order == library::SortOrder::TitleDesc ||
         order == library::SortOrder::AuthorDesc;
}

constexpr bool isRecentSort(const library::SortOrder order) {
  return order == library::SortOrder::RecentAsc || order == library::SortOrder::RecentDesc;
}

constexpr bool isAuthorSort(const library::SortOrder order) {
  return order == library::SortOrder::AuthorAsc || order == library::SortOrder::AuthorDesc;
}

constexpr library::SortOrder orderForTab(const int tab, const uint8_t descendingTabs) {
  const bool descending = (descendingTabs & (1u << tab)) != 0;
  if (tab == TITLE_TAB) return descending ? library::SortOrder::TitleDesc : library::SortOrder::TitleAsc;
  if (tab == AUTHOR_TAB) return descending ? library::SortOrder::AuthorDesc : library::SortOrder::AuthorAsc;
  return descending ? library::SortOrder::RecentDesc : library::SortOrder::RecentAsc;
}

const char* tabLabelFor(const int tab) {
  if (tab == FAVOURITES_TAB) return tr(STR_LIBRARY_TAB_FAVOURITES);
  if (tab == FOLDERS_TAB) return tr(STR_LIBRARY_TAB_FOLDERS);
  if (tab == TITLE_TAB) return tr(STR_LIBRARY_TAB_TITLE);
  if (tab == AUTHOR_TAB) return tr(STR_LIBRARY_TAB_AUTHOR);
  return tr(STR_LIBRARY_TAB_RECENT);
}

}  // namespace

LibraryListActivity::LibraryListActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const int startTab)
    : UiTabListActivity("Library", renderer, mappedInput, true),
      startTab(startTab),
      tabOrder(libtabs::decode(SETTINGS.libraryTabOrder)) {
  // Five tabs, each as wide as its label: equal fifths cut "Favourites" and the longer Greek
  // labels short.
  tabsSpaceBetween = true;
}

void LibraryListActivity::onEnter() {
  // One lock across the base lifecycle AND the data phase: the base onEnter
  // schedules a paint, and the render task must not read the index or the
  // filter before they are in place. The rebuild also needs the lock: the
  // render task's SD-loaded fonts read glyph data at draw time, and the walk
  // needs the card to itself.
  RenderLock lock(*this);
  UiTabListActivity::onEnter();
  app.on(ACTION_SEARCH, &LibraryListActivity::searchActionTrampoline, this);
  app.on(ACTION_FORMATS, &LibraryListActivity::formatsActionTrampoline, this);
  app.on(ACTION_REBUILD, &LibraryListActivity::rebuildActionTrampoline, this);
  app.on(ACTION_BACK, &LibraryListActivity::backActionTrampoline, this);
  app.on(ACTION_FILTER, &LibraryListActivity::filterActionTrampoline, this);
  app.on(ACTION_SORT, &LibraryListActivity::sortActionTrampoline, this);
  if (app.handlerOverflowed()) LOG_ERR("LIB", "action handlers full: raise UiApp MaxHandlers");

  // Recent is backed by the resident store. Prune before opening the index so
  // its persistence write never overlaps the long-lived index reader.
  if (RECENT_BOOKS.pruneMissing()) RECENT_BOOKS.saveToFile();

  // Rebuild when the index is missing, invalid, or was built with the other
  // metadata mode. Otherwise entering the screen stays instant.
  const bool readMetadata = SETTINGS.libraryUseMetadata != 0;
  const bool rebuildNeeded = library::isLibraryIndexDirty() || !index.open(library::libraryIndexPath()) ||
                             index.header().metadataEnabled != readMetadata;
  if (rebuildNeeded) {
    index.close();
    GUI.drawPopup(renderer, tr(STR_LIBRARY_REBUILDING));
    rebuildIndex();
    if (!index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot open library index");
  }
  degraded = index.isOpen() && index.ranksDegraded();
  if (index.isOpen() && index.dedupDegraded()) {
    LOG_ERR("LIB", "index was built without duplicate detection");
  }
  resolvePinned();
  if (SETTINGS.libraryBooksOnly || formatsFiltered()) applyFilter();  // the remembered "Books only" and formats
  applyAuthorFolders();

  // Opened without a tab in mind (not the Favourites row of the home): the one chosen in Settings > Library.
  if (startTab < 0 && SETTINGS.libraryStartTab > 0) startTab = SETTINGS.libraryStartTab;
  if (startTab >= 0 && startTab < TAB_SLOTS) {
    selectTab(startTab, false);
    startTab = -1;
  }

  // Entered while Confirm was still held (typical when launched from the home
  // menu): ignore its release, or we would open whatever sits at row 0.
  lockNextConfirmRelease = mappedInput.isPressed(MappedInputManager::Button::Confirm);
  deferPercents = true;  // list first, percents with the paint after it
  requestUpdate(true);
}

void LibraryListActivity::forgetPercents() {
  percentCache.reset();
  percentCacheSize = 0;
  pathPercents.clear();
}

void LibraryListActivity::onExit() {
  index.close();
  Activity::onExit();
}

bool LibraryListActivity::rebuildIndex() {
  forgetPercents();  // the ordinals change with the index
  library::BuildStats stats;
  const bool ok = library::buildLibraryIndex("/", stats, SETTINGS.libraryUseMetadata != 0);
  if (!ok) {
    LOG_ERR("LIB", "index build failed");
    return false;
  }
  LOG_INF("LIB", "reconciled: %u unchanged, %u added, %u renamed, %u removed, %u enriched (%u dup, %u unreadable)",
          static_cast<unsigned>(stats.unchanged), static_cast<unsigned>(stats.added),
          static_cast<unsigned>(stats.renamed), static_cast<unsigned>(stats.removed),
          static_cast<unsigned>(stats.enriched), static_cast<unsigned>(stats.duplicatesDropped),
          static_cast<unsigned>(stats.unreadableSkipped));
  if (stats.dedupDegraded) LOG_ERR("LIB", "rebuild completed without duplicate detection");
  return true;
}

void LibraryListActivity::swallowHeldReleases() {
  lockNextConfirmRelease = mappedInput.isPressed(MappedInputManager::Button::Confirm);
  lockNextBackRelease = mappedInput.isPressed(MappedInputManager::Button::Back);
}

int LibraryListActivity::selectedEntry() const {
  const int entry = ringPos() - 1;
  return entry < 0 ? 0 : entry;
}

// The pinned overlay applies only to the shelf that reads as "what am I up
// to": the unfiltered Recent sort, newest first. A search result is a flat
// list the reader narrowed down on purpose, and the ascending toggle asks for
// oldest-first, which pinned fresh reads would contradict.
int LibraryListActivity::pinnedCount() const {
  // Books only keeps the book pins (resolvePinned drops the notes); a search drops them all.
  if (activeTabIndex != RECENT_TAB || !query.empty() || !isDescending(sortOrder) || percentSortActive()) return 0;
  return pinnedTotal;
}

void LibraryListActivity::resolvePinned() {
  const auto& books = RECENT_BOOKS.getBooks();
  pinnedTotal = static_cast<uint8_t>(std::min<size_t>(books.size(), RecentBooksStore::MAX_RECENT_BOOKS));
  for (int i = 0; i < pinnedTotal; i++) pinnedAscRows[i] = 0xFFFF;
  if (pinnedTotal > 0 && index.isOpen()) {
    library::BookIdentity identities[RecentBooksStore::MAX_RECENT_BOOKS];
    for (int i = 0; i < pinnedTotal; i++) {
      const std::string& path = books[static_cast<size_t>(i)].path;
      identities[i].pathHash = library::clixPathHash(path.data(), path.size());
      // Size is only a lookup prefilter; 0 (stat failed, e.g. the index handle
      // is the card's one open reader) falls back to hash-only matching.
      identities[i].fileSize = 0;
      HalFile file;
      if (Storage.openFileForRead("LIB", path.c_str(), file)) {
        identities[i].fileSize = static_cast<uint32_t>(file.fileSize());
      }
    }
    if (!index.recentRowsFor(identities, pinnedTotal, pinnedAscRows)) {
      // Without the match the overlay would duplicate every pinned book that is
      // also in the index; better to drop the pins than to show doubles.
      LOG_ERR("LIB", "recent-book lookup failed; overlay disabled");
      pinnedTotal = 0;
    }
  }
  uint8_t shown = 0;
  for (uint8_t i = 0; i < pinnedTotal; i++) {
    const std::string& path = books[i].path;
    if (SETTINGS.libraryBooksOnly != 0 &&
        (FsHelpers::hasMarkdownExtension(path) || FsHelpers::checkFileExtension(path, ".canvas"))) {
      continue;
    }
    if (!library::formatAllowed(SETTINGS.libraryFormatMask, path)) continue;
    pinnedAscRows[shown] = pinnedAscRows[i];
    pinnedStore[shown++] = i;
  }
  pinnedTotal = shown;
  refreshOverlap();
}

void LibraryListActivity::refreshOverlap() {
  overlapCount = 0;
  const int total = static_cast<int>(index.bookCount());
  for (int i = 0; i < pinnedTotal; i++) {
    if (pinnedAscRows[i] == 0xFFFF || pinnedAscRows[i] >= total) continue;
    const uint16_t row =
        isDescending(sortOrder) ? static_cast<uint16_t>(total - 1 - pinnedAscRows[i]) : pinnedAscRows[i];
    overlapRows[overlapCount++] = row;
  }
  std::sort(overlapRows, overlapRows + overlapCount);
}

void LibraryListActivity::openSelectedBook() { openBookAtEntry(selectedEntry()); }

void LibraryListActivity::openBookAtEntry(const int entry) {
  std::string path;
  if (favouritesTab()) {
    const auto& favs = FAVOURITES.getAll();
    if (entry >= static_cast<int>(favs.size())) return;  // entry is never negative
    const auto& fav = favs[static_cast<size_t>(entry)];
    if (!Storage.exists(fav.path.c_str())) {
      promptRemoveMissingFavourite(fav.path, fav.title);
      return;
    }
    path = fav.path;
  } else if (entry < pinnedCount()) {
    const auto& books = RECENT_BOOKS.getBooks();
    if (entry >= static_cast<int>(books.size())) return;
    path = books[pinnedStore[entry]].path;
  } else {
    if (!index.isOpen()) return;
    const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(rowFor(entry)));
    if (ordinal == 0xFFFF) return;

    library::ClixRecord record{};
    if (!index.readRecord(ordinal, record) || !index.readPath(record, path)) {
      LOG_ERR("LIB", "cannot resolve path for row %d", entry);
      return;
    }
  }
  openBookByPath(path);
}

// Shared by row activation and the options menu: the reader screen this opens
// has its own surfaces; a lingering tap flash would gray an unrelated element
// there. The index handle is released first — on hardware only one reader can
// hold a file open at a time, and the reader is about to open files of its own.
void LibraryListActivity::openBookByPath(const std::string& path) {
  app.clearTapFlash();
  // Reading changes the percent. The by-path percents go with this screen: the reader replaces it.
  percentCache.reset();
  percentCacheSize = 0;
  index.close();
  onSelectBook(path);
}

void LibraryListActivity::activateIndex(const int index) {
  if (groupsCollapsed && authorFolders()) {
    if (groupSize(index) == 1 && !folderTab())
      openBookAtEntry(groupStarts[index]);  // a one-book author is just the book
    else
      openFolder(index);
  } else if (groupsCollapsed) {
    expandGroup(index);
  } else {
    openSelectedBook();
  }
}

// Row long-press prompts delete wherever grouping does not own the gesture:
// an active search is already a flat list the reader narrowed down on purpose
// ("find it, hold it, delete it"). Unfiltered Title/Author lists keep
// collapse-to-groups. The Recent shelf always opens the row options menu.
bool LibraryListActivity::favouritesTab() const { return activeTabIndex == FAVOURITES_TAB; }

bool LibraryListActivity::folderTab() const { return activeTabIndex == FOLDERS_TAB; }

// The Folders tab lists every book; search and Books only belong to the other tabs.
bool LibraryListActivity::filtering() const {
  return !folderTab() && (!query.empty() || SETTINGS.libraryBooksOnly != 0 || formatsFiltered() || percentSortActive());
}

// The read-percent orders belong to the Recent tab only.
bool LibraryListActivity::percentSortActive() const { return percentSort != 0 && activeTabIndex == RECENT_TAB; }

bool LibraryListActivity::formatsFiltered() { return SETTINGS.libraryFormatMask != library::FMT_ALL; }

void LibraryListActivity::onRowLongPress(const int index) {
  if (favouritesTab()) {
    showFavouriteOptions(index);
  } else if (!groupsCollapsed) {
    showRecentBookOptions(index);  // every book row: Recent, Title, Author, and search results
  } else if (authorFolders() && !folderTab() && groupSize(index) == 1) {
    showRecentBookOptions(groupStarts[index]);
  } else {
    activateIndex(index);
  }
}

// Recent-shelf long-press menu (button hold and touch long-press). The first
// rows may come from RecentBooksStore; the rest are index rows sorted by
// modification time. Only store rows can be removed from recents.
void LibraryListActivity::showRecentBookOptions(const int entry) {
  if (entry < 0 || entry >= bookRowCount()) return;

  std::string path;
  std::string title;
  const bool isStoreRow = entry < pinnedCount();
  if (isStoreRow) {
    const auto& books = RECENT_BOOKS.getBooks();
    if (entry >= static_cast<int>(books.size())) return;
    path = books[pinnedStore[entry]].path;
    title = books[pinnedStore[entry]].title;
  } else {
    if (!index.isOpen()) return;
    const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(rowFor(entry)));
    library::ClixRecord record{};
    std::string author;
    if (ordinal == 0xFFFF || !index.readRecord(ordinal, record) || !index.readPath(record, path) ||
        !rowTextFor(entry, title, author)) {
      LOG_ERR("LIB", "cannot resolve Recent row %d", entry);
      return;
    }
  }

  // The favourite toggle is the last row, so the existing rows keep their numbers.
  const char* favouriteLabel = FAVOURITES.contains(path) ? tr(STR_REMOVE_FROM_FAVOURITES) : tr(STR_ADD_TO_FAVOURITES);
  const char* STORE_OPTIONS[] = {
      tr(STR_OPEN), tr(STR_REMOVE_FROM_RECENTS), tr(STR_DELETE), tr(STR_LIBRARY_REBUILD), favouriteLabel, tr(STR_INFO)};
  // Title and Author rows get the same menu (kos25k #18), with their grouping as the last entry.
  const bool canGroup = !isStoreRow && !groupsCollapsed && folderGroup < 0 && !authorFolders() && groupable();
  const char* groupLabel = isAuthorSort(sortOrder) ? tr(STR_LIBRARY_GROUP_AUTHOR) : tr(STR_LIBRARY_GROUP_LETTER);
  const char* INDEX_OPTIONS[] = {tr(STR_OPEN),   tr(STR_DELETE), tr(STR_LIBRARY_REBUILD),
                                 favouriteLabel, tr(STR_INFO),   groupLabel};
  std::string author;
  if (isStoreRow)
    author = RECENT_BOOKS.getBooks()[pinnedStore[entry]].author;
  else {
    std::string ignoredTitle;
    rowTextFor(entry, ignoredTitle, author);
  }
  app.clearTapFlash();
  optionPopup.show(tr(STR_LIBRARY), title.c_str(), isStoreRow ? STORE_OPTIONS : INDEX_OPTIONS,
                   isStoreRow ? 6 : (canGroup ? 6 : 5), 0,
                   [this, path, title, author, isStoreRow, canGroup, entry](const int choice) {
                     swallowHeldReleases();
                     if (canGroup && choice == 5) {
                       collapseGroups(entry);
                       requestUpdate();
                       return;
                     }
                     if (choice == (isStoreRow ? 5 : 4)) {
                       showBookInfo(path);
                       return;
                     }
                     if (choice == (isStoreRow ? 4 : 3)) {
                       // The render task reads the store while it draws the Favourites tab.
                       RenderLock lock(*this);
                       if (!FAVOURITES.remove(path)) FAVOURITES.add(path, title, author);
                       requestUpdate();
                       return;
                     }
                     switch (choice) {
                       case 0:
                         openBookByPath(path);
                         break;
                       case 1:
                         if (isStoreRow) {
                           promptRemoveRecentBook(path, title);
                         } else {
                           promptDeleteBookByPath(path, title);
                         }
                         break;
                       case 2:
                         if (isStoreRow)
                           promptDeleteBookByPath(path, title);
                         else
                           promptRebuildIndex();
                         break;
                       case 3:
                         if (isStoreRow) promptRebuildIndex();
                         break;
                       default:
                         break;
                     }
                   });
  requestUpdate();
}

#if FREEINK_CAP_TOUCH
void LibraryListActivity::swipeDelete(const int entry) {
  activeNav().selected = entry + 1;
  if (favouritesTab()) {
    // Same as the long-press Remove: the list entry goes, the book stays on the card.
    if (entry >= 0 && entry < static_cast<int>(FAVOURITES.getAll().size())) {
      const std::string path = FAVOURITES.getAll()[static_cast<size_t>(entry)].path;
      RenderLock lock(*this);
      FAVOURITES.remove(path);
    }
    activeNav().selected = 0;
    requestUpdate();
  } else if (isRecentSort(sortOrder) && entry < pinnedCount()) {
    const auto& book = RECENT_BOOKS.getBooks()[pinnedStore[entry]];
    promptDeleteBookByPath(book.path, book.title);
  } else {
    promptDeleteBook(entry);
  }
}
#endif

// Favourites-tab long-press: open, or take the book off the list (the file stays).
void LibraryListActivity::showFavouriteOptions(const int entry) {
  const auto& favs = FAVOURITES.getAll();
  if (entry < 0 || entry >= static_cast<int>(favs.size())) return;
  const std::string path = favs[static_cast<size_t>(entry)].path;
  const std::string title = favs[static_cast<size_t>(entry)].title;
  const char* OPTIONS[] = {tr(STR_OPEN), tr(STR_REMOVE_FROM_FAVOURITES), tr(STR_INFO)};
  app.clearTapFlash();
  optionPopup.show(tr(STR_FAVOURITES), title.c_str(), OPTIONS, 3, 0, [this, path, title](const int choice) {
    swallowHeldReleases();
    if (choice == 0) {
      if (Storage.exists(path.c_str())) {
        openBookByPath(path);
      } else {
        promptRemoveMissingFavourite(path, title);
      }
    } else if (choice == 2) {
      showBookInfo(path);
    } else if (choice == 1) {
      {
        RenderLock lock(*this);
        FAVOURITES.remove(path);
        activeNav().selected = 0;
      }
      requestUpdate();
    }
  });
}

// Book info (kos25k #15). The helper opens the library index itself, so this screen lets go of its
// own handle for the moment (one reader of the file at a time on the device), then takes it back.
void LibraryListActivity::showBookInfo(const std::string& path) {
  {
    RenderLock lock(*this);
    index.close();
    infoText = bookinfo::text(path);
    if (!index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot reopen library index");
  }
  infoAt = millis() + bookinfo::SHOW_AFTER_MS;  // opened from a row menu: let it close first
  requestUpdate();
}

// A favourite whose file was deleted or moved outside VaultInk: say so, offer to drop it.
void LibraryListActivity::promptRemoveMissingFavourite(const std::string& path, const std::string& title) {
  const char* OPTIONS[] = {tr(STR_REMOVE_FROM_FAVOURITES), tr(STR_CANCEL)};
  app.clearTapFlash();
  RenderLock popupLock(*this);  // the row menu's strings may still be in the render task's hands
  optionPopup.show(tr(STR_FAVOURITE_NOT_FOUND), title.c_str(), OPTIONS, 2, 0, [this, path](const int choice) {
    swallowHeldReleases();
    if (choice == 0) {
      RenderLock lock(*this);
      FAVOURITES.remove(path);
      activeNav().selected = 0;
    }
    requestUpdate();
  });
}

// Manual index refresh, same card discipline as the onEnter rebuild: the walk
// wants the card to itself, and the render task must not read the index (or
// the filter) around it.
void LibraryListActivity::promptRebuildIndex() {
  RenderLock lock(*this);
  GUI.drawPopup(renderer, tr(STR_LIBRARY_REBUILDING));
  index.close();
  rebuildIndex();
  if (!index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot open library index");
  resetAfterRebuild();
  requestUpdate(true);
}

void LibraryListActivity::resetAfterRebuild() {
  // Sort positions, group starts, and pinned rows all point into the old order.
  resolvePinned();
  applyFilter();
  applyAuthorFolders();
  auto& nav = activeNav();
  const int count = listCount();
  if (count == 0) {
    nav.selected = 0;
  } else if (nav.selected > count) {
    nav.selected = count;
  }
  nav.followOnBuild = true;
}

void LibraryListActivity::promptRemoveRecentBook(const std::string& path, const std::string& title) {
  const bool reopenIndex = index.isOpen();
  index.close();
  auto confirmation =
      makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_REMOVE_FROM_RECENTS), title);
  if (!confirmation) {
    LOG_ERR("LIB", "OOM: recent removal confirmation");
    if (reopenIndex && !index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot reopen library index");
    return;
  }

  startActivityForResult(std::move(confirmation), [this, path, reopenIndex](const ActivityResult& result) {
    swallowHeldReleases();
    if (reopenIndex && !index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot reopen library index");
    if (!result.isCancelled && RECENT_BOOKS.removeByPath(path)) {
      resolvePinned();
      closeRouting();
      auto& nav = activeNav();
      const int count = listCount();
      if (count == 0) {
        nav.selected = 0;
      } else if (nav.selected > count) {
        nav.selected = count;
      }
      nav.followOnBuild = true;
    }
  });
}

#if FREEINK_CAP_TOUCH
// Swipe-left delete on an index row; long presses go through the row menu.
void LibraryListActivity::promptDeleteBook(const int entry) {
  if (!index.isOpen() || entry < 0 || entry >= bookRowCount()) return;
  const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(rowFor(entry)));
  if (ordinal == 0xFFFF) return;

  std::string path;
  library::ClixRecord record{};
  if (!index.readRecord(ordinal, record) || !index.readPath(record, path)) {
    LOG_ERR("LIB", "cannot resolve path for row %d", entry);
    return;
  }
  std::string title;
  std::string author;
  rowTextFor(entry, title, author);
  promptDeleteBookByPath(path, title);
}
#endif

void LibraryListActivity::promptDeleteBookByPath(const std::string& path, const std::string& title) {
  // The dialog and the delete both want the card; reopen when we resume.
  index.close();
  auto confirmation =
      makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_DELETE_ITEM_CONFIRM), title);
  if (!confirmation) {
    LOG_ERR("LIB", "OOM: delete confirmation");
    if (!index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot reopen library index");
    return;
  }

  startActivityForResult(std::move(confirmation), [this, path](const ActivityResult& result) {
    swallowHeldReleases();
    {
      // Same lock rationale as onEnter: the walk wants the card to itself, and
      // the render task must not read the index (or the filter) around the
      // rebuild.
      RenderLock lock(*this);
      if (!result.isCancelled) {
        LOG_DBG("LIB", "deleting %s", path.c_str());
        if (!removeBookFile(path)) {
          LOG_ERR("LIB", "cannot delete %s", path.c_str());
        } else {
          FAVOURITES.remove(path);  // a book still on the card stays a favourite
        }
        if (RECENT_BOOKS.removeByPath(path)) RECENT_BOOKS.saveToFile();
        GUI.drawPopup(renderer, tr(STR_LIBRARY_REBUILDING));
        rebuildIndex();
      }
      if (!index.open(library::libraryIndexPath())) LOG_ERR("LIB", "cannot reopen library index");
      if (!result.isCancelled) {
        resetAfterRebuild();
      }
    }
    if (!result.isCancelled) {
      closeRouting();
      requestUpdate(true);
    }
  });
}

void LibraryListActivity::openSearch() {
  app.clearTapFlash();
  focusedBar = BAR_NONE;
  // Search covers the whole library: from Favourites it lands on the Title tab.
  if (favouritesTab() || folderTab()) selectTab(TITLE_TAB, false);
  // No key filtering here on purpose. Greying out the letters that lead nowhere
  // was built, tested on device and removed: a letter you can see but cannot
  // reach reads as a broken keyboard, and the eye keeps returning to it.
  auto keyboard = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_LIBRARY_SEARCH), query, 48,
                                                           InputType::Text);
  if (!keyboard) {
    LOG_ERR("LIB", "OOM: search keyboard");
    return;
  }
  startActivityForResult(std::move(keyboard), [this](const ActivityResult& result) {
    swallowHeldReleases();
    if (result.isCancelled) return;
    query = std::get<KeyboardResult>(result.data).text;
    applyFilter();
    applyAuthorFolders();
    auto& nav = activeNav();
    if (!query.empty() && filteredCount == 0 && !degraded) {
      // Up from the tab bar reopens Search even with no results.
      nav.selected = 0;
    } else {
      // A non-empty result belongs to the list: land on
      // its first surviving row, not on the strip.
      nav.selected = 1;
    }
    nav.top = 0;
    requestUpdate();
  });
}

void LibraryListActivity::stepTab(const int direction) {
  const int next = (activeTab() + (direction > 0 ? 1 : TAB_SLOTS - 1)) % TAB_SLOTS;
  selectTab(tabOrder[next], false);
}

void LibraryListActivity::onTabAction(const int index) {
  app.clearTapFlash();
  if (index < 0 || index >= TAB_SLOTS) return;
  selectTab(tabOrder[index], true);  // the strip gives a position, the tab is known by its id
}

void LibraryListActivity::selectTab(const int index, const bool toggleIfActive) {
#if FREEINK_CAP_TOUCH
  closeSwipeDelete();
#endif
  if (index < 0 || index >= TAB_SLOTS) return;
  focusedBar = BAR_NONE;
  // Favourites have one order (newest first): no direction to toggle, and no grouping.
  if (index == FAVOURITES_TAB) {
    if (groupsCollapsed) restoreExpandedList();
  } else if (index == FOLDERS_TAB) {
    // Folders have one order too: the folders as the index lists them, books by title.
  } else if (toggleIfActive && index == activeTabIndex) {
    descendingTabs ^= static_cast<uint8_t>(1u << index);
  }
  if (index == FAVOURITES_TAB)
    sortOrder = library::SortOrder::RecentDesc;
  else if (index == FOLDERS_TAB)
    sortOrder = library::SortOrder::TitleAsc;
  else
    sortOrder = orderForTab(index, descendingTabs);
  // The filter and the overlap rows hold positions in the old order, so they
  // must be rebuilt, for the new tab: which rows it filters, pins and sorts depends on the tab.
  activeTabIndex = index;
  if (percentSortActive()) {
    RenderLock lock(*this);  // the sort draws a popup; onEnter(), which holds the lock, never gets here with it on
    applyFilter();
  } else {
    applyFilter();
  }
  refreshOverlap();
  applyAuthorFolders();
  // Tab changes happen only while the bar owns focus. A tab's remembered row
  // must not pull focus back into the list after the switch.
  auto& nav = activeNav();
  nav.selected = 0;
  nav.top = 0;
  requestUpdate();
}

void LibraryListActivity::toggleSortDirection() { selectTab(activeTabIndex, true); }

int LibraryListActivity::tabCount() const { return TAB_SLOTS; }

// The tab strip works in positions, everything else in tab ids (the order is Settings > Library > Tab order).
int LibraryListActivity::activeTab() const {
  return libtabs::positionOf(tabOrder, static_cast<uint8_t>(activeTabIndex));
}

const char* LibraryListActivity::tabLabel(const int index) const {
  return tabLabelFor(index >= 0 && index < TAB_SLOTS ? tabOrder[index] : index);
}

fui::TabIndicator LibraryListActivity::tabIndicator(const int position) const {
  const int tabId = position >= 0 && position < TAB_SLOTS ? tabOrder[position] : position;
  if (tabId != activeTabIndex || tabId == FAVOURITES_TAB || tabId == FOLDERS_TAB) return fui::TabIndicator::None;
  return isDescending(sortOrder) ? fui::TabIndicator::Down : fui::TabIndicator::Up;
}

int LibraryListActivity::bookRowCount() const { return folderGroup >= 0 ? groupSize(folderGroup) : flatRowCount(); }

int LibraryListActivity::groupSize(const int group) const {
  if (group < 0 || group >= groupCount) return 0;
  const int end = group + 1 < groupCount ? groupStarts[group + 1] : flatRowCount();
  return end - groupStarts[group];
}

int LibraryListActivity::flatRowCount() const {
  if (favouritesTab()) return static_cast<int>(FAVOURITES.getAll().size());
  if (filtering()) return pinnedCount() + static_cast<int>(filteredCount);
  // Pinned books already in the index are skipped below the pins, not doubled;
  // pinned books the index missed still show, so the difference stays split.
  const int pinned = pinnedCount();
  return static_cast<int>(index.bookCount()) + (pinned > 0 ? pinned - overlapCount : 0);
}

int LibraryListActivity::listCount() const { return groupsCollapsed ? static_cast<int>(groupCount) : bookRowCount(); }

// Entry position on screen to row position in the sort order. Identity while
// unfiltered and unpinned, so the shelf costs nothing when nothing is typed.
// With pins active, entries below pinnedCount() belong to the store and must
// not reach this; the rest walk past the pinned books' own sort rows.
int LibraryListActivity::rowFor(const int shownEntry) const {
  // Inside an author folder the rows are that author's run of the full list.
  const int entry = folderGroup >= 0 && folderGroup < groupCount ? shownEntry + groupStarts[folderGroup] : shownEntry;
  if (folderTab()) {
    // Grouped by folder: position k of the regrouped list is a Title row.
    return folderRows && entry >= 0 && entry < index.bookCount() ? folderRows[entry] : entry;
  }
  if (filtering()) {
    const int at = entry - pinnedCount();
    if (at < 0 || at >= static_cast<int>(filteredCount) || !filtered) return 0;
    return filtered[at];
  }
  const int pinned = pinnedCount();
  if (pinned == 0) return entry;
  int row = entry - pinned;
  for (int i = 0; i < overlapCount; i++) {
    if (overlapRows[i] <= row) row++;
  }
  return row;
}

bool LibraryListActivity::groupable() const {
  return !favouritesTab() && !degraded && !isRecentSort(sortOrder) && bookRowCount() > 0;
}

uint32_t LibraryListActivity::titleInitialFor(const int entry) {
  const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(rowFor(entry)));
  library::ClixRecord record{};
  if (ordinal == 0xFFFF || !index.readRecord(ordinal, record)) return 0;
  return library::foldedGroupInitial(std::string_view(record.fold, record.foldLen));
}

bool LibraryListActivity::buildGroupStarts() {
  const int count = bookRowCount();
  if (count <= 0) return false;
  if (groupCapacity < count) {
    auto starts = makeUniqueNoThrow<uint16_t[]>(static_cast<size_t>(count));
    if (!starts) {
      LOG_ERR("LIB", "cannot allocate %u-byte group map", static_cast<unsigned>(count * sizeof(uint16_t)));
      return false;
    }
    groupStarts = std::move(starts);
    groupCapacity = static_cast<uint16_t>(count);
  }

  if (folderTab()) return buildFolderGroups();

  groupCount = 0;
  uint32_t previousInitial = 0;
  std::string previousAuthor;
  std::string title;
  std::string author;
  previousAuthor.reserve(128);
  title.reserve(128);
  author.reserve(128);
  for (int entry = 0; entry < count; entry++) {
    bool startsGroup = entry == 0;
    if (isAuthorSort(sortOrder)) {
      rowTextFor(entry, title, author);
      startsGroup = startsGroup || author != previousAuthor;
      previousAuthor = author;
    } else {
      const uint32_t initial = titleInitialFor(entry);
      startsGroup = startsGroup || initial != previousInitial;
      previousInitial = initial;
    }
    if (startsGroup) groupStarts[groupCount++] = static_cast<uint16_t>(entry);
  }
  LOG_DBG("LIB", "group map: %u groups, %u bytes", static_cast<unsigned>(groupCount),
          static_cast<unsigned>(groupCapacity * sizeof(uint16_t)));
  return groupCount > 0;
}

// Reads each book's folder in Title order, then regroups them with library::bucketByFolder. The
// scratch arrays are freed on return; folderRows and groupFolder stay until applyFilter().
bool LibraryListActivity::buildFolderGroups() {
  const uint16_t total = index.bookCount();
  const uint16_t folders = index.header().folderCount;
  if (total == 0 || folders == 0) return false;
  auto ids = makeUniqueNoThrow<uint16_t[]>(total);
  auto counts = makeUniqueNoThrow<uint16_t[]>(folders);
  auto rows = makeUniqueNoThrow<uint16_t[]>(total);
  auto owners = makeUniqueNoThrow<uint16_t[]>(std::min<size_t>(total, folders));
  if (!ids || !counts || !rows || !owners) {
    LOG_ERR("LIB", "cannot allocate the folder map");
    return false;
  }
  for (uint16_t row = 0; row < total; row++) {
    const uint16_t ordinal = index.ordinalForRow(library::SortOrder::TitleAsc, row);
    library::ClixRecord record{};
    if (ordinal == 0xFFFF || !index.readRecord(ordinal, record)) {
      LOG_ERR("LIB", "folder map: cannot read row %u", static_cast<unsigned>(row));
      return false;
    }
    ids[row] = record.folderId;
  }
  const uint16_t groups =
      library::bucketByFolder(ids.get(), total, folders, counts.get(), rows.get(), groupStarts.get(), owners.get());
  if (groups == 0) return false;
  folderRows = std::move(rows);
  groupFolder = std::move(owners);
  groupCount = groups;
  return true;
}

// The folder's own name (last path component); the card root shows as "/".
void LibraryListActivity::folderNameFor(const int group, std::string& out) {
  out.clear();
  if (group < 0 || group >= groupCount || !groupFolder) return;
  std::string path;
  if (!index.readFolderPath(groupFolder[group], path)) return;
  while (path.size() > 1 && path.back() == '/') path.pop_back();
  const size_t slash = path.find_last_of('/');
  out = slash == std::string::npos || path.size() == 1 ? path : path.substr(slash + 1);
}

int LibraryListActivity::groupForBook(const int bookEntry) const {
  int group = 0;
  while (group + 1 < groupCount && groupStarts[group + 1] <= bookEntry) group++;
  return group;
}

bool LibraryListActivity::collapseGroups(const int bookEntry) {
  if (!groupable() || !buildGroupStarts()) return false;
  expandedNav = activeNav();
  groupsCollapsed = true;
  auto& nav = activeNav();
  nav.reset(groupForBook(bookEntry) + 1);
  requestUpdate();
  return true;
}

bool LibraryListActivity::authorFolders() const {
  if (folderTab()) return !degraded;  // the Folders tab is always folders
  return SETTINGS.libraryAuthorFolders != 0 && activeTabIndex == AUTHOR_TAB && query.empty() && !degraded;
}

// Called after every applyFilter(), which drops the grouping: the Author tab goes back to its
// author rows whenever the list is rebuilt.
void LibraryListActivity::applyAuthorFolders() {
  folderGroup = -1;
  folderTitle.clear();
  if (authorFolders() && !groupsCollapsed) collapseGroups(0);
}

void LibraryListActivity::openFolder(const int group) {
  if (group < 0 || group >= groupCount) return;
  if (folderTab()) {
    folderNameFor(group, folderTitle);
  } else {
    std::string title;
    std::string author;
    rowTextFor(groupStarts[group], title, author);
    formatAuthorHeading(author, folderTitle);
  }
  folderNav = activeNav();
  folderGroup = group;
  groupsCollapsed = false;
  activeNav().reset(1);
  requestUpdate();
}

void LibraryListActivity::closeFolder() {
  if (folderGroup < 0) return;
  folderGroup = -1;
  folderTitle.clear();
  groupsCollapsed = true;
  activeNav() = folderNav;
  requestUpdate();
}

void LibraryListActivity::expandGroup(const int groupEntry) {
  if (!groupsCollapsed || groupEntry < 0 || groupEntry >= groupCount) return;
  const int bookEntry = groupStarts[groupEntry];
  groupsCollapsed = false;
  activeNav() = expandedNav;
  auto& nav = activeNav();
  nav.selected = bookEntry + 1;
  nav.top = bookEntry;
  nav.followOnBuild = true;
  requestUpdate();
}

void LibraryListActivity::restoreExpandedList() {
  if (!groupsCollapsed) return;
  groupsCollapsed = false;
  activeNav() = expandedNav;
  requestUpdate();
}

// One pass over the sort order, keeping what matches. No index, no cache: at the
// 4096-book format cap this is 4096 comparisons of at most 96 bytes. The result
// array is allocated once with the exact upper bound and fails back to an
// explicit message rather than letting vector growth abort the firmware.
void LibraryListActivity::applyFilter() {
  folderGroup = -1;
  groupsCollapsed = false;
  groupCount = 0;
  folderRows.reset();
  groupFolder.reset();
  filtered.reset();
  filteredCount = 0;
  filterFailed = false;
  // The header shows the active query in place of the screen title, so the
  // reader can see what narrowed the list without reopening the keyboard.
  headerSearchTitle = query.empty() ? std::string() : "“" + query + "”";
  if (!filtering()) return;

  const std::string needle = library::fold(query);
  // Books only and the format filter both leave rows out of the plain list.
  const bool booksOnly = SETTINGS.libraryBooksOnly != 0 || formatsFiltered();
  // Books only under the pins: skip the index rows a pin already shows.
  const bool skipPinned = pinnedCount() > 0;
  if (skipPinned) refreshOverlap();
  std::string name;
  const int total = static_cast<int>(index.bookCount());
  if (total <= 0) return;

  auto matches = makeUniqueNoThrow<uint16_t[]>(static_cast<size_t>(total));
  if (!matches) {
    LOG_ERR("LIB", "cannot allocate %u-byte search result buffer", static_cast<unsigned>(total * sizeof(uint16_t)));
    filterFailed = true;
    return;
  }

  uint16_t matchCount = 0;
  std::string author;
  for (int row = 0; row < total; row++) {
    const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(row));
    library::ClixRecord record{};
    if (ordinal == 0xFFFF || !index.readRecord(ordinal, record)) continue;
    if (query.empty() && !booksOnly) {  // only the read-percent order narrows nothing down
      matches[matchCount++] = static_cast<uint16_t>(row);
      continue;
    }
    if (booksOnly) {
      name.clear();
      if (index.readName(record, name) &&
          ((SETTINGS.libraryBooksOnly != 0 &&
            (FsHelpers::hasMarkdownExtension(name) || FsHelpers::checkFileExtension(name, ".canvas"))) ||
           !library::formatAllowed(SETTINGS.libraryFormatMask, name))) {
        continue;
      }
      if (skipPinned && std::binary_search(overlapRows, overlapRows + overlapCount, static_cast<uint16_t>(row))) {
        continue;
      }
      if (query.empty()) {
        matches[matchCount++] = static_cast<uint16_t>(row);
        continue;
      }
    }
    if (library::matchesQuery(std::string_view(record.fold, record.foldLen), needle)) {
      matches[matchCount++] = static_cast<uint16_t>(row);
      continue;
    }
    // The stored fold covers the title only, so the author has to be read and
    // folded here. That is the search most worth having: the reader who knows
    // the author usually also knows where the book is, while "emily" finding
    // Alice Hunter is the case the shelf exists to answer.
    author.clear();
    if (index.readAuthor(record, author) && library::matchesQuery(library::fold(author), needle)) {
      matches[matchCount++] = static_cast<uint16_t>(row);
    }
  }
  filtered = std::move(matches);
  filteredCount = matchCount;
  if (percentSortActive()) sortFilteredByPercent();
}

int LibraryListActivity::percentForRow(const uint16_t row) {
  const uint16_t ordinal = index.ordinalForRow(sortOrder, row);
  if (ordinal == 0xFFFF) return -1;
  if (!percentCache || percentCacheSize != index.bookCount()) {
    percentCache = makeUniqueNoThrow<int8_t[]>(index.bookCount());
    percentCacheSize = percentCache ? index.bookCount() : 0;
    if (percentCache) std::fill_n(percentCache.get(), percentCacheSize, int8_t{-2});
  }
  if (percentCache && ordinal < percentCacheSize && percentCache[ordinal] != -2) return percentCache[ordinal];
  if (deferPercents) {
    percentsSkipped = true;
    return -1;
  }
  library::ClixRecord record{};
  std::string path;
  int percent = -1;
  if (index.readRecord(ordinal, record) && index.readPath(record, path)) percent = loadBookProgressQuick(path);
  if (percentCache && ordinal < percentCacheSize) percentCache[ordinal] = static_cast<int8_t>(percent);
  return percent;
}

// Percent for the row shown at `entry`: a favourite, a pinned recent or an index row.
int LibraryListActivity::percentForEntry(const int entry) {
  if (favouritesTab()) {
    const auto& favs = FAVOURITES.getAll();
    if (entry < 0 || entry >= static_cast<int>(favs.size())) return -1;
    return pathPercents.get(favs[static_cast<size_t>(entry)].path, deferPercents, percentsSkipped,
                            &loadBookProgressQuick);
  }
  if (entry < pinnedCount()) {
    const auto& books = RECENT_BOOKS.getBooks();
    if (entry < 0 || pinnedStore[entry] >= books.size()) return -1;
    return pathPercents.get(books[pinnedStore[entry]].path, deferPercents, percentsSkipped, &loadBookProgressQuick);
  }
  return percentForRow(static_cast<uint16_t>(rowFor(entry)));
}

// Orders the matched rows by read percent (kos25k #15). Books without a percent count as 0 and keep their
// Recent order among equals. Reads one file check per book that was never opened, the first time only.
void LibraryListActivity::sortFilteredByPercent() {
  if (!filtered || filteredCount < 2) return;
  deferPercents = false;  // the order needs every percent now
  GUI.drawPopup(renderer, tr(STR_LIBRARY_SORTING));
  const bool mostFirst = percentSort == 1;
  std::vector<std::pair<int8_t, uint16_t>> keyed;
  keyed.reserve(filteredCount);
  for (uint16_t i = 0; i < filteredCount; i++) {
    keyed.emplace_back(static_cast<int8_t>(std::max(0, percentForRow(filtered[i]))), filtered[i]);
  }
  std::stable_sort(keyed.begin(), keyed.end(), [mostFirst](const auto& a, const auto& b) {
    return mostFirst ? a.first > b.first : a.first < b.first;
  });
  for (uint16_t i = 0; i < filteredCount; i++) filtered[i] = keyed[i].second;
}

void LibraryListActivity::sortActionTrampoline(const fui::ActionEvent& event, void* user) {
  auto& self = *static_cast<LibraryListActivity*>(user);
  self.app.clearTapFlash();
  self.focusedBar = BAR_NONE;  // a tap takes the button focus off the bars
  self.setPercentSort(static_cast<uint8_t>(std::clamp(static_cast<int>(event.value), 0, 2)));
}

void LibraryListActivity::setPercentSort(const uint8_t mode) {
  auto& self = *this;
  if (mode == self.percentSort) return;
  self.percentSort = mode;
  {
    RenderLock lock(self);
    self.resolvePinned();
    self.applyFilter();
    self.applyAuthorFolders();
    auto& nav = self.activeNav();
    nav.selected = 0;
    nav.top = 0;
  }
  self.requestUpdate();
}

void LibraryListActivity::buildSortBar(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  fui::TabItem tabs[3];
  const char* labels[3] = {tr(STR_LIBRARY_TAB_RECENT), "\xE2\x86\x91%", "\xE2\x86\x93%"};
  for (int i = 0; i < 3; i++) {
    tabs[i].label = labels[i];
    tabs[i].value = static_cast<int16_t>(i);
    tabs[i].selected = percentSort == i;
  }
  fui::TabBarProps props;
  props.tabs = tabs;
  props.count = 3;
  props.action = ACTION_SORT;
  props.inputMask = fui::InputTouch;
  props.text = screen.theme().smallText;
  props.layout = fui::TabBarLayout::EqualWidth;
  props.tabInset = fui::Insets{2, 4, 2, 4};
  props.contentInset = fui::Insets{1, 0, 1, 0};
  props.selectedUnderline = 2;
  fui::StyleSet styles;
  styles.explicitlySet = true;
  styles.normal.foreground = fui::Paint::solid(fui::Color::Black);
  styles.selected.foreground = fui::Paint::solid(fui::Color::Black);
  styles.selected.background = fui::Paint::dither(fui::Color::LightGray);
  styles.selected.radius = screen.theme().listRowRadius;
  if (sortHasFocus()) {  // the same black pill as a focused tab strip
    styles.selected.foreground = fui::Paint::solid(fui::Color::White);
    styles.selected.background = fui::Paint::solid(fui::Color::Black);
  }
  props.tabStyles = styles;
  const int16_t height = static_cast<int16_t>(renderer.getLineHeight(SMALL_FONT_ID) + 14);
  const fui::Rect row = screen.takeTop(height);
  const auto side = static_cast<int16_t>(metrics.contentSidePadding);
  fui::tabBar(
      screen.frame(),
      fui::Rect{static_cast<int16_t>(row.x + side), row.y, static_cast<int16_t>(row.width - 2 * side), row.height},
      props);
}

// Staged back-out, shared by the Back button and the header's back arrow:
// clear the search, expand collapsed groups, return focus to the tabs, then
// leave for home.
void LibraryListActivity::handleBackAction() {
  auto& nav = activeNav();
  if (barHasFocus()) {
    focusedBar = BAR_NONE;
    requestUpdate();
  } else if (!query.empty()) {
    query.clear();
    applyFilter();
    applyAuthorFolders();
    nav.selected = 0;
    nav.top = 0;
    requestUpdate();
  } else if (folderGroup >= 0) {
    closeFolder();
  } else if (groupsCollapsed && !authorFolders()) {
    restoreExpandedList();
  } else if (!tabsFocused() && !degraded) {
    // Keep the current list and viewport while returning focus to the tabs.
    nav.selected = 0;
    requestUpdate();
  } else {
    onGoHome();
  }
}

void LibraryListActivity::formatsActionTrampoline(const fui::ActionEvent&, void* user) {
  static_cast<LibraryListActivity*>(user)->openFormats();
}

void LibraryListActivity::openFormats() {
  app.clearTapFlash();
  focusedBar = BAR_NONE;
  auto formats = makeUniqueNoThrow<LibraryFormatsActivity>(renderer, mappedInput);
  if (!formats) {
    LOG_ERR("LIB", "OOM: formats screen");
    return;
  }
  const uint8_t maskBefore = SETTINGS.libraryFormatMask;
  startActivityForResult(std::move(formats), [this, maskBefore](const ActivityResult&) {
    swallowHeldReleases();
    if (maskBefore == SETTINGS.libraryFormatMask) {
      requestUpdate();  // nothing changed: keep the place in the list
      return;
    }
    {
      RenderLock lock(*this);
      resolvePinned();
      applyFilter();
      applyAuthorFolders();
      auto& nav = activeNav();
      nav.selected = 0;
      nav.top = 0;
    }
    requestUpdate();
  });
}

void LibraryListActivity::searchActionTrampoline(const fui::ActionEvent&, void* user) {
  static_cast<LibraryListActivity*>(user)->openSearch();
}

// All | Books only, under the tabs (kos25k #15): Books only leaves the vault notes out of Recent,
// Title and Author. Remembered in the settings.
void LibraryListActivity::filterActionTrampoline(const fui::ActionEvent& event, void* user) {
  auto& self = *static_cast<LibraryListActivity*>(user);
  self.focusedBar = BAR_NONE;  // a tap takes the button focus off the bars
  self.setBooksOnly(event.value != 0 ? 1 : 0);
}

void LibraryListActivity::setBooksOnly(const uint8_t booksOnly) {
  app.clearTapFlash();
  if (booksOnly == SETTINGS.libraryBooksOnly) return;
  SETTINGS.libraryBooksOnly = booksOnly;
  SETTINGS.saveToFile();
  {
    RenderLock lock(*this);
    resolvePinned();
    applyFilter();
    applyAuthorFolders();
    auto& nav = activeNav();
    nav.selected = 0;
    nav.top = 0;
  }
  requestUpdate();
}

bool LibraryListActivity::filterBarShown() const { return !degraded && !favouritesTab() && !folderTab(); }

bool LibraryListActivity::sortBarShown() const { return !degraded && activeTabIndex == RECENT_TAB; }

bool LibraryListActivity::barShown(const uint8_t bar) const {
  if (bar == BAR_FILTER) return filterBarShown();
  return bar == BAR_SORT && sortBarShown();
}

void LibraryListActivity::buildFilterBar(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  fui::TabItem tabs[2];
  tabs[0].label = tr(STR_LIBRARY_SHOW_ALL);
  tabs[0].value = 0;
  tabs[0].selected = SETTINGS.libraryBooksOnly == 0;
  tabs[1].label = tr(STR_LIBRARY_BOOKS_ONLY);
  tabs[1].value = 1;
  tabs[1].selected = SETTINGS.libraryBooksOnly != 0;
  fui::TabBarProps props;
  props.tabs = tabs;
  props.count = 2;
  props.action = ACTION_FILTER;
  props.inputMask = fui::InputTouch;
  props.text = screen.theme().smallText;
  props.layout = fui::TabBarLayout::EqualWidth;
  props.tabInset = fui::Insets{2, 4, 2, 4};
  props.contentInset = fui::Insets{1, 0, 1, 0};  // no side inset: the pill fills its half
  props.selectedUnderline = 2;
  fui::StyleSet styles;
  styles.explicitlySet = true;
  styles.normal.foreground = fui::Paint::solid(fui::Color::Black);
  styles.selected.foreground = fui::Paint::solid(fui::Color::Black);
  styles.selected.background = fui::Paint::dither(fui::Color::LightGray);
  styles.selected.radius = screen.theme().listRowRadius;
  if (filterHasFocus()) {  // the same black pill as a focused tab strip
    styles.selected.foreground = fui::Paint::solid(fui::Color::White);
    styles.selected.background = fui::Paint::solid(fui::Color::Black);
  }
  props.tabStyles = styles;
  const int16_t height = static_cast<int16_t>(renderer.getLineHeight(SMALL_FONT_ID) + 14);
  const fui::Rect row = screen.takeTop(height);
  const auto side = static_cast<int16_t>(metrics.contentSidePadding);
  fui::tabBar(
      screen.frame(),
      fui::Rect{static_cast<int16_t>(row.x + side), row.y, static_cast<int16_t>(row.width - 2 * side), row.height},
      props);
}

void LibraryListActivity::backActionTrampoline(const fui::ActionEvent&, void* user) {
  static_cast<LibraryListActivity*>(user)->handleBackAction();
}

void LibraryListActivity::rebuildActionTrampoline(const fui::ActionEvent&, void* user) {
  static_cast<LibraryListActivity*>(user)->promptRebuildIndex();
}

// Title and author for one entry, read straight from the index. Only ever
// called for rows about to be drawn, so at most a screenful of strings exists
// at once.
bool LibraryListActivity::rowTextFor(const int entry, std::string& title, std::string& author, std::string* fileName) {
  title.clear();
  author.clear();
  if (fileName) fileName->clear();
  if (favouritesTab()) {
    const auto& favs = FAVOURITES.getAll();
    if (entry < 0 || entry >= static_cast<int>(favs.size())) return false;
    const auto& fav = favs[static_cast<size_t>(entry)];
    title = fav.title.empty() ? fav.path.substr(fav.path.find_last_of('/') + 1) : fav.title;
    author = fav.author;
    if (fileName) *fileName = fav.path;
    return true;
  }
  if (entry < pinnedCount()) {
    const auto& books = RECENT_BOOKS.getBooks();
    if (entry < 0 || entry >= static_cast<int>(books.size())) return false;
    const auto& book = books[pinnedStore[entry]];
    title = book.title;
    author = book.author;
    if (fileName) *fileName = book.path;
    return true;
  }
  const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(rowFor(entry)));
  library::ClixRecord record{};
  if (ordinal != 0xFFFF && index.readRecord(ordinal, record)) {
    // The build already decided both fields — from the book's own metadata when
    // it has any, and with one spelling chosen per author across the library.
    // Re-parsing the name here would throw that away, and only works while the
    // name still looks like "Title - Author".
    if (!index.readAuthor(record, author)) author.clear();
    // The stored title when the book gave one, the filename otherwise.
    if (!index.readTitle(record, title) || title.empty()) {
      // No title stored (notes, CBZ): the file name without ".md" or ".cbz", like the book shelves.
      index.readName(record, title);
      title = FsHelpers::getFileNameWithoutExtension(title);
    }
    if (fileName) index.readName(record, *fileName);
  }
  if (title.empty()) title = tr(STR_LIBRARY_UNKNOWN_TITLE);
  return true;
}

bool LibraryListActivity::handleCustomInput() {
  if (optionPopup.handleInput(mappedInput, [this] { requestUpdate(); })) return true;
  if (infoAt != 0 && millis() >= infoAt && !optionPopup.isActive()) {
    infoAt = 0;
    static const char* const OK[] = {"OK"};
    app.clearTapFlash();
    optionPopup.showMessage(tr(STR_BOOK_INFO), infoText.c_str(), OK, 1, 0, [this](int) {
      swallowHeldReleases();
      requestUpdate();
    });
    requestUpdate();
    return true;
  }

  if (lockNextConfirmRelease && mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    lockNextConfirmRelease = false;
    return true;
  }
  if (lockNextBackRelease && mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    lockNextBackRelease = false;
    return true;
  }

  return false;
}

bool LibraryListActivity::handleButtons() {
  const int count = listCount();

  // Every hold action fires at the threshold, mid-hold, including the ones
  // that open a dialog (remove-recent, delete). The release that follows is
  // armed as suppressed by wasLongPressed() and consumed globally by
  // ActivityManager::loop() before any activity runs, so it cannot land in
  // the freshly opened confirmation and select its default.
  if (mappedInput.wasLongPressed(MappedInputManager::Button::Confirm, LONG_PRESS_MS)) {
    if (barHasFocus()) {
      // nothing on hold: the release that follows is swallowed
    } else if (tabsFocused()) {
      if (!degraded) toggleSortDirection();
    } else if (favouritesTab()) {
      if (count > 0) showFavouriteOptions(selectedEntry());
    } else if (!groupsCollapsed) {
      if (count > 0) showRecentBookOptions(selectedEntry());
    } else {
      activateIndex(selectedEntry());
    }
    return true;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    handleBackAction();
    return true;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    if (filterHasFocus()) {
      setBooksOnly(SETTINGS.libraryBooksOnly != 0 ? 0 : 1);
      return true;
    }
    if (sortHasFocus()) {  // Recent > most read > least read > Recent
      setPercentSort(static_cast<uint8_t>((percentSort + 1) % 3));
      return true;
    }
    if (tabsFocused()) {
      stepTab(1);
      return true;
    }
    if (count > 0) activateIndex(selectedEntry());
    return true;
  }

  return false;
}

void LibraryListActivity::navigateButtons() {
  const int count = listCount();
  if (!tabsFocused()) focusedBar = BAR_NONE;  // touch or a tab change moved focus off the strip
  if (mappedInput.wasPressed(MappedInputManager::Button::NavNext) ||
      mappedInput.wasPressed(MappedInputManager::Button::NavPrevious)) {
    navigationStartedOnBar = barHasFocus();
    navigationStartedOnTabs = tabsFocused() && !navigationStartedOnBar;
  }
  // Rows, one per press and one per 500 ms repeat while held (kos25k #35). The bars sit between the tab
  // strip and the rows: Next goes strip > filter > sort > rows, Previous goes back up the same way.
  auto next = [this, count] {
    if (tabsFocused()) {
      auto bar = static_cast<uint8_t>(barHasFocus() ? focusedBar + 1 : BAR_FILTER);
      while (bar <= BAR_SORT && !barShown(bar)) bar++;
      if (bar <= BAR_SORT) {
        focusedBar = bar;
        requestUpdate();
        return;
      }
    }
    const bool wasFocused = barHasFocus();
    focusedBar = BAR_NONE;
    if (count > 0) {
      moveRingTo(ringPos() == count ? 1 : ringPos() + 1);
    } else if (wasFocused) {
      requestUpdate();
    }
  };
  buttonNavigator.onNextPress(next);
  buttonNavigator.onPreviousPress([this, count] {
    if (barHasFocus()) {
      auto bar = static_cast<uint8_t>(focusedBar - 1);
      while (bar != BAR_NONE && !barShown(bar)) bar--;
      focusedBar = bar;
      requestUpdate();
      return;
    }
    if ((!navigationStartedOnTabs || degraded) && count > 0) {
      moveRingTo(ringPos() <= 1 ? count : ringPos() - 1);
    }
  });
  // Search is an activation: defer it so holding Previous can still step tabs.
  buttonNavigator.onPreviousRelease([this] {
    if (navigationStartedOnTabs && tabsFocused() && !barHasFocus() && !degraded) openSearch();
  });
  // A held button steps tabs while the strip has focus (the base behaviour Settings keeps) and steps rows
  // once the selection is down in them.
  buttonNavigator.onNextContinuous([this, count, next] {
    if (navigationStartedOnTabs) {
      focusedBar = BAR_NONE;
      activeNav().selected = 0;
      stepTab(1);
    } else if (!navigationStartedOnBar && !barHasFocus() && count > 0) {
      next();
    }
  });
  buttonNavigator.onPreviousContinuous([this, count] {
    if (navigationStartedOnTabs) {
      activeNav().selected = 0;
      stepTab(-1);
    } else if (!navigationStartedOnBar && !barHasFocus() && count > 0) {
      moveRingTo(ringPos() <= 1 ? count : ringPos() - 1);
    }
  });
}

void LibraryListActivity::buildRows(UiScreen& screen) {
  auto& nav = activeNav();
  const int count = listCount();
  const bool authorGrouped = isAuthorSort(sortOrder);
  const bool grouped = !isRecentSort(sortOrder) && !folderTab();  // a folder's books need no letter headings

  fui::ListProps props;
  props.count = static_cast<uint16_t>(count);
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch | fui::InputLongPress;
  props.labelText = screen.theme().bodyText;
  props.labelText.maxLines = 2;
  props.sidePadding = 6;
  props.rowInset = 4;
  props.textGap = 8;
  // Breathing room between rows; the dense theme default packs the two-line
  // rows edge-to-edge.
  props.rowGap = std::max<int16_t>(screen.theme().listRowGap, 6);
  props.iconSize = 44;  // the type-in-icon bitmaps (kos25k #15)
  props.headerUnderline = false;
  syncTabListViewport(screen, props);

  // Keep one extra entry in the reusable window for a clipped trailing row.
  const size_t cap = static_cast<size_t>(nav.visibleRows > 0 ? nav.visibleRows : 1) + 1;
  if (winTitles.size() < cap) winTitles.resize(cap);
  if (winAuthors.size() < cap) winAuthors.resize(cap);
  if (!groupsCollapsed && winHeaders.size() < cap) winHeaders.resize(cap);
  if (winCounts.size() < cap) winCounts.resize(cap);
  const bool folders = groupsCollapsed && authorFolders();
  winItems.clear();
  if (winItems.capacity() < cap) winItems.reserve(cap);

  int rows = 0;
  int headers = 0;
  uint32_t previousInitial = 0;
  std::string rowFile;
  rowFile.reserve(128);
  // Capture this after syncTabListViewport(), which may clamp nav.top.
  const int windowStart = static_cast<int>(props.topIndex);
  for (int entry = windowStart; entry < count && rows < static_cast<int>(cap); entry++) {
    std::string& title = winTitles[static_cast<size_t>(rows)];
    std::string& author = winAuthors[static_cast<size_t>(rows)];
    fui::ListItem item;
    rowFile.clear();
    std::string percentPrefix;
    if (folders && folderTab()) {
      folderNameFor(entry, title);
      std::string& books = winCounts[static_cast<size_t>(rows)];
      char buffer[48];
      if (groupSize(entry) == 1)
        snprintf(buffer, sizeof(buffer), "%s", tr(STR_LIBRARY_FOLDER_COUNT_ONE));
      else
        snprintf(buffer, sizeof(buffer), tr(STR_LIBRARY_FOLDER_COUNT), groupSize(entry));
      books = buffer;
      item.subtitle = books.c_str();
      item.icon = listIconFor(UITheme::getFileIcon("/"), 32);
    } else if (folders && groupSize(entry) == 1) {
      if (!rowTextFor(groupStarts[entry], title, author, &rowFile)) continue;
      if (!author.empty()) item.subtitle = author.c_str();
    } else if (folders) {
      rowTextFor(groupStarts[entry], title, author);
      formatAuthorHeading(author, title);
      std::string& books = winCounts[static_cast<size_t>(rows)];
      char buffer[48];
      snprintf(buffer, sizeof(buffer), tr(STR_LIBRARY_FOLDER_COUNT), groupSize(entry));
      books = buffer;
      item.subtitle = books.c_str();
      item.icon = listIconFor(UITheme::getFileIcon("/"), 32);
    } else if (groupsCollapsed) {
      const int bookEntry = groupStarts[entry];
      if (authorGrouped) {
        rowTextFor(bookEntry, title, author);
        formatAuthorHeading(author, title);
      } else {
        formatInitialHeading(titleInitialFor(bookEntry), title);
      }
    } else {
      if (!rowTextFor(entry, title, author, &rowFile)) continue;
      uint32_t initial = 0;
      bool startsGroup = false;
      if (authorGrouped) {
        startsGroup = rows == 0 || author != winAuthors[static_cast<size_t>(rows - 1)];
      } else if (grouped) {
        initial = titleInitialFor(entry);
        startsGroup = rows == 0 || initial != previousInitial;
        previousInitial = initial;
      }
      if (startsGroup) {
        std::string& heading = winHeaders[static_cast<size_t>(headers++)];
        if (authorGrouped)
          formatAuthorHeading(author, heading);
        else
          formatInitialHeading(initial, heading);
        item.sectionHeading = heading.c_str();
      }
      // The progress sits right of the icon, before the title (kos25k #15); the line under holds the author.
      const int percent = percentForEntry(entry);
      if (percent >= 0) percentPrefix = std::to_string(percent) + "%  ";
      if (!authorGrouped && !author.empty()) item.subtitle = author.c_str();
    }

    if (!rowFile.empty()) {
      // One label with the progress first and the file type last, using both lines (kos25k #15).
      const size_t dot = rowFile.rfind('.');
      const std::string ext = dot == std::string::npos ? std::string() : rowFile.substr(dot);
      const int room = renderer.getScreenWidth() - 2 * 4 - 2 - 2 * 6 - 44 - 8 - 12;
      title = rowfit::nameAndType(renderer, uiScaleSpec().bodyFontId, room, 2, percentPrefix, title, ext);
    }
    item.label = title.c_str();
    // Group headings stay bare; every book row gets its file-type icon.
    if (!rowFile.empty()) {
      item.icon = listIconFor(UITheme::getFileIcon(rowFile), 32);
      filetypeicon::forFile(rowFile, item.icon);  // the type is written inside the icon (kos25k #15)
    }
    item.actionValue = static_cast<int16_t>(entry);
    winItems.push_back(item);
    rows++;
  }

  props.items = winItems.data();
  props.itemsWindowFirst = static_cast<uint16_t>(windowStart);
  props.itemsWindowCount = static_cast<uint16_t>(winItems.size());
#if FREEINK_CAP_TOUCH
  configureSwipeDelete(screen, props);
#endif
  screen.list(props);
#if defined(ENABLE_SERIAL_LOG) && LOG_LEVEL >= 2
  const int next = nav.drawnRows;
  const auto body = screen.body();
  LOG_DBG("LIB", "page tab=%d top=%d full=%d loaded=%d body=%d..%d next=%d title=%s", activeTabIndex, windowStart,
          nav.drawnRows, rows, body.y, body.bottom(),
          next < rows ? winItems[static_cast<size_t>(next)].actionValue : -1,
          next < rows ? winItems[static_cast<size_t>(next)].label : "<none>");
  LOG_DBG("LIB", "page first=%d title=%s", rows > 0 ? winItems[0].actionValue : -1,
          rows > 0 ? winItems[0].label : "<none>");
#endif
}

void LibraryListActivity::formatInitialHeading(uint32_t initial, std::string& out) {
  out.clear();
  if (initial == 0) {
    out.push_back('#');
    return;
  }
  if (initial >= 'a' && initial <= 'z') initial -= 'a' - 'A';
  utf8AppendCodepoint(initial, out);
}

void LibraryListActivity::formatAuthorHeading(const std::string& author, std::string& out) const {
  out = author.empty() ? std::string(tr(STR_LIBRARY_UNKNOWN_AUTHOR)) : author;
  if (author.empty()) return;
  const size_t lastSpace = out.find_last_of(' ');
  if (lastSpace != std::string::npos && lastSpace + 1 < out.size()) {
    out = out.substr(lastSpace + 1) + ", " + out.substr(0, lastSpace);
  }
}

void LibraryListActivity::buildHeader(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto& theme = screen.theme();
  fui::HeaderProps header;
  header.title = headerTitle();
  header.titleText = theme.titleText;
  header.titleText.align = theme.headerTitleAlign;
  header.sidePadding = theme.headerSidePadding;
  header.minTouchSize = theme.minTouchSize;
  header.styles = theme.popup;
  if (header.styles.normal.border.kind == fui::PaintKind::None && theme.headerUnderline > 0) {
    header.styles.normal.border = fui::Paint::solid(fui::Color::Black);
    header.styles.normal.borderWidth = theme.headerUnderline;
  }
  header.trailingStyles = fui::plainStyles(fui::Paint::solid(fui::Color::Black));
  header.borderEdges = fui::EdgeBottom;
  // Same battery/clock band as every GUI.drawHeader screen; the header
  // heights are unified across themes, so the buttons derive from the band.
  GUI.applyHeaderStatus(renderer, header);
  if (mappedInput.hasTouch()) {
    header.leadingIcon = fui::bitmapFromIcon(icon_header_back_32);
    header.leadingAction = ACTION_BACK;
  }
  if (!degraded) {
    // Keep both touch actions together on the right; button boards reach
    // rebuild through the row options menu.
    header.trailingIcon = fui::bitmapFromIcon(icon_search_32);
    header.trailingAction = ACTION_SEARCH;
    if (mappedInput.hasTouch()) {
      header.trailingAdjacentIcon = fui::bitmapFromIcon(icon_refresh_cw_32);
      header.trailingAdjacentAction = ACTION_REBUILD;
    }
    // Vertical placement comes from applyHeaderStatus: buttons center on the
    // unified band.
  }
  const auto frameRect = screen.frame().screen();
  // Header and tabs share a screen-relative boundary, independent of bezel insets.
  const fui::Rect band = BaseTheme::headerBand(renderer,
                                               fui::Rect{frameRect.x, static_cast<int16_t>(metrics.topPadding),
                                                         frameRect.width, static_cast<int16_t>(metrics.headerHeight)},
                                               header);
  fui::header(screen.frame(), band, header);
  BaseTheme::drawConnectivity(screen.frame().target(), band, header);
  if (!degraded && mappedInput.hasTouch() && SETTINGS.libraryFormatButton != 0) {
    // A third header button, left of search and refresh: the header control only has two slots.
    const int16_t size = header.trailingSize > 0 ? header.trailingSize : static_cast<int16_t>(band.height - 8);
    const int16_t x = static_cast<int16_t>(band.right() - 12 - 4 - size - 4 - size - 4 - size);
    fui::ButtonProps gear;
    gear.icon = fui::bitmapFromIcon(icon_settings_32);
    gear.action = ACTION_FORMATS;
    gear.styles = header.trailingStyles;
    gear.radius = header.trailingRadius;
    gear.minTouchSize = header.minTouchSize;
    fui::button(screen.frame(), fui::Rect{x, static_cast<int16_t>(band.y + 4 + header.actionOffsetY), size, size},
                gear);
  }
  fui::Rect home;
  if (BaseTheme::headerHomeRect(band, home)) {
    screen.frame().target().bitmap(home, fui::bitmapFromIcon(icon_house_sleep_56x24), fui::BitmapMode::Center);
  }
}

void LibraryListActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  // The position readout owns the line above the hints; rows must not overlap
  // it.
  constexpr int READOUT_GAP = 4;  // the list's fold sits just above the readout's line box
  const int16_t readoutReserved = static_cast<int16_t>(renderer.getLineHeight(SMALL_FONT_ID) + READOUT_GAP);
  const Rect area = UITheme::getContentArea(renderer);
  const auto bottomInset = static_cast<int16_t>(renderer.getScreenHeight() - area.y - area.height);
  buildHeader(screen);
  screen.setContentMarginFromScreen(
      fui::Insets{static_cast<int16_t>(metrics.topPadding + metrics.headerHeight), 0,
                  static_cast<int16_t>(bottomInset + metrics.buttonHintsHeight + readoutReserved), 0});

  if (!degraded) buildTabBar(screen);
  if (filterBarShown()) buildFilterBar(screen);
  if (sortBarShown()) buildSortBar(screen);
  if (bookRowCount() == 0) {
    const char* message = tr(STR_LIBRARY_NO_RESULTS);
    if (favouritesTab()) {
      message = tr(STR_NO_FAVOURITES);
    } else if (filterFailed) {
      message = tr(STR_LIBRARY_SEARCH_UNAVAILABLE);
    } else if (query.empty() && !formatsFiltered()) {
      message = tr(STR_LIBRARY_EMPTY);
    }
    screen.centeredText(message);
    return;
  }
  buildRows(screen);
}

// "12/69 books" at the bottom right: which book is selected, out of how many.
//
// NOT a page count. How many rows fit varies with the view (author headings
// consume band height), so a page total grows and shrinks as you scroll. The
// book position is stable by construction, and it answers the question the
// reader actually has: how far in am I, and how much is left.
void LibraryListActivity::drawPositionReadout() const {
  const int count = listCount();
  if (count <= 0) return;

  char buf[32];
  const char* positionFormat = groupsCollapsed ? tr(STR_LIBRARY_GROUP_POSITION) : tr(STR_LIBRARY_POSITION);
  snprintf(buf, sizeof(buf), positionFormat, selectedEntry() + 1, count);
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int width = renderer.getTextWidth(SMALL_FONT_ID, buf);
  // Bottom-right of the viewable area, clear of the bezel and rounded corner.
  const Rect area = UITheme::getContentArea(renderer);
  const int right = std::max(renderer.getScreenWidth() - area.x - area.width, bottomCornerClearance());
  const int x = renderer.getScreenWidth() - right - width - SIDE_PADDING;
  const int y = area.y + area.height - metrics.buttonHintsHeight - renderer.getLineHeight(SMALL_FONT_ID);
  renderer.drawText(SMALL_FONT_ID, x, y, buf, true);
}

const char* LibraryListActivity::headerTitle() const {
  if (!headerSearchTitle.empty()) return headerSearchTitle.c_str();
  if (folderGroup >= 0 && !folderTitle.empty()) return folderTitle.c_str();
  return degraded ? tr(STR_LIBRARY_TITLE_UNSORTED) : tr(STR_LIBRARY);
}

void LibraryListActivity::drawHoldHelp() const {
  if (mappedInput.hasTouch() || groupsCollapsed) return;
  const char* help = nullptr;
  if (barHasFocus()) return;  // hold does nothing on the bars
  if (tabsFocused() && !degraded)
    help = tr(STR_LIBRARY_HOLD_SORT);
  else if (!tabsFocused() && listCount() > 0)
    help = tr(STR_LIBRARY_HOLD_OPTIONS);  // every book row: hold opens the row menu
  if (!help) return;

  const auto& metrics = UITheme::getInstance().getMetrics();
  const int lineHeight = renderer.getLineHeight(SMALL_FONT_ID);
  const Rect area = UITheme::getContentArea(renderer);
  const int left = std::max(area.x, bottomCornerClearance());
  const int y = area.y + area.height - metrics.buttonHintsHeight - lineHeight;
  GUI.drawHelpText(renderer,
                   Rect{left + SIDE_PADDING, y, renderer.getScreenWidth() / 2 - left - SIDE_PADDING, lineHeight}, help);
}

// OptionPopup is a self-contained modal: it owns the whole frame (hints
// included) whenever it is up, mirroring the FileBrowser pattern.
void LibraryListActivity::render(RenderLock&& lock) {
  if (optionPopup.processRender(renderer, mappedInput)) return;
  percentsSkipped = false;
  UiTabListActivity::render(std::move(lock));
  if (deferPercents) {
    // That was the quick first paint. Rows left without a percent get it with the next one, which
    // reads those books' cached metadata while the list is already on screen.
    deferPercents = false;
    // buildRows() sets percentsSkipped through the cache's reference parameter, which cppcheck cannot follow.
    // cppcheck-suppress knownConditionTrueFalse
    if (percentsSkipped) requestUpdate();
  }
}

void LibraryListActivity::drawFooter() {
  drawPositionReadout();
  drawHoldHelp();

  const bool backGoesHome = tabsFocused() && !barHasFocus() && !groupsCollapsed && query.empty();
  const char* backLabel = backGoesHome ? tr(STR_HOME) : tr(STR_BACK);
  const char* confirmLabel = groupsCollapsed ? tr(STR_SELECT) : tr(STR_OPEN);
  const bool canSearch = tabsFocused() && !barHasFocus() && !degraded;
  const auto labels = mappedInput.mapLabels(backLabel, tabsFocused() ? tr(STR_TOGGLE) : confirmLabel,
                                            canSearch ? tr(STR_SEARCH) : tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
}
