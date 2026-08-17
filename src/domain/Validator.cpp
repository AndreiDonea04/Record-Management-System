#include "domain/Validator.h"

#include <algorithm>
#include <cctype>
#include <ctime>

#include "domain/Errors.h"

namespace rms {

namespace {

/// The characters at both ends that are worth removing before anything else.
const char* const kBlanks = " \t\r\n";

}  // namespace

int Validator::maxYear() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return 2100;  // The clock is unreadable; fall back on a wide bound.
    }
    return local->tm_year + 1900 + 1;
}

// --- the checks --------------------------------------------------------------

void Validator::checkId(int id) {
    if (!isValidId(id)) {
        throw ValidationError("id",
                              "The ID must be a whole number between " +
                                  std::to_string(kMinId) + " and " +
                                  std::to_string(kMaxId) + ".");
    }
}

void Validator::checkTitle(const std::string& title) {
    checkText(title, "title", kMaxTitle, false);
}

void Validator::checkAuthor(const std::string& author) {
    checkText(author, "author", kMaxAuthor, false);
}

void Validator::checkGenre(const std::string& genre) {
    // The genre may be left out, so an empty genre is allowed here.
    checkText(genre, "genre", kMaxGenre, true);
}

void Validator::checkYear(int year) {
    if (!isValidYear(year)) {
        throw ValidationError("year",
                              "The year must be between " + std::to_string(kMinYear) +
                                  " and " + std::to_string(maxYear()) + ".");
    }
}

void Validator::checkText(const std::string& value,
                          const std::string& field,
                          std::size_t maxLength,
                          bool allowEmpty) {
    if (value.empty()) {
        if (allowEmpty) {
            return;
        }
        throw ValidationError(field, "The " + field + " cannot be left empty.");
    }
    if (value.size() > maxLength) {
        throw ValidationError(field, "The " + field + " cannot be longer than " +
                                         std::to_string(maxLength) + " characters.");
    }
    if (hasControlCharacter(value)) {
        throw ValidationError(field, "The " + field + " cannot hold control characters.");
    }
}

// --- the same checks, without an exception -----------------------------------

bool Validator::isValidId(int id) noexcept {
    return id >= kMinId && id <= kMaxId;
}

bool Validator::isValidYear(int year) noexcept {
    return year >= kMinYear && year <= maxYear();
}

// --- tidying up --------------------------------------------------------------

std::string Validator::trim(const std::string& text) {
    const std::size_t first = text.find_first_not_of(kBlanks);
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(kBlanks);
    return text.substr(first, last - first + 1);
}

bool Validator::hasControlCharacter(const std::string& text) noexcept {
    return std::any_of(text.begin(), text.end(), [](unsigned char character) {
        // Bytes above 127 carry the accented letters of UTF-8 and must stay.
        return character < 0x20 || character == 0x7F;
    });
}

}  // namespace rms
