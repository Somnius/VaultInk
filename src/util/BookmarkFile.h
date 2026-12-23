#pragma once
#include <string>
#include <vector>

#include "../BookmarkEntry.h"

// Per-book bookmark persistence. Takes the book's path; bookmark-file path
// derivation (BookmarkUtil) and directory creation are hidden inside.
namespace BookmarkFile {

// Loads the bookmarks for bookPath. The vector is cleared first. No bookmark
// file is an empty list and true. False: there is a file and it could not be
// read (low memory, a card error), so saving over it would lose its bookmarks.
// A damaged file (cut short) is renamed to .bad and counts as no file.
bool load(const std::string& bookPath, std::vector<BookmarkEntry>& bookmarks);

// Saves the bookmarks for bookPath, creating the bookmarks directory as needed.
bool save(const std::string& bookPath, const std::vector<BookmarkEntry>& bookmarks);

// Moves the bookmarks along with a book, before or after the book itself. Those a deleted book left at the new path
// are dropped. They stay behind when another book there (same name, other extension) uses the file. newFolder: the
// book's whole folder moved. False only when a rename failed.
bool moveFor(const std::string& oldBookPath, const std::string& newBookPath, bool& moved, bool newFolder = false);

// Deletes the bookmarks of a deleted book, unless another book of the same name uses them.
void removeFor(const std::string& bookPath);

}  // namespace BookmarkFile
