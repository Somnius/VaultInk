#include "LiveSyncDevice.h"

#include <ArduinoJson.h>
#include <CaBundle.h>
#include <HalStorage.h>
#include <LiveSyncHttp.h>
#include <LiveSyncIds.h>
#include <LiveSyncPush.h>
#include <LiveSyncSetup.h>
#include <Logging.h>
#include <ObfuscationUtils.h>
#include <SecureHttpClient.h>
#include <TrustedTime.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <mbedtls/platform_util.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <ctime>
#include <memory>
#include <string_view>
#include <vector>

#include "util/TaskWatchdog.h"
#include "util/VaultEdit.h"
#include "util/VaultFiles.h"

namespace livesyncdev {
namespace {

constexpr size_t MAX_PROFILE = 8 * 1024;
constexpr size_t MAX_PENDING = 48 * 1024;           // a Setup URI (32 KB at most) as JSON
constexpr size_t MAX_STATE_FILE = 2 * 1024 * 1024;  // the id->path map of a big vault
// One CouchDB answer (a page of changes, a batch of docs or chunks); lands in PSRAM. The engine
// parses it into a JSON document of about the same size and then decrypts a chunk out of that, so
// the cap is a quarter of the PSRAM; the engine sizes its chunk batches for 1.5 MB.
constexpr size_t MAX_RESPONSE = 2 * 1024 * 1024;
// The answer to a request for ONE chunk (a picture stored as one piece is over 2 MB of JSON) may be
// longer: the engine does not parse it into a document but decrypts and decodes the chunk inside
// the answer's own buffer, so the answer is held once. Up to three quarters of the largest free
// PSRAM block, never under MAX_RESPONSE and never over this (livesync::oneAnswerCap). The buffer
// is taken once at that cap, not at the size the file's record suggests: on a reader three files
// had a piece longer than that guess (3.6, 3.1 and 3.1 MB read when the buffer was full), and a
// buffer that holds 3 MB cannot grow, a second block of its size and more is not there.
constexpr size_t MAX_ONE_CHUNK_RESPONSE = 6 * 1024 * 1024;

size_t oneChunkCap() {
  return livesync::oneAnswerCap(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM), MAX_RESPONSE,
                                MAX_ONE_CHUNK_RESPONSE);
}

// One line with the free memory, at every step of a sync and every connection made or closed: the
// internal heap (the Wi-Fi's and the TLS session's) and the PSRAM (the answers'). `lowest` is
// since boot.
void logMemory(const char* what) {
  LOG_INF("LSY", "MEM %s: internal %u free, lowest %u, largest %u; PSRAM %u free, largest %u", what,
          static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
          static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)),
          static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)),
          static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
          static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)));
}

void wipe(std::string& s) {
  mbedtls_platform_zeroize(s.data(), s.size());
  s.clear();
}

std::string urlEncode(const std::string& s) {
  static constexpr char hexd[] = "0123456789ABCDEF";
  std::string out;
  for (const unsigned char c : s) {
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hexd[c >> 4];
      out += hexd[c & 15];
    }
  }
  return out;
}

// Writes `text` to `path` straight from the std::string (no Arduino String copy).
bool writeText(const std::string& path, const std::string& text) {
  HalFile f;
  if (!Storage.openFileForWrite("LSY", path, f)) return false;
  const bool ok = f.write(text.data(), text.size()) == text.size();
  f.flush();
  f.close();
  return ok;
}

std::string parentOf(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  return slash == std::string::npos || slash == 0 ? std::string("/") : path.substr(0, slash);
}

livesync::Obfuscator obfuscator() {
  livesync::Obfuscator o;
  o.hide = [](const std::string& plain) { return std::string(obfuscation::obfuscateToBase64(plain).c_str()); };
  o.reveal = [](const char* encoded, bool* ok) { return obfuscation::deobfuscateFromBase64(encoded, ok); };
  return o;
}

std::string b64(const uint8_t* data, size_t len) { return livesync::base64Encode(data, len); }

// The file being streamed by Storage::begin/append/commit.
struct Writer {
  HalFile file;
  std::string tmp;
};
Writer writer;

void closeWriter() {
  if (!writer.file) return;
  writer.file.flush();
  writer.file.close();
}

// One TLS session for the whole sync: repeated handshakes fragment the heap.
std::unique_ptr<freeink::SecureHttpClient> session;
livesync::FailureCause failureCause = livesync::FailureCause::None;
bool sessionWorked = false;   // a request of this session was answered
uint32_t connectsLogged = 0;  // connections of this session that have their "connect #N" line
livesync::SecondTry secondTry;
std::string caPem;
livesync::ResponseInfo lastInfo;  // of the last answer, for the engine's error log

}  // namespace

void wipeProfile(Profile& p) {
  wipe(p.password);
  mbedtls_platform_zeroize(p.master, sizeof(p.master));
}

const livesync::ProfileFs& profileFs() {
  static const livesync::ProfileFs fs = [] {
    livesync::ProfileFs f;
    f.exists = [](const std::string& p) { return Storage.exists(p.c_str()); };
    f.readAll = [](const std::string& p, std::string& out) {
      return Storage.readFileToString("LSY", p, MAX_PENDING, out);
    };
    f.writeAll = [](const std::string& p, const std::string& text) {
      Storage.ensureDirectoryExists(parentOf(p).c_str());
      const std::string tmp = p + ".tmp";
      return writeText(tmp, text) && Storage.replaceFile(tmp.c_str(), p.c_str());
    };
    f.remove = [](const std::string& p) { return !Storage.exists(p.c_str()) || Storage.remove(p.c_str()); };
    f.rename = [](const std::string& from, const std::string& to) {
      Storage.ensureDirectoryExists(parentOf(to).c_str());
      return Storage.rename(from.c_str(), to.c_str());
    };
    return f;
  }();
  // Until it is done: a move that failed (a card error) is tried again on the next call, not
  // only after the next boot.
  static bool migrated = false;
  static bool failureLogged = false;
  if (!migrated) {
    migrated = livesync::migrateLegacy(fs);
    if (!migrated && !failureLogged) {
      failureLogged = true;
      LOG_ERR("LSY", "Could not move the old LiveSync profile to profiles/1 (tried again on the next use)");
    }
  }
  return fs;
}

namespace {
std::string stateBaseOf(const std::string& folder) {
  const std::string index = vaultfiles::indexPathFor(std::string(vaultfiles::VAULTS_ROOT) + "/" + folder);
  return index.substr(0, index.find_last_of('/'));
}
}  // namespace

livesync::SlotInfo slotInfo(const int slot, const bool withCanPush) {
  if (!withCanPush) return livesync::slotInfo(profileFs(), slot);
  const livesync::Obfuscator secrets = obfuscator();
  return livesync::slotInfo(profileFs(), slot, &secrets);
}

bool vaultFolderHasFiles(const std::string& folder) {
  if (folder.empty()) return false;
  HalFile dir = Storage.open((std::string(vaultfiles::VAULTS_ROOT) + "/" + folder).c_str());
  if (!dir || !dir.isDirectory()) return false;
  HalFile first = dir.openNextFile();
  const bool any = static_cast<bool>(first);
  if (first) first.close();
  dir.close();
  return any;
}

std::string cardSpelling(const std::string& folder) {
  HalFile root = Storage.open(vaultfiles::VAULTS_ROOT);
  if (!root || !root.isDirectory()) return folder;
  std::string found = folder;
  char name[256];
  for (HalFile entry = root.openNextFile(); entry; entry = root.openNextFile()) {
    if (!entry.isDirectory()) continue;
    name[0] = '\0';
    entry.getName(name, sizeof(name));
    if (name == folder) {  // the exact name is there: nothing to choose
      found = folder;
      break;
    }
    if (livesync::sameFolder(name, folder)) found = name;
  }
  root.close();
  return found;
}

livesync::StateCheck prepareSyncState(const Profile& profile, const std::string& previousIdentity) {
  const livesync::StateCheck check = livesync::prepareSyncState(profileFs(), stateBaseOf(profile.vaultName),
                                                                livesync::identityOf(profile), previousIdentity);
  if (check == livesync::StateCheck::SetAside) {
    LOG_INF("LSY", "The sync state of another vault in %s was moved aside", profile.vaultName.c_str());
  } else if (check == livesync::StateCheck::Failed) {
    LOG_ERR("LSY", "The sync state in %s could not be prepared", profile.vaultName.c_str());
  }
  return check;
}

bool hasProfile(const int slot) {
  profileFs();
  return livesync::validSlot(slot) && Storage.exists(livesync::profileFile(slot).c_str());
}

bool hasProfile() {
  for (int slot = 1; slot <= MAX_PROFILES; ++slot) {
    if (hasProfile(slot)) return true;
  }
  return false;
}

bool load(const int slot, Profile& out) {
  out = Profile{};
  if (!hasProfile(slot)) return false;
  std::string text;
  if (!Storage.readFileToString("LSY", livesync::profileFile(slot), MAX_PROFILE, text)) return false;
  const bool ok = livesync::profileFromJson(text, obfuscator(), out);
  wipe(text);
  return ok;
}

bool save(const int slot, const Profile& p) {
  if (!livesync::validSlot(slot)) return false;
  std::string text = livesync::profileToJson(p, obfuscator());
  const bool ok = profileFs().writeAll(livesync::profileFile(slot), text);
  wipe(text);
  return ok;
}

void forget(const int slot) {
  const auto& fs = profileFs();
  // The folder's sync state stays: it keeps the name of the vault it belongs to, so that another
  // database set up into this folder later never takes over its unsent notes and revisions.
  const livesync::SlotInfo info = livesync::slotInfo(fs, slot);
  if (info.configured) livesync::rememberIdentity(fs, stateBaseOf(info.vault), info.identity);
  livesync::removeSlot(fs, slot);
}

bool profileFromSetup(const std::string& uri, const std::string& passphrase, Profile& out, std::string& e2ee,
                      std::string& why) {
  std::string json;
  // The time-bound form is tried for this week only when the clock is set (after Wi-Fi/NTP).
  const time_t now = time(nullptr);
  const int64_t week = now > 1700000000 ? static_cast<int64_t>(now) * 1000 / 604800000 : -1;
  const livesync::Result r = livesync::decodeSetupUri(uri, passphrase, week, json);
  if (r != livesync::Result::Ok) {
    why = r == livesync::Result::WrongKey ? "Wrong passphrase for this Setup URI."
                                          : "This doesn't look like a LiveSync Setup URI.";
    return false;
  }
  JsonDocument s;
  const bool parsed = deserializeJson(s, json) == DeserializationError::Ok;
  wipe(json);  // held the CouchDB password and the E2EE passphrase
  if (!parsed) {
    why = "The Setup URI's settings could not be read.";
    return false;
  }
  const std::string remote = s["remoteType"] | "";
  if (!remote.empty() && remote != "COUCHDB") {
    why = "Only CouchDB remotes are supported.";
    return false;
  }
  switch (livesync::checkSetupEncryption(s["encrypt"] | false, !s["E2EEAlgorithm"].isNull(),
                                         std::string_view(s["E2EEAlgorithm"] | ""))) {
    case livesync::SetupEncryption::Ok:
      break;
    case livesync::SetupEncryption::EncryptionOff:
      why = "End-to-end encryption is off in this Setup URI. Turn it on (V2) in LiveSync, then copy a new Setup URI.";
      return false;
    case livesync::SetupEncryption::LegacyAlgorithm:
      why = "This vault uses the old V1 encryption. Switch LiveSync to V2 first.";
      return false;
  }
  if (s["enableCompression"] | false) {
    why = "Turn off compression in LiveSync first.";
    return false;
  }
  out = Profile{};
  out.serverUrl = s["couchDB_URI"] | "";
  while (!out.serverUrl.empty() && out.serverUrl.back() == '/') out.serverUrl.pop_back();
  out.user = s["couchDB_USER"] | "";
  out.password = s["couchDB_PASSWORD"] | "";
  out.database = s["couchDB_DBNAME"] | "";
  e2ee = s["passphrase"] | "";
  // The device writes only the id schemes it was tested with: obfuscated paths, case-insensitive
  // names, xxhash64, and either the legacy id derivation (no key, path version 0) or scheme 1
  // (a 64-hex key; path version 0 or 1 = NFC). Anything else is refused.
  const std::string idKey = s["idDerivationKey"] | "";
  const int idVersion = s["idDerivationVersion"] | 0;
  const int pathVersion = s["pathNormalizationVersion"] | 0;
  const bool legacyIds = idKey.empty() && idVersion == 0 && pathVersion == 0;
  const bool v1Ids = idVersion == 1 && livesync::isIdKeyHex(idKey) && (pathVersion == 0 || pathVersion == 1);
  out.pushAllowed = (s["usePathObfuscation"] | false) && (legacyIds || v1Ids) &&
                    !(s["handleFilenameCaseSensitive"] | false) && std::string(s["hashAlg"] | "xxhash64") == "xxhash64";
  if (out.pushAllowed && v1Ids) {
    out.idKey = idKey;
    out.nfcPaths = pathVersion == 1;
  }
  for (JsonPair kv : s.as<JsonObject>()) {  // the parsed copy holds the secrets too
    if (kv.value().is<const char*>()) {
      char* v = const_cast<char*>(kv.value().as<const char*>());
      mbedtls_platform_zeroize(v, strlen(v));
    }
  }
  out.vaultName = out.database;
  if (out.serverUrl.empty() || out.database.empty() || e2ee.empty()) {
    why = "The Setup URI has no server, database or passphrase.";
    return false;
  }
  return true;
}

bool finishSetup(Profile& p, const std::string& e2ee, std::string& why) {
  std::string body;
  const int status = transport(p).request("GET", "_local/obsidian_livesync_sync_parameters", "", body);
  JsonDocument doc;
  if (status != 200 || deserializeJson(doc, body) != DeserializationError::Ok) {
    why = status == 401 || status == 403 ? "The server refused the user name or password."
          : status < 0                   ? "Could not reach the server."
                                         : "The database has no LiveSync encryption settings.";
    return false;
  }
  p.saltB64 = doc["pbkdf2salt"] | "";
  if (p.pushAllowed && !p.idsV1()) {
    p.hashedPass = livesync::hashedPassphrase(e2ee);
    p.passDigest = livesync::passphraseDigest(e2ee);
  }
  std::string salt;
  if (!livesync::base64Decode(p.saltB64, salt) ||
      !livesync::deriveMaster(e2ee, reinterpret_cast<const uint8_t*>(salt.data()), salt.size(), p.master)) {
    why = "The database's encryption salt could not be read.";
    return false;
  }
  return true;
}

livesync::Transport transport(const Profile& p) {
  livesync::Transport t;
  const std::string base = p.serverUrl + "/" + urlEncode(p.database) + "/";
  const std::string userPass = p.user + ":" + p.password;
  const std::string authHeader = "Basic " + b64(reinterpret_cast<const uint8_t*>(userPass.data()), userPass.size());
  const bool check = p.checkCert;
  const auto ask = [base, authHeader, check](const char* method, const std::string& path, const std::string& body,
                                             std::string& response, const bool oneChunk, const size_t expected) {
    if (!session) session.reset(new (std::nothrow) freeink::SecureHttpClient());
    if (!session) return -1;
    auto& http = *session;
    http.setUserAgent("VaultInk");
    if (!check) {
      http.setInsecure();  // encrypted, not checked: the user turned the check off
    } else {
      // Certificate dates need the real time; a cold boot without an RTC reading starts near 1970.
      if (trustedtime::trustedNow() == 0) trustedtime::syncNow(8000);
      // Your own ca.pem replaces the built-in roots; one that can't be read stops the request
      // rather than quietly trusting the public roots instead.
      if (caPem.empty() && Storage.exists(CA_CERT) &&
          (!Storage.readFileToString("LSY", CA_CERT, 16 * 1024, caPem) || caPem.empty())) {
        LOG_ERR("LSY", "%s could not be read", CA_CERT);
        caPem.clear();
        failureCause = livesync::FailureCause::Certificate;
        return -1;
      }
      http.setCACert(caPem.empty() ? ca_bundle::PEM : caPem.c_str());
    }
    http.setTimeout(livesync::BODY_TIMEOUT_MS);
#ifndef SIMULATOR  // the simulator's own HTTP client has the one timeout
    http.setConnectTimeout(livesync::CONNECT_TIMEOUT_MS);
    http.setResponseTimeout(livesync::ANSWER_TIMEOUT_MS);
#endif
    lastInfo = livesync::ResponseInfo{};
    lastInfo.complete = false;
    const auto prepare = [&] {
      if (!http.begin(base + path)) return false;
      http.addHeader("Authorization", authHeader);
      http.addHeader("Accept", "application/json");
      if (!body.empty()) http.addHeader("Content-Type", "application/json");
      return true;
    };
    if (!prepare()) return -1;
    // One line for every connection made, so a log shows which requests shared one and that a
    // closed one was replaced.
    const auto logConnects = [&http, &base] {
#ifndef SIMULATOR  // the simulator's own HTTP client does not count them
      const bool tls = base.rfind("https://", 0) == 0;
      while (connectsLogged < http.connectionsOpened()) {
        ++connectsLogged;  // not inside LOG_INF: a build without logs drops its arguments, and this would never end
        LOG_INF("LSY", "LSY connect #%u (%s)", static_cast<unsigned>(connectsLogged),
                tls ? "new TLS session" : "new connection, no TLS");
        logMemory("connected");
      }
#else
      (void)http;
      (void)base;
#endif
    };
    // Streamed into `response` (capped); every piece and every wait feeds the watchdog, since a
    // slow server can take up to the timeout.
    livesync::CappedRequest limits;
    limits.cap = oneChunk ? oneChunkCap() : MAX_RESPONSE;
    // One chunk: the buffer is taken once at the cap (see MAX_ONE_CHUNK_RESPONSE), whatever the
    // engine expects from the file's record.
    limits.expected = oneChunk ? limits.cap : expected;
    limits.largestFreeBlock = [] { return heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT); };
    limits.tick = [] {
      resetTaskWatchdogIfSubscribed();
      secondTry.piece(lastInfo.received, millis());
    };
    bool stalled = false;
    secondTry.start(millis());
    limits.closed = [&](const bool answerStarted) {
      stalled = secondTry.bodyStalled(answerStarted, millis());
      logConnects();
      if (answerStarted) {
        LOG_ERR("LSY", "%s: closed after an unfinished answer (%u bytes of it read)", method,
                static_cast<unsigned>(lastInfo.received));
      } else {
        LOG_ERR("LSY", "%s: closed after a request with no answer", method);
      }
      logMemory("closed");
    };
    // A request that only reads is sent once more on a new connection before it counts as failed;
    // one that writes (a note going up) is not, since the first try may have reached the database.
    const bool reads = strcmp(method, "GET") == 0 || path.rfind("_all_docs", 0) == 0;
    limits.again = [&](const int failed) {
      bool connectFailed = false;
      int timesWritten = 1;
#ifndef SIMULATOR
      // No connection could be made at all: the next try would only wait as long again.
      connectFailed = failed < 0 && (http.failure() == freeink::SecureHttpClient::Failure::Connect ||
                                     http.failure() == freeink::SecureHttpClient::Failure::Handshake);
      timesWritten = http.requestAttempts();
#endif
      if (!secondTry.allowed(reads, connectFailed, timesWritten, stalled) || !prepare()) return false;
      LOG_ERR("LSY", "%s: asking again on a new connection (the first try ended with %d)", method, failed);
      return true;
    };
    livesync::CappedResult result;
    const int status = livesync::requestCapped(http, method, body, response, limits, lastInfo, result);
    secondTry.done(status);
    logConnects();
#ifndef SIMULATOR  // the simulator's own HTTP client does not report this
    if (status < 0 && !result.tooBig && !result.noMemory) {
      // Where a request with no answer stopped. A body that was not sent whole never reaches a
      // server behind a proxy that waits for all of it; one sent whole and not answered is the
      // server's (or the network's) side.
      using Failure = freeink::SecureHttpClient::Failure;
      const unsigned sent = static_cast<unsigned>(http.requestBodySent());
      const unsigned total = static_cast<unsigned>(http.requestBodyLength());
      switch (http.failure()) {
        case Failure::Connect:
          LOG_ERR("LSY", "%s: could not connect", method);
          break;
        case Failure::Handshake:
          LOG_ERR("LSY", "%s: connected, the TLS handshake failed", method);
          break;
        case Failure::WriteHeaders:
          LOG_ERR("LSY", "%s: the request headers could not be sent; request body: sent 0 of %u bytes", method, total);
          break;
        case Failure::WriteBody:
          LOG_ERR("LSY", "%s request body: sent %u of %u bytes", method, sent, total);
          break;
        case Failure::NoStatusLine:
          LOG_ERR("LSY", "%s: request sent whole (body %u of %u bytes), no answer came back", method, sent, total);
          break;
        case Failure::None:
          break;
      }
      // The Wi-Fi and TLS need the internal memory: how much of it was left when the request failed.
      LOG_ERR("LSY", "%s failed with %u bytes of internal memory free (lowest so far %u)", method,
              static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
              static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)));
    }
#endif
    if (result.tooBig) {
      LOG_ERR("LSY", "Response over %u bytes%s", static_cast<unsigned>(limits.cap),
              oneChunk ? " (one chunk asked for)" : "");
      failureCause = livesync::FailureCause::None;
      return status;
    }
    if (result.noMemory) {
      LOG_ERR("LSY", "No memory for a response (%u bytes read, largest free block %u)",
              static_cast<unsigned>(lastInfo.received),
              static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT)));
      failureCause = livesync::FailureCause::None;
      return status;
    }
#ifndef SIMULATOR
    const bool connectFailed = http.failure() == freeink::SecureHttpClient::Failure::Connect;
    const bool handshakeFailed = http.failure() == freeink::SecureHttpClient::Failure::Handshake;
#else
    const bool connectFailed = false;
    const bool handshakeFailed = status < 0;  // as before: the hint whenever the certificate is checked
#endif
    failureCause =
        livesync::failureCause(status, lastInfo.complete, connectFailed, handshakeFailed, check, sessionWorked);
    if (status >= 0 && lastInfo.complete) sessionWorked = true;
    return status;
  };
  t.request = [ask](const char* method, const std::string& path, const std::string& body, std::string& response) {
    return ask(method, path, body, response, false, 0);
  };
  t.requestOne = [ask](const char* method, const std::string& path, const std::string& body, std::string& response,
                       const size_t expected) { return ask(method, path, body, response, true, expected); };
  t.info = [] { return lastInfo; };
  return t;
}

livesync::FileStore storage() {
  livesync::FileStore s;
  s.exists = [](const std::string& p) { return Storage.exists(p.c_str()); };
  s.readAll = [](const std::string& p, std::string& out) {
    if (!Storage.exists(p.c_str())) return false;
    if (Storage.readFileToString("LSY", p, MAX_STATE_FILE, out)) return true;
    // readFileToString refuses an empty file; an empty map is saved as one.
    HalFile file;
    if (!Storage.openFileForRead("LSY", p, file)) return false;
    out.clear();
    return !file.isDirectory() && file.fileSize() == 0;
  };
  s.writeAll = [](const std::string& p, const std::string& text) {
    Storage.ensureDirectoryExists(parentOf(p).c_str());
    const std::string tmp = p + ".tmp";
    return writeText(tmp, text) && Storage.replaceFile(tmp.c_str(), p.c_str());
  };
  s.begin = [](const std::string& p) {
    if (writer.file) {  // an earlier file was never committed: drop its partial copy
      writer.file.close();
      Storage.remove(writer.tmp.c_str());
    }
    Storage.ensureDirectoryExists(parentOf(p).c_str());
    writer.tmp = p + ".lstmp";
    return Storage.openFileForWrite("LSY", writer.tmp, writer.file);
  };
  s.append = [](const char* bytes, size_t len) { return writer.file.write(bytes, len) == len; };
  s.commit = [](const std::string& p) {
    closeWriter();
    return Storage.replaceFile(writer.tmp.c_str(), p.c_str());
  };
  s.drop = [] {
    closeWriter();
    Storage.remove(writer.tmp.c_str());
  };
  s.same = [](const std::string& p) {
    closeWriter();
    HalFile a, b;
    if (!Storage.openFileForRead("LSY", writer.tmp, a) || !Storage.openFileForRead("LSY", p, b)) return false;
    size_t left = a.fileSize();
    if (b.fileSize() != left) return false;
    char one[256], other[256];
    while (left > 0) {
      const size_t n = std::min(left, sizeof(one));
      if (a.read(one, n) != static_cast<int>(n) || b.read(other, n) != static_cast<int>(n) || memcmp(one, other, n)) {
        return false;
      }
      left -= n;
    }
    return true;
  };
  s.move = [](const std::string& from, const std::string& to) {
    Storage.ensureDirectoryExists(parentOf(to).c_str());
    if (Storage.exists(to.c_str())) Storage.remove(to.c_str());
    return Storage.rename(from.c_str(), to.c_str());
  };
  return s;
}

livesync::SyncOptions options(const Profile& p) {
  livesync::SyncOptions o;
  o.vaultDir = std::string(vaultfiles::VAULTS_ROOT) + "/" + p.vaultName;
  const std::string index = vaultfiles::indexPathFor(o.vaultDir);
  o.stateDir = index.substr(0, index.find_last_of('/')) + "/livesync";
  o.saltB64 = p.saltB64;
  // Notes changed on the device stay; remote changes to them land beside them as conflict copies.
  std::vector<std::string> changed;
  o.localChangesKnown = vaultedit::changedList(o.vaultDir, changed);
  o.locallyChanged = vaultedit::changedLookup(changed);
  const time_t now = static_cast<time_t>(trustedtime::trustedNow());
  char date[16] = "undated";
  if (now > 0) {
    struct tm t;
    localtime_r(&now, &t);
    strftime(date, sizeof(date), "%Y-%m-%d", &t);
  }
  o.conflictDate = date;
  // A conflict copy holds the server's text: it is sent back up too, so Obsidian keeps both.
  const std::string vaultDir = o.vaultDir;
  o.onConflictCopy = [vaultDir](const std::string& rel) { vaultedit::markChanged(vaultDir + "/" + rel); };
  // A log entry holds 255 characters: a longer line goes out in pieces.
  o.logError = [](const std::string& line) {
    for (size_t at = 0; at < line.size(); at += 200) LOG_ERR("LSY", "%s", line.substr(at, 200).c_str());
  };
  o.stage = [](const std::string& stage) { logMemory(stage.c_str()); };
  return o;
}

namespace {
// A state file is replaced by removing it and renaming its new copy: a power cut between the two leaves the copy only.
// With the checkpoint there (saved last) the copy is whole, and it is taken back.
bool recoverState(const std::string& stateDir) {
  if (!Storage.exists((stateDir + "/checkpoint").c_str())) return true;
  // cppcheck-suppress useStlAlgorithm
  for (const char* name : {"/files.tsv", "/revs.tsv", "/skipped.txt"}) {
    const std::string file = stateDir + name, copy = file + ".tmp";
    if (!Storage.exists(file.c_str()) && Storage.exists(copy.c_str()) && !Storage.rename(copy.c_str(), file.c_str())) {
      return false;
    }
  }
  return true;
}

// Puts a note's document on the skip list, which the next pull asks for first: that brings its revision back without
// pulling the whole vault again.
bool askAgain(const livesync::FileStore& fs, const std::string& stateDir, const std::string& path,
              const std::string& id) {
  const std::string file = stateDir + "/" + livesync::SKIPPED_FILE;
  std::string text;
  if (!fs.readAll(file, text) && fs.exists(file)) return false;
  if (text.find("\t" + id + "\n") != std::string::npos) return true;
  if (!text.empty() && text.back() != '\n') text += '\n';
  return fs.writeAll(file, text + path + "\tits revision is missing\t" + id + "\n");
}
}  // namespace

bool pushChanges(Profile& p, PushStats& stats, std::string& error) {
  const auto o = options(p);
  if (!recoverState(o.stateDir)) {
    error = "Could not read the sync state on the SD card.";
    return false;
  }
  if (!p.canPush()) return true;
  std::vector<std::string> changed;
  if (!vaultedit::changedList(o.vaultDir, changed)) {
    error = "Could not read the list of changed notes on the SD card.";
    return false;
  }
  if (changed.empty()) return true;
  const auto deleted = vaultedit::deletedList(o.vaultDir);
  const auto fs = storage();
  // What the last pull saw: id -> path and id -> _rev.
  std::map<std::string, std::string> ids, revs;
  if (!livesync::loadMap(fs, o.stateDir + "/files.tsv", ids) ||
      !livesync::loadMap(fs, o.stateDir + "/revs.tsv", revs)) {
    error = "Could not read the sync state on the SD card.";
    return false;
  }
  // The revisions are gone although there was a sync: sending now would save a list with only the notes sent, and the
  // others could never be sent again. The pull brings them all back first; then the caller sends (as after a conflict).
  const std::string checkpoint = o.stateDir + "/checkpoint";
  if (Storage.exists(checkpoint.c_str()) && !Storage.exists((o.stateDir + "/revs.tsv").c_str())) {
    stats.conflicts += static_cast<int>(changed.size());
    return true;
  }
  const auto net = transport(p);
  if (!livesync::remoteMatches(net, fs, p.master, o, error)) return false;
  const livesync::PushIdentity identity{p.hashedPass, p.passDigest, p.idKey, p.nfcPaths};
  const livesync::RandomFill random = [](uint8_t* out, size_t len) { esp_fill_random(out, len); };
  const time_t now = static_cast<time_t>(trustedtime::trustedNow());
  const int64_t nowMs = now > 0 ? static_cast<int64_t>(now) * 1000 : 0;
  for (const std::string& rel : changed) {
    resetTaskWatchdogIfSubscribed();
    livesync::PushItem item;
    item.path = rel;
    livesync::findKnown(ids, item);
    // A note made here and sent before any pull brought it back has no map entry yet: its id
    // is the one the plugin would give it, and its revision is in revs.tsv already.
    if (item.knownId.empty()) item.knownId = livesync::noteIdFor(identity, rel);
    if (!item.knownId.empty()) {
      const auto it = revs.find(item.knownId);
      if (it != revs.end()) item.knownRev = it->second;
    }
    const std::string full = o.vaultDir + "/" + rel;
    // Only a note deleted on purpose is deleted on the server. One that is missing for another
    // reason (the card, a power cut, a computer) stays on the list and is reported.
    const std::string key = livesync::cardKey(rel);
    const bool markedDeleted = std::any_of(deleted.begin(), deleted.end(),
                                           [&key](const std::string& path) { return livesync::cardKey(path) == key; });
    if (!markedDeleted) vaultedit::recoverTmp(full);
    if (!Storage.exists(full.c_str())) {
      if (!markedDeleted) {
        LOG_ERR("LSY", "%s is not on the card and was not deleted here: not sent", rel.c_str());
        ++stats.skipped;
        continue;
      }
      item.deleted = true;
    }
    if (!item.deleted && !vaultedit::readNote(full, item.content)) {
      ++stats.skipped;  // too big for the device to send (over 256 KB): stays on the list
      continue;
    }
    std::string newId, newRev;
    switch (livesync::pushNote(net, p.master, identity, random, item, nowMs, newId, newRev, error)) {
      case livesync::PushResult::Pushed:
        ++stats.pushed;
        // The new revision is saved before the note leaves the list, so a power cut in between
        // can't leave an old revision for the next edit to build on.
        if (!newRev.empty()) {
          revs[newId] = newRev;
          if (!livesync::saveMap(fs, o.stateDir + "/revs.tsv", revs)) {
            error = "Could not save the sync state on the SD card.";
            return false;
          }
        }
        vaultedit::unmarkChanged(o.vaultDir, rel);
        break;
      case livesync::PushResult::Conflict:
        ++stats.conflicts;  // the pull saves the server's text beside it; the next sync sends ours
        // A note of an earlier sync without its revision (a list damaged as above by an older version).
        if (item.knownRev.empty() && ids.count(item.knownId) && !askAgain(fs, o.stateDir, rel, item.knownId)) {
          error = "Could not save the sync state on the SD card.";
          return false;
        }
        break;
      case livesync::PushResult::Skipped:
        if (!error.empty()) {
          ++stats.skipped;
          error.clear();
        } else {
          vaultedit::unmarkChanged(o.vaultDir, rel);  // nothing to send (gone on both sides)
        }
        break;
      case livesync::PushResult::Failed:
        return false;
    }
  }
  return true;
}

// The companion app drops this tiny file on the card while File Transfer is open (the web server cannot start a sync
// itself: it would restart the device). Leaving File Transfer restarts the reader, and the wake that follows runs the
// sync once, as if it were due.
constexpr char SYNC_REQUEST[] = "/.vaultink/sync-request";

uint8_t autoSyncDue() {
  const bool requested = Storage.exists(SYNC_REQUEST);
  if (requested) Storage.remove(SYNC_REQUEST);
  const int64_t now = trustedtime::trustedNow();
  uint8_t mask = 0;
  for (int slot = 1; slot <= MAX_PROFILES; ++slot) {
    if (!hasProfile(slot)) continue;
    Profile p;
    if (!load(slot, p)) continue;
    const bool due = p.autoHours > 0 && now > 0 && now - p.lastAttempt >= static_cast<int64_t>(p.autoHours) * 3600;
    if (due) {
      p.lastAttempt = now;
      save(slot, p);
    }
    wipeProfile(p);
    if (due || requested) mask |= static_cast<uint8_t>(1u << (slot - 1));
  }
  return mask;
}

bool hasOwnCaCert() { return Storage.exists(CA_CERT); }

livesync::FailureCause lastFailureCause() { return failureCause; }

void clearLastFailure() { failureCause = livesync::FailureCause::None; }

void resetSyncState(const Profile& profile) {
  const auto o = options(profile);
  Storage.remove((o.stateDir + "/checkpoint").c_str());
  Storage.remove((o.stateDir + "/files.tsv").c_str());
  // Without it a note made here before the pull is done can't replace a server note not seen again yet.
  Storage.remove((o.stateDir + "/revs.tsv").c_str());
  Storage.remove(skippedListPath(profile).c_str());  // everything is pulled again anyway
}

std::string skippedListPath(const Profile& profile) { return options(profile).stateDir + "/" + livesync::SKIPPED_FILE; }

void endSession() {
  if (session) session->end();
  session.reset();  // drops the Authorization header and the TLS state with it
  sessionWorked = false;
  connectsLogged = 0;
  secondTry = livesync::SecondTry{};
  caPem.clear();
  logMemory("session ended");
}

}  // namespace livesyncdev
