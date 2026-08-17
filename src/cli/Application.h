#ifndef RMS_CLI_APPLICATION_H
#define RMS_CLI_APPLICATION_H

// The program as the user meets it: the menu, and what each entry of it does.
//
// This is the only class that both asks questions and gives orders. Everything
// it orders goes through RecordService, so it never touches a file itself and
// would work just as well against the MySQL store.

#include <iosfwd>
#include <optional>
#include <string>

#include "cli/InputReader.h"
#include "cli/Menu.h"
#include "cli/TablePrinter.h"
#include "domain/Book.h"

namespace rms {

class RecordService;

class Application {
public:
    Application(RecordService& service, std::istream& in, std::ostream& out);

    /// Builds the menu and runs it until the user leaves. Hands back what the
    /// program should return to the shell: 0 when all is well.
    int run();

private:
    // --- the entries of the menu --------------------------------------------
    void addRecord();
    void displayAllRecords();
    void searchRecordByID();
    void searchByText();
    void updateRecord();
    void deleteRecord();
    void showSortedRecords();
    void exportToCsv();

    // --- the pieces they share ----------------------------------------------
    /// Puts the number of records under the title of the menu.
    void refreshSubtitle();

    /// Asks for an ID and hands back the record that has it. Prints the "no
    /// such record" message and hands back nothing when there is none, which
    /// is what search, update and delete all need to do first.
    std::optional<Book> askForRecord(const std::string& prompt);

    RecordService& service_;
    InputReader reader_;
    TablePrinter printer_;
    Menu menu_;
    std::ostream& out_;
};

}  // namespace rms

#endif  // RMS_CLI_APPLICATION_H
