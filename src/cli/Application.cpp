#include "cli/Application.h"

#include <filesystem>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "domain/Errors.h"
#include "domain/Validator.h"
#include "export/CsvExporter.h"
#include "service/RecordService.h"
#include "service/RecordSorter.h"

namespace rms {

namespace {

/// Where an export goes when the user just presses Enter.
const char* const kDefaultCsvFile = "exports/records.csv";

}  // namespace

Application::Application(RecordService& service, std::istream& in, std::ostream& out)
    : service_(service),
      reader_(in, out),
      printer_(out),
      menu_("Record Management System", reader_, out),
      out_(out) {}

int Application::run() {
    menu_.add('1', "Add a record", [this] { addRecord(); });
    menu_.add('2', "Show all records", [this] { displayAllRecords(); });
    menu_.add('3', "Search for a record by ID", [this] { searchRecordByID(); });
    menu_.add('4', "Search by title, author or genre", [this] { searchByText(); });
    menu_.add('5', "Update a record", [this] { updateRecord(); });
    menu_.add('6', "Delete a record", [this] { deleteRecord(); });
    menu_.addSeparator();
    menu_.add('7', "Show the records in order", [this] { showSortedRecords(); });
    menu_.add('8', "Export to a CSV file", [this] { exportToCsv(); });
    menu_.addSeparator();
    menu_.add('q', "Quit", [this] { menu_.stop(); });

    refreshSubtitle();
    try {
        menu_.run();
    } catch (const InputAborted&) {
        // Ctrl+Z, or a script that has been fed in and has run out. Leaving
        // quietly is the right answer; the records are on the disk already.
        return 0;
    }
    out_ << "  Goodbye.\n";
    return 0;
}

void Application::refreshSubtitle() {
    menu_.setSubtitle(std::to_string(service_.count()) + " record(s) in " +
                      service_.storeDescription());
}

// --- the entries of the menu -------------------------------------------------

void Application::addRecord() {
    out_ << "  Add a record\n"
         << "  ------------\n"
         << "  Leave the ID empty to take the one that is offered.\n\n";

    const int id = reader_.readIntOrDefault("  ID", Validator::kMinId, Validator::kMaxId,
                                            service_.suggestNextId());
    if (service_.searchRecordByID(id).has_value()) {
        // Caught here rather than at the store, so the user is told before
        // they have typed the title and the author for nothing.
        throw DuplicateRecordError(id);
    }

    const std::string title = reader_.readText("  Title: ", Validator::checkTitle);
    const std::string author = reader_.readText("  Author: ", Validator::checkAuthor);
    const int year = reader_.readInt("  Year: ", Validator::kMinYear, Validator::maxYear());
    const std::string genre = reader_.readText("  Genre (may be left empty): ",
                                               Validator::checkGenre);
    const bool available = reader_.readYesNo("  Is it on the shelf?", true);

    const Book book(id, title, author, year, genre, available);
    service_.addRecord(book);

    refreshSubtitle();
    menu_.setNotice("Added " + book.summary() + ".");
}

void Application::displayAllRecords() {
    out_ << "  All records\n"
         << "  -----------\n\n";
    printer_.printTable(service_.allRecords());
    reader_.pause();
}

std::optional<Book> Application::askForRecord(const std::string& prompt) {
    const int id = reader_.readInt(prompt, Validator::kMinId, Validator::kMaxId);
    const std::optional<Book> found = service_.searchRecordByID(id);
    if (!found.has_value()) {
        // Not an error: asking after a record that is not there is a fair
        // question, and it deserves an answer rather than an exception.
        out_ << "\n  There is no record with ID " << id << ".\n";
    }
    return found;
}

void Application::searchRecordByID() {
    out_ << "  Search by ID\n"
         << "  ------------\n\n";
    const std::optional<Book> found = askForRecord("  ID to look for: ");
    if (found.has_value()) {
        out_ << '\n';
        printer_.printDetail(*found);
    }
    reader_.pause();
}

void Application::searchByText() {
    out_ << "  Search by title, author or genre\n"
         << "  --------------------------------\n\n";
    const std::string needle = reader_.readText("  What to look for: ", Validator::checkTitle);

    const std::vector<Book> matches = service_.searchByText(needle);
    out_ << '\n';
    if (matches.empty()) {
        out_ << "  Nothing matches \"" << needle << "\".\n";
    } else {
        printer_.printTable(matches);
    }
    reader_.pause();
}

void Application::updateRecord() {
    out_ << "  Update a record\n"
         << "  ---------------\n\n";
    const std::optional<Book> found = askForRecord("  ID to change: ");
    if (!found.has_value()) {
        reader_.pause();
        return;
    }

    out_ << "\n  This is the record as it stands:\n\n";
    printer_.printDetail(*found);
    out_ << "\n  Press Enter at a field to leave it as it is.\n\n";

    // A copy is edited, so a value the user gets wrong at the third field
    // cannot leave the record half changed. Only a whole, valid record is
    // handed to the service.
    Book edited = *found;
    edited.setTitle(reader_.readTextOrKeep("  Title", edited.title(), Validator::checkTitle));
    edited.setAuthor(reader_.readTextOrKeep("  Author", edited.author(), Validator::checkAuthor));
    edited.setYear(reader_.readIntOrDefault("  Year", Validator::kMinYear, Validator::maxYear(),
                                            edited.year()));
    edited.setGenre(reader_.readTextOrKeep("  Genre", edited.genre(), Validator::checkGenre));
    edited.setAvailable(reader_.readYesNo("  Is it on the shelf?", edited.available()));

    service_.updateRecord(edited);
    refreshSubtitle();
    menu_.setNotice("Updated " + edited.summary() + ".");
}

void Application::deleteRecord() {
    out_ << "  Delete a record\n"
         << "  ---------------\n\n";
    const std::optional<Book> found = askForRecord("  ID to delete: ");
    if (!found.has_value()) {
        reader_.pause();
        return;
    }

    out_ << "\n  This is the record that would go:\n\n";
    printer_.printDetail(*found);
    out_ << '\n';

    // Deleting cannot be undone, so it is the one thing that is asked twice,
    // and the answer that does nothing is the one that needs no thought.
    if (!reader_.readYesNo("  Delete it for good?", false)) {
        menu_.setNotice("Nothing was deleted.");
        return;
    }

    service_.deleteRecord(found->id());
    refreshSubtitle();
    menu_.setNotice("Deleted " + found->summary() + ".");
}

void Application::showSortedRecords() {
    out_ << "  Show the records in order\n"
         << "  -------------------------\n\n"
         << "    [i]  by ID\n"
         << "    [t]  by title\n"
         << "    [a]  by author\n"
         << "    [y]  by year\n\n";

    const char field = reader_.readChoice("  Order by: ", "itay");
    const bool descending = !reader_.readYesNo("  Smallest first?", true);

    const std::unique_ptr<RecordComparator> comparator =
        RecordSorter::comparatorFor(field, descending);
    const std::vector<Book> ordered = RecordSorter::sorted(service_.allRecords(), *comparator);

    out_ << "\n  In order of " << comparator->name() << ":\n\n";
    printer_.printTable(ordered);
    out_ << "\n  This is only the way the list is shown. The file has not been changed.\n";
    reader_.pause();
}

void Application::exportToCsv() {
    out_ << "  Export to a CSV file\n"
         << "  --------------------\n\n";
    if (service_.empty()) {
        out_ << "  There are no records to export yet.\n";
        reader_.pause();
        return;
    }

    const std::string given =
        reader_.readLine("  File to write [" + std::string(kDefaultCsvFile) + "]: ");
    const std::filesystem::path path = given.empty() ? kDefaultCsvFile : given;

    if (std::filesystem::exists(path) &&
        !reader_.readYesNo("  " + path.string() + " is there already. Overwrite it?", false)) {
        menu_.setNotice("Nothing was exported.");
        return;
    }

    const CsvExporter exporter;
    const std::size_t written = exporter.exportToFile(service_.allRecords(), path);
    menu_.setNotice(std::to_string(written) + " record(s) written to " + path.string() + ".");
}

}  // namespace rms
