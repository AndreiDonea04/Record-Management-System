#ifndef RMS_EXPORT_CSVEXPORTER_H
#define RMS_EXPORT_CSVEXPORTER_H

// Writes the records out as a CSV file that a spreadsheet will open.
//
// The rules are the ones in RFC 4180, which is what Excel and LibreOffice
// expect: a field that holds a comma, a quotation mark or a line break is
// wrapped in quotation marks, and a quotation mark inside such a field is
// doubled. Without that a title like `Emma, or the Orphan` would silently
// become two columns and every row after it would be one column out.
//
// The lines end in CRLF because the standard says so and because a stray
// spreadsheet on Windows still cares.

#include <cstddef>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

#include "domain/Book.h"

namespace rms {

class CsvExporter {
public:
    /// The first row of the file, naming the columns.
    static constexpr const char* kHeader = "ID,Title,Author,Year,Genre,Status";

    /// Writes the records to that path and hands back how many were written.
    /// Throws StorageError when the file cannot be written.
    std::size_t exportToFile(const std::vector<Book>& books,
                             const std::filesystem::path& path) const;

    /// The same, to a stream that is already open. This is what the tests use,
    /// and what makes the export easy to check without touching a disk.
    std::size_t write(const std::vector<Book>& books, std::ostream& out) const;

    /// One field, quoted if it has to be. Left alone if it does not.
    static std::string quote(const std::string& field);

private:
    /// One record as one row.
    static std::string row(const Book& book);
};

}  // namespace rms

#endif  // RMS_EXPORT_CSVEXPORTER_H
