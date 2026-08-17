// RecordService, run against the in-memory store. That it can be tested this
// way, with no file and no database anywhere, is the point of RecordStore
// being an abstract class.

#include <string>
#include <vector>

#include "TestFramework.h"
#include "TestSupport.h"
#include "domain/Errors.h"
#include "service/RecordService.h"

using rms::Book;
using rms::DuplicateRecordError;
using rms::RecordNotFoundError;
using rms::RecordService;
using rms::ValidationError;
using testing::makeBook;
using testing::MemoryRecordStore;

TEST(Service, addsAndCountsRecords) {
    MemoryRecordStore store;
    RecordService service(store);
    CHECK(service.empty());

    service.addRecord(makeBook(1));
    service.addRecord(makeBook(2));
    CHECK_EQ(service.count(), static_cast<std::size_t>(2));
    CHECK(!service.empty());
}

TEST(Service, passesADuplicateStraightThrough) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1));
    CHECK_THROWS(DuplicateRecordError, service.addRecord(makeBook(1)));
}

// --- searching by ID ---------------------------------------------------------

TEST(Service, findsARecordByItsId) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(4, "Dune"));
    CHECK(service.searchRecordByID(4).has_value());
    CHECK_EQ(service.searchRecordByID(4)->title(), std::string("Dune"));
}

TEST(Service, findsNothingForAnIdThatIsNotThere) {
    MemoryRecordStore store;
    RecordService service(store);
    CHECK(!service.searchRecordByID(4).has_value());
}

TEST(Service, refusesAnIdThatCouldNotBelongToAnyRecord) {
    // "There is no record 0" would be a poor answer, because 0 was never an ID
    // the program could have given out. The user has typed something wrong.
    MemoryRecordStore store;
    RecordService service(store);
    CHECK_THROWS(ValidationError, service.searchRecordByID(0));
    CHECK_THROWS(ValidationError, service.searchRecordByID(-3));
}

// --- the next ID -------------------------------------------------------------

TEST(Service, offersOneAsTheFirstId) {
    MemoryRecordStore store;
    const RecordService service(store);
    CHECK_EQ(service.suggestNextId(), 1);
}

TEST(Service, offersOneMoreThanTheHighestIdInUse) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1));
    service.addRecord(makeBook(7));
    service.addRecord(makeBook(3));
    CHECK_EQ(service.suggestNextId(), 8);
}

TEST(Service, doesNotOfferAnIdThatWasFreedByADelete) {
    // Going back over old ground would hand a new book the ID of a book that
    // has just been thrown out, and any note of the old one would now point at
    // the new one.
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1));
    service.addRecord(makeBook(2));
    service.deleteRecord(2);
    CHECK_EQ(service.suggestNextId(), 2);  // 2 is free again and is offered.

    service.addRecord(makeBook(9));
    service.deleteRecord(9);
    CHECK_EQ(service.suggestNextId(), 2);
}

// --- searching by words ------------------------------------------------------

TEST(Service, findsRecordsByPartOfTheTitle) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1, "The Left Hand of Darkness", "Ursula K. Le Guin"));
    service.addRecord(makeBook(2, "Dune", "Frank Herbert"));

    const std::vector<Book> matches = service.searchByText("hand");
    CHECK_EQ(matches.size(), static_cast<std::size_t>(1));
    CHECK_EQ(matches[0].id(), 1);
}

TEST(Service, findsRecordsByAuthorAndByGenre) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1, "Dune", "Frank Herbert", 1965, "Science fiction"));
    service.addRecord(makeBook(2, "Emma", "Jane Austen", 1815, "Classic"));

    CHECK_EQ(service.searchByText("herbert").size(), static_cast<std::size_t>(1));
    CHECK_EQ(service.searchByText("classic").size(), static_cast<std::size_t>(1));
}

TEST(Service, doesNotCareAboutTheCase) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1, "Dune"));
    CHECK_EQ(service.searchByText("DUNE").size(), static_cast<std::size_t>(1));
    CHECK_EQ(service.searchByText("dune").size(), static_cast<std::size_t>(1));
    CHECK_EQ(service.searchByText("DuNe").size(), static_cast<std::size_t>(1));
}

TEST(Service, findsNothingRatherThanEverythingForAnEmptySearch) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1));
    service.addRecord(makeBook(2));
    CHECK_EQ(service.searchByText("").size(), static_cast<std::size_t>(0));
    CHECK_EQ(service.searchByText("    ").size(), static_cast<std::size_t>(0));
}

TEST(Service, findsSeveralRecordsAtOnce) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1, "Dune", "Frank Herbert", 1965, "Science fiction"));
    service.addRecord(makeBook(2, "Dune Messiah", "Frank Herbert", 1969, "Science fiction"));
    service.addRecord(makeBook(3, "Emma", "Jane Austen", 1815, "Classic"));
    CHECK_EQ(service.searchByText("dune").size(), static_cast<std::size_t>(2));
}

// --- updating and deleting ---------------------------------------------------

TEST(Service, updatesARecord) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1, "Old"));
    service.updateRecord(makeBook(1, "New"));
    CHECK_EQ(service.searchRecordByID(1)->title(), std::string("New"));
}

TEST(Service, refusesToUpdateWhatIsNotThere) {
    MemoryRecordStore store;
    RecordService service(store);
    CHECK_THROWS(RecordNotFoundError, service.updateRecord(makeBook(1)));
}

TEST(Service, deletesARecord) {
    MemoryRecordStore store;
    RecordService service(store);
    service.addRecord(makeBook(1));
    service.deleteRecord(1);
    CHECK(service.empty());
}

TEST(Service, refusesToDeleteWhatIsNotThere) {
    MemoryRecordStore store;
    RecordService service(store);
    CHECK_THROWS(RecordNotFoundError, service.deleteRecord(1));
}

TEST(Service, refusesToDeleteAnIdThatCouldNotBelongToAnyRecord) {
    MemoryRecordStore store;
    RecordService service(store);
    CHECK_THROWS(ValidationError, service.deleteRecord(0));
}

TEST(Service, saysWhereTheRecordsAreKept) {
    MemoryRecordStore store;
    const RecordService service(store);
    CHECK_EQ(service.storeDescription(), std::string("memory"));
}
