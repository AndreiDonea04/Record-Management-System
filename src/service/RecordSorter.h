#ifndef RMS_SERVICE_RECORDSORTER_H
#define RMS_SERVICE_RECORDSORTER_H

// Putting the records in order.
//
// Each way of ordering is its own small class behind RecordComparator, and
// RecordSorter takes any one of them. Ordering the other way round is not four
// more classes: Descending wraps a comparator and turns its answer round, so
// eight orderings come out of five classes.
//
// Comparing titles and authors ignores the case, because a list where "the
// Hobbit" sits far away from "The Hobbit" is not the list a reader expects.

#include <memory>
#include <string>
#include <vector>

#include "domain/Book.h"

namespace rms {

/// One way of deciding which of two records comes first.
class RecordComparator {
public:
    virtual ~RecordComparator() = default;

    /// True when the first record belongs above the second.
    virtual bool before(const Book& first, const Book& second) const = 0;

    /// What this ordering is called, for the menu and the heading.
    virtual std::string name() const = 0;
};

/// Lowest ID first, which is the order the records were added in.
class ById : public RecordComparator {
public:
    bool before(const Book& first, const Book& second) const override;
    std::string name() const override { return "ID"; }
};

/// A to Z by title, ignoring the case.
class ByTitle : public RecordComparator {
public:
    bool before(const Book& first, const Book& second) const override;
    std::string name() const override { return "title"; }
};

/// A to Z by the author field as it was typed, and by title within one author.
/// Note that this is not by surname: "Frank Herbert" files under F. Finding
/// the surname in a free line of text cannot be done reliably, so a user who
/// wants shelf order should enter the author as "Herbert, Frank".
class ByAuthor : public RecordComparator {
public:
    bool before(const Book& first, const Book& second) const override;
    std::string name() const override { return "author"; }
};

/// Oldest first, and by title within one year.
class ByYear : public RecordComparator {
public:
    bool before(const Book& first, const Book& second) const override;
    std::string name() const override { return "year"; }
};

/// Any other comparator, the other way round.
class Descending : public RecordComparator {
public:
    explicit Descending(std::unique_ptr<RecordComparator> inner);

    bool before(const Book& first, const Book& second) const override;
    std::string name() const override;

private:
    std::unique_ptr<RecordComparator> inner_;
};

/// Applies a comparator to a list of records.
class RecordSorter {
public:
    /// A sorted copy. The original list is left alone, because the order on
    /// the screen is a way of looking at the records, not a change to them:
    /// nothing is written back to the file.
    ///
    /// The sort is stable, so records the comparator cannot tell apart stay in
    /// the order they came in.
    static std::vector<Book> sorted(std::vector<Book> books, const RecordComparator& comparator);

    /// Builds a comparator from the letter the menu offers: i, t, a or y,
    /// turned round when `descending` is asked for. Throws ValidationError on
    /// any other letter.
    static std::unique_ptr<RecordComparator> comparatorFor(char field, bool descending);

    /// Smaller first, ignoring the case. Shared by the title and author
    /// comparators and useful on its own to the tests.
    static bool lessIgnoringCase(const std::string& first, const std::string& second);
};

}  // namespace rms

#endif  // RMS_SERVICE_RECORDSORTER_H
