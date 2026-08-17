#include "cli/TablePrinter.h"

#include <algorithm>
#include <ostream>
#include <string>

namespace rms {

namespace {

const char* const kIdHead = "ID";
const char* const kTitleHead = "Title";
const char* const kAuthorHead = "Author";
const char* const kYearHead = "Year";
const char* const kGenreHead = "Genre";
const char* const kStatusHead = "Status";

/// The genre may be empty, and an empty cell in a table reads as a mistake.
std::string orDash(const std::string& text) {
    return text.empty() ? "-" : text;
}

}  // namespace

void TablePrinter::printTable(const std::vector<Book>& books) const {
    if (books.empty()) {
        out_ << "  There are no records to show yet.\n";
        return;
    }

    const Widths widths = measure(books);
    printRow(widths, kIdHead, kTitleHead, kAuthorHead, kYearHead, kGenreHead, kStatusHead);

    // The line under the heading is as long as the heading itself.
    const std::size_t total = widths.id + widths.title + widths.author + widths.year +
                              widths.genre + widths.status + 5 * 3 + 2;
    out_ << std::string(total, '-') << '\n';

    for (const Book& book : books) {
        printRow(widths, std::to_string(book.id()), book.title(), book.author(),
                 std::to_string(book.year()), orDash(book.genre()), book.statusText());
    }
    out_ << "\n  " << books.size() << (books.size() == 1 ? " record.\n" : " records.\n");
}

void TablePrinter::printDetail(const Book& book) const {
    out_ << "  ID      : " << book.id() << '\n'
         << "  Title   : " << book.title() << '\n'
         << "  Author  : " << book.author() << '\n'
         << "  Year    : " << book.year() << '\n'
         << "  Genre   : " << orDash(book.genre()) << '\n'
         << "  Status  : " << book.statusText() << '\n';
}

// --- the measuring -----------------------------------------------------------

TablePrinter::Widths TablePrinter::measure(const std::vector<Book>& books) {
    Widths widths;
    for (const Book& book : books) {
        widths.id = std::max(widths.id, std::to_string(book.id()).size());
        widths.title = std::max(widths.title, book.title().size());
        widths.author = std::max(widths.author, book.author().size());
        widths.genre = std::max(widths.genre, orDash(book.genre()).size());
        widths.status = std::max(widths.status, book.statusText().size());
    }
    // No column may grow past its ceiling, however long one title happens to be.
    widths.title = std::min(widths.title, kMaxTitle);
    widths.author = std::min(widths.author, kMaxAuthor);
    widths.genre = std::min(widths.genre, kMaxGenre);
    return widths;
}

std::string TablePrinter::fit(const std::string& text, std::size_t width) {
    if (text.size() == width) {
        return text;
    }
    if (text.size() < width) {
        return text + std::string(width - text.size(), ' ');
    }
    if (width <= 3) {
        return text.substr(0, width);
    }
    return text.substr(0, width - 3) + "...";
}

void TablePrinter::printRow(const Widths& widths,
                            const std::string& id,
                            const std::string& title,
                            const std::string& author,
                            const std::string& year,
                            const std::string& genre,
                            const std::string& status) const {
    out_ << "  " << fit(id, widths.id) << " | " << fit(title, widths.title) << " | "
         << fit(author, widths.author) << " | " << fit(year, widths.year) << " | "
         << fit(genre, widths.genre) << " | " << fit(status, widths.status) << '\n';
}

}  // namespace rms
