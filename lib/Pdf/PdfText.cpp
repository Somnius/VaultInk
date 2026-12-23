#include "PdfText.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "PdfCrypt.h"

namespace pdf {

std::string pageSeparator(std::string& previous, const std::string& next) {
  if (previous.empty() || next.empty()) return "";
  // The last and first code points as bytes: a letter is ASCII or any multi-byte character that isn't
  // typographic punctuation (U+2000-U+206F, U+00B7, U+037E), good enough to tell "mid-sentence".
  const auto lastCodePoint = [](const std::string& s) {
    size_t i = s.size() - 1;
    while (i > 0 && (static_cast<uint8_t>(s[i]) & 0xC0) == 0x80) --i;
    uint32_t cp = static_cast<uint8_t>(s[i]);
    size_t extra = cp >= 0xF0 ? 3 : cp >= 0xE0 ? 2 : cp >= 0xC0 ? 1 : 0;
    if (extra) cp &= 0x3F >> extra;
    for (size_t k = 1; k <= extra && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<uint8_t>(s[i + k]) & 0x3F);
    return cp;
  };
  const auto isLetter = [](uint32_t cp) {
    if (cp < 0x80) return std::isalpha(static_cast<int>(cp)) != 0;
    if (cp == 0xB7 || cp == 0x37E || (cp >= 0x2000 && cp <= 0x206F) || cp == 0xAB || cp == 0xBB) return false;
    return cp >= 0xC0;
  };
  const auto isLower = [](uint32_t cp) {
    if (cp < 0x80) return std::islower(static_cast<int>(cp)) != 0;
    // Greek lower case and the Latin-1 and Latin Extended lower-case blocks, enough for the common cases.
    return (cp >= 0x3AC && cp <= 0x3CE) || (cp >= 0xDF && cp <= 0xFF && cp != 0xF7) || (cp >= 0x430 && cp <= 0x45F);
  };
  const uint32_t last = lastCodePoint(previous);
  // The first code point of `next`.
  uint32_t first = static_cast<uint8_t>(next[0]);
  if (first >= 0xC0 && next.size() >= 2) {
    const size_t extra = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : 1;
    first &= 0x3F >> extra;
    for (size_t k = 1; k <= extra && k < next.size(); ++k)
      first = (first << 6) | (static_cast<uint8_t>(next[k]) & 0x3F);
  }
  if (last == '-' && previous.size() >= 2 && isLetter(lastCodePoint(previous.substr(0, previous.size() - 1))) &&
      isLower(first)) {
    previous.pop_back();
    return "";
  }
  if ((isLetter(last) || last == ',') && isLower(first)) return " ";
  return "\n\n";
}

void appendUtf8(std::string& out, uint32_t cp) {
  if (cp < 0x80) {
    out += static_cast<char>(cp);
  } else if (cp < 0x800) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp <= 0x10FFFF) {
    out += static_cast<char>(0xF0 | (cp >> 18));
    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
}

namespace {

// ---------------------------------------------------------------------------------------------
// Objects

struct Obj {
  enum Type : uint8_t { Null, Bool, Int, Real, Name, Str, Arr, Dict, Ref, Stream } type = Null;
  int64_t i = 0;        // Int, Bool, Ref number
  double r = 0;         // Real
  uint32_t gen = 0;     // Ref: the generation it names; a loaded object: its own
  uint32_t objNum = 0;  // a loaded object: its number (for decrypting)
  std::string s;        // Name, Str
  std::vector<Obj> a;
  std::map<std::string, Obj> d;  // Dict and Stream
  uint64_t streamPos = 0;        // Stream: file offset of the data
  int64_t streamLen = -1;        // Stream: /Length when it was a direct number, else -1 until resolved

  bool isNum() const { return type == Int || type == Real; }
  double num() const { return type == Int ? static_cast<double>(i) : r; }
  bool isDict() const { return type == Dict || type == Stream; }
  const Obj* get(const std::string& key) const {
    if (!isDict()) return nullptr;
    const auto it = d.find(key);
    return it == d.end() ? nullptr : &it->second;
  }
};

bool isWhite(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\f' || c == '\0'; }
bool isDelim(char c) {
  return c == '(' || c == ')' || c == '<' || c == '>' || c == '[' || c == ']' || c == '{' || c == '}' || c == '/' ||
         c == '%';
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Tokenizer and object parser over a byte buffer. `truncated` is set when the buffer ended inside an
// object, so the caller can read more and try again.
class Lexer {
 public:
  explicit Lexer(std::string_view buf, size_t pos = 0) : buf(buf), pos(pos) {}
  size_t position() const { return pos; }
  void seek(size_t p) { pos = p; }
  bool truncated = false;

  void skipSpace() {
    while (pos < buf.size()) {
      if (isWhite(buf[pos])) {
        ++pos;
      } else if (buf[pos] == '%') {
        while (pos < buf.size() && buf[pos] != '\n' && buf[pos] != '\r') ++pos;
      } else {
        break;
      }
    }
  }
  bool atEnd() {
    skipSpace();
    return pos >= buf.size();
  }

  // A bare word (keyword or operator): letters, digits and the rest up to a delimiter.
  std::string_view word() {
    skipSpace();
    const size_t start = pos;
    while (pos < buf.size() && !isWhite(buf[pos]) && !isDelim(buf[pos])) ++pos;
    return buf.substr(start, pos - start);
  }

  bool peekIs(std::string_view w) {
    skipSpace();
    return buf.substr(pos, w.size()) == w;
  }

  // Parses one object. Names, numbers, strings, arrays, dictionaries and "n g R" references. Returns false
  // at a keyword (operator) or on error, leaving `kw` with the keyword when it was one.
  bool object(Obj& out, std::string_view* kw = nullptr, int depth = 0) {
    if (depth > 12) return false;  // real files nest 6 deep at most; the stack is 24 KB and an Obj 152 bytes
    skipSpace();
    if (pos >= buf.size()) {
      truncated = true;
      return false;
    }
    const char c = buf[pos];
    if (c == '/') {
      ++pos;
      out = Obj();
      out.type = Obj::Name;
      while (pos < buf.size() && !isWhite(buf[pos]) && !isDelim(buf[pos])) {
        if (buf[pos] == '#' && pos + 2 < buf.size() && hexVal(buf[pos + 1]) >= 0 && hexVal(buf[pos + 2]) >= 0) {
          out.s += static_cast<char>(hexVal(buf[pos + 1]) * 16 + hexVal(buf[pos + 2]));
          pos += 3;
        } else {
          out.s += buf[pos++];
        }
      }
      return true;
    }
    if (c == '(') return literalString(out);
    if (c == '<' && pos + 1 < buf.size() && buf[pos + 1] == '<') return dict(out, depth);
    if (c == '<') return hexString(out);
    if (c == '[') {
      ++pos;
      out = Obj();
      out.type = Obj::Arr;
      while (true) {
        skipSpace();
        if (pos >= buf.size()) {
          truncated = true;
          return false;
        }
        if (buf[pos] == ']') {
          ++pos;
          return true;
        }
        Obj item;
        std::string_view keyword;
        if (!object(item, &keyword, depth + 1)) {
          if (keyword == "true" || keyword == "false" || keyword == "null") continue;
          if (truncated) return false;
          if (!keyword.empty()) continue;  // a stray keyword inside an array: skip it
          return false;
        }
        out.a.push_back(std::move(item));
        if (out.a.size() > 30000) return false;  // an Obj is big; a longer array would not fit in memory
      }
    }
    if (c == ']' || c == '>' || c == ')' || c == '{' || c == '}') {
      ++pos;
      return false;
    }
    // number, boolean, null, reference or keyword
    const std::string_view w = word();
    if (w.empty()) return false;
    const bool numeric = (w[0] >= '0' && w[0] <= '9') || w[0] == '+' || w[0] == '-' || w[0] == '.';
    if (numeric) {
      const std::string text(w);
      char* end = nullptr;
      const double v = std::strtod(text.c_str(), &end);
      if (end == text.c_str()) {
        if (kw) *kw = w;
        return false;
      }
      const bool isInt = text.find_first_of(".eE") == std::string::npos;
      out = Obj();
      if (isInt) {
        out.type = Obj::Int;
        out.i = static_cast<int64_t>(v);
        // "n g R"?
        if (out.i >= 0) {
          const size_t save = pos;
          const std::string_view w2 = word();
          if (!w2.empty() && w2.find_first_not_of("0123456789") == std::string_view::npos && w2.size() < 6) {
            const std::string_view w3 = word();
            if (w3 == "R") {
              out.type = Obj::Ref;
              out.gen = static_cast<uint32_t>(std::strtoul(std::string(w2).c_str(), nullptr, 10));
              return true;
            }
          }
          pos = save;
        }
      } else {
        out.type = Obj::Real;
        out.r = v;
      }
      return true;
    }
    if (w == "true" || w == "false") {
      out = Obj();
      out.type = Obj::Bool;
      out.i = w == "true";
      return true;
    }
    if (w == "null") {
      out = Obj();
      return true;
    }
    if (kw) *kw = w;
    return false;
  }

 private:
  bool dict(Obj& out, int depth) {
    pos += 2;
    out = Obj();
    out.type = Obj::Dict;
    while (true) {
      skipSpace();
      if (pos >= buf.size()) {
        truncated = true;
        return false;
      }
      if (buf.substr(pos, 2) == ">>") {
        pos += 2;
        return true;
      }
      Obj key;
      if (buf[pos] != '/' || !object(key, nullptr, depth + 1)) return false;
      Obj value;
      std::string_view keyword;
      if (!object(value, &keyword, depth + 1)) {
        if (truncated) return false;
        if (keyword == "endobj" || keyword == "stream") return false;
        continue;  // a key without a value
      }
      out.d[key.s] = std::move(value);
    }
  }

  bool literalString(Obj& out) {
    ++pos;
    out = Obj();
    out.type = Obj::Str;
    int nesting = 1;
    while (pos < buf.size()) {
      const char c = buf[pos++];
      if (c == '\\') {
        if (pos >= buf.size()) break;
        const char e = buf[pos++];
        switch (e) {
          case 'n':
            out.s += '\n';
            break;
          case 'r':
            out.s += '\r';
            break;
          case 't':
            out.s += '\t';
            break;
          case 'b':
            out.s += '\b';
            break;
          case 'f':
            out.s += '\f';
            break;
          case '\r':
            if (pos < buf.size() && buf[pos] == '\n') ++pos;
            break;
          case '\n':
            break;
          default:
            if (e >= '0' && e <= '7') {
              int v = e - '0';
              for (int k = 0; k < 2 && pos < buf.size() && buf[pos] >= '0' && buf[pos] <= '7'; ++k) {
                v = v * 8 + (buf[pos++] - '0');
              }
              out.s += static_cast<char>(v & 0xFF);
            } else {
              out.s += e;
            }
        }
      } else if (c == '(') {
        ++nesting;
        out.s += c;
      } else if (c == ')') {
        if (--nesting == 0) return true;
        out.s += c;
      } else {
        out.s += c;
      }
    }
    truncated = true;
    return false;
  }

  bool hexString(Obj& out) {
    ++pos;
    out = Obj();
    out.type = Obj::Str;
    int high = -1;
    while (pos < buf.size()) {
      const char c = buf[pos++];
      if (c == '>') {
        if (high >= 0) out.s += static_cast<char>(high * 16);
        return true;
      }
      const int v = hexVal(c);
      if (v < 0) continue;
      if (high < 0) {
        high = v;
      } else {
        out.s += static_cast<char>(high * 16 + v);
        high = -1;
      }
    }
    truncated = true;
    return false;
  }

  std::string_view buf;
  size_t pos;
};

// ---------------------------------------------------------------------------------------------
// The file: cross-reference table, objects, streams

struct XEntry {
  enum Kind : uint8_t { Free, InFile, InStream } kind = Free;
  uint32_t num = 0;     // the object's number
  uint64_t offset = 0;  // InFile; InStream: the object stream's number (high half) and the position inside it
  uint32_t stream() const { return static_cast<uint32_t>(offset >> 32); }
  uint32_t index() const { return static_cast<uint32_t>(offset); }
};

// Sorts a table by `key` and leaves one entry per key: the first one written, or the last. Tables that were a hash
// node per entry (the cross-reference table, a font's ToUnicode map and widths: tens of thousands of 16 to 36 byte
// blocks, all in the reader's internal memory) are one block this way, which the reader keeps in its PSRAM.
template <typename E, typename Key>
void packTable(std::vector<E>& v, const Key& key, const bool keepLast) {
  std::stable_sort(v.begin(), v.end(), [&key](const E& a, const E& b) { return key(a) < key(b); });
  size_t n = 0;
  for (size_t k = 0; k < v.size(); ++k) {
    if (n > 0 && key(v[n - 1]) == key(v[k])) {
      if (keepLast) v[n - 1] = v[k];
    } else {
      if (n != k) v[n] = v[k];
      ++n;
    }
  }
  v.resize(n);
}

template <typename E, typename Key>
const E* findInTable(const std::vector<E>& v, const size_t sortedCount, const uint32_t wanted, const Key& key) {
  const auto end = v.begin() + static_cast<std::ptrdiff_t>(sortedCount);
  const auto it = std::lower_bound(v.begin(), end, wanted, [&key](const E& e, const uint32_t w) { return key(e) < w; });
  return it != end && key(*it) == wanted ? &*it : nullptr;
}

class Doc {
 public:
  Doc(const Source& src, const Inflate& inflate, const Limits& limits) : src(src), inflate(inflate), limits(limits) {}

  bool open(Result& result) {
    if (src.size < 20) return false;
    std::string head;
    if (!readRange(0, std::min<uint64_t>(1024, src.size), head) || head.find("%PDF-") == std::string::npos) {
      return false;
    }
    uint64_t xrefAt = 0;
    if (!findStartXref(xrefAt)) {
      result.xrefFailed = true;
      return false;
    }
    std::set<uint64_t> seen;
    bool first = true;
    while (xrefAt != 0 && !seen.count(xrefAt) && seen.size() < 200) {
      seen.insert(xrefAt);
      Obj trailer;
      const bool read = readXref(xrefAt, trailer);
      // The newest section is read first and its entries win: the first written of a number is the one kept.
      packTable(xref, xrefNum, false);
      xrefSorted = xref.size();
      if (!checkMemory()) {
        result.outOfMemory = true;
        return false;
      }
      if (!read) {
        result.xrefFailed = first;
        if (first) return false;
        break;
      }
      if (first) {
        root = trailerRoot(trailer);
        first = false;
        firstTrailer = trailer;
      }
      const Obj* prev = trailer.get("Prev");
      xrefAt = prev && prev->isNum() ? static_cast<uint64_t>(prev->num()) : 0;
    }
    if (root == 0) {
      result.xrefFailed = true;
      return false;
    }
    if (firstTrailer.get("Encrypt") && !setupEncryption(firstTrailer)) {
      result.outOfMemory = stop;
      result.encrypted = !stop;
      return false;
    }
    return true;
  }

  // Loads object `num`. Streams keep their data position; the data is read with streamData().
  bool load(uint32_t num, Obj& out, int depth = 0) {
    if (depth > 8 || stop) return false;
    const auto cached = cache.find(num);
    if (cached != cache.end()) {
      out = cached->second;
      return true;
    }
    const XEntry* entry = findXref(num);
    if (!entry) return false;
    // By value: an object read on the way (a stream's /Length) may be looked up in the table too.
    const XEntry at = *entry;
    bool ok = false;
    if (at.kind == XEntry::InFile) {
      ok = loadAt(at.offset, num, out, depth);
    } else if (at.kind == XEntry::InStream) {
      ok = loadFromObjStm(at.stream(), at.index(), num, out, depth);
    }
    // Every object read from the file passes here: the place to look at the memory left.
    if (!checkMemory()) return false;
    if (ok && out.type != Obj::Stream) {
      // The cache is bounded by what it holds, not only by how many objects: one object can be an array of
      // thousands (a font's widths, a page's annotations), and 600 of those were megabytes.
      const size_t weight = weigh(out);
      if (weight <= limits.maxCacheBytes / 4) {
        if (cache.size() > 600 || cacheWeight + weight > limits.maxCacheBytes) dropCache();
        cache[num] = out;
        cacheWeight += weight;
      }
    }
    return ok;
  }

  // The memory guard (Limits::freeMemory). Low: the cached objects go. Still under half of the limit: everything
  // stops (load() and streamData() fail from here on) until resume(). False when stopped.
  bool checkMemory() {
    if (stop) return false;
    if (!memoryLow()) return true;
    dropCache();
    if (limits.freeMemory() < limits.minFreeMemory / 2) stop = true;
    return !stop;
  }
  // Before a block of `bytes` is allocated (Limits::largestBlock): false, and everything stops, when it does not fit
  // with some room left. Small blocks are checkMemory()'s business.
  bool fits(const size_t bytes) {
    constexpr size_t SMALL = 16384;
    constexpr size_t ROOM = 16384;
    if (bytes <= SMALL || !limits.largestBlock || limits.largestBlock() >= bytes + ROOM) return true;
    dropCache();
    if (limits.largestBlock() >= bytes + ROOM) return true;
    stop = true;
    return false;
  }
  // The same for a string about to hold `size` bytes: it at least doubles when it grows.
  bool fits(const std::string& s, const size_t size) {
    return size <= s.capacity() || fits(std::max(size, 2 * s.capacity()));
  }
  bool memoryLow() const { return limits.freeMemory && limits.freeMemory() < limits.minFreeMemory; }
  bool stopped() const { return stop; }
  void resume() { stop = false; }
  void halt() { stop = true; }

  // Follows references until a direct object (or gives up and returns Null).
  Obj resolve(const Obj& o) {
    Obj cur = o;
    for (int hops = 0; cur.type == Obj::Ref && hops < 8; ++hops) {
      Obj next;
      if (!load(static_cast<uint32_t>(cur.i), next)) return Obj();
      cur = std::move(next);
    }
    return cur.type == Obj::Ref ? Obj() : cur;
  }

  Obj resolveKey(const Obj& dict, const std::string& key) {
    const Obj* v = dict.get(key);
    return v ? resolve(*v) : Obj();
  }

  // The decoded bytes of a stream object. False for filters this reader doesn't do.
  bool streamData(const Obj& stream, std::string& out) {
    out.clear();
    if (stream.type != Obj::Stream || !checkMemory()) return false;
    int64_t len = stream.streamLen;
    if (const Obj* l = stream.get("Length")) {
      const Obj v = resolve(*l);
      if (v.type == Obj::Int) len = v.i;
    }
    std::string raw;
    if (len < 0 || static_cast<uint64_t>(len) > limits.maxStreamBytes || stream.streamPos > src.size ||
        static_cast<uint64_t>(len) > src.size - stream.streamPos ||
        !readRange(stream.streamPos, static_cast<size_t>(len), raw)) {
      // A wrong /Length: read up to "endstream".
      if (!scanToEndstream(stream.streamPos, raw)) return false;
    } else {
      // A /Length that stops short of "endstream" is also seen: trust it only when "endstream" follows.
      std::string after;
      const uint64_t end = stream.streamPos + static_cast<uint64_t>(len);
      if (readRange(end, static_cast<size_t>(std::min<uint64_t>(24, src.size - end)), after)) {
        const size_t first = after.find_first_not_of(" \r\n\t");
        if (first == std::string::npos || after.compare(first, 9, "endstream") != 0) {
          if (!scanToEndstream(stream.streamPos, raw)) return false;
        }
      }
    }
    const bool xrefStream = stream.d.count("Type") && stream.d.at("Type").s == "XRef";
    if (encrypted && !xrefStream && stream.objNum != encryptNum &&
        ((aes && !fits(raw.size())) || !decryptBytes(stream.objNum, stream.gen, raw))) {
      return false;
    }
    std::vector<std::string> filters;
    std::vector<Obj> parms;
    collectFilters(stream, filters, parms);
    std::string data = std::move(raw);
    for (size_t f = 0; f < filters.size(); ++f) {
      if (filters[f] == "ASCII85Decode" || filters[f] == "A85") {
        std::string decoded;
        if (!ascii85(data, decoded)) return false;
        data = std::move(decoded);
        continue;
      }
      if (filters[f] == "ASCIIHexDecode" || filters[f] == "AHx") {
        std::string decoded;
        int high = -1;
        for (const char c : data) {
          if (c == '>') break;
          const int v = hexVal(c);
          if (v < 0) continue;
          if (high < 0) {
            high = v;
          } else {
            decoded += static_cast<char>(high * 16 + v);
            high = -1;
          }
        }
        if (high >= 0) decoded += static_cast<char>(high * 16);
        data = std::move(decoded);
        continue;
      }
      if (filters[f] != "FlateDecode" && filters[f] != "Fl") return false;
      std::string inflated;
      if (!inflate(reinterpret_cast<const uint8_t*>(data.data()), data.size(), inflated, limits.maxStreamBytes)) {
        if (limits.inflateOutOfMemory && *limits.inflateOutOfMemory) stop = true;
        return false;
      }
      data = std::move(inflated);
      if (f < parms.size() && parms[f].isDict()) {
        const Obj p = resolveKey(parms[f], "Predictor");
        if (p.isNum() && p.num() >= 10) {
          const Obj cols = resolveKey(parms[f], "Columns");
          const Obj colors = resolveKey(parms[f], "Colors");
          const Obj bpc = resolveKey(parms[f], "BitsPerComponent");
          const int columns = cols.isNum() ? static_cast<int>(std::clamp(cols.num(), 1.0, 1048576.0)) : 1;
          const int pixelBytes = std::max(1, (colors.isNum() ? static_cast<int>(colors.num()) : 1) *
                                                 (bpc.isNum() ? static_cast<int>(bpc.num()) : 8) / 8);
          if (!fits(data.size()) || !pngPredictor(data, columns * pixelBytes, pixelBytes)) return false;
        }
      }
    }
    out = std::move(data);
    return true;
  }

  // The standard security handler, revisions 2 to 4 (RC4 and AES-128), opened with the empty user password.
  // AES-256 (revisions 5 and 6) is read too. Files that need a password are not read.
  bool setupEncryption(const Obj& trailer) {
    const Obj* ref = trailer.get("Encrypt");
    if (!ref) return true;
    if (ref->type == Obj::Ref) encryptNum = static_cast<uint32_t>(ref->i);
    const Obj enc = resolve(*ref);
    if (!enc.isDict() || resolveKey(enc, "Filter").s != "Standard") return false;
    const Obj v = resolveKey(enc, "V");
    const Obj r = resolveKey(enc, "R");
    if (!v.isNum() || !r.isNum()) return false;
    const int version = static_cast<int>(v.num());
    const int revision = static_cast<int>(r.num());
    if (version == 5) return setupAes256(enc, revision);
    if (version < 1 || version > 4 || revision < 2 || revision > 4) return false;
    int keyBytes = 5;
    bool useAes = false;
    if (version >= 2) {
      const Obj length = resolveKey(enc, "Length");
      keyBytes = length.isNum() ? static_cast<int>(length.num()) / 8 : 5;
    }
    if (version == 4) {
      const Obj cf = resolveKey(enc, "CF");
      const Obj stmF = resolveKey(enc, "StmF");
      keyBytes = 16;
      if (stmF.type == Obj::Name && stmF.s != "Identity") {
        const Obj filter = cf.isDict() ? resolveKey(cf, stmF.s) : Obj();
        const std::string method = filter.isDict() ? resolveKey(filter, "CFM").s : std::string();
        if (method == "AESV2") {
          useAes = true;
        } else if (method != "V2") {
          return false;
        }
      } else {
        return false;  // Identity: no encryption on streams; treat it as unsupported rather than guess
      }
    }
    if (keyBytes < 5 || keyBytes > 16) return false;
    const Obj o = resolveKey(enc, "O");
    const Obj u = resolveKey(enc, "U");
    const Obj p = resolveKey(enc, "P");
    if (o.type != Obj::Str || u.type != Obj::Str || o.s.size() < 32 || u.s.size() < 32 || !p.isNum()) return false;
    const Obj meta = resolveKey(enc, "EncryptMetadata");
    const bool encryptMetadata = !(meta.type == Obj::Bool && meta.i == 0);
    std::string id;
    const Obj* idArray = trailer.get("ID");
    if (idArray) {
      const Obj ids = resolve(*idArray);
      if (ids.type == Obj::Arr && !ids.a.empty()) id = resolve(ids.a[0]).s;
    }
    static const uint8_t pad[32] = {0x28, 0xBF, 0x4E, 0x5E, 0x4E, 0x75, 0x8A, 0x41, 0x64, 0x00, 0x4E,
                                    0x56, 0xFF, 0xFA, 0x01, 0x08, 0x2E, 0x2E, 0x00, 0xB6, 0xD0, 0x68,
                                    0x3E, 0x80, 0x2F, 0x0C, 0xA9, 0xFE, 0x64, 0x53, 0x69, 0x7A};
    const std::string padding(reinterpret_cast<const char*>(pad), 32);
    std::string material = padding + o.s.substr(0, 32);
    const uint32_t flags = static_cast<uint32_t>(static_cast<int64_t>(p.num()));
    for (int k = 0; k < 4; ++k) material += static_cast<char>((flags >> (8 * k)) & 0xFF);
    material += id;
    if (revision >= 4 && !encryptMetadata) material.append(4, '\xFF');
    std::string key = crypt::md5(material);
    if (revision >= 3) {
      for (int round = 0; round < 50; ++round) key = crypt::md5(key.substr(0, static_cast<size_t>(keyBytes)));
    }
    key.resize(static_cast<size_t>(revision == 2 ? 5 : keyBytes));
    // The empty password must be the right one: check the key against /U.
    std::string check;
    if (revision == 2) {
      check = padding;
      crypt::rc4(reinterpret_cast<const uint8_t*>(key.data()), key.size(), reinterpret_cast<uint8_t*>(check.data()),
                 32);
      if (check != u.s.substr(0, 32)) return false;
    } else {
      check = crypt::md5(padding + id);
      crypt::rc4(reinterpret_cast<const uint8_t*>(key.data()), key.size(), reinterpret_cast<uint8_t*>(check.data()),
                 16);
      for (int round = 1; round <= 19; ++round) {
        std::string roundKey = key;
        std::transform(roundKey.begin(), roundKey.end(), roundKey.begin(),
                       [round](const char c) { return static_cast<char>(c ^ round); });
        crypt::rc4(reinterpret_cast<const uint8_t*>(roundKey.data()), roundKey.size(),
                   reinterpret_cast<uint8_t*>(check.data()), 16);
      }
      if (check.substr(0, 16) != u.s.substr(0, 16)) return false;
    }
    fileKey = key;
    aes = useAes;
    encrypted = true;
    dropCache();  // objects read before the key was known
    return true;
  }

  // ISO 32000-2 algorithm 2.B: the revision 6 hash. `udata` is empty for the user password.
  static std::string hashR6(const std::string& password, const std::string& salt, const std::string& udata) {
    auto sha = [](int bits, const std::string& in) {
      uint8_t out[64];
      const auto* p = reinterpret_cast<const uint8_t*>(in.data());
      if (bits == 256) crypt::sha256(p, in.size(), out);
      if (bits == 384) crypt::sha384(p, in.size(), out);
      if (bits == 512) crypt::sha512(p, in.size(), out);
      return std::string(reinterpret_cast<const char*>(out), static_cast<size_t>(bits / 8));
    };
    std::string k = sha(256, password + salt + udata);
    std::string k1, e;
    for (int i = 0; i < 64 || static_cast<uint8_t>(e.back()) > i - 32; ++i) {
      const std::string unit = password + k + udata;
      k1.clear();
      for (int rep = 0; rep < 64; ++rep) k1 += unit;
      e.assign(k1.size(), '\0');
      crypt::aes128CbcEncryptRaw(
          reinterpret_cast<const uint8_t*>(k.data()), reinterpret_cast<const uint8_t*>(k.data()) + 16,
          reinterpret_cast<const uint8_t*>(k1.data()), k1.size(), reinterpret_cast<uint8_t*>(e.data()));
      int mod = 0;
      for (int b = 0; b < 16; ++b) mod += static_cast<uint8_t>(e[static_cast<size_t>(b)]);
      k = sha(mod % 3 == 0 ? 256 : (mod % 3 == 1 ? 384 : 512), e);
    }
    k.resize(32);
    return k;
  }

  // Revisions 5 and 6 (V 5, AESV3): the empty user password is checked against /U and the file key is
  // unwrapped from /UE. Anything short or malformed is refused, never read past.
  bool setupAes256(const Obj& enc, int revision) {
    if (revision != 5 && revision != 6) return false;
    const Obj cf = resolveKey(enc, "CF");
    const Obj stmF = resolveKey(enc, "StmF");
    if (stmF.type != Obj::Name || !cf.isDict()) return false;
    const Obj filter = resolveKey(cf, stmF.s);
    if (!filter.isDict() || resolveKey(filter, "CFM").s != "AESV3") return false;
    const Obj u = resolveKey(enc, "U");
    const Obj ue = resolveKey(enc, "UE");
    if (u.type != Obj::Str || ue.type != Obj::Str || u.s.size() < 48 || ue.s.size() < 32) return false;
    const std::string validationSalt = u.s.substr(32, 8);
    const std::string keySalt = u.s.substr(40, 8);
    auto hash = [revision](const std::string& salt) {
      if (revision == 6) return hashR6(std::string(), salt, std::string());
      uint8_t out[32];
      crypt::sha256(reinterpret_cast<const uint8_t*>(salt.data()), salt.size(), out);
      return std::string(reinterpret_cast<const char*>(out), 32);
    };
    if (hash(validationSalt) != u.s.substr(0, 32)) return false;
    const std::string intermediate = hash(keySalt);
    const uint8_t zeroIv[16] = {};
    std::string key;
    if (!crypt::aes256CbcDecryptRaw(reinterpret_cast<const uint8_t*>(intermediate.data()), zeroIv,
                                    reinterpret_cast<const uint8_t*>(ue.s.data()), 32, key)) {
      return false;
    }
    fileKey = key;
    aes = true;
    aes256 = true;
    encrypted = true;
    dropCache();
    return true;
  }

  // Decrypts the strings and stream data of object `num` in place. False when AES data is malformed.
  bool decryptBytes(uint32_t num, uint32_t gen, std::string& data) const {
    if (!encrypted) return true;
    if (aes256) {
      std::string plain;
      if (!crypt::aes256CbcDecrypt(reinterpret_cast<const uint8_t*>(fileKey.data()),
                                   reinterpret_cast<const uint8_t*>(data.data()), data.size(), plain)) {
        return false;
      }
      data = std::move(plain);
      return true;
    }
    std::string key = fileKey;
    for (int k = 0; k < 3; ++k) key += static_cast<char>((num >> (8 * k)) & 0xFF);
    for (int k = 0; k < 2; ++k) key += static_cast<char>((gen >> (8 * k)) & 0xFF);
    if (aes) key += "sAlT";
    const std::string hash = crypt::md5(key);
    const size_t keyLen = std::min<size_t>(fileKey.size() + 5, 16);
    if (aes) {
      std::string plain;
      if (!crypt::aes128CbcDecrypt(reinterpret_cast<const uint8_t*>(hash.data()),
                                   reinterpret_cast<const uint8_t*>(data.data()), data.size(), plain)) {
        return false;
      }
      data = std::move(plain);
      return true;
    }
    crypt::rc4(reinterpret_cast<const uint8_t*>(hash.data()), keyLen, reinterpret_cast<uint8_t*>(data.data()),
               data.size());
    return true;
  }

  void decryptStrings(Obj& o, uint32_t num, uint32_t gen) const {
    if (o.type == Obj::Str) {
      std::string copy = o.s;
      if (decryptBytes(num, gen, copy)) o.s = std::move(copy);
    }
    for (Obj& item : o.a) decryptStrings(item, num, gen);
    for (auto& entry : o.d) decryptStrings(entry.second, num, gen);
  }

  uint32_t rootNum() const { return root; }

 private:
  // The bytes of the cache an object takes, about: itself and everything inside it. On the reader an object is 104
  // bytes and one in a dictionary 150 (the map's node and the key); a string of 16 bytes or more has its own block.
  static size_t weigh(const Obj& o) {
    size_t n = 160 + (o.s.size() > 15 ? o.s.size() + 8 : 0);
    for (const Obj& item : o.a) n += weigh(item);
    for (const auto& entry : o.d) n += weigh(entry.second);
    return n;
  }

  void dropCache() {
    cache.clear();
    cacheWeight = 0;
  }

  static uint32_t xrefNum(const XEntry& e) { return e.num; }

  // The sections read so far are sorted; the one being read is looked through from its start (an object is only
  // loaded from there for a cross-reference stream's /Length).
  const XEntry* findXref(const uint32_t num) const {
    if (const XEntry* e = findInTable(xref, xrefSorted, num, xrefNum)) return e;
    const auto it = std::find_if(xref.begin() + static_cast<std::ptrdiff_t>(xrefSorted), xref.end(),
                                 [num](const XEntry& e) { return e.num == num; });
    return it == xref.end() ? nullptr : &*it;
  }

  // An entry of the section being read. More than a million objects is no book the reader can hold.
  void addXref(const uint32_t num, const XEntry::Kind kind, const uint64_t offset) {
    if (stop || xref.size() >= 1000000) return;
    if (xref.size() == xref.capacity()) {
      const size_t capacity = xref.capacity() + std::max<size_t>(1024, xref.capacity() / 4);
      if (!fits(capacity * sizeof(XEntry))) return;
      xref.reserve(capacity);
    }
    XEntry e;
    e.kind = kind;
    e.num = num;
    e.offset = offset;
    xref.push_back(e);
  }

  bool readRange(uint64_t offset, size_t len, std::string& out) {
    if (offset > src.size || len > src.size - offset || !fits(out, len)) return false;
    out.resize(len);
    return len == 0 || src.read(offset, reinterpret_cast<uint8_t*>(&out[0]), len);
  }

  bool scanToEndstream(uint64_t pos, std::string& out) {
    out.clear();
    std::string chunk;
    uint64_t at = pos;
    while (at < src.size && out.size() <= limits.maxStreamBytes) {
      const size_t n = static_cast<size_t>(std::min<uint64_t>(16384, src.size - at));
      if (!readRange(at, n, chunk) || !fits(out, out.size() + n)) return false;
      out += chunk;
      const size_t e = out.find("endstream");
      if (e != std::string::npos) {
        out.resize(e);
        while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
        return true;
      }
      at += n;
    }
    return false;
  }

  void collectFilters(const Obj& stream, std::vector<std::string>& filters, std::vector<Obj>& parms) {
    Obj f = resolveKey(stream, "Filter");
    if (f.type == Obj::Null) f = resolveKey(stream, "F");
    Obj p = resolveKey(stream, "DecodeParms");
    if (p.type == Obj::Null) p = resolveKey(stream, "DP");
    if (f.type == Obj::Name) {
      filters.push_back(f.s);
      parms.push_back(p);
    } else if (f.type == Obj::Arr) {
      for (size_t k = 0; k < f.a.size(); ++k) {
        const Obj fk = resolve(f.a[k]);
        filters.push_back(fk.s);
        parms.push_back(p.type == Obj::Arr && k < p.a.size() ? resolve(p.a[k]) : (k == 0 ? p : Obj()));
      }
    }
  }

  static bool ascii85(const std::string& in, std::string& out) {
    uint32_t group[5];
    int n = 0;
    size_t i = 0;
    if (in.compare(0, 2, "<~") == 0) i = 2;
    for (; i < in.size(); ++i) {
      const char c = in[i];
      if (isWhite(c)) continue;
      if (c == '~') break;
      if (c == 'z' && n == 0) {
        out.append(4, '\0');
        continue;
      }
      if (c < '!' || c > 'u') return false;
      group[n++] = static_cast<uint32_t>(c - '!');
      if (n == 5) {
        uint32_t v = 0;
        for (int k = 0; k < 5; ++k) v = v * 85 + group[k];
        for (int k = 3; k >= 0; --k) out += static_cast<char>((v >> (8 * k)) & 0xFF);
        n = 0;
      }
    }
    if (n > 1) {
      for (int k = n; k < 5; ++k) group[k] = 84;
      uint32_t v = 0;
      for (int k = 0; k < 5; ++k) v = v * 85 + group[k];
      for (int k = 3; k > 4 - n; --k) out += static_cast<char>((v >> (8 * k)) & 0xFF);
    }
    return true;
  }

  static bool pngPredictor(std::string& data, int rowBytes, int pixelBytes) {
    if (rowBytes <= 0) return false;
    const size_t stride = static_cast<size_t>(rowBytes) + 1;
    const size_t rows = data.size() / stride;
    std::string out(rows * static_cast<size_t>(rowBytes), '\0');
    for (size_t row = 0; row < rows; ++row) {
      const uint8_t filter = static_cast<uint8_t>(data[row * stride]);
      const uint8_t* in = reinterpret_cast<const uint8_t*>(&data[row * stride + 1]);
      uint8_t* cur = reinterpret_cast<uint8_t*>(&out[row * rowBytes]);
      const uint8_t* up = row ? cur - rowBytes : nullptr;
      for (int x = 0; x < rowBytes; ++x) {
        const int a = x >= pixelBytes ? cur[x - pixelBytes] : 0;
        const int b = up ? up[x] : 0;
        const int c = up && x >= pixelBytes ? up[x - pixelBytes] : 0;
        int v = in[x];
        switch (filter) {
          case 0:
            break;
          case 1:
            v += a;
            break;
          case 2:
            v += b;
            break;
          case 3:
            v += (a + b) / 2;
            break;
          case 4: {
            const int p = a + b - c;
            const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
            v += (pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c);
            break;
          }
          default:
            return false;
        }
        cur[x] = static_cast<uint8_t>(v & 0xFF);
      }
    }
    data = std::move(out);
    return true;
  }

  bool findStartXref(uint64_t& out) {
    const size_t n = static_cast<size_t>(std::min<uint64_t>(2048, src.size));
    std::string tail;
    if (!readRange(src.size - n, n, tail)) return false;
    const size_t at = tail.rfind("startxref");
    if (at == std::string::npos) return false;
    Lexer lx(tail, at + 9);
    Obj v;
    if (!lx.object(v) || v.type != Obj::Int || v.i <= 0) return false;
    out = static_cast<uint64_t>(v.i);
    return true;
  }

  static uint32_t trailerRoot(const Obj& trailer) {
    const Obj* r = trailer.get("Root");
    return r && r->type == Obj::Ref ? static_cast<uint32_t>(r->i) : 0;
  }

  // Reads "N G obj <object> [stream]" at `offset`; the buffer window grows until the object fits.
  bool loadAt(uint64_t offset, uint32_t expectNum, Obj& out, int depth) {
    for (size_t window = 8192; window <= (1u << 21); window *= 4) {
      const size_t n = static_cast<size_t>(std::min<uint64_t>(window, src.size - std::min(offset, src.size)));
      std::string buf;
      if (n == 0 || !readRange(offset, n, buf)) return false;
      Lexer lx(buf);
      Obj numObj, genObj;
      if (!lx.object(numObj) || numObj.type != Obj::Int) return false;
      if (!lx.object(genObj) || genObj.type != Obj::Int) return false;
      if (lx.word() != "obj") return false;
      if (expectNum != 0 && static_cast<uint32_t>(numObj.i) != expectNum) return false;
      if (!lx.object(out)) {
        if (lx.truncated && n == window && offset + n < src.size) continue;
        return false;
      }
      if (out.type == Obj::Dict && lx.peekIs("stream")) {
        lx.word();
        size_t p = lx.position();
        if (p < buf.size() && buf[p] == '\r') ++p;
        if (p < buf.size() && buf[p] == '\n') ++p;
        out.type = Obj::Stream;
        out.streamPos = offset + p;
        const Obj* len = out.get("Length");
        out.streamLen = len && len->type == Obj::Int ? len->i : -1;
      }
      (void)depth;
      out.objNum = static_cast<uint32_t>(numObj.i);
      out.gen = static_cast<uint32_t>(genObj.i);
      // Strings are encrypted too, except in the encryption dictionary itself and in cross-reference streams.
      const bool xrefStream = out.type == Obj::Stream && out.d.count("Type") && out.d.at("Type").s == "XRef";
      if (encrypted && out.objNum != encryptNum && !xrefStream) decryptStrings(out, out.objNum, out.gen);
      return true;
    }
    return false;
  }

  bool loadFromObjStm(uint32_t stmNum, uint32_t index, uint32_t wantNum, Obj& out, int depth) {
    if (cachedStm != stmNum) {
      Obj stm;
      if (!load(stmNum, stm, depth + 1) || stm.type != Obj::Stream) return false;
      if (!streamData(stm, stmData)) {
        cachedStm = 0;
        return false;
      }
      cachedStm = stmNum;
      stmN = 0;
      stmFirst = 0;
      const Obj n = resolveKey(stm, "N");
      const Obj first = resolveKey(stm, "First");
      if (n.type != Obj::Int || first.type != Obj::Int || n.i < 0 || n.i > 100000) {
        cachedStm = 0;
        return false;
      }
      stmN = static_cast<size_t>(n.i);
      stmFirst = static_cast<size_t>(first.i);
    }
    Lexer head(stmData);
    size_t offset = 0;
    bool found = false;
    for (size_t k = 0; k < stmN; ++k) {
      Obj on, oo;
      if (!head.object(on) || !head.object(oo)) return false;
      if (k == index || static_cast<uint32_t>(on.i) == wantNum) {
        if (static_cast<uint32_t>(on.i) != wantNum) continue;
        offset = static_cast<size_t>(oo.i);
        found = true;
        break;
      }
    }
    if (!found || stmFirst + offset >= stmData.size()) return false;
    Lexer lx(stmData, stmFirst + offset);
    return lx.object(out);
  }

  bool readXref(uint64_t offset, Obj& trailer) {
    std::string head;
    if (!readRange(offset, static_cast<size_t>(std::min<uint64_t>(16, src.size - std::min(offset, src.size))), head)) {
      return false;
    }
    if (head.compare(0, 4, "xref") == 0) return readXrefTable(offset, trailer);
    return readXrefStream(offset, trailer);
  }

  bool readXrefTable(uint64_t offset, Obj& trailer) {
    uint64_t pos = offset + 4;
    for (int subsections = 0; subsections < 100000; ++subsections) {
      std::string buf;
      const size_t n = static_cast<size_t>(std::min<uint64_t>(4096, src.size - std::min(pos, src.size)));
      if (n == 0 || !readRange(pos, n, buf)) return false;
      Lexer lx(buf);
      lx.skipSpace();
      if (lx.peekIs("trailer")) {
        lx.word();
        if (!lx.object(trailer)) {
          // A big trailer: read it with more room.
          std::string bigger;
          if (!readRange(pos, static_cast<size_t>(std::min<uint64_t>(65536, src.size - pos)), bigger)) return false;
          Lexer l2(bigger);
          l2.word();
          if (!l2.object(trailer)) return false;
        }
        if (const Obj* stm = trailer.get("XRefStm")) {
          if (stm->isNum()) {
            Obj ignored;
            readXrefStream(static_cast<uint64_t>(stm->num()), ignored);
          }
        }
        return trailer.isDict();
      }
      Obj startObj, countObj;
      if (!lx.object(startObj) || !lx.object(countObj) || startObj.type != Obj::Int || countObj.type != Obj::Int) {
        return false;
      }
      if (startObj.i < 0 || countObj.i < 0 || countObj.i > 50000000) return false;
      uint64_t entriesAt = pos + lx.position();
      // Entries are 20 bytes each, after the newline that ends the subsection line.
      std::string tmp;
      if (!readRange(entriesAt, std::min<uint64_t>(4, src.size - entriesAt), tmp)) return false;
      size_t skip = 0;
      while (skip < tmp.size() && isWhite(tmp[skip])) ++skip;
      entriesAt += skip;
      for (int64_t k = 0; k < countObj.i; ++k) {
        std::string entry;
        if (!readRange(entriesAt + static_cast<uint64_t>(k) * 20, 20, entry)) return false;
        const uint32_t num = static_cast<uint32_t>(startObj.i + k);
        if (stop) return false;
        if (entry[17] == 'n') {
          addXref(num, XEntry::InFile, std::strtoull(entry.substr(0, 10).c_str(), nullptr, 10));
        } else if (entry[17] == 'f') {
          addXref(num, XEntry::Free, 0);
        }
      }
      pos = entriesAt + static_cast<uint64_t>(countObj.i) * 20;
    }
    return false;
  }

  bool readXrefStream(uint64_t offset, Obj& trailer) {
    Obj stm;
    if (!loadAt(offset, 0, stm, 0) || stm.type != Obj::Stream) return false;
    const Obj type = resolveKey(stm, "Type");
    if (type.s != "XRef") return false;
    std::string data;
    if (!streamData(stm, data)) return false;
    const Obj w = resolveKey(stm, "W");
    if (w.type != Obj::Arr || w.a.size() != 3) return false;
    const int w0 = static_cast<int>(w.a[0].num()), w1 = static_cast<int>(w.a[1].num()),
              w2 = static_cast<int>(w.a[2].num());
    if (w0 < 0 || w1 < 0 || w2 < 0 || w0 > 8 || w1 > 8 || w2 > 8 || w0 + w1 + w2 == 0) return false;
    const Obj size = resolveKey(stm, "Size");
    std::vector<std::pair<int64_t, int64_t>> ranges;
    const Obj index = resolveKey(stm, "Index");
    if (index.type == Obj::Arr) {
      for (size_t k = 0; k + 1 < index.a.size(); k += 2) {
        ranges.emplace_back(static_cast<int64_t>(index.a[k].num()), static_cast<int64_t>(index.a[k + 1].num()));
      }
    } else {
      ranges.emplace_back(0, size.isNum() ? static_cast<int64_t>(size.num()) : 0);
    }
    const size_t rowLen = static_cast<size_t>(w0 + w1 + w2);
    size_t at = 0;
    const auto field = [&](int width) {
      uint64_t v = 0;
      for (int k = 0; k < width; ++k) v = (v << 8) | static_cast<uint8_t>(data[at++]);
      return v;
    };
    for (const auto& [start, count] : ranges) {
      for (int64_t k = 0; k < count; ++k) {
        if (at + rowLen > data.size()) break;
        if (stop) return false;
        const uint64_t t = w0 ? field(w0) : 1;
        const uint64_t f2 = field(w1);
        const uint64_t f3 = field(w2);
        const uint32_t num = static_cast<uint32_t>(start + k);
        if (t == 1) {
          addXref(num, XEntry::InFile, f2);
        } else if (t == 2) {
          addXref(num, XEntry::InStream, (f2 << 32) | static_cast<uint32_t>(f3));
        } else {
          addXref(num, XEntry::Free, 0);
        }
      }
    }
    trailer = stm;
    return true;
  }

  const Source& src;
  const Inflate& inflate;
  const Limits& limits;
  std::vector<XEntry> xref;  // by object number up to `xrefSorted` (see packTable)
  size_t xrefSorted = 0;
  std::unordered_map<uint32_t, Obj> cache;
  size_t cacheWeight = 0;  // weigh() of everything in `cache`
  bool stop = false;       // the memory guard: nothing more is read
  uint32_t root = 0;
  Obj firstTrailer;
  bool encrypted = false;
  bool aes = false;
  bool aes256 = false;  // AESV3: the file key is used as it is, no per-object key
  std::string fileKey;
  uint32_t encryptNum = 0;
  uint32_t cachedStm = 0;
  std::string stmData;
  size_t stmN = 0, stmFirst = 0;
};

// ---------------------------------------------------------------------------------------------
// Fonts

struct Font {
  bool twoByte = false;
  // code -> UTF-8, as one sorted table and one string of all the texts (see packTable): a map with a node and a
  // string per code was the reader's internal memory in 16 to 36 byte blocks, 30000 of them in one book.
  struct Mapped {
    uint32_t code;
    uint32_t at;  // in `mappedText`
    uint32_t len;
  };
  struct CidWidth {
    uint32_t code;
    double width;
  };
  static uint32_t mappedCode(const Mapped& m) { return m.code; }
  static uint32_t widthCode(const CidWidth& w) { return w.code; }
  std::vector<Mapped> toUnicode;
  std::string mappedText;
  void map(const uint32_t code, const std::string& utf8) {
    if (mappedText.size() + utf8.size() > 2 * 1024 * 1024) return;  // no font's map is this long
    toUnicode.push_back(Mapped{code, static_cast<uint32_t>(mappedText.size()), static_cast<uint32_t>(utf8.size())});
    mappedText += utf8;
  }
  // The text of a code, or false when the map has none.
  bool mapped(const uint32_t code, std::string_view& text) const {
    const Mapped* m = findInTable(toUnicode, toUnicode.size(), code, mappedCode);
    if (m) text = std::string_view(mappedText).substr(m->at, m->len);
    return m != nullptr;
  }
  // After loading: the tables sorted for mapped() and width(); a code written twice keeps its last value.
  void pack() {
    packTable(toUnicode, mappedCode, true);
    packTable(cidWidths, widthCode, true);
    toUnicode.shrink_to_fit();
    cidWidths.shrink_to_fit();
    mappedText.shrink_to_fit();
  }
  bool hasToUnicode = false;
  bool utf16Codes = false;  // Type0 without ToUnicode and a Uni*-UCS2/UTF16 CMap: the codes are UTF-16
  std::string simple[256];  // simple fonts without a ToUnicode map
  bool simpleReady = false;
  bool bold = false;  // from the font's name and descriptor (style marks, 0.73.0)
  bool italic = false;
  // Glyph widths in 1/1000 em, to know where a string ends and so where a word space is.
  double defaultWidth = 500;
  int firstChar = 0;
  std::vector<double> widths;       // simple fonts, from FirstChar
  std::vector<CidWidth> cidWidths;  // CID fonts
  double width(uint32_t code) const {
    if (twoByte) {
      const CidWidth* w = findInTable(cidWidths, cidWidths.size(), code, widthCode);
      return w ? w->width : defaultWidth;
    }
    const int k = static_cast<int>(code) - firstChar;
    return k >= 0 && static_cast<size_t>(k) < widths.size() ? widths[static_cast<size_t>(k)] : defaultWidth;
  }
  // Roughly the memory this font holds (Limits::maxFontBytes): the tables' entries with their nodes.
  size_t bytes() const {
    return sizeof(Font) + toUnicode.capacity() * sizeof(Mapped) + mappedText.capacity() +
           cidWidths.capacity() * sizeof(CidWidth) + widths.capacity() * sizeof(double);
  }
};

// cp1252 for 0x80-0x9F, latin-1 elsewhere.
uint32_t winAnsi(uint8_t c) {
  static const uint16_t high[32] = {0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
                                    0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
                                    0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
                                    0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};
  return c >= 0x80 && c < 0xA0 ? high[c - 0x80] : c;
}

// MacRomanEncoding: ASCII, then its own upper half (0: no character).
uint32_t macRoman(uint8_t c) {
  static const uint16_t high[128] = {
      0x00C4, 0x00C5, 0x00C7, 0x00C9, 0x00D1, 0x00D6, 0x00DC, 0x00E1, 0x00E0, 0x00E2, 0x00E4, 0x00E3, 0x00E5,
      0x00E7, 0x00E9, 0x00E8, 0x00EA, 0x00EB, 0x00ED, 0x00EC, 0x00EE, 0x00EF, 0x00F1, 0x00F3, 0x00F2, 0x00F4,
      0x00F6, 0x00F5, 0x00FA, 0x00F9, 0x00FB, 0x00FC, 0x2020, 0x00B0, 0x00A2, 0x00A3, 0x00A7, 0x2022, 0x00B6,
      0x00DF, 0x00AE, 0x00A9, 0x2122, 0x00B4, 0x00A8, 0x2260, 0x00C6, 0x00D8, 0x221E, 0x00B1, 0x2264, 0x2265,
      0x00A5, 0x00B5, 0x2202, 0x2211, 0x220F, 0x03C0, 0x222B, 0x00AA, 0x00BA, 0x03A9, 0x00E6, 0x00F8, 0x00BF,
      0x00A1, 0x00AC, 0x221A, 0x0192, 0x2248, 0x2206, 0x00AB, 0x00BB, 0x2026, 0x0020, 0x00C0, 0x00C3, 0x00D5,
      0x0152, 0x0153, 0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0x00F7, 0x25CA, 0x00FF, 0x0178, 0x2044,
      0x00A4, 0x2039, 0x203A, 0xFB01, 0xFB02, 0x2021, 0x00B7, 0x201A, 0x201E, 0x2030, 0x00C2, 0x00CA, 0x00C1,
      0x00CB, 0x00C8, 0x00CD, 0x00CE, 0x00CF, 0x00CC, 0x00D3, 0x00D4, 0x0000, 0x00D2, 0x00DA, 0x00DB, 0x00D9,
      0x0131, 0x02C6, 0x02DC, 0x00AF, 0x02D8, 0x02D9, 0x02DA, 0x00B8, 0x02DD, 0x02DB, 0x02C7,
  };
  return c >= 0x80 ? high[c - 0x80] : c;
}

// A Latin letter with an accent by its glyph name ("eacute"), or 0.
uint32_t accentedLetter(const std::string& n) {
  struct Accent {
    const char* name;
    const char* letters;
    uint16_t accented[12];
  };
  static const Accent accents[] = {
      {"grave", "AEIOUaeiou", {0xC0, 0xC8, 0xCC, 0xD2, 0xD9, 0xE0, 0xE8, 0xEC, 0xF2, 0xF9}},
      {"acute", "AEIOUYaeiouy", {0xC1, 0xC9, 0xCD, 0xD3, 0xDA, 0xDD, 0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xFD}},
      {"circumflex", "AEIOUaeiou", {0xC2, 0xCA, 0xCE, 0xD4, 0xDB, 0xE2, 0xEA, 0xEE, 0xF4, 0xFB}},
      {"dieresis", "AEIOUYaeiouy", {0xC4, 0xCB, 0xCF, 0xD6, 0xDC, 0x178, 0xE4, 0xEB, 0xEF, 0xF6, 0xFC, 0xFF}},
      {"tilde", "ANOano", {0xC3, 0xD1, 0xD5, 0xE3, 0xF1, 0xF5}},
      {"ring", "Aa", {0xC5, 0xE5}},
      {"cedilla", "Cc", {0xC7, 0xE7}},
      {"slash", "Oo", {0xD8, 0xF8}},
      {"caron", "SZsz", {0x160, 0x17D, 0x161, 0x17E}},
  };
  for (const Accent& accent : accents) {
    if (n.size() < 2 || n[0] == '\0' || n.compare(1, std::string::npos, accent.name) != 0) continue;
    const char* at = std::strchr(accent.letters, n[0]);
    return at ? accent.accented[at - accent.letters] : 0;
  }
  return 0;
}

uint32_t glyphNameToUnicode(const std::string& n) {
  static const std::map<std::string, uint32_t> names = {{"space", 32},
                                                        {"exclam", 33},
                                                        {"quotedbl", 34},
                                                        {"numbersign", 35},
                                                        {"dollar", 36},
                                                        {"percent", 37},
                                                        {"ampersand", 38},
                                                        {"quotesingle", 39},
                                                        {"parenleft", 40},
                                                        {"parenright", 41},
                                                        {"asterisk", 42},
                                                        {"plus", 43},
                                                        {"comma", 44},
                                                        {"hyphen", 45},
                                                        {"minus", 0x2212},
                                                        {"period", 46},
                                                        {"slash", 47},
                                                        {"zero", 48},
                                                        {"one", 49},
                                                        {"two", 50},
                                                        {"three", 51},
                                                        {"four", 52},
                                                        {"five", 53},
                                                        {"six", 54},
                                                        {"seven", 55},
                                                        {"eight", 56},
                                                        {"nine", 57},
                                                        {"colon", 58},
                                                        {"semicolon", 59},
                                                        {"less", 60},
                                                        {"equal", 61},
                                                        {"greater", 62},
                                                        {"question", 63},
                                                        {"at", 64},
                                                        {"bracketleft", 91},
                                                        {"backslash", 92},
                                                        {"bracketright", 93},
                                                        {"underscore", 95},
                                                        {"grave", 96},
                                                        {"braceleft", 123},
                                                        {"bar", 124},
                                                        {"braceright", 125},
                                                        {"asciitilde", 126},
                                                        {"endash", 0x2013},
                                                        {"emdash", 0x2014},
                                                        {"quoteleft", 0x2018},
                                                        {"quoteright", 0x2019},
                                                        {"quotedblleft", 0x201C},
                                                        {"quotedblright", 0x201D},
                                                        {"bullet", 0x2022},
                                                        {"ellipsis", 0x2026},
                                                        {"AE", 0xC6},
                                                        {"ae", 0xE6},
                                                        {"OE", 0x152},
                                                        {"oe", 0x153},
                                                        {"dotlessi", 0x131},
                                                        {"germandbls", 0xDF}};
  if (n.size() == 1) return static_cast<uint8_t>(n[0]);
  if (n.size() == 7 && n.compare(0, 3, "uni") == 0)
    return static_cast<uint32_t>(std::strtoul(n.c_str() + 3, nullptr, 16));
  const auto it = names.find(n);
  return it != names.end() ? it->second : accentedLetter(n);
}

// Keeps a function out of its caller's stack frame. Interpreter::run() calls itself for every form XObject inside a
// form, on a 24 KB task stack: with the font loader inlined its frame was 8.4 KB on the ESP32-S3, and a page drawn as
// a form in a form overflowed the stack into the heap (a PANIC reset while opening the book).
#define STACK_NOINLINE __attribute__((noinline))

void parseToUnicode(const std::string& cmap, Font& font) {
  Lexer lx(cmap);
  const auto hexCode = [](const Obj& o, uint32_t& code, size_t& bytes) {
    if (o.type != Obj::Str || o.s.empty() || o.s.size() > 4) return false;
    code = std::accumulate(o.s.begin(), o.s.end(), uint32_t{0},
                           [](const uint32_t acc, const char c) { return (acc << 8) | static_cast<uint8_t>(c); });
    bytes = o.s.size();
    return true;
  };
  const auto utf16ToUtf8 = [](const std::string& s) {
    std::string out;
    for (size_t k = 0; k + 1 < s.size(); k += 2) {
      uint32_t u = (static_cast<uint8_t>(s[k]) << 8) | static_cast<uint8_t>(s[k + 1]);
      if (u >= 0xD800 && u < 0xDC00 && k + 3 < s.size()) {
        const uint32_t lo = (static_cast<uint8_t>(s[k + 2]) << 8) | static_cast<uint8_t>(s[k + 3]);
        u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
        k += 2;
      }
      appendUtf8(out, u);
    }
    return out;
  };
  size_t maxBytes = 0;
  while (!lx.atEnd()) {
    Obj o;
    std::string_view kw;
    if (lx.object(o, &kw)) continue;
    if (kw == "beginbfchar") {
      while (true) {
        Obj src, dst;
        std::string_view k2;
        if (!lx.object(src, &k2)) break;
        if (!lx.object(dst, &k2)) break;
        uint32_t code;
        size_t bytes;
        if (hexCode(src, code, bytes) && dst.type == Obj::Str) {
          font.map(code, utf16ToUtf8(dst.s));
          maxBytes = std::max(maxBytes, bytes);
        }
      }
    } else if (kw == "beginbfrange") {
      while (true) {
        Obj lo, hi, dst;
        std::string_view k2;
        if (!lx.object(lo, &k2)) break;
        if (!lx.object(hi, &k2)) break;
        if (!lx.object(dst, &k2)) break;
        uint32_t a, b;
        size_t bytes;
        if (!hexCode(lo, a, bytes) || !hexCode(hi, b, bytes) || b < a || b - a > 0xFFFF ||
            font.toUnicode.size() + (b - a) > 80000)
          continue;
        maxBytes = std::max(maxBytes, bytes);
        if (dst.type == Obj::Str) {
          std::string base = dst.s;
          for (uint32_t k = 0; k <= b - a; ++k) {
            font.map(a + k, utf16ToUtf8(base));
            // Increment the last UTF-16 unit.
            if (base.size() >= 2) {
              for (size_t p = base.size(); p-- > base.size() - 2;) {
                if (++reinterpret_cast<uint8_t&>(base[p]) != 0) break;
              }
            }
          }
        } else if (dst.type == Obj::Arr) {
          for (uint32_t k = 0; k <= b - a && k < dst.a.size(); ++k) font.map(a + k, utf16ToUtf8(dst.a[k].s));
        }
      }
    }
  }
  font.hasToUnicode = !font.toUnicode.empty();
  if (maxBytes >= 2) font.twoByte = true;
}

void loadWidths(Doc& doc, const Obj& fontDict, Font& font) {
  if (font.twoByte) {
    const Obj desc = doc.resolveKey(fontDict, "DescendantFonts");
    const Obj cid = desc.type == Obj::Arr && !desc.a.empty() ? doc.resolve(desc.a[0]) : Obj();
    if (!cid.isDict()) return;
    const Obj dw = doc.resolveKey(cid, "DW");
    font.defaultWidth = dw.isNum() ? dw.num() : 1000;
    const Obj w = doc.resolveKey(cid, "W");
    if (w.type != Obj::Arr) return;
    for (size_t k = 0; k < w.a.size() && font.cidWidths.size() < 70000;) {
      const Obj first = doc.resolve(w.a[k]);
      const Obj second = k + 1 < w.a.size() ? doc.resolve(w.a[k + 1]) : Obj();
      if (!first.isNum() || first.num() < 0 || first.num() > 4294967000.0) break;
      if (second.type == Obj::Arr) {
        for (size_t j = 0; j < second.a.size(); ++j) {
          font.cidWidths.push_back(Font::CidWidth{static_cast<uint32_t>(first.num()) + static_cast<uint32_t>(j),
                                                  doc.resolve(second.a[j]).num()});
        }
        k += 2;
      } else if (second.isNum() && second.num() >= first.num() && second.num() <= 4294967000.0 && k + 2 < w.a.size()) {
        const double width = doc.resolve(w.a[k + 2]).num();
        const uint32_t a = static_cast<uint32_t>(first.num());
        const uint32_t b = static_cast<uint32_t>(second.num());
        for (uint32_t c = a; c <= b && c - a < 70000 && font.cidWidths.size() < 140000; ++c) {
          font.cidWidths.push_back(Font::CidWidth{c, width});
        }
        k += 3;
      } else {
        break;
      }
    }
    return;
  }
  const Obj first = doc.resolveKey(fontDict, "FirstChar");
  const Obj widths = doc.resolveKey(fontDict, "Widths");
  if (first.isNum()) font.firstChar = static_cast<int>(first.num());
  if (widths.type == Obj::Arr) {
    for (const Obj& item : widths.a) font.widths.push_back(doc.resolve(item).num());
  }
  const Obj desc = doc.resolveKey(fontDict, "FontDescriptor");
  if (desc.isDict()) {
    const Obj missing = doc.resolveKey(desc, "MissingWidth");
    if (missing.isNum() && missing.num() > 0) font.defaultWidth = missing.num();
  }
}

// Bold and italic, from what the font says about itself: its name ("ABCDEF+Arial-BoldMT") and, for simple fonts, the
// descriptor's flags (italic bit 7, force-bold bit 19) and weight.
void loadFontStyle(Doc& doc, const Obj& fontDict, Font& font) {
  const Obj baseFont = doc.resolveKey(fontDict, "BaseFont");
  std::string name = baseFont.s;
  std::transform(name.begin(), name.end(), name.begin(),
                 [](const char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; });
  const auto has = [&name](const char* word) { return name.find(word) != std::string::npos; };
  font.bold = has("bold") || has("black") || has("heavy");
  font.italic = has("italic") || has("oblique");
  const Obj desc = doc.resolveKey(fontDict, "FontDescriptor");
  if (desc.isDict()) {
    const Obj flags = doc.resolveKey(desc, "Flags");
    if (flags.isNum()) {
      const int64_t f = static_cast<int64_t>(flags.num());
      if ((f & 64) != 0) font.italic = true;
      if ((f & 262144) != 0) font.bold = true;
    }
    const Obj weight = doc.resolveKey(desc, "FontWeight");
    if (weight.isNum() && weight.num() >= 700) font.bold = true;
  }
}

// Fills `font` in place: a Font is 6 KB (the 256 strings of a simple font), which must never sit on the stack of the
// content-stream interpreter (see STACK_NOINLINE).
void loadFont(Doc& doc, const Obj& fontDict, Font& font) {
  loadFontStyle(doc, fontDict, font);
  const Obj subtype = doc.resolveKey(fontDict, "Subtype");
  if (subtype.s == "Type0") font.twoByte = true;
  loadWidths(doc, fontDict, font);
  const Obj toUni = doc.resolveKey(fontDict, "ToUnicode");
  if (toUni.type == Obj::Stream) {
    std::string cmap;
    if (doc.streamData(toUni, cmap)) parseToUnicode(cmap, font);
  }
  const Obj enc = doc.resolveKey(fontDict, "Encoding");
  if (font.twoByte && !font.hasToUnicode && enc.type == Obj::Name && enc.s.compare(0, 3, "Uni") == 0 &&
      (enc.s.find("-UCS2-") != std::string::npos || enc.s.find("-UTF16-") != std::string::npos)) {
    font.utf16Codes = true;  // the predefined Unicode CMaps map UTF-16 code units to CIDs
  }
  if (font.twoByte || font.hasToUnicode) return;
  // A simple font by its encoding. Ligatures are written as their letters, for search and the dictionary.
  const bool mac = enc.s == "MacRomanEncoding" || doc.resolveKey(enc, "BaseEncoding").s == "MacRomanEncoding";
  for (int c = 0; c < 256; ++c) {
    if (c < 32 && c != '\t') continue;  // control codes show nothing unless a Differences entry says so
    const uint32_t u = mac ? macRoman(static_cast<uint8_t>(c)) : winAnsi(static_cast<uint8_t>(c));
    std::string s;
    if (u == 0xFB01 || u == 0xFB02) {
      s = u == 0xFB01 ? "fi" : "fl";
    } else if (u) {
      appendUtf8(s, u);
    }
    font.simple[c] = s;
  }
  if (enc.isDict()) {
    const Obj diff = doc.resolveKey(enc, "Differences");
    if (diff.type == Obj::Arr) {
      int code = 0;
      for (const Obj& item : diff.a) {
        const Obj v = doc.resolve(item);
        if (v.type == Obj::Int) {
          code = static_cast<int>(v.i);
        } else if (v.type == Obj::Name && code >= 0 && code < 256) {
          const uint32_t u = glyphNameToUnicode(v.s);
          if (v.s == "ff" || v.s == "fi" || v.s == "fl" || v.s == "ffi" || v.s == "ffl") {
            font.simple[code] = v.s;
          } else if (u) {
            std::string s;
            appendUtf8(s, u);
            font.simple[code] = s;
          }
          ++code;
        }
      }
    }
  }
  font.simpleReady = true;
}

// ---------------------------------------------------------------------------------------------
// Content streams

struct TextOut {
  std::string text;
  double lastY = 0;
  bool haveY = false;
  double fontSize = 10;
  size_t maxBytes = 0;

  bool full() const { return text.size() >= maxBytes; }

  void gap(double y, double size, bool needSpace) {
    if (!haveY) {
      haveY = true;
      lastY = y;
      return;
    }
    const double dy = std::fabs(y - lastY);
    const double ref = std::max(size, 1.0);
    if (dy > 0.4 * ref) {
      // A new line: a paragraph when the gap is wide, the line joins otherwise (a hyphen at the end goes).
      if (dy > 1.9 * ref) {
        while (!text.empty() && text.back() == ' ') text.pop_back();
        text += "\n\n";
      } else if (text.size() >= 2 && text.back() == '-' && text[text.size() - 2] != ' ' &&
                 static_cast<uint8_t>(text[text.size() - 2]) >= 0x41) {
        text.pop_back();
      } else if (!text.empty() && text.back() != ' ' && text.back() != '\n') {
        text += ' ';
      }
    } else if (needSpace && !text.empty() && text.back() != ' ' && text.back() != '\n') {
      text += ' ';
    }
    lastY = y;
  }
};

struct Matrix {
  double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
};

// p' = p x M, row vectors as in the PDF spec: the result applies m first and then n.
Matrix multiply(const Matrix& m, const Matrix& n) {
  return Matrix{m.a * n.a + m.b * n.c, m.a * n.b + m.b * n.d,       m.c * n.a + m.d * n.c,
                m.c * n.b + m.d * n.d, m.e * n.a + m.f * n.c + n.e, m.e * n.b + m.f * n.d + n.f};
}

// One text-showing operator's text with where it sat on the page (x across, row down).
struct Fragment {
  double x0 = 0, x1 = 0;  // left edge and where the last glyph ended
  double row = 0;         // smaller is higher on the page
  double size = 10;       // line height scale, for deciding what is a new line
  double unit = 10;       // the em across, for deciding what is a word gap
  uint8_t style = 0;      // bit 0 bold, bit 1 italic
  std::string text;
};

// A filled or stroked rectangle on the page (a callout, a note box): x across, row down like Fragment.
struct BoxRect {
  double x0, x1, r0, r1;
};

struct PageText {
  std::vector<Fragment> frags;
  std::vector<BoxRect> rects;  // at most MAX_RECTS; past that the page is a table or a grid and has none
  bool rectsOverflow = false;
  static constexpr size_t MAX_RECTS = 48;
  size_t bytes = 0;
  size_t maxBytes = 0;
  size_t keptGlyphs = 0;                     // glyphs shown (the share that droppedGlyphs is weighed against)
  size_t droppedGlyphs = 0;                  // two-byte codes with no way to text (a CID font without a ToUnicode map)
  size_t formsRun = 0;                       // form XObjects drawn, the ones inside others too
  static constexpr size_t MAX_FORMS = 2000;  // forms that draw each other many times would run for hours
  // Also by count: a page drawn one glyph at a time is one Fragment (72 bytes and its text) for every glyph.
  static constexpr size_t MAX_FRAGS = 20000;
  bool full() const { return bytes >= maxBytes || frags.size() >= MAX_FRAGS; }
};

// Reads `frags` band by band: lines first (fragments by row, a new line when the row moves more than a part
// of a line height, each line left to right), and a line that crosses any gutter splits the page into bands.
// A band is its first column's lines, then its second column's, and so on. `gutters` is sorted.
std::vector<size_t> orderByColumns(const std::vector<Fragment>& frags, const std::vector<double>& gutters) {
  const size_t n = frags.size();
  std::vector<size_t> byRow(n);
  for (size_t i = 0; i < n; ++i) byRow[i] = i;
  std::stable_sort(byRow.begin(), byRow.end(), [&](size_t a, size_t b) { return frags[a].row < frags[b].row; });
  std::vector<size_t> order;
  std::vector<std::vector<size_t>> bands(gutters.size() + 1);
  const auto flushBand = [&] {
    for (std::vector<size_t>& band : bands) {
      order.insert(order.end(), band.begin(), band.end());
      band.clear();
    }
  };
  const auto crossesGutter = [&](const Fragment& f) {
    return std::any_of(gutters.begin(), gutters.end(), [&f](double g) { return f.x0 < g && f.x1 > g; });
  };
  for (size_t start = 0; start < n;) {
    size_t end = start + 1;
    const double lineRow = frags[byRow[start]].row;
    const double tolerance = 0.4 * std::max(frags[byRow[start]].size, 1.0);
    while (end < n && std::fabs(frags[byRow[end]].row - lineRow) <= tolerance) ++end;
    std::vector<size_t> line(byRow.begin() + static_cast<std::ptrdiff_t>(start),
                             byRow.begin() + static_cast<std::ptrdiff_t>(end));
    std::stable_sort(line.begin(), line.end(), [&](size_t a, size_t b) { return frags[a].x0 < frags[b].x0; });
    const bool crosses = std::any_of(line.begin(), line.end(), [&](size_t i) { return crossesGutter(frags[i]); });
    if (crosses) {
      flushBand();
      order.insert(order.end(), line.begin(), line.end());
    } else {
      for (const size_t i : line) {
        size_t column = 0;
        while (column < gutters.size() && frags[i].x0 >= gutters[column]) ++column;
        bands[column].push_back(i);
      }
    }
    start = end;
  }
  flushBand();
  return order;
}

// Gutters for a page of three or four columns: the empty vertical stripes (crossed by next to no fragment,
// at least a few ems wide) between 15 and 85 % of the text width. Empty unless there are exactly two or
// three of them, every column holds a fair share of the fragments, and the fragments are line-long (a
// table's short cells have the same stripes but read in rows).
std::vector<double> multiColumnGutters(const std::vector<Fragment>& frags, double minX, double width) {
  const size_t n = frags.size();
  const size_t allowed = n / 24;  // a title or two crossing the stripe
  const double minGap = std::max(6.0, width * 0.02);
  std::vector<double> gutters;
  double runStart = 0, runEnd = 0;
  bool inRun = false;
  const auto closeRun = [&] {
    if (inRun && runEnd - runStart >= minGap) gutters.push_back((runStart + runEnd) / 2);
    inRun = false;
  };
  for (int step = 150; step <= 850; ++step) {
    const double x = minX + width * step / 1000.0;
    const size_t crossing = static_cast<size_t>(
        std::count_if(frags.begin(), frags.end(), [x](const Fragment& f) { return f.x0 < x && f.x1 > x; }));
    if (crossing <= allowed) {
      if (!inRun) runStart = x;
      runEnd = x;
      inRun = true;
    } else {
      closeRun();
    }
    if (gutters.size() > 3) return {};
  }
  closeRun();
  if (gutters.size() < 2 || gutters.size() > 3) return {};
  std::vector<size_t> inColumn(gutters.size() + 1, 0);
  size_t spanning = 0;
  double sumWidth = 0, sumUnit = 0;
  for (const Fragment& f : frags) {
    size_t column = 0;
    while (column < gutters.size() && f.x0 >= gutters[column]) ++column;
    if (column < gutters.size() && f.x1 > gutters[column]) {
      ++spanning;
    } else {
      ++inColumn[column];
      sumWidth += f.x1 - f.x0;
      sumUnit += f.unit;
    }
  }
  if (spanning * 12 > n) return {};
  if (std::any_of(inColumn.begin(), inColumn.end(), [n](const size_t count) { return count * 8 < n; })) return {};
  if (sumWidth < 6.0 * sumUnit) return {};
  return gutters;
}

// Text order for a page set in columns: the fragments read top to bottom in the left column, then the next
// one, and so on (two to four columns), with anything that crosses a gutter (a title, a table) as a break
// between bands. Other pages keep the order the content stream drew them in. Empty when the page isn't set
// in columns.
std::vector<size_t> columnOrder(const std::vector<Fragment>& frags) {
  if (frags.size() < 12) return {};
  double minX = frags[0].x0, maxX = frags[0].x1;
  for (const Fragment& f : frags) {
    minX = std::min(minX, f.x0);
    maxX = std::max(maxX, f.x1);
  }
  const double width = maxX - minX;
  if (width < 150) return {};
  const std::vector<double> many = multiColumnGutters(frags, minX, width);
  if (!many.empty()) return orderByColumns(frags, many);
  // The best gutter: the x in the middle part of the page that the fewest fragments cross.
  double gutter = 0;
  size_t fewest = frags.size() + 1;
  double runStart = 0;
  size_t bestRunLength = 0, runLength = 0;
  for (int step = 30; step <= 70; ++step) {
    const double x = minX + width * step / 100.0;
    const auto crossing = static_cast<size_t>(
        std::count_if(frags.begin(), frags.end(), [x](const Fragment& f) { return f.x0 < x && f.x1 > x; }));
    if (crossing < fewest) {
      fewest = crossing;
      gutter = x;
      runStart = x;
      runLength = 1;
      bestRunLength = 1;
    } else if (crossing == fewest) {
      ++runLength;
      if (runLength > bestRunLength) {
        bestRunLength = runLength;
        gutter = runStart + (x - runStart) / 2;
      }
    } else {
      runLength = 0;
      runStart = x;
    }
  }
  size_t left = 0, right = 0, spanning = 0;
  for (const Fragment& f : frags) {
    if (f.x1 <= gutter) {
      ++left;
    } else if (f.x0 >= gutter) {
      ++right;
    } else {
      ++spanning;
    }
  }
  const size_t n = frags.size();
  if (left * 5 < n || right * 5 < n || spanning * 12 > n) return {};
  return orderByColumns(frags, {gutter});
}

// The page's text: fragments in reading order, with the spaces, line joins and paragraph breaks their
// positions imply.
// The rectangles worth marking: big enough to hold text, never all of the page's text, and few (more is a table).
// Each fragment gets the smallest one around its centre, or -1.
constexpr size_t MAX_BOXES = 6;

std::vector<int> boxOfFragments(const PageText& page) {
  std::vector<int> box(page.frags.size(), -1);
  if (page.rectsOverflow || page.rects.empty()) return box;
  const size_t n = page.rects.size();
  std::vector<int> count(n, 0);
  std::vector<int> best(page.frags.size(), -1);
  for (size_t i = 0; i < page.frags.size(); ++i) {
    const Fragment& f = page.frags[i];
    const double cx = (f.x0 + f.x1) / 2;
    double bestArea = 0;
    for (size_t k = 0; k < n; ++k) {
      const BoxRect& r = page.rects[k];
      if (r.r1 - r.r0 < 1.5 * f.size || r.x1 - r.x0 < 4 * f.unit) continue;  // a rule, an underline, a cell edge
      if (cx < r.x0 || cx > r.x1 || f.row < r.r0 || f.row > r.r1 + 0.3 * f.size) continue;
      const double area = (r.x1 - r.x0) * (r.r1 - r.r0);
      if (best[i] < 0 || area < bestArea) {
        best[i] = static_cast<int>(k);
        bestArea = area;
      }
    }
    if (best[i] >= 0) ++count[static_cast<size_t>(best[i])];
  }
  // A callout holds sentences. A chart or a figure frame holds many short labels, and a page background holds
  // most of the page: both are left out.
  std::vector<size_t> letters(n, 0);  // code points of text in each box
  for (size_t i = 0; i < best.size(); ++i) {
    if (best[i] < 0) continue;
    for (const char c : page.frags[i].text) {
      if ((static_cast<uint8_t>(c) & 0xC0) != 0x80) ++letters[static_cast<size_t>(best[i])];
    }
  }
  for (size_t k = 0; k < n; ++k) {
    if (count[k] == 0) continue;
    const bool background = page.frags.size() >= 4 && count[k] * 5 >= static_cast<int>(page.frags.size()) * 4;
    if (background || letters[k] < 12 || letters[k] < 6 * static_cast<size_t>(count[k])) count[k] = 0;
  }
  for (size_t i = 0; i < best.size(); ++i) {
    if (best[i] >= 0 && count[static_cast<size_t>(best[i])] == 0) best[i] = -1;
  }
  size_t marked = 0;
  const size_t used = static_cast<size_t>(std::count_if(count.begin(), count.end(), [](int c) { return c > 0; }));
  if (used > MAX_BOXES) return box;  // that many boxes with text in them is a table, not callouts
  for (size_t i = 0; i < best.size(); ++i) {
    if (best[i] >= 0) {
      box[i] = best[i];
      ++marked;
    }
  }
  if (marked == box.size()) std::fill(box.begin(), box.end(), -1);  // a frame round everything is no callout
  return box;
}

// Style marks for the converted text (Limits::styleMarks, 0.73.0, kos25k #29), as control bytes the reader turns into
// tags or drops (lib/Txt/TxtToHtml.cpp): STYLE_BOLD and STYLE_ITALIC switch the style on and off, HEADING_START and a
// digit 1-3 open a heading and HEADING_END closes it.
constexpr char STYLE_HEADING_START = '\x01';
constexpr char STYLE_BOLD = '\x02';
constexpr char STYLE_ITALIC = '\x03';
constexpr char STYLE_HEADING_END = '\x04';

// 0 for body text, else 1-3: a short line well above the body size is a heading.
int headingLevel(const Fragment& f, const double bodySize) {
  if (bodySize <= 0 || f.size < 1.2 * bodySize || f.text.size() > 240) return 0;
  const double ratio = f.size / bodySize;
  return ratio >= 1.8 ? 1 : (ratio >= 1.4 ? 2 : 3);
}

std::string layoutPage(const PageText& page, const bool marks = false, const double bodySize = 0) {
  TextOut out;
  out.maxBytes = page.maxBytes;
  std::vector<size_t> order = columnOrder(page.frags);
  if (order.empty()) {
    order.resize(page.frags.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
  }
  const std::vector<int> boxOf = boxOfFragments(page);
  static const char* const RULE =
      "\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94"
      "\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94";  // twelve em dashes
  const auto trimEnd = [&] {
    while (!out.text.empty() && (out.text.back() == ' ' || out.text.back() == '\n')) out.text.pop_back();
  };
  bool bold = false, italic = false;
  int heading = 0;
  const auto setStyle = [&](const bool wantBold, const bool wantItalic) {
    if (wantBold != bold) out.text += STYLE_BOLD;
    if (wantItalic != italic) out.text += STYLE_ITALIC;
    bold = wantBold;
    italic = wantItalic;
  };
  // Ends whatever style is open, before a box edge or the end of the page.
  const auto closeStyles = [&] {
    if (!marks) return;
    setStyle(false, false);
    if (heading > 0) {
      trimEnd();  // no line break inside the heading
      out.text += STYLE_HEADING_END;
      out.text += "\n\n";
      heading = 0;
    }
  };
  int inBox = -1;
  const Fragment* prev = nullptr;
  for (const size_t i : order) {
    const Fragment& f = page.frags[i];
    bool needSpace = false;
    if (prev) {
      const double gap = f.x0 - prev->x1;  // where the last glyph ended against where this one starts
      needSpace = gap > 0.15 * f.unit || gap < -2 * f.unit;
    }
    out.gap(f.row, f.size, needSpace);
    const bool blank = f.text.find_first_not_of(' ') == std::string::npos;
    int box = boxOf[i];
    if (blank) box = inBox;  // a blank piece stays where it is
    if (box != inBox) {
      closeStyles();
      trimEnd();
      if (inBox >= 0 && box >= 0) {  // one box straight after another: a single divider between them
        out.text += "\n";
        out.text += RULE;
        out.text += "\n";
      } else if (inBox >= 0) {
        out.text += "\n";
        out.text += RULE;
        out.text += "\n\n";
      } else {
        if (!out.text.empty()) out.text += "\n\n";
        out.text += RULE;
        out.text += "\n";
      }
      inBox = box;
    }
    if (marks && !blank) {
      const int level = headingLevel(f, bodySize);
      if (level != heading) {
        if (heading > 0) {
          trimEnd();
          out.text += STYLE_HEADING_END;
          out.text += "\n\n";
        }
        if (level > 0) {
          setStyle(false, false);
          trimEnd();
          if (!out.text.empty()) out.text += "\n\n";
          out.text += STYLE_HEADING_START;
          out.text += static_cast<char>('0' + level);
        }
        heading = level;
      }
      if (heading == 0) setStyle((f.style & 1) != 0, (f.style & 2) != 0);
    }
    if (marks) {
      for (const char c : f.text) {
        if (c < 1 || c > 4) out.text += c;  // the marks' own bytes never come from the PDF's text
      }
    } else {
      out.text += f.text;
    }
    prev = &f;
    if (out.full()) break;
  }
  closeStyles();
  if (inBox >= 0) {
    trimEnd();
    out.text += "\n";
    out.text += RULE;
  }
  return out.text;
}

class Interpreter {
 public:
  Interpreter(Doc& doc, std::unordered_map<uint32_t, std::unique_ptr<Font>>& fonts, PageText& out)
      : doc(doc), fonts(fonts), out(out) {}

  void run(const std::string& content, const Obj& resources, int depth, const Matrix& base = Matrix()) {
    if (depth > MAX_FORM_DEPTH) return;
    Lexer lx(content);
    std::vector<Obj> stack;
    Font* font = nullptr;
    std::map<std::string, std::unique_ptr<Font>> localFonts;  // fonts with no object number
    double size = 10;
    Matrix tm, line;
    Matrix ctm = base;
    std::vector<Matrix> saved;
    double leading = 0, charSpace = 0, wordSpace = 0, hScale = 1;
    Fragment cur;
    bool open = false;
    bool inlineImage = false;        // between BI and ID
    bool imageEnds = true;           // false once an image had no EI after it: no later one has, so no more searches
    std::vector<BoxRect> pathRects;  // `re` rectangles waiting for the paint operator that follows
    const Obj fontDict = doc.resolveKey(resources, "Font");
    const Obj xobjects = doc.resolveKey(resources, "XObject");

    const auto num = [&](size_t k) { return k < stack.size() ? stack[k].num() : 0.0; };
    const auto move = [&](double textX) {  // the text position along its line
      tm.e += textX * tm.a;
      tm.f += textX * tm.b;
    };
    const auto closeFragment = [&] {
      if (open && !cur.text.empty()) {
        cur.x1 = multiply(tm, ctm).e;
        if (out.frags.size() == out.frags.capacity() && !doc.fits(2 * out.frags.size() * sizeof(Fragment))) return;
        out.bytes += cur.text.size();
        out.frags.push_back(std::move(cur));
      }
      cur = Fragment();
      open = false;
    };
    const auto showBytes = [&](const std::string& s) {
      if (!font || out.full()) return;
      if (!open) {
        const Matrix trm = multiply(tm, ctm);  // text space to the page
        cur = Fragment();
        cur.x0 = trm.e;
        cur.row = trm.d >= 0 ? -trm.f : trm.f;
        cur.size = size * std::max(std::fabs(trm.d), std::fabs(trm.c));
        cur.unit = size * std::hypot(trm.a, trm.b);
        cur.style = static_cast<uint8_t>((font->bold ? 1 : 0) | (font->italic ? 2 : 0));
        open = true;
      }
      double advance = 0;
      if (font->twoByte) {
        for (size_t k = 0; k + 1 < s.size(); k += 2) {
          const uint32_t code = (static_cast<uint8_t>(s[k]) << 8) | static_cast<uint8_t>(s[k + 1]);
          std::string_view text;
          if (font->mapped(code, text)) {
            cur.text += text;
            ++out.keptGlyphs;
          } else if (font->utf16Codes && code >= 0x20 && (code < 0xD800 || code > 0xDFFF)) {
            appendUtf8(cur.text, code);
            ++out.keptGlyphs;
          } else if (font->utf16Codes && code >= 0xD800 && code <= 0xDBFF && k + 3 < s.size() &&
                     (static_cast<uint8_t>(s[k + 2]) & 0xFC) == 0xDC) {
            const uint32_t low = (static_cast<uint8_t>(s[k + 2]) << 8) | static_cast<uint8_t>(s[k + 3]);
            appendUtf8(cur.text, 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00));
            ++out.keptGlyphs;
            k += 2;  // the pair is one glyph
          } else {
            ++out.droppedGlyphs;  // never the raw code: it is not text
          }
          advance += (font->width(code) / 1000.0 * size + charSpace) * hScale;
        }
      } else {
        for (const char ch : s) {
          const uint8_t b = static_cast<uint8_t>(ch);
          if (font->hasToUnicode) {
            std::string_view text;
            if (font->mapped(b, text)) {
              cur.text += text;
            } else if (b >= 32 && b < 127) {
              cur.text += ch;
            }
          } else {
            cur.text += font->simple[b];
          }
          ++out.keptGlyphs;
          advance += (font->width(b) / 1000.0 * size + charSpace + (b == 32 ? wordSpace : 0)) * hScale;
        }
      }
      move(advance);
    };

    std::string_view kw;
    unsigned steps = 0;
    while (!lx.atEnd() && !out.full()) {
      // The memory guard, every 256 objects and operators: a page's own text and fragments are small blocks too.
      if (doc.stopped() || ((++steps & 255) == 0 && !doc.checkMemory())) return;
      Obj o;
      if (lx.object(o, &kw)) {
        stack.push_back(std::move(o));
        if (stack.size() > 64) stack.erase(stack.begin());
        continue;
      }
      if (kw.empty()) {
        if (lx.truncated) break;
        continue;  // a stray delimiter
      }
      const std::string op(kw);
      kw = std::string_view();
      if (op == "BT") {
        tm = Matrix();
        line = Matrix();
      } else if (op == "q") {
        if (saved.size() < 64) saved.push_back(ctm);
      } else if (op == "Q") {
        if (!saved.empty()) {
          ctm = saved.back();
          saved.pop_back();
        }
      } else if (op == "re" && stack.size() >= 4) {
        // Axis-aligned rectangles only (a rotated or skewed page has no boxes to mark here).
        if (pathRects.size() >= 8) out.rectsOverflow = true;  // one path of many rectangles is a grid
        if (std::fabs(ctm.b) < 1e-6 && std::fabs(ctm.c) < 1e-6 && pathRects.size() < 8) {
          const double x = num(stack.size() - 4), y = num(stack.size() - 3);
          const double w = num(stack.size() - 2), h = num(stack.size() - 1);
          const double ax = x * ctm.a + ctm.e, bx = (x + w) * ctm.a + ctm.e;
          const double ay = y * ctm.d + ctm.f, by = (y + h) * ctm.d + ctm.f;
          pathRects.push_back(BoxRect{std::min(ax, bx), std::max(ax, bx), -std::max(ay, by), -std::min(ay, by)});
        }
      } else if (op == "f" || op == "F" || op == "f*" || op == "B" || op == "B*" || op == "b" || op == "b*" ||
                 op == "S" || op == "s") {
        // Filled ones only: a tinted callout is filled, while chart frames and table borders are strokes.
        const bool filled = op != "S" && op != "s";
        for (const BoxRect& r : pathRects) {
          if (!filled) break;
          if (out.rects.size() < PageText::MAX_RECTS) {
            out.rects.push_back(r);
          } else {
            out.rectsOverflow = true;
          }
        }
        pathRects.clear();
      } else if (op == "n" || op == "sh") {
        pathRects.clear();
      } else if (op == "cm" && stack.size() >= 6) {
        ctm = multiply(Matrix{num(0), num(1), num(2), num(3), num(4), num(5)}, ctm);
      } else if (op == "Tf" && stack.size() >= 2) {
        size = num(stack.size() - 1);
        font = fontFor(fontDict, stack[stack.size() - 2].s, localFonts);
      } else if (op == "Td" && stack.size() >= 2) {
        line.e += num(0) * line.a + num(1) * line.c;
        line.f += num(0) * line.b + num(1) * line.d;
        tm = line;
      } else if (op == "TD" && stack.size() >= 2) {
        leading = -num(1);
        line.e += num(0) * line.a + num(1) * line.c;
        line.f += num(0) * line.b + num(1) * line.d;
        tm = line;
      } else if (op == "Tm" && stack.size() >= 6) {
        tm = line = Matrix{num(0), num(1), num(2), num(3), num(4), num(5)};
      } else if (op == "T*") {
        line.f -= leading * line.d;
        tm = line;
      } else if (op == "TL" && !stack.empty()) {
        leading = num(0);
      } else if (op == "Tc" && !stack.empty()) {
        charSpace = num(0);
      } else if (op == "Tw" && !stack.empty()) {
        wordSpace = num(0);
      } else if (op == "Tz" && !stack.empty()) {
        hScale = num(0) / 100.0;
      } else if (op == "Tj" && !stack.empty()) {
        showBytes(stack.back().s);
        closeFragment();
      } else if (op == "'" || op == "\"") {
        line.f -= leading * line.d;
        tm = line;
        if (!stack.empty()) showBytes(stack.back().s);
        closeFragment();
      } else if (op == "TJ" && !stack.empty() && stack.back().type == Obj::Arr) {
        for (const Obj& item : stack.back().a) {
          if (item.type == Obj::Str) {
            showBytes(item.s);
          } else if (item.isNum()) {
            move(-item.num() / 1000.0 * size * hScale);
            if (item.num() < -200 && open && !cur.text.empty() && cur.text.back() != ' ')
              cur.text += ' ';  // a word space
          }
        }
        closeFragment();
      } else if (op == "Do" && !stack.empty() && stack.back().type == Obj::Name) {
        if (const Obj* ref = xobjects.get(stack.back().s)) {
          std::string data;
          Obj res;
          Matrix formMatrix;
          if (depth < MAX_FORM_DEPTH && out.formsRun < PageText::MAX_FORMS && loadForm(*ref, data, res, formMatrix)) {
            ++out.formsRun;
            run(data, res.isDict() ? res : resources, depth + 1, multiply(formMatrix, ctm));
          }
        }
      } else if (op == "BI") {
        inlineImage = true;
      } else if (op == "ID" && inlineImage && imageEnds) {
        inlineImage = false;
        const size_t end = inlineImageEnd(content, lx.position());
        imageEnds = end != std::string::npos;
        if (imageEnds) {
          lx.seek(end);
          lx.truncated = false;
        }
      }
      stack.clear();
    }
  }

 private:
  // Where an inline image's data ends, just after its EI, or npos. `at` is just after ID. The data can hold "EI" too:
  // the real one stands alone and has page content, plain text, after it.
  static size_t inlineImageEnd(const std::string& s, const size_t at) {
    for (size_t e = s.find("EI", at + 1); e != std::string::npos; e = s.find("EI", e + 1)) {
      const size_t end = e + 2;
      if (!isWhite(s[e - 1]) && s[e - 1] != '>') continue;  // '>': the end of ASCII85 or hex data
      if (end < s.size() && !isWhite(s[end]) && !isDelim(s[end])) continue;
      const auto from = s.begin() + static_cast<std::ptrdiff_t>(end);
      const auto to = from + static_cast<std::ptrdiff_t>(std::min<size_t>(10, s.size() - end));
      if (std::all_of(from, to, [](const char c) { return (c >= ' ' && c <= '~') || (c != '\0' && isWhite(c)); })) {
        return end;
      }
    }
    return std::string::npos;
  }

  static constexpr int MAX_FORM_DEPTH = 3;  // the page, and three forms inside each other

  // The font a Tf operator names, loaded the first time it is used. Out of run()'s frame: see STACK_NOINLINE.
  // A font written inside the resources (no object number) is kept by its name in `local`, the fonts of the content
  // stream being run, so it is loaded once there and not at every Tf.
  STACK_NOINLINE Font* fontFor(const Obj& fontDict, const std::string& name,
                               std::map<std::string, std::unique_ptr<Font>>& local) {
    const Obj* ref = fontDict.get(name);
    if (!ref) return nullptr;
    const uint32_t key = ref->type == Obj::Ref ? static_cast<uint32_t>(ref->i) : 0;
    std::unique_ptr<Font>& slot = key ? fonts[key] : local[name];
    if (!slot) {
      slot = std::make_unique<Font>();
      loadFont(doc, doc.resolve(*ref), *slot);
      slot->pack();
    }
    return slot.get();
  }

  // A form XObject's content, resources and matrix. Out of run()'s frame, so the objects read on the way are gone
  // before the form's content runs.
  STACK_NOINLINE bool loadForm(const Obj& ref, std::string& data, Obj& res, Matrix& matrix) {
    const Obj form = doc.resolve(ref);
    if (form.type != Obj::Stream || doc.resolveKey(form, "Subtype").s != "Form") return false;
    if (!doc.streamData(form, data)) return false;
    res = doc.resolveKey(form, "Resources");
    const Obj fm = doc.resolveKey(form, "Matrix");
    if (fm.type == Obj::Arr && fm.a.size() == 6) {
      matrix = Matrix{fm.a[0].num(), fm.a[1].num(), fm.a[2].num(), fm.a[3].num(), fm.a[4].num(), fm.a[5].num()};
    }
    return true;
  }

  Doc& doc;
  std::unordered_map<uint32_t, std::unique_ptr<Font>>& fonts;
  PageText& out;
};

// ---------------------------------------------------------------------------------------------
// Pages

constexpr int MAX_PAGE_TREE_DEPTH = 16;  // real page trees are 2 to 5 deep

void walkPages(Doc& doc, const Obj& node, const Obj& inheritedResources,
               const std::function<void(const Obj& page, const Obj& resources)>& visit, size_t& visits, size_t& pages,
               int depth, size_t maxPages) {
  // A page tree that loops back on itself would be walked for ever: count every node.
  // The depth is bounded by the task stack too: each level is a frame of this function (see STACK_NOINLINE).
  if (depth > MAX_PAGE_TREE_DEPTH || pages >= maxPages || ++visits > 50000 || doc.stopped()) return;
  const Obj own = doc.resolveKey(node, "Resources");
  const Obj& resources = own.isDict() ? own : inheritedResources;
  const bool isPage = doc.resolveKey(node, "Type").s == "Page";
  const Obj kids = doc.resolveKey(node, "Kids");
  if (kids.type == Obj::Arr && !isPage) {
    for (const Obj& kid : kids.a) {
      const Obj child = doc.resolve(kid);
      if (child.isDict()) walkPages(doc, child, resources, visit, visits, pages, depth + 1, maxPages);
      if (pages >= maxPages) return;
    }
    return;
  }
  if (node.isDict()) {
    ++pages;
    visit(node, resources);
  }
}

}  // namespace

bool extractText(const Source& source, const Inflate& inflate,
                 const std::function<void(size_t, size_t, const std::string&)>& page, Result* resultOut,
                 const Limits& limits) {
  Result result;
  Doc doc(source, inflate, limits);
  const bool opened = doc.open(result);
  if (!opened) {
    if (resultOut) *resultOut = result;
    return false;
  }
  Obj rootObj;
  Obj pagesRoot;
  if (!doc.load(doc.rootNum(), rootObj)) {
    result.outOfMemory = doc.stopped();
    result.xrefFailed = !doc.stopped();
    if (resultOut) *resultOut = result;
    return false;
  }
  pagesRoot = doc.resolveKey(rootObj, "Pages");
  // Pages are read as the tree is walked, one at a time, so a book of hundreds of pages never has all of
  // its page dictionaries in memory at once. The count in the root only feeds the progress bar.
  const Obj declared = doc.resolveKey(pagesRoot, "Count");
  const size_t declaredPages =
      declared.type == Obj::Int && declared.i > 0 ? static_cast<size_t>(std::min<int64_t>(declared.i, 100000)) : 0;
  size_t visits = 0;
  size_t index = 0;
  std::unordered_map<uint32_t, std::unique_ptr<Font>> fonts;
  std::map<int, size_t> sizeBytes;  // text per line height (in half points) so far: the body size is the commonest
  // One page's content run into `pageText`. False when the memory guard stopped it.
  const auto readPage = [&](const Obj& node, const Obj& pageResources, PageText& pageText) {
    pageText = PageText();
    pageText.maxBytes = limits.maxPageText;
    const Obj contents = doc.resolveKey(node, "Contents");
    std::string content;
    const auto addStream = [&](const Obj& s) {
      const Obj stream = doc.resolve(s);
      std::string data;
      // A page's streams together stay under the limit of one stream.
      if (stream.type == Obj::Stream && doc.streamData(stream, data) &&
          content.size() + data.size() <= limits.maxStreamBytes &&
          doc.fits(content, content.size() + data.size() + 1)) {
        content += data;
        content += '\n';
      }
    };
    if (contents.type == Obj::Stream) {
      std::string data;
      if (doc.streamData(contents, data)) content = std::move(data);
    } else if (contents.type == Obj::Arr) {
      for (const Obj& item : contents.a) addStream(item);
    } else if (const Obj* raw = node.get("Contents")) {
      addStream(*raw);
    }
    if (!content.empty()) {
      Interpreter interp(doc, fonts, pageText);
      interp.run(content, pageResources, 0);
    }
    return !doc.stopped();
  };
  const auto handlePage = [&](const Obj& node, const Obj& pageResources) {
    const size_t p = index++;
    // The fonts are kept from page to page (a book uses the same few), but a book with hundreds of them, each with
    // its own tables, must not keep them all: past the limit they go, and the next pages load theirs again. Only
    // between pages, where nothing points at a font.
    const size_t fontBytes = std::accumulate(fonts.begin(), fonts.end(), size_t{0},
                                             [](const size_t sum, const auto& f) { return sum + f.second->bytes(); });
    if (fontBytes > limits.maxFontBytes) fonts.clear();
    PageText pageText;
    // The memory guard: low on memory between pages, the fonts go as well (the cache goes in checkMemory()). A page
    // stopped half way is read once more from its start after that, with only its own fonts; stopped again, or
    // nothing won back, the extraction ends there (Result::outOfMemory).
    for (int attempt = 0;; ++attempt) {
      if (doc.stopped() || doc.memoryLow()) fonts.clear();  // a font loaded while stopped is not whole
      doc.resume();
      if (attempt == 2 || !doc.checkMemory()) {
        doc.halt();
        result.outOfMemory = true;
        return;
      }
      if (readPage(node, pageResources, pageText)) break;
    }
    TextOut out;
    // A page where most glyphs had no way to text (a CID font without a ToUnicode map) is not text.
    result.droppedGlyphs += pageText.droppedGlyphs;
    if (pageText.droppedGlyphs > pageText.keptGlyphs) pageText.frags.clear();
    double bodySize = 0;
    if (limits.styleMarks) {
      for (const Fragment& f : pageText.frags) {
        const int key = static_cast<int>(f.size * 2 + 0.5);
        if (key > 0 && (sizeBytes.size() < 200 || sizeBytes.count(key) != 0)) sizeBytes[key] += f.text.size();
      }
      size_t most = 0;
      for (const auto& [key, bytes] : sizeBytes) {
        if (bytes > most) {
          most = bytes;
          bodySize = key / 2.0;
        }
      }
    }
    out.text = layoutPage(pageText, limits.styleMarks, bodySize);
    // Filled-in form fields (a character sheet): "Name: value" after the page text.
    const Obj annots = doc.resolveKey(node, "Annots");
    if (annots.type == Obj::Arr) {
      std::string fields;
      for (const Obj& item : annots.a) {
        const Obj annot = doc.resolve(item);
        if (!annot.isDict() || fields.size() > 16384) continue;
        const Obj value = doc.resolveKey(annot, "V");
        if (value.type != Obj::Str || value.s.empty()) continue;
        Obj name = doc.resolveKey(annot, "T");
        if (name.type != Obj::Str) {
          const Obj parent = doc.resolveKey(annot, "Parent");
          if (parent.isDict()) name = doc.resolveKey(parent, "T");
        }
        const auto text = [](const std::string& raw) {
          if (raw.size() >= 2 && static_cast<uint8_t>(raw[0]) == 0xFE && static_cast<uint8_t>(raw[1]) == 0xFF) {
            std::string utf8;
            for (size_t k = 2; k + 1 < raw.size(); k += 2) {
              appendUtf8(utf8, (static_cast<uint8_t>(raw[k]) << 8) | static_cast<uint8_t>(raw[k + 1]));
            }
            return utf8;
          }
          std::string utf8;
          for (const char c : raw) appendUtf8(utf8, static_cast<uint8_t>(c));
          return utf8;
        };
        if (!fields.empty()) fields += '\n';
        if (name.type == Obj::Str && !name.s.empty()) fields += text(name.s) + ": ";
        fields += text(value.s);
      }
      if (limits.styleMarks) {  // a field's text must not carry the style marks' own bytes
        fields.erase(std::remove_if(fields.begin(), fields.end(), [](const char c) { return c >= 1 && c <= 4; }),
                     fields.end());
      }
      if (!fields.empty()) {
        if (!out.text.empty()) out.text += "\n\n";
        out.text += fields;
      }
    }
    while (!out.text.empty() && (out.text.back() == ' ' || out.text.back() == '\n')) out.text.pop_back();
    if (doc.stopped()) {  // while the form fields were read: the page is not whole
      result.outOfMemory = true;
      return;
    }
    if (!out.text.empty()) ++result.textPages;
    page(p, std::max(declaredPages, index), out.text);
  };
  size_t pagesFound = 0;
  walkPages(doc, pagesRoot, Obj(), handlePage, visits, pagesFound, 0, limits.maxPages);
  // The memory guard can stop the walk while it loads a page-tree node: the pages after it are then missing, and the
  // book must not be saved as whole.
  if (doc.stopped()) result.outOfMemory = true;
  result.pages = index;
  if (resultOut) *resultOut = result;
  return !result.outOfMemory;
}

}  // namespace pdf
