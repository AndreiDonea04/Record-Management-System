// The CSV export, and above all the quoting, which is where a spreadsheet
// full of records quietly goes wrong if it is done loosely.

#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "TestFramework.h"
#include "TestSupport.h"
#include "domain/Errors.h"
#include "export/CsvExporter.h"

using rms::Book;
using rms::CsvExporter;
using testing::makeBook;
using testing::TempDir;

namespace {

/// The records written to a string, which is what most of these tests look at.
std::string exported(const std::vector<Book>& books) {
    const CsvExporter exporter;
    std::ostringstream out;
    exporter.write(books, out);
    return out.str();
}

}  // namespace

TEST(Csv, startsWithTheNamesOfTheColumns) {
    CHECK(exported({}).find("ID,Title,Author,Year,Genre,Status") == 0);
}

TEST(Csv, writesTheHeaderEvenWhenThereAreNoRecords) {
    CHECK_EQ(exported({}), std::string("ID,Title,Author,Year,Genre,Status\r\n"));
}

TEST(Csv, writesOneRowPerRecord) {
    const std::string text = exported({makeBook(1), makeBook(2), makeBook(3)});
    std::size_t rows = 0;
    for (std::size_t at = text.find("\r\n"); at != std::string::npos;
         at = text.find("\r\n", at + 2)) {
        ++rows;
    }
    CHECK_EQ(rows, static_cast<std::size_t>(4));  // the header and three records
}

TEST(Csv, writesTheFieldsInTheOrderOfTheHeader) {
    const std::string text = exported({Book(7, "Dune", "Frank Herbert", 1965, "Sci-fi", true)});
    CHECK(text.find("7,Dune,Frank Herbert,1965,Sci-fi,Available") != std::string::npos);
}

TEST(Csv, writesTheStatusInWordsRatherThanAsZeroOrOne) {
    CHECK(exported({makeBook(1, "T", "A", 2000, "G", false)}).find("On loan") !=
          std::string::npos);
    CHECK(exported({makeBook(1, "T", "A", 2000, "G", true)}).find("Available") !=
          std::string::npos);
}

TEST(Csv, endsEveryLineTheWayTheStandardAsksFor) {
    const std::string text = exported({makeBook(1)});
    CHECK(text.size() >= 2);
    CHECK_EQ(text.substr(text.size() - 2), std::string("\r\n"));
}

// --- the quoting -------------------------------------------------------------

TEST(Csv, leavesAnOrdinaryFieldAlone) {
    CHECK_EQ(CsvExporter::quote("Dune"), std::string("Dune"));
    CHECK_EQ(CsvExporter::quote(""), std::string(""));
    CHECK_EQ(CsvExporter::quote("Frank Herbert"), std::string("Frank Herbert"));
}

TEST(Csv, quotesAFieldThatHoldsAComma) {
    // Without this the title becomes two columns and every column after it in
    // that row is one place out.
    CHECK_EQ(CsvExporter::quote("Emma, or the Orphan"),
             std::string("\"Emma, or the Orphan\""));
}

TEST(Csv, quotesAndDoublesAQuotationMark) {
    CHECK_EQ(CsvExporter::quote("The \"Good\" War"),
             std::string("\"The \"\"Good\"\" War\""));
}

TEST(Csv, quotesAFieldThatHoldsALineBreak) {
    CHECK_EQ(CsvExporter::quote("two\nlines"), std::string("\"two\nlines\""));
    CHECK_EQ(CsvExporter::quote("two\r\nlines"), std::string("\"two\r\nlines\""));
}

TEST(Csv, doesNotQuoteAFieldWithAPipeInIt) {
    // The pipe means something to the data file, and nothing at all to CSV.
    CHECK_EQ(CsvExporter::quote("Either|Or"), std::string("Either|Or"));
}

TEST(Csv, quotesTheAwkwardFieldsOfAWholeRow) {
    const std::string text =
        exported({Book(1, "Emma, or the Orphan", "Austen, Jane", 1815, "Classic", true)});
    CHECK(text.find("1,\"Emma, or the Orphan\",\"Austen, Jane\",1815,Classic,Available") !=
          std::string::npos);
}

// --- writing to a file -------------------------------------------------------

TEST(Csv, writesToAFileAndSaysHowManyRecordsItWrote) {
    const TempDir temporary;
    const CsvExporter exporter;
    const std::size_t written =
        exporter.exportToFile({makeBook(1), makeBook(2)}, temporary.file("out.csv"));
    CHECK_EQ(written, static_cast<std::size_t>(2));
    CHECK(std::filesystem::exists(temporary.file("out.csv")));
}

TEST(Csv, makesTheFolderWhenItIsNotThere) {
    const TempDir temporary;
    const CsvExporter exporter;
    exporter.exportToFile({makeBook(1)}, temporary.file("nested/deeper/out.csv"));
    CHECK(std::filesystem::exists(temporary.file("nested/deeper/out.csv")));
}

TEST(Csv, putsExactlyTheSameTextInTheFileAsInTheStream) {
    const TempDir temporary;
    const CsvExporter exporter;
    const std::vector<Book> books = {makeBook(1, "Emma, or the Orphan")};
    exporter.exportToFile(books, temporary.file("out.csv"));
    // Read back as raw bytes: the CRLF must not have been turned into CR CR LF
    // on the way to the disk on Windows.
    CHECK_EQ(temporary.readFile("out.csv"), exported(books));
}

TEST(Csv, refusesToWriteWithoutAFileName) {
    const CsvExporter exporter;
    CHECK_THROWS(rms::ValidationError, exporter.exportToFile({}, std::filesystem::path()));
}

TEST(Csv, overwritesAFileThatIsAlreadyThere) {
    const TempDir temporary;
    const CsvExporter exporter;
    temporary.writeFile("out.csv", "something much longer that was here before\n");
    exporter.exportToFile({makeBook(1)}, temporary.file("out.csv"));
    // Truncated rather than written over the top of, so nothing of the old
    // file is left hanging off the end.
    CHECK(temporary.readFile("out.csv").find("something much longer") == std::string::npos);
}
