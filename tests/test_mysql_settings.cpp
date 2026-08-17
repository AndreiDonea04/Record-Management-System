// Reading the MySQL connection string apart.
//
// These tests run in every build, with or without the connector, because
// nothing here needs a server: it is all string handling, and it is the part
// of the MySQL support a user is most likely to get wrong.

#include <string>

#include "TestFramework.h"
#include "domain/Errors.h"
#include "storage/MySqlSettings.h"

using rms::MySqlSettings;
using rms::ValidationError;

TEST(MySqlSettings, readsAConnectionWithEveryPartGiven) {
    const MySqlSettings settings = MySqlSettings::parse("bob:secret@db.example.com:3307/library");
    CHECK_EQ(settings.user(), std::string("bob"));
    CHECK_EQ(settings.password(), std::string("secret"));
    CHECK_EQ(settings.host(), std::string("db.example.com"));
    CHECK_EQ(settings.port(), static_cast<unsigned short>(3307));
    CHECK_EQ(settings.database(), std::string("library"));
}

TEST(MySqlSettings, fallsBackToRootWithNoPasswordOnTheUsualPort) {
    const MySqlSettings settings = MySqlSettings::parse("localhost/library");
    CHECK_EQ(settings.user(), std::string("root"));
    CHECK_EQ(settings.password(), std::string(""));
    CHECK_EQ(settings.host(), std::string("localhost"));
    CHECK_EQ(settings.port(), static_cast<unsigned short>(3306));
}

TEST(MySqlSettings, takesAUserWithNoPassword) {
    const MySqlSettings settings = MySqlSettings::parse("bob@localhost/library");
    CHECK_EQ(settings.user(), std::string("bob"));
    CHECK_EQ(settings.password(), std::string(""));
}

TEST(MySqlSettings, takesAnEmptyPasswordWrittenOut) {
    const MySqlSettings settings = MySqlSettings::parse("bob:@localhost/library");
    CHECK_EQ(settings.user(), std::string("bob"));
    CHECK_EQ(settings.password(), std::string(""));
}

TEST(MySqlSettings, keepsAPasswordThatHoldsAnAtSign) {
    // The last @ divides the two halves, so this password survives.
    const MySqlSettings settings = MySqlSettings::parse("bob:p@ssw0rd@localhost/library");
    CHECK_EQ(settings.user(), std::string("bob"));
    CHECK_EQ(settings.password(), std::string("p@ssw0rd"));
    CHECK_EQ(settings.host(), std::string("localhost"));
}

TEST(MySqlSettings, keepsAPasswordThatHoldsAColon) {
    // The first colon divides them, so the rest of it is all password.
    const MySqlSettings settings = MySqlSettings::parse("bob:a:b:c@localhost/library");
    CHECK_EQ(settings.user(), std::string("bob"));
    CHECK_EQ(settings.password(), std::string("a:b:c"));
}

TEST(MySqlSettings, buildsTheAddressTheConnectorWants) {
    CHECK_EQ(MySqlSettings::parse("localhost/library").url(),
             std::string("tcp://localhost:3306"));
    CHECK_EQ(MySqlSettings::parse("db:3307/library").url(), std::string("tcp://db:3307"));
}

TEST(MySqlSettings, neverPutsThePasswordInTheTextItPrints) {
    // This string reaches the screen, the menu heading and any screenshot.
    const MySqlSettings settings = MySqlSettings::parse("bob:hunter2@localhost/library");
    CHECK(settings.describe().find("hunter2") == std::string::npos);
    CHECK(settings.describe().find("library") != std::string::npos);
    CHECK(settings.describe().find("bob") != std::string::npos);
}

// --- what it refuses ---------------------------------------------------------

TEST(MySqlSettings, refusesAConnectionWithNoDatabase) {
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost/"));
}

TEST(MySqlSettings, refusesAConnectionWithNoHost) {
    CHECK_THROWS(ValidationError, MySqlSettings::parse("/library"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("bob@/library"));
}

TEST(MySqlSettings, refusesAnEmptyConnection) {
    CHECK_THROWS(ValidationError, MySqlSettings::parse(""));
}

TEST(MySqlSettings, refusesAnEmptyUser) {
    CHECK_THROWS(ValidationError, MySqlSettings::parse("@localhost/library"));
}

TEST(MySqlSettings, refusesAPortThatIsNotANumberOrIsOutOfRange) {
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost:abc/library"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost:0/library"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost:70000/library"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost:/library"));
}

TEST(MySqlSettings, refusesADatabaseNameThatIsNotPlain) {
    // The name of a database cannot travel as a `?` parameter, so it is the
    // one piece of user text that has to be checked rather than bound.
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost/lib rary"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost/lib;DROP TABLE records"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost/lib`rary"));
    CHECK_THROWS(ValidationError, MySqlSettings::parse("localhost/lib-rary"));
}

TEST(MySqlSettings, allowsAPlainDatabaseName) {
    CHECK_NO_THROW(MySqlSettings::parse("localhost/library"));
    CHECK_NO_THROW(MySqlSettings::parse("localhost/library_2026"));
    CHECK_NO_THROW(MySqlSettings::parse("localhost/Library2"));
}

TEST(MySqlSettings, agreesWithItselfAboutWhatASafeNameIs) {
    CHECK(MySqlSettings::isSafeIdentifier("library"));
    CHECK(MySqlSettings::isSafeIdentifier("a_1"));
    CHECK(!MySqlSettings::isSafeIdentifier(""));
    CHECK(!MySqlSettings::isSafeIdentifier("has space"));
    CHECK(!MySqlSettings::isSafeIdentifier(std::string(65, 'a')));
}
