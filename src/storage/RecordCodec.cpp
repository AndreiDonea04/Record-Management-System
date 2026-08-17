#include "storage/RecordCodec.h"

#include <string>

#include "domain/Errors.h"

namespace rms {

std::string RecordCodec::encode(const Book& book) const {
    std::string line;
    line.reserve(book.title().size() + book.author().size() + 40);
    line += std::to_string(book.id());
    line += kDelimiter;
    line += escape(book.title());
    line += kDelimiter;
    line += escape(book.author());
    line += kDelimiter;
    line += std::to_string(book.year());
    line += kDelimiter;
    line += escape(book.genre());
    line += kDelimiter;
    line += book.available() ? '1' : '0';
    return line;
}

Book RecordCodec::decode(const std::string& line, std::size_t lineNumber) const {
    const std::vector<std::string> fields = split(line);
    if (fields.size() != kFieldCount) {
        throw CorruptRecordError(lineNumber,
                                 "expected " + std::to_string(kFieldCount) +
                                     " fields but found " + std::to_string(fields.size()));
    }

    const int id = parseInt(fields[0], "ID", lineNumber);
    const int year = parseInt(fields[3], "year", lineNumber);
    const std::string& availableField = fields[5];
    if (availableField != "0" && availableField != "1") {
        throw CorruptRecordError(lineNumber,
                                 "the availability must be 0 or 1 but is \"" +
                                     availableField + "\"");
    }

    try {
        return Book(id, unescape(fields[1]), unescape(fields[2]), year,
                    unescape(fields[4]), availableField == "1");
    } catch (const ValidationError& error) {
        // The line was readable but holds a value the program would never have
        // written, so someone edited the file by hand. Say which line it is.
        throw CorruptRecordError(lineNumber, error.what());
    }
}

// --- the escaping ------------------------------------------------------------

std::string RecordCodec::escape(const std::string& field) {
    std::string result;
    result.reserve(field.size());
    for (const char character : field) {
        switch (character) {
            case kEscape:    result += "\\\\"; break;
            case kDelimiter: result += "\\p";  break;
            case '\n':       result += "\\n";  break;
            case '\r':       result += "\\r";  break;
            default:         result += character;
        }
    }
    return result;
}

std::string RecordCodec::unescape(const std::string& field) {
    std::string result;
    result.reserve(field.size());
    for (std::size_t index = 0; index < field.size(); ++index) {
        if (field[index] != kEscape || index + 1 >= field.size()) {
            result += field[index];
            continue;
        }
        const char next = field[++index];
        switch (next) {
            case '\\': result += kEscape;    break;
            case 'p':  result += kDelimiter; break;
            case 'n':  result += '\n';       break;
            case 'r':  result += '\r';       break;
            // An escape nobody wrote: keep both characters rather than lose one.
            default:   result += kEscape; result += next;
        }
    }
    return result;
}

std::vector<std::string> RecordCodec::split(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t index = 0; index < line.size(); ++index) {
        const char character = line[index];
        if (character == kEscape && index + 1 < line.size()) {
            // Both characters of an escape travel together, so an escaped
            // delimiter does not start a new field.
            current += character;
            current += line[++index];
        } else if (character == kDelimiter) {
            fields.push_back(current);
            current.clear();
        } else {
            current += character;
        }
    }
    fields.push_back(current);
    return fields;
}

int RecordCodec::parseInt(const std::string& text,
                          const std::string& field,
                          std::size_t lineNumber) {
    if (text.empty()) {
        throw CorruptRecordError(lineNumber, "the " + field + " is missing");
    }
    try {
        std::size_t consumed = 0;
        const int value = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            throw CorruptRecordError(lineNumber,
                                     "the " + field + " \"" + text + "\" is not a number");
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw CorruptRecordError(lineNumber,
                                 "the " + field + " \"" + text + "\" is not a number");
    } catch (const std::out_of_range&) {
        throw CorruptRecordError(lineNumber,
                                 "the " + field + " \"" + text + "\" is far too large");
    }
}

}  // namespace rms
