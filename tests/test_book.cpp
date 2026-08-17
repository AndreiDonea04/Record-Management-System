// The Book class and the rules it holds its fields to.

#include "TestFramework.h"
#include "TestSupport.h"
#include "domain/Book.h"
#include "domain/Errors.h"
#include "domain/Validator.h"

using rms::Book;
using rms::ValidationError;
using rms::Validator;

// --- what a good record looks like -------------------------------------------

TEST(Book, keepsEveryFieldItWasGiven) {
    const Book book(7, "Dune", "Frank Herbert", 1965, "Science fiction", false);
    CHECK_EQ(book.id(), 7);
    CHECK_EQ(book.title(), std::string("Dune"));
    CHECK_EQ(book.author(), std::string("Frank Herbert"));
    CHECK_EQ(book.year(), 1965);
    CHECK_EQ(book.genre(), std::string("Science fiction"));
    CHECK_EQ(book.available(), false);
}

TEST(Book, isAvailableAndWithoutGenreByDefault) {
    const Book book(1, "A Title", "An Author", 2000);
    CHECK_EQ(book.genre(), std::string(""));
    CHECK_EQ(book.available(), true);
}

TEST(Book, cutsTheSpacesOffTheEndsOfTheText) {
    const Book book(1, "  Dune  ", "\tFrank Herbert ", 1965, "  Science fiction ");
    CHECK_EQ(book.title(), std::string("Dune"));
    CHECK_EQ(book.author(), std::string("Frank Herbert"));
    CHECK_EQ(book.genre(), std::string("Science fiction"));
}

// --- what it refuses ---------------------------------------------------------

TEST(Book, refusesAnIdThatIsNotPositive) {
    CHECK_THROWS(ValidationError, Book(0, "A Title", "An Author", 2000));
    CHECK_THROWS(ValidationError, Book(-1, "A Title", "An Author", 2000));
}

TEST(Book, refusesAnIdThatIsTooLarge) {
    CHECK_THROWS(ValidationError, Book(Validator::kMaxId + 1, "A Title", "An Author", 2000));
    CHECK_NO_THROW(Book(Validator::kMaxId, "A Title", "An Author", 2000));
}

TEST(Book, refusesAnEmptyTitle) {
    CHECK_THROWS(ValidationError, Book(1, "", "An Author", 2000));
    // Spaces are cut off first, so a title of only spaces is an empty one.
    CHECK_THROWS(ValidationError, Book(1, "     ", "An Author", 2000));
}

TEST(Book, refusesAnEmptyAuthor) {
    CHECK_THROWS(ValidationError, Book(1, "A Title", "", 2000));
    CHECK_THROWS(ValidationError, Book(1, "A Title", "  ", 2000));
}

TEST(Book, allowsAnEmptyGenreBecauseItIsOptional) {
    CHECK_NO_THROW(Book(1, "A Title", "An Author", 2000, ""));
}

TEST(Book, refusesTextThatIsTooLong) {
    const std::string longTitle(Validator::kMaxTitle + 1, 'x');
    const std::string longAuthor(Validator::kMaxAuthor + 1, 'x');
    const std::string longGenre(Validator::kMaxGenre + 1, 'x');
    CHECK_THROWS(ValidationError, Book(1, longTitle, "An Author", 2000));
    CHECK_THROWS(ValidationError, Book(1, "A Title", longAuthor, 2000));
    CHECK_THROWS(ValidationError, Book(1, "A Title", "An Author", 2000, longGenre));
}

TEST(Book, allowsTextOfExactlyTheGreatestLength) {
    const std::string title(Validator::kMaxTitle, 'x');
    CHECK_NO_THROW(Book(1, title, "An Author", 2000));
}

TEST(Book, refusesAYearOutsideTheRange) {
    CHECK_THROWS(ValidationError, Book(1, "A Title", "An Author", Validator::kMinYear - 1));
    CHECK_THROWS(ValidationError, Book(1, "A Title", "An Author", Validator::maxYear() + 1));
    CHECK_THROWS(ValidationError, Book(1, "A Title", "An Author", 0));
    CHECK_THROWS(ValidationError, Book(1, "A Title", "An Author", -500));
}

TEST(Book, allowsTheYearsAtBothEndsOfTheRange) {
    CHECK_NO_THROW(Book(1, "A Title", "An Author", Validator::kMinYear));
    CHECK_NO_THROW(Book(1, "A Title", "An Author", Validator::maxYear()));
}

TEST(Book, refusesControlCharactersInTheText) {
    CHECK_THROWS(ValidationError, Book(1, "Two\nLines", "An Author", 2000));
    CHECK_THROWS(ValidationError, Book(1, "A Title", "An\tAuthor", 2000));
}

TEST(Book, allowsThePunctuationThatTitlesRealAndAwkwardActuallyHave) {
    // These three all mean something to one part of the program or another:
    // the pipe to the data file, the comma and the quotation mark to the CSV.
    CHECK_NO_THROW(Book(1, "Either|Or", "Soren Kierkegaard", 1843));
    CHECK_NO_THROW(Book(2, "Emma, or the Orphan", "Jane Austen", 1815));
    CHECK_NO_THROW(Book(3, "The \"Good\" War", "Studs Terkel", 1984));
}

// --- the setters hold to the same rules --------------------------------------

TEST(Book, setterRefusesWhatTheConstructorWouldHaveRefused) {
    Book book = testing::makeBook(1);
    CHECK_THROWS(ValidationError, book.setTitle(""));
    CHECK_THROWS(ValidationError, book.setAuthor(""));
    CHECK_THROWS(ValidationError, book.setYear(1000));
    CHECK_THROWS(ValidationError, book.setId(0));
}

TEST(Book, leavesTheRecordAloneWhenASetterRefuses) {
    Book book = testing::makeBook(1, "Dune");
    try {
        book.setTitle("");
    } catch (const ValidationError&) {
        // The point of the test: the old title is still there afterwards.
    }
    CHECK_EQ(book.title(), std::string("Dune"));
}

// --- what it says about itself -----------------------------------------------

TEST(Book, saysWhetherItIsOnTheShelf) {
    CHECK_EQ(testing::makeBook(1, "T", "A", 2000, "G", true).statusText(),
             std::string("Available"));
    CHECK_EQ(testing::makeBook(1, "T", "A", 2000, "G", false).statusText(),
             std::string("On loan"));
}

TEST(Book, sumsItselfUpInOneLine) {
    const Book book(3, "Dune", "Frank Herbert", 1965);
    CHECK_EQ(book.summary(), std::string("#3 \"Dune\" by Frank Herbert (1965)"));
}

TEST(Book, comparesOnTheIdAloneBecauseThatIsTheKey) {
    const Book first(1, "Dune", "Frank Herbert", 1965);
    const Book second(1, "Something Else", "Another Author", 1990);
    const Book third(2, "Dune", "Frank Herbert", 1965);
    CHECK(first == second);
    CHECK(first != third);
}
