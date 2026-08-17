#ifndef RMS_CLI_APPLICATION_H
#define RMS_CLI_APPLICATION_H

// The program as the user meets it: the menu, and what each entry of it does.
//
// This is the only class that both asks questions and gives orders. Everything
// it orders goes through RecordService, so it never touches a file itself and
// would work just as well against the MySQL store.

#include <iosfwd>

#include "cli/InputReader.h"
#include "cli/Menu.h"
#include "cli/TablePrinter.h"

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

    // --- the pieces they share ----------------------------------------------
    /// Puts the number of records under the title of the menu.
    void refreshSubtitle();

    RecordService& service_;
    InputReader reader_;
    TablePrinter printer_;
    Menu menu_;
    std::ostream& out_;
};

}  // namespace rms

#endif  // RMS_CLI_APPLICATION_H
