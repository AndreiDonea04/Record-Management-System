#ifndef RMS_SERVICE_RECORDSERVICE_H
#define RMS_SERVICE_RECORDSERVICE_H

// The rules of the system, sitting between the menu and the store.
//
// The menu asks the questions and prints the answers; the store reads and
// writes. Everything in between belongs here: which ID the next record should
// get, what counts as a match when searching by words, and the decision that a
// record must exist before it can be changed.
//
// The service holds a RecordStore&, not a FileRecordStore&, so the same
// service runs unchanged over the file store, the MySQL store, or the small
// in-memory store the tests use.

#include <optional>
#include <string>
#include <vector>

#include "domain/Book.h"
#include "storage/RecordStore.h"

namespace rms {

class RecordService {
public:
    /// The store must outlive the service; the Application owns both.
    explicit RecordService(RecordStore& store) : store_(store) {}

    // --- the five operations the assignment asks for ------------------------

    /// Writes a new record. Throws DuplicateRecordError if the ID is taken.
    void addRecord(const Book& book);

    /// Every record, in the order they were added.
    std::vector<Book> allRecords() const;

    /// The record with that ID, or nothing. The caller says what "nothing"
    /// should look like on the screen.
    std::optional<Book> searchRecordByID(int id) const;

    /// Replaces the record that has the same ID, leaving it in its place.
    /// Throws RecordNotFoundError when there is nothing to replace.
    void updateRecord(const Book& book);

    /// Throws RecordNotFoundError when there is no record with that ID.
    void deleteRecord(int id);

    // --- the things that make the menu pleasant to use ----------------------

    /// The lowest free ID, offered as the default when adding a record. The
    /// highest ID in use plus one, or 1 when there is nothing yet.
    int suggestNextId() const;

    /// Every record whose title, author or genre holds the given words,
    /// whatever the case. An empty search hands back nothing.
    std::vector<Book> searchByText(const std::string& needle) const;

    /// How many records there are.
    std::size_t count() const { return store_.count(); }

    /// True when nothing has been added yet.
    bool empty() const { return store_.empty(); }

    /// Where the records are kept, for the menu to print.
    std::string storeDescription() const { return store_.description(); }

    /// The store underneath, for the parts that need it directly.
    RecordStore& store() noexcept { return store_; }

private:
    RecordStore& store_;
};

}  // namespace rms

#endif  // RMS_SERVICE_RECORDSERVICE_H
