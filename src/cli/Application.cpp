#include "cli/Application.h"

#include <ostream>
#include <string>

#include "domain/Errors.h"
#include "domain/Validator.h"
#include "service/RecordService.h"

namespace rms {

Application::Application(RecordService& service, std::istream& in, std::ostream& out)
    : service_(service),
      reader_(in, out),
      printer_(out),
      menu_("Record Management System", reader_, out),
      out_(out) {}

int Application::run() {
    menu_.add('1', "Add a record", [this] { addRecord(); });
    menu_.add('2', "Show all records", [this] { displayAllRecords(); });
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

}  // namespace rms
