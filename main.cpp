// Record Management System - the entry point.
//
// Everything the program does lives in src/. This file only reads the command
// line, opens the store the records are kept in and hands it to the menu.

#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "cli/Application.h"
#include "domain/Errors.h"
#include "service/RecordService.h"
#include "storage/FileRecordStore.h"
#include "storage/StoreFactory.h"

namespace {

const char* const kDefaultDataFile = "data/records.rms";

void printHelp(const char* program) {
    std::cout << "Record Management System\n\n"
              << "  " << program << " [--file <path>] [--mysql <connection>]\n\n"
              << "  --file <path>        the data file to work on\n"
              << "                       (" << kDefaultDataFile << " when nothing is given)\n"
              << "  --mysql <connection> keep the records in MySQL instead, as in\n"
              << "                       root:secret@localhost:3306/library\n"
              << "  --help               this text\n\n"
              << "  This build "
              << (rms::StoreFactory::hasMySqlSupport() ? "can" : "cannot")
              << " talk to MySQL.";
    if (!rms::StoreFactory::hasMySqlSupport()) {
        std::cout << " Build it with \"make MYSQL=1\" if that is wanted.";
    }
    std::cout << '\n';
}

/// Tells the user about the lines of the data file that could not be read,
/// before the menu covers them up. The program carries on with the rest.
void reportProblems(const rms::RecordStore& store) {
    const auto* fileStore = dynamic_cast<const rms::FileRecordStore*>(&store);
    if (fileStore == nullptr) {
        return;  // Only a file can have a line in it that will not read.
    }

    const std::vector<std::string> problems = fileStore->load().problems;
    if (problems.empty()) {
        return;
    }
    std::cout << "  Warning: " << problems.size()
              << " line(s) of the data file could not be read and were skipped:\n";
    for (const std::string& problem : problems) {
        std::cout << "    " << problem << '\n';
    }
    std::cout << "  The file has not been changed and the other records are all there.\n"
              << "  Take a copy of it now if you want to repair those lines by hand:\n"
              << "  updating or deleting a record writes the whole file again, and the\n"
              << "  lines above are not in it to be written.\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string dataFile = kDefaultDataFile;
    std::string mysqlDsn;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--help" || argument == "-h") {
            printHelp(argv[0]);
            return 0;
        }
        if (argument == "--file" || argument == "-f") {
            if (index + 1 >= argc) {
                std::cerr << "--file needs the path of a data file after it.\n";
                return 2;
            }
            dataFile = argv[++index];
            continue;
        }
        if (argument == "--mysql") {
            if (index + 1 >= argc) {
                std::cerr << "--mysql needs a connection after it, as in "
                             "root@localhost/library.\n";
                return 2;
            }
            mysqlDsn = argv[++index];
            continue;
        }
        std::cerr << "I do not know the option \"" << argument << "\". Try --help.\n";
        return 2;
    }

    try {
        // The only place in the program where it matters which store this is.
        std::unique_ptr<rms::RecordStore> store =
            mysqlDsn.empty() ? rms::StoreFactory::openFile(dataFile)
                             : rms::StoreFactory::openMySql(mysqlDsn);
        reportProblems(*store);

        rms::RecordService service(*store);
        rms::Application application(service, std::cin, std::cout);
        return application.run();
    } catch (const rms::RecordError& error) {
        // The store could not be opened at all; there is no menu to go back to.
        std::cerr << "The program cannot start: " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Something went wrong: " << error.what() << '\n';
        return 1;
    }
}
