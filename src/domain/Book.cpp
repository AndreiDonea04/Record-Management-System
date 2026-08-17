#include "domain/Book.h"

#include "domain/Validator.h"

namespace rms {

Book::Book(int id,
           std::string title,
           std::string author,
           int year,
           std::string genre,
           bool available) {
    // The setters are used instead of the initialiser list so that a Book can
    // never be built around a value the setters would have refused.
    setId(id);
    setTitle(std::move(title));
    setAuthor(std::move(author));
    setYear(year);
    setGenre(std::move(genre));
    setAvailable(available);
}

// --- writing the fields ------------------------------------------------------

void Book::setId(int id) {
    Validator::checkId(id);
    id_ = id;
}

void Book::setTitle(std::string title) {
    title = Validator::trim(title);
    Validator::checkTitle(title);
    title_ = std::move(title);
}

void Book::setAuthor(std::string author) {
    author = Validator::trim(author);
    Validator::checkAuthor(author);
    author_ = std::move(author);
}

void Book::setYear(int year) {
    Validator::checkYear(year);
    year_ = year;
}

void Book::setGenre(std::string genre) {
    genre = Validator::trim(genre);
    Validator::checkGenre(genre);
    genre_ = std::move(genre);
}

// --- what the record looks like on the screen --------------------------------

std::string Book::statusText() const {
    return available_ ? "Available" : "On loan";
}

std::string Book::summary() const {
    return "#" + std::to_string(id_) + " \"" + title_ + "\" by " + author_ +
           " (" + std::to_string(year_) + ")";
}

}  // namespace rms
