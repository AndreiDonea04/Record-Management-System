#include "service/RecordSorter.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include "domain/Errors.h"

namespace rms {

namespace {

/// Two letters compared as though both were small.
int compareIgnoringCase(const std::string& first, const std::string& second) {
    const std::size_t shorter = std::min(first.size(), second.size());
    for (std::size_t index = 0; index < shorter; ++index) {
        const int left = std::tolower(static_cast<unsigned char>(first[index]));
        const int right = std::tolower(static_cast<unsigned char>(second[index]));
        if (left != right) {
            return left < right ? -1 : 1;
        }
    }
    if (first.size() == second.size()) {
        return 0;
    }
    return first.size() < second.size() ? -1 : 1;
}

}  // namespace

bool RecordSorter::lessIgnoringCase(const std::string& first, const std::string& second) {
    return compareIgnoringCase(first, second) < 0;
}

// --- the orderings -----------------------------------------------------------

bool ById::before(const Book& first, const Book& second) const {
    return first.id() < second.id();
}

bool ByTitle::before(const Book& first, const Book& second) const {
    return RecordSorter::lessIgnoringCase(first.title(), second.title());
}

bool ByAuthor::before(const Book& first, const Book& second) const {
    const int byAuthor = compareIgnoringCase(first.author(), second.author());
    if (byAuthor != 0) {
        return byAuthor < 0;
    }
    // One author with several books reads best in the order of the titles.
    return RecordSorter::lessIgnoringCase(first.title(), second.title());
}

bool ByYear::before(const Book& first, const Book& second) const {
    if (first.year() != second.year()) {
        return first.year() < second.year();
    }
    return RecordSorter::lessIgnoringCase(first.title(), second.title());
}

Descending::Descending(std::unique_ptr<RecordComparator> inner) : inner_(std::move(inner)) {
    if (!inner_) {
        throw ValidationError("sort", "There is no ordering to turn round.");
    }
}

bool Descending::before(const Book& first, const Book& second) const {
    // The two records are handed over the other way round, which is enough to
    // reverse any ordering that is a proper one.
    return inner_->before(second, first);
}

std::string Descending::name() const {
    return inner_->name() + ", highest first";
}

// --- using them --------------------------------------------------------------

std::vector<Book> RecordSorter::sorted(std::vector<Book> books,
                                       const RecordComparator& comparator) {
    std::stable_sort(books.begin(), books.end(),
                     [&comparator](const Book& first, const Book& second) {
                         return comparator.before(first, second);
                     });
    return books;
}

std::unique_ptr<RecordComparator> RecordSorter::comparatorFor(char field, bool descending) {
    std::unique_ptr<RecordComparator> comparator;
    switch (field) {
        case 'i': comparator = std::make_unique<ById>();     break;
        case 't': comparator = std::make_unique<ByTitle>();  break;
        case 'a': comparator = std::make_unique<ByAuthor>(); break;
        case 'y': comparator = std::make_unique<ByYear>();   break;
        default:
            throw ValidationError("sort", std::string("There is no ordering called \"") + field +
                                              "\". Choose i, t, a or y.");
    }
    if (descending) {
        comparator = std::make_unique<Descending>(std::move(comparator));
    }
    return comparator;
}

}  // namespace rms
