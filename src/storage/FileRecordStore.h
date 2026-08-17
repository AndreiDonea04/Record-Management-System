#ifndef RMS_STORAGE_FILERECORDSTORE_H
#define RMS_STORAGE_FILERECORDSTORE_H

// Keeps the records in one text file, one record per line.
//
// Nothing is held in memory between two calls: every function opens the file,
// does its work and closes it again. For a few thousand books that costs
// nothing, and it means the file on the disk is always the truth. Two copies of
// the program started by mistake cannot drift apart, and there is no cache to
// go stale.
//
// Adding appends a single line. Updating and deleting have to rewrite the file,
// and that rewrite goes to a temporary file which is only renamed over the real
// one once it is complete, so a crash in the middle leaves the old file whole.

#include <filesystem>
#include <string>
#include <vector>

#include "storage/RecordCodec.h"
#include "storage/RecordStore.h"

namespace rms {

class FileRecordStore : public RecordStore {
public:
    /// What came back from reading the file: the records, and the lines that
    /// could not be read. A damaged line is skipped rather than allowed to
    /// stop the program, so one bad line never costs the user the other 500.
    struct LoadResult {
        std::vector<Book> records;
        std::vector<std::string> problems;
    };

    /// The first line of a data file, so the file can be recognised again.
    static constexpr const char* kHeader =
        "# Record Management System data file - format 1";

    explicit FileRecordStore(std::filesystem::path path);

    // --- what a RecordStore has to do ---------------------------------------
    void add(const Book& book) override;
    std::vector<Book> all() const override;
    std::optional<Book> findById(int id) const override;
    void update(const Book& book) override;
    void remove(int id) override;
    std::string description() const override;

    // --- what only a file can offer -----------------------------------------
    /// Reads the file and hands back the records together with the trouble.
    LoadResult load() const;

    /// Where the records are kept.
    const std::filesystem::path& path() const noexcept { return path_; }

private:
    /// Makes the folder and writes the header, if the file is not there yet.
    void ensureFile() const;

    /// Writes every record to a temporary file and renames it over the real
    /// one, so the data file is never half written.
    void writeAll(const std::vector<Book>& books) const;

    /// The path of that temporary file.
    std::filesystem::path temporaryPath() const;

    std::filesystem::path path_;
    RecordCodec codec_;
};

}  // namespace rms

#endif  // RMS_STORAGE_FILERECORDSTORE_H
