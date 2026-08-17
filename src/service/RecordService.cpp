#include "service/RecordService.h"

#include <algorithm>
#include <cctype>

#include "domain/Errors.h"
#include "domain/Validator.h"

namespace rms {

namespace {

/// The same text with every letter made small, so a search does not care
/// whether the user typed "Dune" or "dune".
std::string lowered(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return result;
}

}  // namespace

// --- the five operations -----------------------------------------------------

void RecordService::addRecord(const Book& book) {
    store_.add(book);
}

std::vector<Book> RecordService::allRecords() const {
    return store_.all();
}

std::optional<Book> RecordService::searchRecordByID(int id) const {
    // The ID is checked before the store is asked, so a nonsense ID such as -4
    // is answered with a clear message instead of a plain "not found".
    Validator::checkId(id);
    return store_.findById(id);
}

void RecordService::updateRecord(const Book& book) {
    store_.update(book);
}

void RecordService::deleteRecord(int id) {
    Validator::checkId(id);
    store_.remove(id);
}

// --- the helpers -------------------------------------------------------------

int RecordService::suggestNextId() const {
    const std::vector<Book> books = store_.all();
    int highest = 0;
    for (const Book& book : books) {
        highest = std::max(highest, book.id());
    }
    if (highest >= Validator::kMaxId) {
        // Every ID up to the limit is spoken for; the user has to pick one of
        // the gaps by hand, so nothing sensible can be suggested.
        throw ValidationError("id", "The highest ID has been reached, no new one can be suggested.");
    }
    return highest + 1;
}

std::vector<Book> RecordService::searchByText(const std::string& needle) const {
    const std::string trimmed = Validator::trim(needle);
    if (trimmed.empty()) {
        return {};
    }
    const std::string wanted = lowered(trimmed);

    std::vector<Book> matches;
    for (const Book& book : store_.all()) {
        const bool hit = lowered(book.title()).find(wanted) != std::string::npos ||
                         lowered(book.author()).find(wanted) != std::string::npos ||
                         lowered(book.genre()).find(wanted) != std::string::npos;
        if (hit) {
            matches.push_back(book);
        }
    }
    return matches;
}

}  // namespace rms
