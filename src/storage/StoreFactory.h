#ifndef RMS_STORAGE_STOREFACTORY_H
#define RMS_STORAGE_STOREFACTORY_H

// Builds the store the user asked for on the command line.
//
// main() should not have to know which stores exist or what each one needs to
// be opened. It says "a file here" or "this MySQL connection" and gets back a
// RecordStore it can hand straight to the service.
//
// This is also the one place that knows whether the program was built with
// MySQL in it. Asking for MySQL from a build without it gets a sentence
// explaining how to build it, rather than an option that quietly does nothing.

#include <filesystem>
#include <memory>
#include <string>

#include "storage/RecordStore.h"

namespace rms {

class StoreFactory {
public:
    /// A store kept in that file. The file and its folder are made when they
    /// are not there yet.
    static std::unique_ptr<RecordStore> openFile(const std::filesystem::path& path);

    /// A store kept in MySQL, from a string like root@localhost/library.
    /// Throws StorageError when the program was built without MySQL.
    static std::unique_ptr<RecordStore> openMySql(const std::string& dsn);

    /// True when this build can talk to MySQL at all.
    static bool hasMySqlSupport() noexcept;
};

}  // namespace rms

#endif  // RMS_STORAGE_STOREFACTORY_H
