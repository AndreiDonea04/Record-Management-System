#ifndef RMS_STORAGE_RECORDCODEC_H
#define RMS_STORAGE_RECORDCODEC_H

// Turns one record into one line of the data file, and back again.
//
// The line looks like this:
//
//     3|Dune|Frank Herbert|1965|Science fiction|1
//
// The fields are held apart by `|`. A `|` or a `\` typed by the user is
// written as `\p` and `\\`, so a title such as "Either|Or" comes back exactly
// as it went in. This is deliberately not CSV: the CSV file is something the
// user asks for and can change shape to suit a spreadsheet, while this format
// belongs to the program and stays as it is.

#include <cstddef>
#include <string>
#include <vector>

#include "domain/Book.h"

namespace rms {

class RecordCodec {
public:
    /// The character between two fields.
    static constexpr char kDelimiter = '|';
    /// The character that starts an escape.
    static constexpr char kEscape = '\\';
    /// How many fields a line must hold.
    static constexpr std::size_t kFieldCount = 6;

    /// One record as one line, with no line break at the end.
    std::string encode(const Book& book) const;

    /// Reads a line back. Throws CorruptRecordError, naming the line number,
    /// when the line cannot be understood.
    Book decode(const std::string& line, std::size_t lineNumber) const;

private:
    /// Protects the delimiter and the escape character inside one field.
    static std::string escape(const std::string& field);
    static std::string unescape(const std::string& field);

    /// Cuts a line at every delimiter that is not escaped.
    static std::vector<std::string> split(const std::string& line);

    /// A whole number and nothing else, or CorruptRecordError.
    static int parseInt(const std::string& text,
                        const std::string& field,
                        std::size_t lineNumber);
};

}  // namespace rms

#endif  // RMS_STORAGE_RECORDCODEC_H
