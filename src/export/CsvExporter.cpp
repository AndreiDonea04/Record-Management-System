#include "export/CsvExporter.h"

#include <fstream>
#include <ostream>
#include <system_error>

#include "domain/Errors.h"

namespace rms {

namespace {

/// The line ending RFC 4180 asks for, whatever machine this is built on.
const char* const kNewline = "\r\n";

/// True when the field cannot be written as it stands.
bool needsQuoting(const std::string& field) {
    return field.find_first_of(",\"\r\n") != std::string::npos;
}

}  // namespace

std::string CsvExporter::quote(const std::string& field) {
    if (!needsQuoting(field)) {
        return field;
    }
    std::string result = "\"";
    result.reserve(field.size() + 4);
    for (const char character : field) {
        if (character == '"') {
            result += "\"\"";  // A quotation mark is written twice inside quotes.
        } else {
            result += character;
        }
    }
    result += '"';
    return result;
}

std::string CsvExporter::row(const Book& book) {
    return std::to_string(book.id()) + ',' + quote(book.title()) + ',' + quote(book.author()) +
           ',' + std::to_string(book.year()) + ',' + quote(book.genre()) + ',' +
           quote(book.statusText());
}

std::size_t CsvExporter::write(const std::vector<Book>& books, std::ostream& out) const {
    out << kHeader << kNewline;
    for (const Book& book : books) {
        out << row(book) << kNewline;
    }
    return books.size();
}

std::size_t CsvExporter::exportToFile(const std::vector<Book>& books,
                                      const std::filesystem::path& path) const {
    if (path.empty()) {
        throw ValidationError("file", "No file name was given for the export.");
    }
    if (path.has_parent_path() && !path.parent_path().empty()) {
        std::error_code code;
        std::filesystem::create_directories(path.parent_path(), code);
        if (code) {
            throw StorageError("The folder " + path.parent_path().string() +
                               " could not be created: " + code.message());
        }
    }

    // Opened in binary so the CRLF written above is the CRLF that lands on the
    // disk, instead of Windows turning it into CR CR LF.
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        throw StorageError("The file " + path.string() + " cannot be opened for writing.");
    }

    const std::size_t written = write(books, file);
    file.flush();
    if (!file) {
        throw StorageError("The records could not be written to " + path.string() + ".");
    }
    return written;
}

}  // namespace rms
