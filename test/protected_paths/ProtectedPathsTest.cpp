#include <gtest/gtest.h>

#include "network/ProtectedPaths.h"

using protectedpaths::isPluginPath;
using protectedpaths::isSensitivePath;

TEST(ProtectedPaths, CredentialStoresAreSensitive) {
  EXPECT_TRUE(isSensitivePath("/.crosspoint/wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/opds.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/koreader.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/remotes.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/REMOTES.JSON.part"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/wifi.json.tmp"));
  EXPECT_TRUE(isSensitivePath("/.CrossPoint/WIFI.json"));
}

TEST(ProtectedPaths, TokenLcpLiveSyncAndLockPinFilesAreSensitive) {
  for (const char* path :
       {"/.crosspoint/exports.json", "/.crosspoint/translate.json", "/.crosspoint/opds_tokens.json",
        "/.crosspoint/lcp_passphrases.json", "/.crosspoint/lcp_device.json", "/.vaultink/livesync/profile.json",
        "/.vaultink/livesync/profiles", "/.vaultink/livesync/profiles/1.json", "/.vaultink/LiveSync/Profiles/1.json",
        "/.vaultink/livesync/setup-uri.txt", "/.vaultink/lock-pin.txt", "/.vaultink/livesync/PROFIL~1/1.json",
        "/.vaultink/livesync/PROFIL~1.JSO", "/.vaultink/livesync/SETUP-~1.TXT", "/.VaultInk/LIVESYNC/PROFIL~1/1.json",
        "/.vaultink/LIVESY~1/profiles/1.json", "/.vaultink/LOCK-P~1.TXT"}) {
    EXPECT_TRUE(isSensitivePath(path)) << path;
    EXPECT_FALSE(isPluginPath(path)) << path;
  }
}

TEST(ProtectedPaths, OtherVaultInkFilesStayReachable) {
  for (const char* path :
       {"/.vaultink/sync-request", "/.vaultink/phone-text.txt", "/.vaultink/livesync/ca.pem",
        "/.vaultink/Notes/livesync/skipped.txt", "/.vaultink/Notes/IMG~1.JPG", "/.vaultink/battery-log.tsv"}) {
    EXPECT_FALSE(isSensitivePath(path)) << path;
  }
}

TEST(ProtectedPaths, SpellingVariantsCannotDodgeTheMatch) {
  EXPECT_TRUE(isSensitivePath("/.crosspoint/./wifi.json"));
  EXPECT_TRUE(isSensitivePath("//.crosspoint//wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/plugins/../wifi.json"));
  EXPECT_TRUE(isSensitivePath(".crosspoint/opds.json"));
}

TEST(ProtectedPaths, NamesSdFatWouldTrimOrAliasStillMatch) {
  EXPECT_TRUE(isSensitivePath("/.crosspoint/wifi.json."));
  EXPECT_TRUE(isSensitivePath("/.crosspoint./wifi.json"));
  EXPECT_TRUE(isSensitivePath("/ .crosspoint/ wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint ./opds.json"));
  EXPECT_TRUE(isSensitivePath("/CROSSP~1/wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/WIFI~1.JSO"));
  EXPECT_TRUE(isSensitivePath("/CROSSP~1/WIFI~1.JSO"));
  EXPECT_TRUE(isSensitivePath("/CROSSP~1"));                 // WebDAV PROPFIND would list the stores
  EXPECT_FALSE(isSensitivePath("/Books/Photos/IMG~1.JPG"));  // too deep to reach a store
  EXPECT_FALSE(isSensitivePath("/Books/a~b.epub"));
}

TEST(ProtectedPaths, EverythingElseStaysReachable) {
  EXPECT_FALSE(isSensitivePath("/.crosspoint/settings.json"));
  EXPECT_FALSE(isSensitivePath("/.crosspoint/library.idx"));
  EXPECT_FALSE(isSensitivePath("/.crosspoint/month-wallpaper.json"));
  EXPECT_FALSE(isSensitivePath("/.fonts/Noto/Noto_14.cpfont"));
  EXPECT_FALSE(isSensitivePath("/Books/wifi.json"));
}

TEST(ProtectedPaths, PluginPathRules) {
  EXPECT_FALSE(isPluginPath("/.crosspoint/plugins/../wifi.json"));
  EXPECT_FALSE(isPluginPath("/.crosspoint/./koreader.json"));
  EXPECT_FALSE(isPluginPath("relative/path"));
  EXPECT_FALSE(isPluginPath("/"));
  EXPECT_TRUE(isPluginPath("/.crosspoint/month-wallpaper.json"));
  EXPECT_TRUE(isPluginPath("/Books/new.epub"));
}

TEST(ProtectedPaths, TheDeviceFoldersTakeNoFileFromAServer) {
  using protectedpaths::isInDeviceFolder;
  EXPECT_TRUE(isInDeviceFolder("/.crosspoint/settings.json"));
  EXPECT_TRUE(isInDeviceFolder("/.CrossPoint/state.json"));
  EXPECT_TRUE(isInDeviceFolder("/.crosspoint"));
  EXPECT_TRUE(isInDeviceFolder("/.vaultink/battery-log.tsv"));
  EXPECT_TRUE(isInDeviceFolder("/CROSSP~1/settings.json"));  // the 8.3 alias of .crosspoint
  EXPECT_FALSE(isInDeviceFolder("/books/a.epub"));
  EXPECT_FALSE(isInDeviceFolder("/.crosspointer/a"));  // another folder that only starts the same
  EXPECT_FALSE(isInDeviceFolder("/"));
}
