// The Validator on its own, including the small helpers the menu leans on.

#include <string>

#include "TestFramework.h"
#include "domain/Errors.h"
#include "domain/Validator.h"

using rms::ValidationError;
using rms::Validator;

TEST(Validator, saysWhichFieldWasWrong) {
    try {
        Validator::checkTitle("");
        ::testing::fail("checkTitle allowed an empty title", __FILE__, __LINE__);
    } catch (const ValidationError& error) {
        // The field name is what lets the menu ask that one question again.
        CHECK_EQ(error.field(), std::string("title"));
    }
}

TEST(Validator, theYearsItAllowsMoveWithTheCalendar) {
    // Written so the test does not start failing on the first of January.
    CHECK(Validator::maxYear() >= 2026);
    CHECK(Validator::isValidYear(Validator::maxYear()));
    CHECK(!Validator::isValidYear(Validator::maxYear() + 1));
}

TEST(Validator, allowsNextYearSoAnAnnouncedBookCanBeRecorded) {
    CHECK(Validator::isValidYear(Validator::maxYear()));
}

TEST(Validator, cutsSpacesTabsAndLineEndingsOffBothEnds) {
    CHECK_EQ(Validator::trim("  Dune  "), std::string("Dune"));
    CHECK_EQ(Validator::trim("\t\r\nDune\r\n"), std::string("Dune"));
    CHECK_EQ(Validator::trim("Dune"), std::string("Dune"));
}

TEST(Validator, leavesTheSpacesInTheMiddleAlone) {
    CHECK_EQ(Validator::trim("  Frank  Herbert  "), std::string("Frank  Herbert"));
}

TEST(Validator, trimsTextThatIsNothingButSpacesToNothing) {
    CHECK_EQ(Validator::trim("      "), std::string(""));
    CHECK_EQ(Validator::trim(""), std::string(""));
}

TEST(Validator, findsControlCharacters) {
    CHECK(Validator::hasControlCharacter("two\nlines"));
    CHECK(Validator::hasControlCharacter("a\ttab"));
    CHECK(!Validator::hasControlCharacter("Dune"));
    CHECK(!Validator::hasControlCharacter("Either|Or"));
}

TEST(Validator, leavesAccentedLettersAlone) {
    // The bytes of "Bronte" with an accent are above 127 in UTF-8 and must not
    // be mistaken for control characters, or half of Europe cannot be entered.
    const std::string accented = "Charlotte Bront\xC3\xAB";
    CHECK(!Validator::hasControlCharacter(accented));
    CHECK_NO_THROW(Validator::checkAuthor(accented));
}

TEST(Validator, isValidIdAgreesWithCheckId) {
    CHECK(!Validator::isValidId(0));
    CHECK(Validator::isValidId(1));
    CHECK(Validator::isValidId(Validator::kMaxId));
    CHECK(!Validator::isValidId(Validator::kMaxId + 1));
    CHECK_THROWS(ValidationError, Validator::checkId(0));
    CHECK_NO_THROW(Validator::checkId(1));
}
