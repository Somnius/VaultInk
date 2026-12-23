#include "VaultEdit.h"

#include <Arduino.h>
#include <HalStorage.h>
#include <LiveSyncProfiles.h>
#include <Logging.h>
#include <TaskToggle.h>
#include <TrustedTime.h>
#include <VaultIndex.h>

#include <algorithm>
#include <ctime>
#include <memory>
#include <set>
#include <string_view>

#include "ClippingStore.h"
#include "CrossPointState.h"
#include "FavouritesStore.h"
#include "RecentBooksStore.h"
#include "util/BookmarkFile.h"
#include "util/VaultFiles.h"

namespace vaultedit {
namespace {

constexpr size_t MAX_NOTE_BYTES = 1024 * 1024;  // a note bigger than this isn't edited on the device

std::string stateDirOf(const std::string& vaultDir) {
  const std::string index = vaultfiles::indexPathFor(vaultDir);
  return index.substr(0, index.find_last_of('/'));
}

std::string changedListOf(const std::string& vaultDir) { return stateDirOf(vaultDir) + "/changed.txt"; }
std::string deletedListOf(const std::string& vaultDir) { return stateDirOf(vaultDir) + "/deleted.txt"; }

std::string parentOf(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  return slash == 0 ? "/" : path.substr(0, slash);
}

bool writeAtomic(const std::string& path, const std::string& text) {
  const std::string tmp = path + ".tmp";
  HalFile file;
  if (!Storage.openFileForWrite("EDIT", tmp, file)) return false;
  const bool ok = file.write(reinterpret_cast<const uint8_t*>(text.data()), text.size()) == text.size();
  file.close();
  if (ok && Storage.replaceFile(tmp.c_str(), path.c_str())) return true;
  // With the old file gone the temp file is the only copy: it stays for recoverTmp.
  if (!ok || Storage.exists(path.c_str())) Storage.remove(tmp.c_str());
  return false;
}

// One of the vault's lists (one path per line). A missing or empty list is an empty text; false
// when it is there but can't be read, and must then not be written over.
bool readList(const std::string& list, std::string& text) {
  recoverTmp(list);
  if (readNote(list, text)) return true;
  if (!Storage.exists(list.c_str()) && !Storage.exists((list + ".tmp").c_str())) return true;
  LOG_ERR("EDIT", "Could not read %s", list.c_str());
  return false;
}

std::vector<std::string> linesOf(const std::string& text) {
  std::vector<std::string> lines;
  for (size_t start = 0; start < text.size();) {
    size_t end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    if (end > start) lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}

bool addLine(const std::string& list, const std::string& line) {
  std::string text;
  if (!readList(list, text)) return false;
  // A list cut off by a power loss may end in half a line.
  if (!text.empty() && text.back() != '\n') text += '\n';
  if (("\n" + text).find("\n" + line + "\n") != std::string::npos) return true;
  Storage.ensureDirectoryExists(parentOf(list).c_str());
  return writeAtomic(list, text + line + "\n");
}

bool removeLines(const std::string& list, const std::function<bool(const std::string&)>& gone) {
  std::string text, kept;
  if (!readList(list, text)) return false;
  if (text.empty()) return true;
  bool changed = false;
  for (const auto& line : linesOf(text)) {
    if (gone(line)) {
      changed = true;
    } else {
      kept += line + "\n";
    }
  }
  if (!changed) return true;
  return kept.empty() ? Storage.remove(list.c_str()) : writeAtomic(list, kept);
}

// The vault that holds `path` and the path inside it. False when it is in none.
bool splitVaultPath(const std::string& path, std::string& vaultDir, std::string& rel) {
  vaultDir = vaultDirOf(path);
  if (vaultDir.empty() || path.size() <= vaultDir.size() + 1) return false;
  rel = path.substr(vaultDir.size() + 1);
  return true;
}

// A note or canvas under /Vaults, whatever the case of its letters. `path` gets the vault's own spelling.
bool isSyncedNote(std::string& path) {
  const std::string key = livesync::cardKey(path);
  const auto endsWith = [&key](const std::string_view end) {
    return key.size() > end.size() && key.compare(key.size() - end.size(), end.size(), end) == 0;
  };
  if (key.rfind(livesync::cardKey("/Vaults/"), 0) != 0) return false;
  if (!endsWith(livesync::cardKey(".md")) && !endsWith(livesync::cardKey(".canvas"))) return false;
  if (!vaultDirOf(path).empty()) return true;
  for (const auto& vault : vaultfiles::findVaults()) {
    // The part of `path` as deep as the vault's folder.
    size_t end = 0;
    for (auto slashes = std::count(vault.path.begin(), vault.path.end(), '/'); slashes > 0 && end != std::string::npos;
         --slashes) {
      end = path.find('/', end + 1);
    }
    if (end == std::string::npos || livesync::cardKey(path.substr(0, end)) != livesync::cardKey(vault.path)) continue;
    path = vault.path + path.substr(end);
    return true;
  }
  return false;
}

// The vault's changed notes that are `path` or lie in it, when that is a folder.
std::vector<std::string> changedUnder(const std::string& path, std::string& vaultDir) {
  std::string rel;
  std::vector<std::string> paths;
  if (!splitVaultPath(path, vaultDir, rel) || !changedList(vaultDir, paths)) return {};
  const std::string key = livesync::cardKey(rel);
  paths.erase(std::remove_if(paths.begin(), paths.end(),
                             [&key](const std::string& line) {
                               const std::string k = livesync::cardKey(line);
                               return k != key && k.rfind(key + "/", 0) != 0;
                             }),
              paths.end());
  return paths;
}

// Takes a new name off the list when the note never got it.
void forgetMissing(const std::string& path) {
  std::string vaultDir, rel;
  if (Storage.exists(path.c_str()) || Storage.exists((path + ".tmp").c_str())) return;
  if (splitVaultPath(path, vaultDir, rel)) unmarkChanged(vaultDir, rel);
}

// What a note is called between the two steps of a rename that only changes the case.
constexpr const char* RENAMING = ".renaming";

// Renames a note with its highlights. They can't move onto those an earlier note of the new name
// left behind: the note is then renamed without them.
bool moveNote(const std::string& from, const std::string& to) {
  if (ClippingStore::moveBook(from, to)) return true;
  if (Storage.exists(to.c_str()) || !Storage.rename(from.c_str(), to.c_str())) return false;
  LOG_ERR("EDIT", "The highlights of %s could not move along", from.c_str());
  return true;
}

// The vault's file list goes stale when a note appears, moves or goes: the next open rescans.
void dropFileList(const std::string& vaultDir) { Storage.remove(vaultindex::fileListPathFor(vaultDir).c_str()); }

std::string bookCacheOf(const std::string& path) {
  return "/.crosspoint/epub_" + std::to_string(std::hash<std::string>{}(path));
}

// "-20261027-153012" from the trusted clock, else a counter-free fallback of the uptime.
std::string timeSuffix() {
  const time_t now = static_cast<time_t>(trustedtime::trustedNow());
  char buf[24];
  if (now > 0) {
    struct tm t;
    localtime_r(&now, &t);
    strftime(buf, sizeof(buf), "-%Y%m%d-%H%M%S", &t);
  } else {
    snprintf(buf, sizeof(buf), "-%lu", static_cast<unsigned long>(millis()));
  }
  return buf;
}

}  // namespace

std::string vaultDirOf(const std::string& path) {
  const auto vaults = vaultfiles::findVaults();
  const auto* vault = vaultfiles::vaultOf(vaults, path);
  return vault ? vault->path : "";
}

bool markChanged(const std::string& path) {
  std::string vaultDir, rel;
  if (!splitVaultPath(path, vaultDir, rel)) return true;  // not in a vault: nothing syncs it
  if (!addLine(changedListOf(vaultDir), rel)) {
    LOG_ERR("EDIT", "Could not record %s as changed", rel.c_str());
    return false;
  }
  // The note is there (again): an older delete no longer holds, whatever the case of its letters.
  const std::string key = livesync::cardKey(rel);
  if (!removeLines(deletedListOf(vaultDir),
                   [&key](const std::string& line) { return livesync::cardKey(line) == key; })) {
    LOG_ERR("EDIT", "Could not take back the delete of %s", rel.c_str());
  }
  return true;
}

bool markDeleted(const std::string& path) {
  if (!markChanged(path)) return false;
  std::string vaultDir, rel;
  if (!splitVaultPath(path, vaultDir, rel)) return true;
  if (addLine(deletedListOf(vaultDir), rel)) return true;
  LOG_ERR("EDIT", "Could not record %s as deleted", rel.c_str());
  return false;
}

void noteExternalChange(std::string path) {
  if (isSyncedNote(path)) markChanged(path);
}

void noteExternalDelete(std::string path) {
  if (isSyncedNote(path)) markDeleted(path);
}

void noteTreeRemoved(const std::string& path) {
  std::string vaultDir;
  for (const auto& rel : changedUnder(path, vaultDir)) markDeleted(vaultDir + "/" + rel);
}

void noteTreeMoved(const std::string& from, const std::string& to) {
  std::string vaultDir;
  for (const auto& rel : changedUnder(from, vaultDir)) {
    const std::string old = vaultDir + "/" + rel;
    markDeleted(old);
    noteExternalChange(to + old.substr(std::min(from.size(), old.size())));
  }
}

std::function<bool(const std::string&)> changedLookup(const std::vector<std::string>& paths) {
  if (paths.empty()) return nullptr;
  auto keys = std::make_shared<std::set<std::string>>();
  for (const auto& path : paths) keys->insert(livesync::cardKey(path));
  return [keys](const std::string& rel) { return keys->count(livesync::cardKey(rel)) > 0; };
}

bool changedList(const std::string& vaultDir, std::vector<std::string>& paths) {
  std::string text;
  paths.clear();
  if (!readList(changedListOf(vaultDir), text)) return false;
  paths = linesOf(text);
  return true;
}

std::vector<std::string> deletedList(const std::string& vaultDir) {
  std::string text;
  if (!readList(deletedListOf(vaultDir), text)) return {};
  return linesOf(text);
}

bool unmarkChanged(const std::string& vaultDir, const std::string& relPath) {
  const auto isPath = [&relPath](const std::string& line) { return line == relPath; };
  return removeLines(changedListOf(vaultDir), isPath) && removeLines(deletedListOf(vaultDir), isPath);
}

bool setChangesAside(const std::string& vaultDir) {
  const auto aside = [](const std::string& list) {
    recoverTmp(list);
    if (Storage.exists(list.c_str()) && !Storage.replaceFile(list.c_str(), (list + ".old").c_str())) return false;
    return !Storage.exists((list + ".tmp").c_str());
  };
  return aside(changedListOf(vaultDir)) && aside(deletedListOf(vaultDir));
}

void recoverTmp(const std::string& path) {
  const std::string tmp = path + ".tmp";
  const std::string mid = path + RENAMING;
  if (Storage.exists(path.c_str())) {
    if (Storage.exists(tmp.c_str())) Storage.remove(tmp.c_str());
  } else if (Storage.exists(tmp.c_str())) {
    if (Storage.rename(tmp.c_str(), path.c_str())) LOG_INF("EDIT", "Recovered %s from its temp file", path.c_str());
  } else if (Storage.exists(mid.c_str())) {
    if (moveNote(mid, path)) LOG_INF("EDIT", "Took back a half-done rename of %s", path.c_str());
  }
}

Result toggleTask(const std::string& notePath, const std::string& href) {
  uint32_t line = 0;
  uint32_t hash = 0;
  if (!tasktoggle::parseHref(href, line, hash)) return Result::Failed;
  std::string text;
  if (!Storage.readFileToString("EDIT", notePath, MAX_NOTE_BYTES, text)) return Result::Failed;
  const auto r = tasktoggle::toggle(text, line, hash);
  if (r != tasktoggle::Result::Ok) return Result::Changed;
  // Listed first: a power cut after the save must not leave a change a LiveSync pull overwrites.
  if (!markChanged(notePath) || !writeAtomic(notePath, text)) return Result::Failed;
  return Result::Ok;
}

bool readNote(const std::string& notePath, std::string& text) {
  if (Storage.readFileToString("EDIT", notePath, 256 * 1024, text)) return true;
  // readFileToString refuses an empty file; an empty note is fine.
  HalFile file;
  if (!Storage.openFileForRead("EDIT", notePath, file)) return false;
  const bool empty = !file.isDirectory() && file.fileSize() == 0;
  file.close();
  text.clear();
  return empty;
}

uint32_t contentHash(const std::string& text) { return tasktoggle::lineHash(text); }

Result saveNote(const std::string& notePath, const std::string& text, const uint32_t loadedHash,
                const size_t loadedSize) {
  std::string current;
  if (!readNote(notePath, current)) return Result::Failed;
  if (current.size() != loadedSize || contentHash(current) != loadedHash) return Result::Changed;
  if (!markChanged(notePath) || !writeAtomic(notePath, text)) return Result::Failed;
  return Result::Ok;
}

bool validTitle(const std::string& title) {
  if (title.empty() || title.size() > 100 || title[0] == '.' || title[0] == ' ') return false;
  if (title.back() == ' ' || title.back() == '.') return false;
  return std::none_of(title.begin(), title.end(), [](const char c) {
    return static_cast<unsigned char>(c) < 0x20 || std::string_view("\\/:*?\"<>|").find(c) != std::string_view::npos;
  });
}

Result createNote(const std::string& folder, const std::string& title, std::string& outPath) {
  if (!validTitle(title)) return Result::BadName;
  outPath = (folder.back() == '/' ? folder : folder + "/") + title + ".md";
  if (Storage.exists(outPath.c_str())) return Result::Exists;
  if (!markChanged(outPath) || !writeAtomic(outPath, "# " + title + "\n")) {
    forgetMissing(outPath);
    return Result::Failed;
  }
  dropFileList(vaultDirOf(outPath));
  return Result::Ok;
}

Result renameNote(const std::string& notePath, const std::string& title, std::string& outPath) {
  if (!validTitle(title)) return Result::BadName;
  outPath = parentOf(notePath) + "/" + title + ".md";
  if (outPath == notePath) return Result::Ok;
  // FAT ignores case: "note.md" and "Note.md" are one file, so a case-only rename goes through a
  // temporary name.
  const bool caseOnly = Storage.exists(outPath.c_str());
  if (caseOnly) {
    if (!livesync::sameFolder(outPath, notePath)) return Result::Exists;
    if (!markChanged(notePath) || !markChanged(outPath)) return Result::Failed;
    const std::string mid = notePath + RENAMING;
    if (!moveNote(notePath, mid)) return Result::Failed;
    if (!moveNote(mid, outPath)) {
      moveNote(mid, notePath);
      return Result::Failed;
    }
  } else {
    // To LiveSync this is a new note and a deleted one; both stay local until pushed.
    if (!markDeleted(notePath) || !markChanged(outPath)) return Result::Failed;
    if (!moveNote(notePath, outPath)) {
      markChanged(notePath);  // still there: not deleted
      forgetMissing(outPath);
      return Result::Failed;
    }
    // Bookmarks are filed under the note's path (a change of case leaves that file as it is).
    bool moved = false;
    if (!BookmarkFile::moveFor(notePath, outPath, moved)) {
      LOG_ERR("EDIT", "The bookmarks of %s could not move along", notePath.c_str());
    }
  }
  // The reading position and page cache come along (the cache is keyed by the path).
  const std::string oldCache = bookCacheOf(notePath);
  const std::string newCache = bookCacheOf(outPath);
  if (Storage.exists(oldCache.c_str()) && !Storage.exists(newCache.c_str())) {
    Storage.rename(oldCache.c_str(), newCache.c_str());
  }
  RECENT_BOOKS.updatePath(notePath, outPath, oldCache, newCache);
  FAVOURITES.updatePath(notePath, outPath);
  if (APP_STATE.openEpubPath == notePath) {
    APP_STATE.openEpubPath = outPath;
    APP_STATE.saveToFile();
  }
  dropFileList(vaultDirOf(outPath));
  return Result::Ok;
}

Result trashNote(const std::string& notePath) {
  const std::string vaultDir = vaultDirOf(notePath);
  if (vaultDir.empty()) return Result::Failed;
  const std::string rel = notePath.substr(vaultDir.size() + 1);
  std::string target = vaultDir + "/.trash/" + rel;
  if (Storage.exists(target.c_str())) {
    const size_t dot = target.find_last_of('.');
    const size_t slash = target.find_last_of('/');
    const size_t at = dot != std::string::npos && dot > slash + 1 ? dot : target.size();
    target.insert(at, timeSuffix());
  }
  if (!markDeleted(notePath)) return Result::Failed;
  Storage.ensureDirectoryExists(parentOf(target).c_str());
  if (!Storage.rename(notePath.c_str(), target.c_str())) {
    markChanged(notePath);  // still there: not deleted
    return Result::Failed;
  }
  Storage.removeDir(bookCacheOf(notePath).c_str());
  if (APP_STATE.openEpubPath == notePath) {
    APP_STATE.openEpubPath.clear();
    APP_STATE.saveToFile();
  }
  dropFileList(vaultDir);
  return Result::Ok;
}

}  // namespace vaultedit
