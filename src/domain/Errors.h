#ifndef RMS_DOMAIN_ERRORS_H
#define RMS_DOMAIN_ERRORS_H

// Every error the program raises on purpose comes from RecordError, so the
// menu can catch that one type and print the message instead of letting the
// program fall over. The subclasses exist so the code that catches can tell
// the cases apart when it needs to.

#include <stdexcept>
#include <string>

namespace rms {

/// Base of every error this program throws on purpose.
class RecordError : public std::runtime_error {
public:
    explicit RecordError(const std::string& message)
        : std::runtime_error(message) {}
};

/// A field of a record does not hold a value that is allowed.
class ValidationError : public RecordError {
public:
    ValidationError(std::string field, const std::string& message)
        : RecordError(message), field_(std::move(field)) {}

    /// The name of the field that was wrong, e.g. "year".
    const std::string& field() const noexcept { return field_; }

private:
    std::string field_;
};

/// No record with the asked-for ID is in the store.
class RecordNotFoundError : public RecordError {
public:
    explicit RecordNotFoundError(int id)
        : RecordError("No record with ID " + std::to_string(id) + " was found."),
          id_(id) {}

    int id() const noexcept { return id_; }

private:
    int id_;
};

/// A record with that ID is in the store already.
class DuplicateRecordError : public RecordError {
public:
    explicit DuplicateRecordError(int id)
        : RecordError("A record with ID " + std::to_string(id) + " already exists."),
          id_(id) {}

    int id() const noexcept { return id_; }

private:
    int id_;
};

/// A file could not be opened, read or written.
class StorageError : public RecordError {
public:
    explicit StorageError(const std::string& message) : RecordError(message) {}
};

/// A line of the data file cannot be read back into a record.
class CorruptRecordError : public StorageError {
public:
    CorruptRecordError(std::size_t line, const std::string& reason)
        : StorageError("Line " + std::to_string(line) + " of the data file is damaged: " + reason),
          line_(line) {}

    std::size_t line() const noexcept { return line_; }

private:
    std::size_t line_;
};

}  // namespace rms

#endif  // RMS_DOMAIN_ERRORS_H
