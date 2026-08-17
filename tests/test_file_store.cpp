// The store that keeps the records in a file. Every test here works inside a
// temporary folder of its own, so none of them can touch a real data file.

#include <filesystem>
#include <string>

#include "TestFramework.h"
#include "TestSupport.h"
#include "domain/Errors.h"
#include "storage/FileRecordStore.h"

using rms::Book;
using rms::DuplicateRecordError;
using rms::FileRecordStore;
using rms::RecordNotFoundError;
using testing::makeBook;
using testing::TempDir;

TEST(FileStore, makesTheFileAndTheFolderWhenTheyAreNotThere) {
    const TempDir temporary;
    const std::filesystem::path path = temporary.file("nested/deeper/records.rms");
    const FileRecordStore store(path);
    CHECK(std::filesystem::exists(path));
    CHECK_EQ(store.count(), static_cast<std::size_t>(0));
}

TEST(FileStore, startsEmpty) {
    const TempDir temporary;
    const FileRecordStore store(temporary.file("records.rms"));
    CHECK(store.empty());
    CHECK_EQ(store.all().size(), static_cast<std::size_t>(0));
}

// --- adding ------------------------------------------------------------------

TEST(FileStore, addsARecordAndReadsItBack) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(Book(1, "Dune", "Frank Herbert", 1965, "Science fiction", true));

    const std::vector<Book> books = store.all();
    CHECK_EQ(books.size(), static_cast<std::size_t>(1));
    CHECK_EQ(books[0].title(), std::string("Dune"));
    CHECK_EQ(books[0].author(), std::string("Frank Herbert"));
}

TEST(FileStore, keepsTheOrderTheRecordsWereAddedIn) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(5, "Fifth"));
    store.add(makeBook(2, "Second"));
    store.add(makeBook(9, "Ninth"));

    const std::vector<Book> books = store.all();
    CHECK_EQ(books[0].id(), 5);
    CHECK_EQ(books[1].id(), 2);
    CHECK_EQ(books[2].id(), 9);
}

TEST(FileStore, refusesAnIdThatIsAlreadyThere) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1));
    CHECK_THROWS(DuplicateRecordError, store.add(makeBook(1, "A Different Title")));
    CHECK_EQ(store.count(), static_cast<std::size_t>(1));
}

TEST(FileStore, writesTheRecordsWhereAnotherStoreCanReadThem) {
    // The file is the truth, not anything held in memory: a second store built
    // over the same path sees everything the first one wrote.
    const TempDir temporary;
    const std::filesystem::path path = temporary.file("records.rms");
    {
        FileRecordStore first(path);
        first.add(makeBook(1, "Dune"));
    }
    const FileRecordStore second(path);
    CHECK_EQ(second.count(), static_cast<std::size_t>(1));
    CHECK_EQ(second.findById(1)->title(), std::string("Dune"));
}

// --- searching ---------------------------------------------------------------

TEST(FileStore, findsARecordByItsId) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1, "Dune"));
    store.add(makeBook(2, "Neuromancer"));

    CHECK(store.findById(2).has_value());
    CHECK_EQ(store.findById(2)->title(), std::string("Neuromancer"));
}

TEST(FileStore, findsNothingWhenThereIsNoSuchId) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1));
    CHECK(!store.findById(99).has_value());
}

// --- updating ----------------------------------------------------------------

TEST(FileStore, updatesARecordInItsPlace) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1, "First"));
    store.add(makeBook(2, "Second"));
    store.add(makeBook(3, "Third"));

    store.update(makeBook(2, "Second, changed"));

    const std::vector<Book> books = store.all();
    CHECK_EQ(books.size(), static_cast<std::size_t>(3));
    // Still the middle one: updating must not shuffle the file about.
    CHECK_EQ(books[1].id(), 2);
    CHECK_EQ(books[1].title(), std::string("Second, changed"));
    CHECK_EQ(books[0].title(), std::string("First"));
    CHECK_EQ(books[2].title(), std::string("Third"));
}

TEST(FileStore, refusesToUpdateARecordThatIsNotThere) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1));
    CHECK_THROWS(RecordNotFoundError, store.update(makeBook(99)));
}

TEST(FileStore, updatingChangesEveryFieldButTheId) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(Book(1, "Old", "Old Author", 1990, "Old genre", true));
    store.update(Book(1, "New", "New Author", 2001, "New genre", false));

    const Book changed = *store.findById(1);
    CHECK_EQ(changed.title(), std::string("New"));
    CHECK_EQ(changed.author(), std::string("New Author"));
    CHECK_EQ(changed.year(), 2001);
    CHECK_EQ(changed.genre(), std::string("New genre"));
    CHECK_EQ(changed.available(), false);
}

// --- deleting ----------------------------------------------------------------

TEST(FileStore, deletesARecord) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1, "First"));
    store.add(makeBook(2, "Second"));

    store.remove(1);

    CHECK_EQ(store.count(), static_cast<std::size_t>(1));
    CHECK(!store.findById(1).has_value());
    CHECK(store.findById(2).has_value());
}

TEST(FileStore, refusesToDeleteARecordThatIsNotThere) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    CHECK_THROWS(RecordNotFoundError, store.remove(1));
}

TEST(FileStore, letsTheIdBeUsedAgainAfterTheRecordIsDeleted) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1, "First"));
    store.remove(1);
    CHECK_NO_THROW(store.add(makeBook(1, "A new first")));
    CHECK_EQ(store.findById(1)->title(), std::string("A new first"));
}

// --- the file on the disk ----------------------------------------------------

TEST(FileStore, putsTheHeaderAtTheTopOfTheFile) {
    const TempDir temporary;
    const FileRecordStore store(temporary.file("records.rms"));
    CHECK(temporary.readFile("records.rms").find("Record Management System") !=
          std::string::npos);
}

TEST(FileStore, leavesNoTemporaryFileBehindAfterAWrite) {
    const TempDir temporary;
    FileRecordStore store(temporary.file("records.rms"));
    store.add(makeBook(1));
    store.update(makeBook(1, "Changed"));
    store.remove(1);
    CHECK(!std::filesystem::exists(temporary.file("records.rms.tmp")));
}

TEST(FileStore, readsAFileWrittenOnAnotherKindOfMachine) {
    // A file written on Windows, read on Linux: every line ends in CR LF.
    const TempDir temporary;
    temporary.writeFile("records.rms",
                        "# Record Management System data file - format 1\r\n"
                        "1|Dune|Frank Herbert|1965|Science fiction|1\r\n");
    const FileRecordStore store(temporary.file("records.rms"));
    CHECK_EQ(store.count(), static_cast<std::size_t>(1));
    CHECK_EQ(store.findById(1)->genre(), std::string("Science fiction"));
}

TEST(FileStore, skipsCommentsAndEmptyLines) {
    const TempDir temporary;
    temporary.writeFile("records.rms",
                        "# a comment\n"
                        "\n"
                        "1|Dune|Frank Herbert|1965|Science fiction|1\n"
                        "\n"
                        "# another comment\n");
    const FileRecordStore store(temporary.file("records.rms"));
    CHECK_EQ(store.count(), static_cast<std::size_t>(1));
}

// --- a damaged file ----------------------------------------------------------

TEST(FileStore, skipsADamagedLineAndKeepsTheRest) {
    const TempDir temporary;
    temporary.writeFile("records.rms",
                        "# Record Management System data file - format 1\n"
                        "1|Dune|Frank Herbert|1965|Science fiction|1\n"
                        "this line is nonsense\n"
                        "3|Neuromancer|William Gibson|1984|Cyberpunk|1\n");
    const FileRecordStore store(temporary.file("records.rms"));

    const FileRecordStore::LoadResult loaded = store.load();
    CHECK_EQ(loaded.records.size(), static_cast<std::size_t>(2));
    CHECK_EQ(loaded.problems.size(), static_cast<std::size_t>(1));
    CHECK_EQ(loaded.records[0].id(), 1);
    CHECK_EQ(loaded.records[1].id(), 3);
}

TEST(FileStore, saysWhichLineOfTheFileWasDamaged) {
    const TempDir temporary;
    temporary.writeFile("records.rms",
                        "# Record Management System data file - format 1\n"
                        "1|Dune|Frank Herbert|1965|Science fiction|1\n"
                        "nonsense\n");
    const FileRecordStore store(temporary.file("records.rms"));
    const std::vector<std::string> problems = store.load().problems;
    CHECK_EQ(problems.size(), static_cast<std::size_t>(1));
    CHECK(problems[0].find("Line 3") != std::string::npos);
}

TEST(FileStore, aDamagedFileDoesNotStopTheOtherRecordsBeingUsed) {
    const TempDir temporary;
    temporary.writeFile("records.rms",
                        "1|Dune|Frank Herbert|1965|Science fiction|1\n"
                        "broken\n");
    FileRecordStore store(temporary.file("records.rms"));
    CHECK_NO_THROW(store.add(makeBook(2, "Another")));
    CHECK_EQ(store.count(), static_cast<std::size_t>(2));
}

TEST(FileStore, refusesToBeBuiltWithoutAPath) {
    CHECK_THROWS(rms::StorageError, FileRecordStore(std::filesystem::path()));
}

TEST(FileStore, saysWhereItKeepsTheRecords) {
    const TempDir temporary;
    const FileRecordStore store(temporary.file("records.rms"));
    CHECK(store.description().find("records.rms") != std::string::npos);
}
