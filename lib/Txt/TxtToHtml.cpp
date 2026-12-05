#include "TxtToHtml.h"

#include <FsHelpers.h>
#include <Logging.h>
#include <MarkdownToHtml.h>
#include <Memory.h>
#include <MobiFormat.h>

#include <algorithm>
#include <cstring>

namespace {
// The output is declared UTF-8 and expat stops at the first byte that is not valid UTF-8 or not an XML character,
// so a multi-byte sequence is only copied once it is complete and valid; anything else becomes U+FFFD. A sequence
// may span reads. Bytes below 0x80 are left to the caller.
struct Utf8Repair {
  static constexpr std::string_view REPLACEMENT = "\xEF\xBF\xBD";
  uint8_t seq[4] = {};
  size_t len = 0;
  size_t need = 0;
  uint32_t cp = 0;

  // With a sequence open: takes a continuation byte (true), or ends the sequence as broken and returns false so the
  // caller handles `b` on its own.
  template <class Write>
  bool continueWith(const uint8_t b, Write&& write) {
    if (need == 0) return false;
    if ((b & 0xC0) != 0x80) {
      write(REPLACEMENT);
      len = need = 0;
      return false;
    }
    seq[len++] = b;
    cp = (cp << 6) | (b & 0x3F);
    if (len == need) {
      const uint32_t minimum = need == 2 ? 0x80 : need == 3 ? 0x800 : 0x10000;
      const bool valid =
          cp >= minimum && cp <= 0x10FFFF && !(cp >= 0xD800 && cp <= 0xDFFF) && cp != 0xFFFE && cp != 0xFFFF;
      write(valid ? std::string_view(reinterpret_cast<const char*>(seq), len) : REPLACEMENT);
      len = need = 0;
    }
    return true;
  }

  // A byte of 0x80 or more with no sequence open.
  template <class Write>
  void start(const uint8_t b, Write&& write) {
    if (b < 0xC2 || b > 0xF4) {
      write(REPLACEMENT);
      return;
    }
    seq[0] = b;
    len = 1;
    need = b <= 0xDF ? 2 : b <= 0xEF ? 3 : 4;
    cp = b & (b <= 0xDF ? 0x1F : b <= 0xEF ? 0x0F : 0x07);
  }

  template <class Write>
  void finish(Write&& write) {
    if (need > 0) write(REPLACEMENT);
    len = need = 0;
  }
};
}  // namespace

const char* TxtToHtml::cacheVersionTag(std::string_view filename) {
  if (FsHelpers::hasMobiExtension(filename)) return mobi::CACHE_VERSION_TAG;
  if (isPdfText(filename)) return "<!-- TXT_CACHE_VERSION: 3 -->";  // the Style setting: Txt::syncPdfStyle
  if (!FsHelpers::hasMarkdownExtension(filename)) return "<!-- TXT_CACHE_VERSION: 2 -->";  // 2: invalid UTF-8 repaired
  return taskBoxes ? "<!-- MD_CACHE_VERSION: 10 boxes -->" : "<!-- MD_CACHE_VERSION: 10 -->";
}

void TxtToHtml::repairUtf8(std::string& text) {
  std::string out;
  out.reserve(text.size());
  Utf8Repair utf8;
  const auto write = [&out](const std::string_view bytes) { out.append(bytes.data(), bytes.size()); };
  for (const char c : text) {
    const auto b = static_cast<uint8_t>(c);
    if (utf8.continueWith(b, write)) continue;
    if (b < 0x80) {
      out += c;
    } else {
      utf8.start(b, write);
    }
  }
  utf8.finish(write);
  text.swap(out);
}

bool TxtToHtml::isPdfText(const std::string_view filename) {
  constexpr std::string_view FOLDER = "/.vaultink/pdf/";
  return filename.size() > FOLDER.size() && filename.compare(0, FOLDER.size(), FOLDER) == 0 &&
         FsHelpers::hasTxtExtension(filename);
}

size_t TxtToHtml::escapedHtmlSize(const std::string_view text) {
  size_t size = 0;
  for (const char c : text) {
    size += c == '&' ? 5 : (c == '<' || c == '>') ? 4 : 1;
  }
  return size;
}

void TxtToHtml::appendEscapedHtml(std::string& out, const std::string_view text) {
  TxtToHtml::streamEscapedHtml([&out](std::string_view fragment) { out.append(fragment); }, text);
}

bool TxtToHtml::stream(std::string_view filename, void* readerCtx, int (*readFn)(void* ctx, uint8_t* buf, size_t size),
                       Print& out, const MarkdownToHtml::ImageResolver* images,
                       const MarkdownToHtml::NoteLoader* notes) {
  constexpr size_t IN_BUF_SIZE = 8192;
  constexpr size_t OUT_BUF_SIZE = 8192;

  auto inBuf = makeUniqueNoThrow<uint8_t[]>(IN_BUF_SIZE);
  auto outBuf = makeUniqueNoThrow<uint8_t[]>(OUT_BUF_SIZE);
  if (!inBuf || !outBuf) {
    LOG_ERR("TXT", "OOM: TXT/MD HTML streaming buffers");
    return false;
  }

  if (FsHelpers::hasMarkdownExtension(filename)) {
    return streamMarkdown(filename, readerCtx, readFn, inBuf.get(), IN_BUF_SIZE, outBuf.get(), OUT_BUF_SIZE, out,
                          images, notes);
  }

  size_t outPos = 0;
  bool outputOk = true;
  auto flushOut = [&]() {
    if (outPos > 0) {
      const size_t written = out.write(outBuf.get(), outPos);
      outputOk = outputOk && (written == outPos);
      outPos = 0;
    }
  };

  auto writeByte = [&](uint8_t b) {
    outBuf[outPos++] = b;
    if (outPos == OUT_BUF_SIZE) flushOut();
  };

  auto writeStr = [&](std::string_view s) {
    for (char c : s) {
      writeByte(static_cast<uint8_t>(c));
    }
  };

  writeStr("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
  writeStr(cacheVersionTag(filename));
  writeByte('\n');
  writeStr("<!DOCTYPE html>\n<html>\n<head><title>");
  std::string title = FsHelpers::getFileNameWithoutExtension(filename);
  TxtToHtml::streamEscapedHtml(writeStr, title);
  writeStr("</title></head>\n<body>\n");

  bool isStart = true;
  bool atLineStart = true;
  size_t pendingSpaces = 0;
  int bytesRead = 0;
  Utf8Repair utf8;

  // A PDF's text carries style marks (lib/Pdf/PdfText.cpp): 1 + digit opens a heading, 4 closes it, 2 and 3 switch bold
  // and italic. Styled makes them tags, plain drops them.
  const bool marks = isPdfText(filename);
  const bool styled = marks && pdfStyled;
  bool bold = false, italic = false, levelNext = false;
  int heading = 0;
  size_t skipBreaks = 0;          // the blank lines a heading already has round it
  const auto flushSpaces = [&] {  // spaces wait for the next letter; a tag goes after them
    if (pendingSpaces == 0) return;
    for (size_t k = 0; k + 1 < pendingSpaces; ++k) writeStr("&#160;");
    writeByte(' ');
    pendingSpaces = 0;
  };
  const auto closeHeading = [&] {
    if (heading == 0) return;
    writeStr(heading == 1 ? "</h1>" : (heading == 2 ? "</h2>" : "</h3>"));
    heading = 0;
  };
  const auto closeInline = [&] {
    if (italic) writeStr("</i>");
    if (bold) writeStr("</b>");
  };
  const auto openInline = [&] {
    if (bold) writeStr("<b>");
    if (italic) writeStr("<i>");
  };

  while ((bytesRead = readFn(readerCtx, inBuf.get(), IN_BUF_SIZE)) > 0) {
    int startIdx = 0;
    if (isStart) {
      isStart = false;
      if (bytesRead >= 3 && inBuf[0] == 0xEF && inBuf[1] == 0xBB && inBuf[2] == 0xBF) {
        startIdx = 3;
      }
    }

    for (int i = startIdx; i < bytesRead; i++) {
      uint8_t b = inBuf[i];
      if (utf8.continueWith(b, writeStr)) continue;
      if (b == '\r') continue;

      if (marks) {
        if (levelNext) {
          levelNext = false;
          if (styled && b >= '1' && b <= '3') {
            flushSpaces();
            closeInline();  // a heading never sits inside bold or italic, nor inside another heading
            closeHeading();
            bold = italic = false;
            heading = b - '0';
            writeStr(heading == 1 ? "<h1>" : (heading == 2 ? "<h2>" : "<h3>"));
          }
          continue;
        }
        if (b >= 1 && b <= 4) {
          if (b == 1) {
            levelNext = true;
          } else if (styled && b == 4) {
            if (heading > 0) {
              flushSpaces();
              closeHeading();
              skipBreaks = 2;
            }
          } else if (styled && heading == 0) {  // a heading is bold already
            flushSpaces();
            closeInline();
            if (b == 2) bold = !bold;
            if (b == 3) italic = !italic;
            openInline();
          }
          continue;
        }
      }

      if (b == '\n') {
        pendingSpaces = 0;
        if (skipBreaks > 0) {
          --skipBreaks;
          continue;
        }
        writeStr("<br />");
        atLineStart = true;
        continue;
      }

      if (b == ' ') {
        if (atLineStart) {
          writeStr("&#160;");
        } else {
          pendingSpaces++;
        }
        continue;
      }

      if (pendingSpaces > 0) {
        for (size_t s = 0; s < pendingSpaces - 1; s++) {
          writeStr("&#160;");
        }
        writeByte(' ');
        pendingSpaces = 0;
      }
      atLineStart = false;
      skipBreaks = 0;

      if (b == '&' || b == '<' || b == '>') {
        const char special = static_cast<char>(b);
        TxtToHtml::streamEscapedHtml(writeStr, std::string_view(&special, 1));
      } else if (b < 0x20 && b != '\t') {
        writeByte(' ');
      } else if (b < 0x80) {
        writeByte(b);
      } else {
        utf8.start(b, writeStr);
      }
    }
  }
  utf8.finish(writeStr);

  if (bytesRead < 0) {
    LOG_ERR("TXT", "Read error while streaming TXT/MD: %.*s", static_cast<int>(filename.size()), filename.data());
    return false;
  }

  closeInline();
  closeHeading();
  writeStr("\n</body>\n</html>\n");
  flushOut();
  if (!outputOk) {
    LOG_ERR("TXT", "Failed to stream complete HTML (write error or disk full)");
    return false;
  }
  return true;
}

bool TxtToHtml::stream(std::string_view filename, std::string_view content, Print& out) {
  struct ViewReader {
    std::string_view s;
    size_t pos = 0;
  } reader{content, 0};

  return stream(
      filename, &reader,
      [](void* ctx, uint8_t* buf, size_t size) -> int {
        auto* r = static_cast<ViewReader*>(ctx);
        if (r->pos >= r->s.size()) return 0;
        const size_t n = std::min(size, r->s.size() - r->pos);
        memcpy(buf, r->s.data() + r->pos, n);
        r->pos += n;
        return static_cast<int>(n);
      },
      out);
}

// v2 of the .md cache: Obsidian Markdown rendered by lib/Vault instead of shown as plain text.
bool TxtToHtml::streamMarkdown(std::string_view filename, void* readerCtx,
                               int (*readFn)(void* ctx, uint8_t* buf, size_t size), uint8_t* inBuf,
                               const size_t inBufSize, uint8_t* outBuf, const size_t outBufSize, Print& out,
                               const MarkdownToHtml::ImageResolver* images, const MarkdownToHtml::NoteLoader* notes) {
  struct PrintSink final : MarkdownToHtml::Sink {
    Print& out;
    bool ok = true;
    explicit PrintSink(Print& out) : out(out) {}
    void write(std::string_view text) override {
      ok = ok && out.write(reinterpret_cast<const uint8_t*>(text.data()), text.size()) == text.size();
    }
  } sink(out);
  MarkdownToHtml converter(sink);
  if (images) converter.setImageResolver(*images);
  if (notes) converter.setNoteLoader(*notes);
  converter.setTaskLinks(true);
  converter.setTaskBoxes(taskBoxes);
  if (queryLabel) converter.setQueryLabel(queryLabel);
  converter.begin(FsHelpers::getFileNameWithoutExtension(filename), cacheVersionTag(filename));
  bool first = true;
  int bytesRead = 0;
  // The text is repaired to valid UTF-8 (see Utf8Repair) in outBuf before the converter sees it.
  Utf8Repair utf8;
  size_t outPos = 0;
  const auto flush = [&] {
    if (outPos > 0) converter.feed(std::string_view(reinterpret_cast<const char*>(outBuf), outPos));
    outPos = 0;
  };
  const auto write = [&](const std::string_view text) {
    if (outPos + text.size() > outBufSize) flush();
    memcpy(outBuf + outPos, text.data(), text.size());
    outPos += text.size();
  };
  while ((bytesRead = readFn(readerCtx, inBuf, inBufSize)) > 0) {
    std::string_view chunk(reinterpret_cast<const char*>(inBuf), static_cast<size_t>(bytesRead));
    if (first && chunk.size() >= 3 && chunk.compare(0, 3, "\xEF\xBB\xBF") == 0) chunk.remove_prefix(3);
    first = false;
    for (const char c : chunk) {
      const auto b = static_cast<uint8_t>(c);
      if (utf8.continueWith(b, write)) continue;
      if (b < 0x80) {
        if (outPos == outBufSize) flush();
        outBuf[outPos++] = b;
      } else {
        utf8.start(b, write);
      }
    }
    flush();
  }
  utf8.finish(write);
  flush();
  if (bytesRead < 0) {
    LOG_ERR("TXT", "Read error while streaming MD: %.*s", static_cast<int>(filename.size()), filename.data());
    return false;
  }
  converter.finish();
  if (!sink.ok) LOG_ERR("TXT", "Failed to stream complete MD HTML (write error or disk full)");
  return sink.ok;
}
