// Putting records in order.

#include <memory>
#include <string>
#include <vector>

#include "TestFramework.h"
#include "TestSupport.h"
#include "domain/Errors.h"
#include "service/RecordSorter.h"

using rms::Book;
using rms::ByAuthor;
using rms::ById;
using rms::ByTitle;
using rms::ByYear;
using rms::Descending;
using rms::RecordComparator;
using rms::RecordSorter;
using rms::ValidationError;
using testing::makeBook;

namespace {

/// A small shelf that has something to say about every ordering.
std::vector<Book> shelf() {
    return {
        makeBook(3, "Neuromancer", "William Gibson", 1984, "Cyberpunk"),
        makeBook(1, "dune", "Frank Herbert", 1965, "Science fiction"),
        makeBook(4, "Emma", "Jane Austen", 1815, "Classic"),
        makeBook(2, "A Wizard of Earthsea", "Ursula K. Le Guin", 1968, "Fantasy"),
    };
}

/// The IDs of a sorted list, which is the easiest thing to write an
/// expectation about.
std::vector<int> idsOf(const std::vector<Book>& books) {
    std::vector<int> ids;
    ids.reserve(books.size());
    for (const Book& book : books) {
        ids.push_back(book.id());
    }
    return ids;
}

std::string joined(const std::vector<int>& ids) {
    std::string result;
    for (const int id : ids) {
        if (!result.empty()) {
            result += ",";
        }
        result += std::to_string(id);
    }
    return result;
}

}  // namespace

TEST(Sorter, ordersByIdSmallestFirst) {
    const std::vector<Book> sorted = RecordSorter::sorted(shelf(), ById());
    CHECK_EQ(joined(idsOf(sorted)), std::string("1,2,3,4"));
}

TEST(Sorter, ordersByTitleWithoutCaringAboutTheCase) {
    // "dune" is written in small letters and still belongs between "A Wizard"
    // and "Emma", not away at the end after "Neuromancer".
    const std::vector<Book> sorted = RecordSorter::sorted(shelf(), ByTitle());
    CHECK_EQ(joined(idsOf(sorted)), std::string("2,1,4,3"));
}

TEST(Sorter, ordersByAuthor) {
    const std::vector<Book> sorted = RecordSorter::sorted(shelf(), ByAuthor());
    // Frank Herbert, Jane Austen, Ursula K. Le Guin, William Gibson.
    CHECK_EQ(joined(idsOf(sorted)), std::string("1,4,2,3"));
}

TEST(Sorter, ordersOnTheAuthorFieldAsWrittenAndNotBySurname) {
    // Worth pinning down, because a library catalogue usually files by
    // surname and this does not. There is no honest way to find the surname
    // in a free line of text: the last word gives "Guin" for Ursula K. Le
    // Guin and nothing at all for an author with one name. Ordering the field
    // as the user typed it is at least the same every time, and a user who
    // wants shelf order can type "Herbert, Frank".
    const std::vector<Book> books = {
        makeBook(1, "A", "Zoe Adams"),
        makeBook(2, "B", "Adam Zouche"),
    };
    const std::vector<Book> sorted = RecordSorter::sorted(books, ByAuthor());
    CHECK_EQ(joined(idsOf(sorted)), std::string("2,1"));
}

TEST(Sorter, ordersByYearOldestFirst) {
    const std::vector<Book> sorted = RecordSorter::sorted(shelf(), ByYear());
    CHECK_EQ(joined(idsOf(sorted)), std::string("4,1,2,3"));
}

TEST(Sorter, ordersByTitleWithinOneAuthor) {
    const std::vector<Book> books = {
        makeBook(1, "Dune Messiah", "Frank Herbert", 1969),
        makeBook(2, "Children of Dune", "Frank Herbert", 1976),
        makeBook(3, "Dune", "Frank Herbert", 1965),
    };
    const std::vector<Book> sorted = RecordSorter::sorted(books, ByAuthor());
    CHECK_EQ(joined(idsOf(sorted)), std::string("2,3,1"));
}

TEST(Sorter, ordersByTitleWithinOneYear) {
    const std::vector<Book> books = {
        makeBook(1, "Zebra", "An Author", 1990),
        makeBook(2, "Apple", "An Author", 1990),
    };
    const std::vector<Book> sorted = RecordSorter::sorted(books, ByYear());
    CHECK_EQ(joined(idsOf(sorted)), std::string("2,1"));
}

// --- the other way round -----------------------------------------------------

TEST(Sorter, turnsAnyOrderingRoundWithoutASecondClassPerField) {
    const Descending descending(std::make_unique<ByYear>());
    const std::vector<Book> sorted = RecordSorter::sorted(shelf(), descending);
    CHECK_EQ(joined(idsOf(sorted)), std::string("3,2,1,4"));
}

TEST(Sorter, turnsTheIdOrderingRoundToo) {
    const Descending descending(std::make_unique<ById>());
    CHECK_EQ(joined(idsOf(RecordSorter::sorted(shelf(), descending))), std::string("4,3,2,1"));
}

TEST(Sorter, saysWhichOrderingItIs) {
    CHECK_EQ(ById().name(), std::string("ID"));
    CHECK_EQ(ByTitle().name(), std::string("title"));
    CHECK_EQ(ByAuthor().name(), std::string("author"));
    CHECK_EQ(ByYear().name(), std::string("year"));
    CHECK_EQ(Descending(std::make_unique<ByYear>()).name(),
             std::string("year, highest first"));
}

TEST(Sorter, refusesToBeBuiltAroundNothing) {
    CHECK_THROWS(ValidationError, Descending(nullptr));
}

// --- what the menu asks for --------------------------------------------------

TEST(Sorter, buildsTheOrderingTheMenuAskedFor) {
    CHECK_EQ(RecordSorter::comparatorFor('i', false)->name(), std::string("ID"));
    CHECK_EQ(RecordSorter::comparatorFor('t', false)->name(), std::string("title"));
    CHECK_EQ(RecordSorter::comparatorFor('a', false)->name(), std::string("author"));
    CHECK_EQ(RecordSorter::comparatorFor('y', false)->name(), std::string("year"));
    CHECK_EQ(RecordSorter::comparatorFor('y', true)->name(),
             std::string("year, highest first"));
}

TEST(Sorter, refusesAnOrderingThatDoesNotExist) {
    CHECK_THROWS(ValidationError, RecordSorter::comparatorFor('z', false));
}

// --- the properties that are easy to get wrong -------------------------------

TEST(Sorter, leavesTheListItWasGivenAlone) {
    // Sorting is a way of looking at the records, not a change to them.
    const std::vector<Book> original = shelf();
    const std::vector<Book> sorted = RecordSorter::sorted(original, ByTitle());
    CHECK_EQ(joined(idsOf(original)), std::string("3,1,4,2"));
    CHECK_EQ(joined(idsOf(sorted)), std::string("2,1,4,3"));
}

TEST(Sorter, keepsRecordsItCannotTellApartInTheOrderTheyCameIn) {
    const std::vector<Book> books = {
        makeBook(5, "Same", "An Author", 1990),
        makeBook(3, "Same", "An Author", 1990),
        makeBook(9, "Same", "An Author", 1990),
    };
    CHECK_EQ(joined(idsOf(RecordSorter::sorted(books, ByTitle()))), std::string("5,3,9"));
}

TEST(Sorter, copesWithAnEmptyListAndWithOneRecord) {
    CHECK_EQ(RecordSorter::sorted({}, ByTitle()).size(), static_cast<std::size_t>(0));
    CHECK_EQ(RecordSorter::sorted({makeBook(1)}, ByTitle()).size(),
             static_cast<std::size_t>(1));
}

TEST(Sorter, comparesTextIgnoringTheCase) {
    CHECK(RecordSorter::lessIgnoringCase("apple", "Banana"));
    CHECK(RecordSorter::lessIgnoringCase("Apple", "banana"));
    CHECK(!RecordSorter::lessIgnoringCase("banana", "Apple"));
    CHECK(!RecordSorter::lessIgnoringCase("same", "SAME"));
    // A shorter word that starts the same comes first.
    CHECK(RecordSorter::lessIgnoringCase("Dune", "Dune Messiah"));
}
