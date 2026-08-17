#ifndef RMS_DOMAIN_BOOK_H
#define RMS_DOMAIN_BOOK_H

// One record of the system: a book on the shelf of a library.
//
// The fields are private and are reached through the setters, and every setter
// asks the Validator first. That is the whole point of the class: once a Book
// object exists it is known to hold values that are allowed, so nothing further
// down, not the store and not the CSV export, has to check again.

#include <string>

namespace rms {

class Book {
public:
    /// An empty record, used while the menu is still asking for the fields.
    Book() = default;

    /// A complete record. Throws ValidationError when a field is not allowed.
    Book(int id,
         std::string title,
         std::string author,
         int year,
         std::string genre = "",
         bool available = true);

    // --- reading the fields -------------------------------------------------
    int id() const noexcept { return id_; }
    const std::string& title() const noexcept { return title_; }
    const std::string& author() const noexcept { return author_; }
    int year() const noexcept { return year_; }
    const std::string& genre() const noexcept { return genre_; }
    bool available() const noexcept { return available_; }

    // --- writing the fields, each one checked -------------------------------
    void setId(int id);
    void setTitle(std::string title);
    void setAuthor(std::string author);
    void setYear(int year);
    void setGenre(std::string genre);
    void setAvailable(bool available) noexcept { available_ = available; }

    // --- what the record looks like on the screen ---------------------------
    /// "Available" or "On loan", the words used in the table and in the CSV.
    std::string statusText() const;

    /// One short line, e.g. `#3 "Dune" by Frank Herbert (1965)`. Used by the
    /// messages that confirm what has just been done.
    std::string summary() const;

    /// Two records are the same record when they hold the same ID. The store
    /// treats the ID as the key, so equality follows the same idea.
    bool operator==(const Book& other) const noexcept { return id_ == other.id_; }
    bool operator!=(const Book& other) const noexcept { return !(*this == other); }

private:
    int id_ = 0;
    std::string title_;
    std::string author_;
    int year_ = 0;
    std::string genre_;
    bool available_ = true;
};

}  // namespace rms

#endif  // RMS_DOMAIN_BOOK_H
