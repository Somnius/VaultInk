#include <HalStorage.h>
#include <gtest/gtest.h>

#include "util/BookCacheUtils.h"
#include "util/BookmarkFile.h"
#include "util/BookmarkUtil.h"

namespace {

class BookmarkFileTest : public ::testing::Test {
 protected:
  void SetUp() override {
    Storage.card.clear();
    String::maxBlock = SIZE_MAX;
    for (const char* dir : {"/", "/Books", "/Inbox"}) Storage.mkdir(dir);
  }
  void TearDown() override { String::maxBlock = SIZE_MAX; }

  static void book(const std::string& path) { Storage.card[path].bytes = "book"; }

  static std::vector<BookmarkEntry> marks(const size_t count, const std::string& summary = "words of the page") {
    BookmarkEntry entry;
    entry.xpath = "/body/DocFragment[7]/body/p[12]/text().0";
    entry.summary = summary;
    return std::vector<BookmarkEntry>(count, entry);
  }
  static void mark(const std::string& path, const std::string& summary) {
    ASSERT_TRUE(BookmarkFile::save(path, marks(1, summary)));
  }
  static std::string summaryOf(const std::string& path) {
    std::vector<BookmarkEntry> loaded;
    EXPECT_TRUE(BookmarkFile::load(path, loaded));
    return loaded.empty() ? "" : loaded.front().summary;
  }
  static std::string& fileOf(const std::string& path) {
    return Storage.card.at(BookmarkUtil::getBookmarkPath(path)).bytes;
  }
};

TEST_F(BookmarkFileTest, NoFileIsAnEmptyListThatMayBeSaved) {
  std::vector<BookmarkEntry> loaded = marks(1);
  EXPECT_TRUE(BookmarkFile::load("/Books/A.epub", loaded));
  EXPECT_TRUE(loaded.empty());
}

TEST_F(BookmarkFileTest, SaveThatRunsOutOfMemoryKeepsTheOldFile) {
  ASSERT_TRUE(BookmarkFile::save("/Books/A.epub", marks(60)));
  const std::string before = fileOf("/Books/A.epub");
  ASSERT_GT(before.size(), 4096u);
  String::maxBlock = 4096;
  EXPECT_FALSE(BookmarkFile::save("/Books/A.epub", marks(61)));
  EXPECT_EQ(fileOf("/Books/A.epub"), before);
}

TEST_F(BookmarkFileTest, SaveTooLongToReadBackKeepsTheOldFile) {
  mark("/Books/A.epub", "first");
  EXPECT_FALSE(BookmarkFile::save("/Books/A.epub", marks(1000)));
  EXPECT_EQ(summaryOf("/Books/A.epub"), "first");
}

TEST_F(BookmarkFileTest, GoodFileThatCannotBeReadIsReportedAndKept) {
  ASSERT_TRUE(BookmarkFile::save("/Books/A.epub", marks(60)));
  std::vector<BookmarkEntry> loaded;
  String::maxBlock = 4096;
  EXPECT_FALSE(BookmarkFile::load("/Books/A.epub", loaded));
  String::maxBlock = SIZE_MAX;
  EXPECT_TRUE(BookmarkFile::load("/Books/A.epub", loaded));
  EXPECT_EQ(loaded.size(), 60u);
}

TEST_F(BookmarkFileTest, CutFileIsSetAside) {
  ASSERT_TRUE(BookmarkFile::save("/Books/A.epub", marks(3)));
  std::string& file = fileOf("/Books/A.epub");
  file.resize(file.size() - 40);
  std::vector<BookmarkEntry> loaded;
  EXPECT_TRUE(BookmarkFile::load("/Books/A.epub", loaded));
  EXPECT_TRUE(loaded.empty());
  EXPECT_FALSE(Storage.exists("/.crosspoint/bookmarks/Books_A.json"));
  EXPECT_TRUE(Storage.exists("/.crosspoint/bookmarks/Books_A.json.bad"));
}

TEST_F(BookmarkFileTest, DeletingABookDeletesItsBookmarks) {
  book("/Books/A.epub");
  mark("/Books/A.epub", "old");
  EXPECT_TRUE(removeBookFile("/Books/A.epub"));
  EXPECT_FALSE(Storage.exists("/.crosspoint/bookmarks/Books_A.json"));
}

TEST_F(BookmarkFileTest, DeletingABookKeepsBookmarksItShares) {
  book("/Books/A.epub");
  book("/Books/a.MD");
  mark("/Books/a.MD", "shared");
  EXPECT_TRUE(removeBookFile("/Books/A.epub"));
  EXPECT_EQ(summaryOf("/Books/a.MD"), "shared");
}

TEST_F(BookmarkFileTest, MoveReplacesBookmarksADeletedBookLeft) {
  mark("/Books/A.epub", "left over");
  book("/Inbox/A.epub");
  mark("/Inbox/A.epub", "mine");
  EXPECT_TRUE(moveBookWithState("/Inbox/A.epub", "/Books/A.epub"));
  EXPECT_EQ(summaryOf("/Books/A.epub"), "mine");
  EXPECT_FALSE(Storage.exists("/.crosspoint/bookmarks/Inbox_A.json"));
  EXPECT_FALSE(Storage.exists("/.crosspoint/bookmarks/Books_A.json.old"));
}

TEST_F(BookmarkFileTest, MoveOfAnUnmarkedBookDoesNotPickUpOldBookmarks) {
  mark("/Books/A.epub", "left over");
  book("/Inbox/A.epub");
  EXPECT_TRUE(moveBookWithState("/Inbox/A.epub", "/Books/A.epub"));
  EXPECT_EQ(summaryOf("/Books/A.epub"), "");
}

TEST_F(BookmarkFileTest, MoveNextToABookOfTheSameNameKeepsThatBooksBookmarks) {
  book("/Books/A.md");
  mark("/Books/A.md", "theirs");
  book("/Inbox/A.epub");
  mark("/Inbox/A.epub", "mine");
  EXPECT_TRUE(moveBookWithState("/Inbox/A.epub", "/Books/A.epub"));
  EXPECT_EQ(summaryOf("/Books/A.md"), "theirs");
}

TEST_F(BookmarkFileTest, RenameOfTheExtensionKeepsTheBookmarks) {
  book("/Books/notes.txt");
  mark("/Books/notes.txt", "mine");
  EXPECT_TRUE(moveBookWithState("/Books/notes.txt", "/Books/notes.md"));
  EXPECT_EQ(summaryOf("/Books/notes.md"), "mine");
  // The same with a change of case: both names are one bookmark file on the card.
  EXPECT_TRUE(moveBookWithState("/Books/notes.md", "/Books/Notes.txt"));
  EXPECT_EQ(summaryOf("/Books/Notes.txt"), "mine");
}

TEST_F(BookmarkFileTest, FailedMoveLeavesTheBookmarks) {
  mark("/Inbox/A.epub", "mine");  // no such book: the file's own rename fails
  mark("/Books/A.epub", "theirs");
  EXPECT_FALSE(moveBookWithState("/Inbox/A.epub", "/Books/A.epub"));
  EXPECT_EQ(summaryOf("/Inbox/A.epub"), "mine");
  EXPECT_EQ(summaryOf("/Books/A.epub"), "theirs");
}

TEST_F(BookmarkFileTest, FolderMoveCarriesBookmarksOverStaleOnes) {
  book("/Inbox/A.epub");
  book("/Inbox/A.md");
  mark("/Inbox/A.epub", "shared");
  mark("/New/A.epub", "left over");
  EXPECT_TRUE(moveBookWithState("/Inbox", "/New"));
  EXPECT_EQ(summaryOf("/New/A.epub"), "shared");
  EXPECT_EQ(summaryOf("/New/A.md"), "shared");
}

TEST_F(BookmarkFileTest, ABookElsewhereWithTheSameFileNameKeepsItsBookmarks) {
  Storage.mkdir("/Books/Tolkien");
  book("/Books/Tolkien_Hobbit.epub");
  mark("/Books/Tolkien_Hobbit.epub", "theirs");
  book("/Books/Tolkien/Hobbit.epub");
  EXPECT_TRUE(removeBookFile("/Books/Tolkien/Hobbit.epub"));
  EXPECT_EQ(summaryOf("/Books/Tolkien_Hobbit.epub"), "theirs");
  // The same for a book, and for a folder, that is moved there.
  book("/Inbox/Hobbit.epub");
  EXPECT_TRUE(moveBookWithState("/Inbox/Hobbit.epub", "/Books/Tolkien/Hobbit.epub"));
  EXPECT_EQ(summaryOf("/Books/Tolkien_Hobbit.epub"), "theirs");
  mark("/Inbox/Hobbit.epub", "mine");
  book("/Inbox/Hobbit.epub");
  Storage.card.erase("/Books/Tolkien/Hobbit.epub");
  Storage.card.erase("/Books/Tolkien");
  EXPECT_TRUE(moveBookWithState("/Inbox", "/Books/Tolkien"));
  EXPECT_EQ(summaryOf("/Books/Tolkien_Hobbit.epub"), "theirs");
  // The last book of that name takes its bookmarks along.
  EXPECT_TRUE(removeBookFile("/Books/Tolkien/Hobbit.epub"));
  EXPECT_TRUE(removeBookFile("/Books/Tolkien_Hobbit.epub"));
  EXPECT_FALSE(Storage.exists("/.crosspoint/bookmarks/Books_Tolkien_Hobbit.json"));
}

TEST_F(BookmarkFileTest, FinishedBookIsMovedBeforeItsBookmarks) {
  book("/read/A.epub");
  Storage.mkdir("/read");
  mark("/Books/A.epub", "mine");
  mark("/read/A.epub", "left over");
  bool moved = false;
  EXPECT_TRUE(BookmarkFile::moveFor("/Books/A.epub", "/read/A.epub", moved));
  EXPECT_TRUE(moved);
  EXPECT_EQ(summaryOf("/read/A.epub"), "mine");
}

}  // namespace
