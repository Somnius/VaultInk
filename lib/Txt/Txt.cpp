#include "Txt.h"

#include <Epub/BookMetadataCache.h>
#include <FsHelpers.h>
#include <HalStorage.h>
#include <JpegToBmpConverter.h>
#include <Logging.h>
#include <Memory.h>
#include <Mobi.h>
#include <PngToBmpConverter.h>
#include <Serialization.h>
#include <Utf8.h>
#include <VaultLink.h>
#include <VaultSdFs.h>

#include <cstring>
#include <vector>

#include "MarkupBook.h"
#include "TxtToHtml.h"

bool Txt::isTxtOrMd(std::string_view path) {
  return FsHelpers::hasTxtExtension(path) || FsHelpers::hasMarkdownExtension(path);
}

bool Txt::isPlainBook(std::string_view path) {
  return isTxtOrMd(path) || Mobi::isMobi(path) || MarkupBook::isMarkupBook(path);
}

std::string Txt::findCompanionCoverImage(const std::string& filepath) {
  std::string folder = FsHelpers::extractFolderPath(filepath);

  std::string baseName = FsHelpers::getFileNameWithoutExtension(filepath);
  const char* extensions[] = {".bmp", ".jpg", ".jpeg", ".png", ".BMP", ".JPG", ".JPEG", ".PNG"};

  for (const auto& ext : extensions) {
    std::string coverPath = folder + "/" + baseName + ext;
    if (Storage.exists(coverPath.c_str())) return coverPath;
  }

  const char* coverNames[] = {"cover", "Cover", "COVER"};
  for (const auto& name : coverNames) {
    for (const auto& ext : extensions) {
      std::string coverPath = folder + "/" + std::string(name) + ext;
      if (Storage.exists(coverPath.c_str())) return coverPath;
    }
  }

  return "";
}

bool Txt::convertCoverImageToBmp(const std::string& imagePath, const std::string& destBmpPath, int thumbHeight,
                                 bool cropped, bool originalThresholds) {
  if (!Storage.exists(imagePath.c_str())) return false;

  const bool isBmp = FsHelpers::hasBmpExtension(imagePath);
  const bool isJpg = FsHelpers::hasJpgExtension(imagePath);
  const bool isPng = FsHelpers::hasPngExtension(imagePath);
  if (!isBmp && !isJpg && !isPng) return false;

  HalFile src, dst;
  if (!Storage.openFileForRead("TXT", imagePath, src) || !Storage.openFileForWrite("TXT", destBmpPath, dst)) {
    return false;
  }

  bool success = false;
  if (isBmp) {
    uint8_t buf[128];
    int n;
    success = true;
    while ((n = src.read(buf, sizeof(buf))) > 0) {
      if (dst.write(buf, n) != static_cast<size_t>(n)) {
        success = false;
        break;
      }
    }
    if (n < 0) {
      success = false;
    }
  } else if (thumbHeight > 0) {
    const int targetWidth = thumbHeight * 0.6;
    const int targetHeight = thumbHeight;
    if (isJpg) {
      success = JpegToBmpConverter::jpegFileTo1BitBmpStreamWithSize(src, dst, targetWidth, targetHeight);
    } else if (isPng) {
      success = PngToBmpConverter::pngFileTo1BitBmpStreamWithSize(src, dst, targetWidth, targetHeight);
    }
  } else {
    if (isJpg) {
      success = JpegToBmpConverter::jpegFileToBmpStream(src, dst, cropped, originalThresholds);
    } else if (isPng) {
      success = PngToBmpConverter::pngFileToBmpStream(src, dst, cropped, originalThresholds);
    }
  }

  src.close();
  dst.close();

  if (!success) {
    Storage.remove(destBmpPath.c_str());
  }

  return success;
}

bool Txt::streamTxtToHtml(const std::string& filepath, Print& out, const std::string& cachePath) {
  if (Mobi::isMobi(filepath)) return Mobi::streamHtml(filepath, out, cachePath);
  if (MarkupBook::isMarkupBook(filepath)) return MarkupBook::streamHtml(filepath, out);
  const uint32_t t0 = millis();
  HalFile src;
  if (!Storage.openFileForRead("TXT", filepath, src)) {
    LOG_ERR("TXT", "Failed to open TXT/MD for streaming: %s", filepath.c_str());
    return false;
  }

  const size_t srcSize = src.size();
  LOG_DBG("TXT", "Converting TXT/MD to HTML: %s (%zu bytes)", filepath.c_str(), srcSize);

  // Notes find embedded images anywhere in their vault, like Obsidian.
  // One lookup per image name per note: a name embedded twice doesn't scan the vault twice.
  std::vector<std::pair<std::string, std::string>> resolved;
  const MarkdownToHtml::ImageResolver images = [&filepath, &resolved](std::string_view name) {
    for (const auto& [seen, path] : resolved) {
      if (seen == name) return path;
    }
    const auto fs = vaultsd::fs();  // finds names in the vault's index file list before scanning
    vaultlink::Target target{std::string(name), ""};
    const size_t slash = filepath.find_last_of('/');
    const std::string folder = slash == std::string::npos || slash == 0 ? "/" : filepath.substr(0, slash);
    std::string path = vaultlink::resolve(vaultlink::vaultRoot(filepath, fs), folder, target, fs);
    resolved.emplace_back(std::string(name), path);
    return path;
  };
  // ![[Note]] on its own line: the embedded note's text, read through the same lookup.
  std::vector<std::pair<std::string, size_t>> embedded;  // path, size: for validateCache()
  const MarkdownToHtml::NoteLoader notes = [&images, &embedded](std::string_view name, std::string& text) {
    std::string target(name);
    if (!FsHelpers::hasMarkdownExtension(target)) target += ".md";  // "Dr. Smith" is "Dr. Smith.md"
    const std::string path = images(target);
    if (path.empty()) return false;
    HalFile file;
    if (!Storage.openFileForRead("TXT", path, file)) return false;
    embedded.emplace_back(path, file.size());
    const size_t size = std::min<size_t>(file.size(), MarkdownToHtml::MAX_EMBED);
    text.resize(size);
    size_t got = 0;
    while (got < size) {
      const int n = file.read(reinterpret_cast<uint8_t*>(text.data()) + got, size - got);
      if (n < 0) return false;
      if (n == 0) break;
      got += static_cast<size_t>(n);
    }
    // A note cut at the cap must not end inside a UTF-8 character.
    if (got == MarkdownToHtml::MAX_EMBED) {
      size_t keep = got;
      while (keep > 0 && (static_cast<unsigned char>(text[keep - 1]) & 0xC0) == 0x80) --keep;
      if (keep > 0 && static_cast<unsigned char>(text[keep - 1]) >= 0xC0) --keep;
      got = keep;
    }
    text.resize(got);
    TxtToHtml::repairUtf8(text);  // the host note's own text is repaired in stream(); an embed must not stop expat
    return true;
  };
  const bool ok = TxtToHtml::stream(
      filepath, &src, [](void* ctx, uint8_t* buf, size_t size) { return static_cast<HalFile*>(ctx)->read(buf, size); },
      out, FsHelpers::hasMarkdownExtension(filepath) ? &images : nullptr,
      FsHelpers::hasMarkdownExtension(filepath) ? &notes : nullptr);

  LOG_DBG("TXT", "Converted TXT/MD to HTML in %lu ms (%zu bytes in)", millis() - t0, srcSize);
  if (ok && !cachePath.empty() && FsHelpers::hasMarkdownExtension(filepath)) {
    const std::string listPath = cachePath + "/embeds.txt";
    if (embedded.empty()) {
      if (Storage.exists(listPath.c_str())) Storage.remove(listPath.c_str());
    } else {
      std::string list;
      for (const auto& [path, size] : embedded) list += std::to_string(size) + "\t" + path + "\n";
      if (!Storage.writeFile(listPath.c_str(), String(list.c_str())))
        LOG_ERR("TXT", "Failed to write %s", listPath.c_str());
    }
  }
  return ok;
}

void Txt::syncPdfStyle(const std::string& filepath, const std::string& cachePath, const bool styled) {
  if (!TxtToHtml::isPdfText(filepath) || cachePath.empty()) return;
  const std::string markerPath = cachePath + "/pdfstyle.txt";
  const char want = styled ? 's' : 'p';
  if (Storage.exists(markerPath.c_str())) {
    const String stored = Storage.readFile(markerPath.c_str());
    if (stored.length() > 0 && stored[0] == want) return;
  }
  invalidateCache(cachePath);
  if (!Storage.exists(cachePath.c_str())) Storage.mkdir(cachePath.c_str());
  const char text[2] = {want, '\0'};
  if (!Storage.writeFile(markerPath.c_str(), String(text))) LOG_ERR("TXT", "Failed to write %s", markerPath.c_str());
}

void Txt::invalidateCache(const std::string& cachePath) {
  Storage.removeDir((cachePath + "/html").c_str());
  Storage.removeDir((cachePath + "/sections").c_str());
}

bool Txt::validateCache(const std::string& filepath, const std::string& cachePath, size_t cachedSize) {
  bool valid = true;

  // 1. If html/0.html exists, check its embedded version comment
  const std::string htmlPath = cachePath + "/html/0.html";
  if (Storage.exists(htmlPath.c_str())) {
    HalFile htmlFile;
    if (Storage.openFileForRead("TXT", htmlPath, htmlFile)) {
      char header[80] = {0};
      const int bytesRead = htmlFile.read(header, sizeof(header) - 1);
      if (bytesRead > 0) {
        header[bytesRead] = '\0';
        const char* tag = MarkupBook::isMarkupBook(filepath) ? MarkupBook::cacheVersionTag(filepath)
                                                             : TxtToHtml::cacheVersionTag(filepath);
        if (strstr(header, tag) == nullptr) {
          LOG_DBG("TXT", "HTML cache version mismatch or missing, invalidating: %s", htmlPath.c_str());
          valid = false;
        }
      } else {
        valid = false;
      }
    } else {
      valid = false;
    }
  }

  // 2. Check if source file size changed
  if (valid && cachedSize > 0) {
    HalFile rawFile;
    if (Storage.openFileForRead("TXT", filepath, rawFile)) {
      if (rawFile.size() != cachedSize) {
        LOG_DBG("TXT", "File size changed (%u vs cached %u), invalidating cache", static_cast<uint32_t>(rawFile.size()),
                static_cast<uint32_t>(cachedSize));
        valid = false;
      }
    } else {
      valid = false;
    }
  }

  // 3. A note's embedded notes, as they were when it was built (embeds.txt, see streamTxtToHtml).
  const std::string listPath = cachePath + "/embeds.txt";
  if (valid && Storage.exists(listPath.c_str())) {
    const String list = Storage.readFile(listPath.c_str());
    const std::string text(list.c_str());
    size_t at = 0;
    while (valid && at < text.size()) {
      const size_t end = text.find('\n', at);
      const std::string line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
      at = end == std::string::npos ? text.size() : end + 1;
      const size_t tab = line.find('\t');
      if (tab == std::string::npos) continue;
      const size_t size = static_cast<size_t>(strtoul(line.c_str(), nullptr, 10));
      const std::string path = line.substr(tab + 1);
      HalFile embed;
      if (!Storage.openFileForRead("TXT", path, embed) || embed.size() != size) {
        LOG_DBG("TXT", "Embedded note changed: %s", path.c_str());
        valid = false;
      }
    }
    if (!valid) Storage.remove(listPath.c_str());
  }

  if (!valid) {
    LOG_DBG("TXT", "Cache invalid for %s, wiping html and sections", filepath.c_str());
    invalidateCache(cachePath);
  }

  return valid;
}

bool Txt::buildTxtCache(const std::string& filepath, const std::string& cachePath,
                        std::unique_ptr<BookMetadataCache>& bookMetadataCache) {
  if (Mobi::isMobi(filepath)) return Mobi::buildCache(filepath, cachePath, bookMetadataCache);
  if (MarkupBook::isMarkupBook(filepath)) return MarkupBook::buildCache(filepath, cachePath, bookMetadataCache);
  LOG_DBG("TXT", "Building metadata cache for TXT: %s", filepath.c_str());

  if (!Storage.exists(cachePath.c_str())) {
    Storage.mkdir(cachePath.c_str());
  } else {
    invalidateCache(cachePath);
  }

  if (!bookMetadataCache->beginWrite()) {
    LOG_ERR("TXT", "Could not begin writing cache");
    return false;
  }

  if (!bookMetadataCache->beginContentOpfPass()) {
    LOG_ERR("TXT", "Could not begin writing content.opf pass");
    return false;
  }

  bookMetadataCache->createSpineEntry("content.html");

  if (!bookMetadataCache->endContentOpfPass()) {
    LOG_ERR("TXT", "Could not end writing content.opf pass");
    return false;
  }

  if (!bookMetadataCache->beginTocPass()) {
    LOG_ERR("TXT", "Could not begin writing toc pass");
    return false;
  }

  std::string title = FsHelpers::getFileNameWithoutExtension(filepath);
  bookMetadataCache->createTocEntry(title, "content.html", "", 0);

  if (!bookMetadataCache->endTocPass()) {
    LOG_ERR("TXT", "Could not end writing toc pass");
    return false;
  }

  if (!bookMetadataCache->endWrite()) {
    LOG_ERR("TXT", "Could not end writing cache");
    return false;
  }

  BookMetadataCache::BookMetadata bookMetadata;
  bookMetadata.title = utf8ComposeNfc(title);
  bookMetadata.language = "en";

  std::string companionCover = findCompanionCoverImage(filepath);
  if (!companionCover.empty()) {
    bookMetadata.coverItemHref = companionCover;
  }

  if (!bookMetadataCache->buildBookBin(filepath, bookMetadata)) {
    LOG_ERR("TXT", "Could not build book.bin for TXT");
    return false;
  }

  bookMetadataCache->cleanupTmpFiles();

  bookMetadataCache = makeUniqueNoThrow<BookMetadataCache>(cachePath);
  if (!bookMetadataCache || !bookMetadataCache->load()) {
    LOG_ERR("TXT", "Failed to reload cache after build");
    return false;
  }

  return true;
}
