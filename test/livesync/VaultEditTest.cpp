#include <HalStorage.h>
#include <gtest/gtest.h>

#include "ClippingStore.h"
#include "util/BookmarkFile.h"
#include "util/VaultEdit.h"

// The lists of local changes and deletes (src/util/VaultEdit) over a card that ignores case.
namespace {
using vaultedit::Result;
const std::string V = "/Vaults/V/";
const std::string CHANGED = "/.vaultink/1/changed.txt";
const std::string DELETED = "/.vaultink/1/deleted.txt";

struct VaultEdit : ::testing::Test {
  void SetUp() override { card::reset(); }
  static std::string list(const std::string& path) { return card::files.count(path) ? card::files[path] : ""; }
};
}  // namespace

TEST_F(VaultEdit, OnlyADeleteOnPurposeIsMarkedDeleted) {
  card::files[V + "A.md"] = "a";
  card::files[V + "B.md"] = "b";
  ASSERT_TRUE(vaultedit::markChanged(V + "A.md"));
  ASSERT_EQ(vaultedit::trashNote(V + "B.md"), Result::Ok);
  EXPECT_EQ(list(CHANGED), "A.md\nB.md\n");
  EXPECT_EQ(list(DELETED), "B.md\n");
  EXPECT_EQ(list(V + ".trash/B.md"), "b");
  // Made again under the same name: no longer deleted.
  std::string path;
  ASSERT_EQ(vaultedit::createNote("/Vaults/V", "b", path), Result::Ok);
  EXPECT_TRUE(vaultedit::deletedList("/Vaults/V").empty());
  // Sent: off both lists.
  ASSERT_TRUE(vaultedit::markDeleted(V + "A.md"));
  ASSERT_TRUE(vaultedit::unmarkChanged("/Vaults/V", "A.md"));
  EXPECT_EQ(list(CHANGED), "B.md\nb.md\n");
  EXPECT_TRUE(vaultedit::deletedList("/Vaults/V").empty());
}

TEST_F(VaultEdit, DeleteThatFailsLeavesNoMark) {
  card::files[V + "A.md"] = "a";
  card::failRenameTo = V + ".trash/A.md";
  EXPECT_EQ(vaultedit::trashNote(V + "A.md"), Result::Failed);
  EXPECT_TRUE(vaultedit::deletedList("/Vaults/V").empty());
  EXPECT_EQ(list(V + "A.md"), "a");
}

TEST_F(VaultEdit, ExternalChanges) {
  vaultedit::noteExternalDelete(V + "Old.md");
  vaultedit::noteExternalChange(V + "New.canvas");
  vaultedit::noteExternalChange(V + "Picture.png");
  vaultedit::noteExternalDelete("/Books/Note.md");
  EXPECT_EQ(list(CHANGED), "Old.md\nNew.canvas\n");
  EXPECT_EQ(list(DELETED), "Old.md\n");
  // A rename that only changes the case: the file is there under its new name.
  vaultedit::noteExternalDelete(V + "οδός.md");
  vaultedit::noteExternalChange(V + "Οδός.md");
  EXPECT_EQ(list(DELETED), "Old.md\n");
}

TEST_F(VaultEdit, ExternalChangesInAnotherSpelling) {
  card::files[V + "Note.md"] = "n";
  vaultedit::noteExternalDelete("/vaults/v/Note.MD");
  EXPECT_EQ(list(CHANGED), "Note.MD\n");
  EXPECT_EQ(list(DELETED), "Note.MD\n");
}

TEST_F(VaultEdit, FileBrowserRemovesAndMovesOnlyRecordNotesNotSentYet) {
  for (const char* rel : {"In/A.md", "In/B.md", "Inside.md", "C.md"}) card::files[V + rel] = "x";
  for (const char* rel : {"In/A.md", "Inside.md", "C.md"}) ASSERT_TRUE(vaultedit::markChanged(V + rel));
  vaultedit::noteTreeMoved("/Vaults/V/In", "/Vaults/V/Out");
  EXPECT_EQ(list(DELETED), "In/A.md\n");
  EXPECT_EQ(list(CHANGED), "In/A.md\nInside.md\nC.md\nOut/A.md\n");
  vaultedit::noteTreeRemoved("/Vaults/V/C.md");
  EXPECT_EQ(list(DELETED), "In/A.md\nC.md\n");
  // Out of the vault: only gone from it.
  vaultedit::noteTreeMoved("/Vaults/V/Inside.md", "/Books/Inside.md");
  EXPECT_EQ(list(DELETED), "In/A.md\nC.md\nInside.md\n");
  // The whole vault folder is no wish to delete its notes on the server.
  vaultedit::noteTreeRemoved("/Vaults/V");
  EXPECT_EQ(list(DELETED), "In/A.md\nC.md\nInside.md\n");
}

TEST_F(VaultEdit, RenameThatFailsForgetsTheNewName) {
  card::files[V + "A.md"] = "a";
  card::failRenameTo = V + "B.md";
  std::string path;
  EXPECT_EQ(vaultedit::renameNote(V + "A.md", "B", path), Result::Failed);
  EXPECT_EQ(list(CHANGED), "A.md\n");
  EXPECT_TRUE(vaultedit::deletedList("/Vaults/V").empty());
}

TEST_F(VaultEdit, RenameMovesHighlightsAndBookmarks) {
  card::files[V + "A.md"] = "a";
  card::files[ClippingStore::fileOf(V + "A.md")] = "clips";
  card::files[BookmarkFile::fileOf(V + "A.md")] = "marks";
  std::string path;
  ASSERT_EQ(vaultedit::renameNote(V + "A.md", "B", path), Result::Ok);
  EXPECT_EQ(list(V + "B.md"), "a");
  EXPECT_EQ(list(ClippingStore::fileOf(V + "B.md")), "clips");
  EXPECT_EQ(list(BookmarkFile::fileOf(V + "B.md")), "marks");
  EXPECT_EQ(list(CHANGED), "A.md\nB.md\n");
  EXPECT_EQ(list(DELETED), "A.md\n");
  // Only the case: nothing is deleted, and both files stay with the note.
  ASSERT_EQ(vaultedit::renameNote(V + "B.md", "b", path), Result::Ok);
  EXPECT_EQ(list(V + "b.md"), "a");
  EXPECT_EQ(list(ClippingStore::fileOf(V + "b.md")), "clips");
  EXPECT_TRUE(Storage.exists(BookmarkFile::fileOf(V + "b.md").c_str()));
  EXPECT_EQ(list(DELETED), "A.md\n");
}

TEST_F(VaultEdit, RenameWithHighlightsOfAnEarlierNoteInTheWay) {
  card::files[V + "A.md"] = "a";
  card::files[ClippingStore::fileOf(V + "B.md")] = "earlier";
  std::string path;
  EXPECT_EQ(vaultedit::renameNote(V + "A.md", "B", path), Result::Ok);
  EXPECT_EQ(list(V + "B.md"), "a");
}

TEST_F(VaultEdit, RenameInCaseOnlyAndToATakenName) {
  card::files[V + "οδός.md"] = "a";
  card::files[V + "B.md"] = "b";
  std::string path;
  EXPECT_EQ(vaultedit::renameNote(V + "οδός.md", "b", path), Result::Exists);
  EXPECT_EQ(list(CHANGED), "");  // refused: nothing changed
  ASSERT_EQ(vaultedit::renameNote(V + "οδός.md", "Οδός", path), Result::Ok);
  EXPECT_EQ(card::files.count(V + "Οδός.md"), 1u);
  EXPECT_EQ(list(DELETED), "");
}

TEST_F(VaultEdit, RecoversACutSaveAndACutRename) {
  card::files[V + "A.md.tmp"] = "new text";
  vaultedit::recoverTmp(V + "A.md");
  EXPECT_EQ(list(V + "A.md"), "new text");
  card::files[V + "A.md.tmp"] = "half";
  vaultedit::recoverTmp(V + "A.md");
  EXPECT_EQ(list(V + "A.md"), "new text");
  EXPECT_EQ(card::files.count(V + "A.md.tmp"), 0u);
  card::files[V + "b.md.renaming"] = "b";
  vaultedit::recoverTmp(V + "b.md");
  EXPECT_EQ(list(V + "b.md"), "b");
}

TEST_F(VaultEdit, SaveWhoseRenameFailsKeepsTheOnlyCopy) {
  card::files[V + "A.md"] = "old";
  card::failRenameTo = V + "A.md";
  EXPECT_EQ(vaultedit::saveNote(V + "A.md", "new", vaultedit::contentHash("old"), 3), Result::Failed);
  EXPECT_EQ(list(V + "A.md.tmp"), "new");
  card::failRenameTo.clear();
  vaultedit::recoverTmp(V + "A.md");
  EXPECT_EQ(list(V + "A.md"), "new");
}

TEST_F(VaultEdit, ListsThatCannotBeReadAreNotTakenAsEmpty) {
  std::vector<std::string> paths;
  EXPECT_TRUE(vaultedit::changedList("/Vaults/V", paths));  // missing
  card::files[CHANGED] = "";
  EXPECT_TRUE(vaultedit::changedList("/Vaults/V", paths));  // empty
  EXPECT_TRUE(paths.empty());
  card::files[CHANGED] = "A.md\n";
  card::unreadable = CHANGED;
  EXPECT_FALSE(vaultedit::changedList("/Vaults/V", paths));
  EXPECT_FALSE(vaultedit::markChanged(V + "B.md"));
  EXPECT_FALSE(vaultedit::unmarkChanged("/Vaults/V", "A.md"));
  EXPECT_EQ(list(CHANGED), "A.md\n");
  // Cut off between the remove and the rename: the temp file is the list.
  card::reset();
  card::files[CHANGED + ".tmp"] = "A.md\n";
  ASSERT_TRUE(vaultedit::changedList("/Vaults/V", paths));
  EXPECT_EQ(paths, std::vector<std::string>{"A.md"});
}

TEST_F(VaultEdit, LookupComparesAsTheCardDoes) {
  const auto changed = vaultedit::changedLookup({"Notes/οδός.md", "Dr/x.md"});
  EXPECT_TRUE(changed("notes/Οδός.md"));
  EXPECT_TRUE(changed("Dr./x.md"));
  EXPECT_FALSE(changed("Dr/y.md"));
  EXPECT_FALSE(vaultedit::changedLookup({}));
}

TEST_F(VaultEdit, SettingTheListsAside) {
  EXPECT_TRUE(vaultedit::setChangesAside("/Vaults/V"));
  card::files[CHANGED] = "A.md\nB.md\n";
  card::files[DELETED] = "B.md\n";
  card::failRenameTo = CHANGED + ".old";
  EXPECT_FALSE(vaultedit::setChangesAside("/Vaults/V"));
  EXPECT_EQ(list(CHANGED), "A.md\nB.md\n");
  card::failRenameTo.clear();
  card::files[CHANGED + ".old"] = "earlier\n";
  EXPECT_TRUE(vaultedit::setChangesAside("/Vaults/V"));
  EXPECT_EQ(list(CHANGED + ".old"), "A.md\nB.md\n");
  EXPECT_EQ(card::files.count(CHANGED) + card::files.count(DELETED), 0u);
}
