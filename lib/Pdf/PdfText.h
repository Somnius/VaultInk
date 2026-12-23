#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

// Plain text out of a PDF (Phase 7 spike): the pages' text in reading order of the content stream,
// as UTF-8 for a text reader. No layout, no pictures, no scanned pages (image only), no encryption.
// The file is read through a callback (random access, never held whole), and the zlib streams are
// inflated by a callback so the library stays free of platform code.
namespace pdf {

struct Source {
  uint64_t size = 0;
  // Reads exactly `len` bytes at `offset`; false when that isn't possible.
  std::function<bool(uint64_t offset, uint8_t* out, size_t len)> read;
};

// Inflates a zlib-wrapped stream into `out` (cleared first); false on error or over `maxOut` bytes. One that gives up
// for lack of memory also sets Limits::inflateOutOfMemory.
using Inflate = std::function<bool(const uint8_t* in, size_t len, std::string& out, size_t maxOut)>;

struct Limits {
  size_t maxPages = 5000;
  size_t maxStreamBytes = 4 * 1024 * 1024;  // one decoded content or object stream
  size_t maxPageText = 256 * 1024;
  // Memory kept between pages, so a long book does not grow until the reader runs out (0.76.x): the loaded fonts'
  // tables in bytes (past it they are dropped between pages and loaded again when used), and the cached objects
  // in bytes (an estimate: an object and every object inside it, as small blocks of the reader's internal memory).
  // The cache saves few reads (a 166-page book: 1762 reads with 4000 parts kept, 1763 with 400), so it is small.
  size_t maxFontBytes = 1024 * 1024;
  size_t maxCacheBytes = 48 * 1024;
  // The memory guard (the reader): `freeMemory` gives the bytes free right now in the memory small blocks come from
  // (the internal heap; empty: no guard). Below `minFreeMemory` the cached objects and the fonts are dropped (both
  // are read again when needed); still below half of it after that, the extraction stops (Result::outOfMemory)
  // before an allocation fails, which on the reader is a reset.
  std::function<size_t()> freeMemory;
  size_t minFreeMemory = 40960;
  // The largest block that can be allocated right now (empty: no check), looked at before a table or a stream takes a
  // big one: with enough free in all, one piece can still be too big. The extraction then stops in the same way.
  std::function<size_t()> largestBlock;
  // Set by the Inflate callback on every call: true when it stopped because memory ran out (null: it never says).
  const bool* inflateOutOfMemory = nullptr;
  // Bold, italic and headings as control bytes in the text (kos25k #29, 0.73.0); off for plain text.
  bool styleMarks = false;
};

struct Result {
  size_t pages = 0;          // pages found
  size_t textPages = 0;      // pages that gave some text
  size_t droppedGlyphs = 0;  // CID glyphs that could not be turned into text (no ToUnicode map)
  bool encrypted = false;    // the file is encrypted: nothing was read
  bool xrefFailed = false;
  bool outOfMemory = false;  // stopped by the memory guard (Limits::freeMemory, largestBlock): the text is not whole
};

// Calls `page` with each page's text, in page order (and how many pages there are). Returns false when the file isn't a
// PDF this reader can open (see Result for why).
bool extractText(const Source& source, const Inflate& inflate,
                 const std::function<void(size_t pageIndex, size_t pageCount, const std::string& text)>& page,
                 Result* result = nullptr, const Limits& limits = Limits());

// What goes between a page and the next one in a flowing text. A page that stops in the middle of a
// sentence (no closing punctuation, and the next page starts with a lower-case letter) continues with a
// space, and a trailing hyphen between two letters is dropped so the word is whole; otherwise a paragraph
// break. May shorten `previous`.
std::string pageSeparator(std::string& previous, const std::string& next);

// UTF-8 of a code point (exposed for tests).
void appendUtf8(std::string& out, uint32_t cp);

}  // namespace pdf
