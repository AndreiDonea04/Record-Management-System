#ifndef RMS_CLI_TABLEPRINTER_H
#define RMS_CLI_TABLEPRINTER_H

// Prints records as a table that lines up.
//
// The width of each column is measured from the records that are about to be
// printed, so a shelf of short titles gives a narrow table instead of a wide
// one full of spaces. Each column still has a ceiling, because a 120 character
// title would push everything else off the screen; anything longer than the
// ceiling ends in "...".

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

#include "domain/Book.h"

namespace rms {

class TablePrinter {
public:
    // --- the widest a column is allowed to become ---------------------------
    static constexpr std::size_t kMaxTitle = 40;
    static constexpr std::size_t kMaxAuthor = 26;
    static constexpr std::size_t kMaxGenre = 18;

    explicit TablePrinter(std::ostream& out) : out_(out) {}

    /// The whole table, with the heading and a line underneath. An empty list
    /// prints a sentence saying so instead of an empty frame.
    void printTable(const std::vector<Book>& books) const;

    /// One record, field by field, for when a search has found exactly one.
    void printDetail(const Book& book) const;

private:
    /// How wide each column has to be for these records.
    struct Widths {
        std::size_t id = 2;
        std::size_t title = 5;
        std::size_t author = 6;
        std::size_t year = 4;
        std::size_t genre = 5;
        std::size_t status = 6;
    };

    static Widths measure(const std::vector<Book>& books);

    /// The text padded with spaces to exactly that width, or cut short with
    /// "..." when it does not fit.
    static std::string fit(const std::string& text, std::size_t width);

    void printRow(const Widths& widths,
                  const std::string& id,
                  const std::string& title,
                  const std::string& author,
                  const std::string& year,
                  const std::string& genre,
                  const std::string& status) const;

    std::ostream& out_;
};

}  // namespace rms

#endif  // RMS_CLI_TABLEPRINTER_H
