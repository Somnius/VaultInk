#include "BookmarkFile.h"

#include <ArduinoJson.h>
#include <FsHelpers.h>
#include <HalStorage.h>
#include <Logging.h>
#include <PersistableStore.h>
#include <strings.h>

#include <algorithm>
#include <cstring>
#include <utility>

#include "BookmarkUtil.h"

namespace {
// Every saved file ends in "]}"; one that was cut short does not.
bool isCutShort(const std::string& path) {
  HalFile file;
  if (!Storage.openFileForRead("BKM", path, file)) return false;
  const size_t size = file.fileSize();
  if (size < 2) return true;
  char end[2] = {};
  return file.seekSet(size - 2) && file.read(end, 2) == 2 && (end[0] != ']' || end[1] != '}');
}

// A bookmark file is named after the book's path without the extension and with '_' for each '/': true when another
// book shares it. `elsewhere` leaves out the books in bookPath's own folder.
bool hasTwin(const std::string& bookPath, const std::string& exceptPath, const bool elsewhere = false) {
  const size_t dot = bookPath.find_last_of('.');
  const size_t slash = bookPath.find_last_of('/');
  if (dot == std::string::npos || slash == std::string::npos || dot < slash) return false;
  std::string flat = bookPath.substr(1, dot - 1);
  std::replace(flat.begin(), flat.end(), '/', '_');

  // Folders that can hold such a book, each with the length of `flat` its own path takes.
  std::vector<std::pair<std::string, size_t>> folders{{"/", 0}};
  char name[500];
  while (!folders.empty()) {
    const auto [folder, at] = std::move(folders.back());
    folders.pop_back();
    const bool own = folder.size() == std::max<size_t>(slash, 1) && bookPath.compare(0, folder.size(), folder) == 0;
    const std::string prefix = folder == "/" ? folder : folder + "/";
    const char* const wanted = flat.c_str() + at;
    const size_t wantedLength = flat.size() - at;
    HalFile dir = Storage.open(folder.c_str());
    if (!dir || !dir.isDirectory()) continue;
    while (HalFile entry = dir.openNextFile()) {
      const size_t length = entry.getName(name, sizeof(name));
      if (length == 0 || length >= sizeof(name)) continue;
      if (entry.isDirectory()) {
        if (length < wantedLength && wanted[length] == '_' && strncasecmp(name, wanted, length) == 0) {
          folders.emplace_back(prefix + name, at + length + 1);
        }
        continue;
      }
      if (length <= wantedLength || strrchr(name, '.') != name + wantedLength ||
          strncasecmp(name, wanted, wantedLength) != 0 || (own && elsewhere)) {
        continue;
      }
      const std::string path = prefix + name;
      if (path != bookPath && path != exceptPath && FsHelpers::hasReflowableBookExtension(path)) return true;
    }
  }
  return false;
}
}  // namespace

bool BookmarkFile::load(const std::string& bookPath, std::vector<BookmarkEntry>& bookmarks) {
  bookmarks.clear();

  // Read/write go through PersistableStoreBase so the JSON parser and
  // serializer stay instantiated once, in PersistableStore.cpp.
  const std::string path = BookmarkUtil::getBookmarkPath(bookPath);
  JsonDocument doc;
  if (!PersistableStoreBase::readDocFromFile(path.c_str(), doc)) {
    if (!Storage.exists(path.c_str())) return true;
    if (!isCutShort(path)) return false;
    const std::string bad = path + ".bad";
    Storage.remove(bad.c_str());
    LOG_ERR("BKM", "Damaged bookmark file set aside: %s", bad.c_str());
    return Storage.rename(path.c_str(), bad.c_str());
  }

  JsonArray arr = doc["bookmarks"].as<JsonArray>();
  bookmarks.reserve(arr.size());
  for (JsonObject obj : arr) {
    bookmarks.emplace_back();
    auto& bookmark = bookmarks.back();
    bookmark.xpath = obj["xpath"] | "";
    bookmark.percentage = obj["percentage"] | static_cast<float>(0);
    bookmark.summary = obj["summary"] | "";
    bookmark.name = obj["name"] | "";
    if (bookmark.name.size() > BookmarkEntry::MAX_NAME_LENGTH) {
      bookmark.name.resize(BookmarkEntry::MAX_NAME_LENGTH);
    }
    bookmark.computedSpineIndex = obj["si"] | static_cast<uint16_t>(0);
    bookmark.computedChapterPageCount = obj["pc"] | static_cast<uint16_t>(0);
    bookmark.computedChapterProgress = obj["pp"] | static_cast<uint16_t>(0);
    if (!obj["vo"].isNull()) {
      bookmark.visibleTextOffset = obj["vo"] | static_cast<uint32_t>(0);
      bookmark.hasVisibleTextOffset = true;
    }
  }

  LOG_DBG("BKM", "Loaded %zu bookmarks from file", bookmarks.size());
  return true;
}

bool BookmarkFile::save(const std::string& bookPath, const std::vector<BookmarkEntry>& bookmarks) {
  for (const auto& bookmark : bookmarks) {
    if (bookmark.name.size() > BookmarkEntry::MAX_NAME_LENGTH) {
      LOG_ERR("BKM", "Bookmark name exceeds %zu bytes", BookmarkEntry::MAX_NAME_LENGTH);
      return false;
    }
  }

  JsonDocument doc;
  JsonArray arr = doc["bookmarks"].to<JsonArray>();
  LOG_DBG("BKM", "Saving %zu bookmarks to file", bookmarks.size());
  for (const auto& bookmark : bookmarks) {
    JsonObject obj = arr.add<JsonObject>();
    obj["xpath"] = bookmark.xpath;
    obj["percentage"] = bookmark.percentage;
    obj["summary"] = bookmark.summary;
    if (!bookmark.name.empty()) {
      obj["name"] = bookmark.name;
    }
    obj["si"] = bookmark.computedSpineIndex;
    obj["pc"] = bookmark.computedChapterPageCount;
    obj["pp"] = bookmark.computedChapterProgress;
    if (bookmark.hasVisibleTextOffset) {
      obj["vo"] = bookmark.visibleTextOffset;
    }
  }

  // writeDocToFile ensures /.crosspoint; the bookmarks subdirectory is ours.
  Storage.mkdir(BookmarkUtil::getBookmarksDir().c_str());
  const std::string path = BookmarkUtil::getBookmarkPath(bookPath);
  return PersistableStoreBase::writeDocToFile(path.c_str(), doc);
}

bool BookmarkFile::moveFor(const std::string& oldBookPath, const std::string& newBookPath, bool& moved,
                           const bool newFolder) {
  moved = false;
  const std::string from = BookmarkUtil::getBookmarkPath(oldBookPath);
  const std::string to = BookmarkUtil::getBookmarkPath(newBookPath);
  if (from == to) return true;
  const bool hasBookmarks = Storage.exists(from.c_str());
  if (Storage.exists(to.c_str())) {
    // In a folder that did not exist nothing used them, except a twin that moved with it just before.
    if (hasTwin(newBookPath, oldBookPath, newFolder && hasBookmarks)) return true;
    if (!hasBookmarks) {
      Storage.remove(to.c_str());
      return true;
    }
    // Set aside before it is deleted: two names that differ only in case are one file on the card.
    const std::string aside = to + ".old";
    Storage.remove(aside.c_str());
    if (!Storage.rename(to.c_str(), aside.c_str())) return false;
    if (!Storage.exists(from.c_str())) return Storage.rename(aside.c_str(), to.c_str());
    Storage.remove(aside.c_str());
  }
  if (!hasBookmarks) return true;
  moved = Storage.rename(from.c_str(), to.c_str());
  if (!moved) LOG_ERR("BKM", "Failed to move bookmarks: %s -> %s", from.c_str(), to.c_str());
  return moved;
}

void BookmarkFile::removeFor(const std::string& bookPath) {
  const std::string path = BookmarkUtil::getBookmarkPath(bookPath);
  if (Storage.exists(path.c_str()) && !hasTwin(bookPath, "")) Storage.remove(path.c_str());
}
