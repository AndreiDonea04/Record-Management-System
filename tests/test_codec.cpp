// Writing a record to a line and reading it back.

#include <string>

#include "TestFramework.h"
#include "TestSupport.h"
#include "domain/Book.h"
#include "domain/Errors.h"
#include "storage/RecordCodec.h"

using rms::Book;
using rms::CorruptRecordError;
using rms::RecordCodec;

namespace {

/// The round trip, which is the property that actually matters: whatever goes
/// in has to come back out the same.
Book roundTrip(const Book& book) {
    const RecordCodec codec;
    return codec.decode(codec.encode(book), 1);
}

}  // namespace

TEST(Codec, writesTheFieldsInOrderSeparatedByPipes) {
    const RecordCodec codec;
    const Book book(3, "Dune", "Frank Herbert", 1965, "Science fiction", true);
    CHECK_EQ(codec.encode(book), std::string("3|Dune|Frank Herbert|1965|Science fiction|1"));
}

TEST(Codec, writesAvailabilityAsZeroOrOne) {
    const RecordCodec codec;
    CHECK_EQ(codec.encode(testing::makeBook(1, "T", "A", 2000, "G", false)),
             std::string("1|T|A|2000|G|0"));
    CHECK_EQ(codec.encode(testing::makeBook(1, "T", "A", 2000, "G", true)),
             std::string("1|T|A|2000|G|1"));
}

TEST(Codec, bringsEveryFieldBackUnchanged) {
    const Book original(42, "Dune", "Frank Herbert", 1965, "Science fiction", false);
    const Book returned = roundTrip(original);
    CHECK_EQ(returned.id(), 42);
    CHECK_EQ(returned.title(), std::string("Dune"));
    CHECK_EQ(returned.author(), std::string("Frank Herbert"));
    CHECK_EQ(returned.year(), 1965);
    CHECK_EQ(returned.genre(), std::string("Science fiction"));
    CHECK_EQ(returned.available(), false);
}

TEST(Codec, bringsAnEmptyGenreBack) {
    CHECK_EQ(roundTrip(testing::makeBook(1, "T", "A", 2000, "")).genre(), std::string(""));
}

// --- the escaping, which is the whole reason the codec is its own class ------

TEST(Codec, escapesAPipeSoItDoesNotLookLikeANewField) {
    const RecordCodec codec;
    const std::string line = codec.encode(testing::makeBook(1, "Either|Or"));
    // The pipe of the title is written as \p, so the line still has six fields.
    CHECK(line.find("Either\\pOr") != std::string::npos);
    CHECK_EQ(roundTrip(testing::makeBook(1, "Either|Or")).title(), std::string("Either|Or"));
}

TEST(Codec, escapesABackslash) {
    CHECK_EQ(roundTrip(testing::makeBook(1, "A\\B")).title(), std::string("A\\B"));
}

TEST(Codec, survivesATitleThatIsNothingButEscapeCharacters) {
    CHECK_EQ(roundTrip(testing::makeBook(1, "\\\\|\\|")).title(), std::string("\\\\|\\|"));
}

TEST(Codec, survivesAPipeAtEitherEnd) {
    CHECK_EQ(roundTrip(testing::makeBook(1, "|leading")).title(), std::string("|leading"));
    CHECK_EQ(roundTrip(testing::makeBook(1, "trailing|")).title(), std::string("trailing|"));
}

TEST(Codec, escapesInEveryFieldNotJustTheTitle) {
    const Book book = testing::makeBook(1, "T", "Ann|Author", 2000, "Sci|Fi");
    const Book returned = roundTrip(book);
    CHECK_EQ(returned.author(), std::string("Ann|Author"));
    CHECK_EQ(returned.genre(), std::string("Sci|Fi"));
}

// --- lines that cannot be read -----------------------------------------------

TEST(Codec, refusesALineWithTooFewFields) {
    const RecordCodec codec;
    CHECK_THROWS(CorruptRecordError, codec.decode("1|Dune|Frank Herbert", 4));
}

TEST(Codec, refusesALineWithTooManyFields) {
    const RecordCodec codec;
    CHECK_THROWS(CorruptRecordError, codec.decode("1|T|A|2000|G|1|extra", 4));
}

TEST(Codec, refusesAnIdThatIsNotANumber) {
    const RecordCodec codec;
    CHECK_THROWS(CorruptRecordError, codec.decode("one|T|A|2000|G|1", 4));
    CHECK_THROWS(CorruptRecordError, codec.decode("12x|T|A|2000|G|1", 4));
}

TEST(Codec, refusesAYearThatIsNotANumber) {
    const RecordCodec codec;
    CHECK_THROWS(CorruptRecordError, codec.decode("1|T|A|nineteen|G|1", 4));
}

TEST(Codec, refusesANumberTooLargeForAnInt) {
    const RecordCodec codec;
    CHECK_THROWS(CorruptRecordError, codec.decode("99999999999999|T|A|2000|G|1", 4));
}

TEST(Codec, refusesAnAvailabilityThatIsNotZeroOrOne) {
    const RecordCodec codec;
    CHECK_THROWS(CorruptRecordError, codec.decode("1|T|A|2000|G|7", 4));
    CHECK_THROWS(CorruptRecordError, codec.decode("1|T|A|2000|G|yes", 4));
}

TEST(Codec, refusesALineWhoseValuesTheBookWouldRefuse) {
    const RecordCodec codec;
    // Readable as six fields, but a year of 1200 is not a year this program
    // would ever have written, so the line has been edited by hand.
    CHECK_THROWS(CorruptRecordError, codec.decode("1|T|A|1200|G|1", 4));
    CHECK_THROWS(CorruptRecordError, codec.decode("1||A|2000|G|1", 4));
}

TEST(Codec, namesTheLineThatWasWrong) {
    const RecordCodec codec;
    try {
        codec.decode("rubbish", 17);
        ::testing::fail("a line of rubbish was accepted", __FILE__, __LINE__);
    } catch (const CorruptRecordError& error) {
        CHECK_EQ(error.line(), static_cast<std::size_t>(17));
        CHECK(std::string(error.what()).find("17") != std::string::npos);
    }
}
