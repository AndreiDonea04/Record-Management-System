#ifndef RMS_STORAGE_RECORDSTORE_H
#define RMS_STORAGE_RECORDSTORE_H

// What every place that can keep records has to be able to do.
//
// This is the hinge of the whole program. Nothing above this file knows
// whether the records sit in a text file or in a MySQL table; it only holds a
// RecordStore& and calls these six functions. That is why a second kind of
// storage could be added without a single line changing in the service, the
// menu or the CSV export.

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "domain/Book.h"

namespace rms {

class RecordStore {
public:
    virtual ~RecordStore() = default;

    /// Writes one new record. Throws DuplicateRecordError when the ID is taken.
    virtual void add(const Book& book) = 0;

    /// Every record, in the order they were written.
    virtual std::vector<Book> all() const = 0;

    /// The record with that ID, or nothing when there is none.
    virtual std::optional<Book> findById(int id) const = 0;

    /// Overwrites the record that has the same ID, leaving it where it is.
    /// Throws RecordNotFoundError when there is no such record.
    virtual void update(const Book& book) = 0;

    /// Throws RecordNotFoundError when there is no record with that ID.
    virtual void remove(int id) = 0;

    /// How many records are kept. The default counts them; a store that knows
    /// the number without reading everything should say so itself.
    virtual std::size_t count() const { return all().size(); }

    /// True when the store holds no records at all.
    bool empty() const { return count() == 0; }

    /// Where the records are being kept, in words, for the menu to print.
    virtual std::string description() const = 0;
};

}  // namespace rms

#endif  // RMS_STORAGE_RECORDSTORE_H
