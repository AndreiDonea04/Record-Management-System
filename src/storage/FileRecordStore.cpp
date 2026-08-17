#include "storage/FileRecordStore.h"

#include <algorithm>
#include <fstream>
#include <system_error>
#include <utility>

#include "domain/Errors.h"

namespace rms {

namespace {

/// A line that carries no record: a comment or an empty line.
bool isSkippable(const std::string& line) {
    return line.empty() || line[0] == '#';
}

/// Files written on Windows and read on Linux keep their carriage return.
void stripCarriageReturn(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

}  // namespace

FileRecordStore::FileRecordStore(std::filesystem::path path) : path_(std::move(path)) {
    if (path_.empty()) {
        throw StorageError("No data file was given.");
    }
    ensureFile();
}

// --- reading -----------------------------------------------------------------

FileRecordStore::LoadResult FileRecordStore::load() const {
    LoadResult result;
    std::ifstream file(path_);
    if (!file) {
        if (!std::filesystem::exists(path_)) {
            return result;  // Nothing written yet is not a problem.
        }
        throw StorageError("The data file " + path_.string() + " cannot be opened for reading.");
    }

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        stripCarriageReturn(line);
        if (isSkippable(line)) {
            continue;
        }
        try {
            result.records.push_back(codec_.decode(line, lineNumber));
        } catch (const CorruptRecordError& error) {
            result.problems.emplace_back(error.what());
        }
    }
    return result;
}

std::vector<Book> FileRecordStore::all() const {
    return load().records;
}

std::optional<Book> FileRecordStore::findById(int id) const {
    const std::vector<Book> books = all();
    const auto found = std::find_if(books.begin(), books.end(),
                                    [id](const Book& book) { return book.id() == id; });
    if (found == books.end()) {
        return std::nullopt;
    }
    return *found;
}

// --- writing -----------------------------------------------------------------

void FileRecordStore::add(const Book& book) {
    if (findById(book.id()).has_value()) {
        throw DuplicateRecordError(book.id());
    }
    ensureFile();

    // A new record only ever goes at the end, so the file is opened to append
    // and the records that are already there are not touched.
    std::ofstream file(path_, std::ios::app);
    if (!file) {
        throw StorageError("The data file " + path_.string() + " cannot be opened for writing.");
    }
    file << codec_.encode(book) << '\n';
    if (!file) {
        throw StorageError("The record could not be written to " + path_.string() + ".");
    }
}

void FileRecordStore::update(const Book& book) {
    std::vector<Book> books = all();
    const auto found = std::find_if(books.begin(), books.end(), [&book](const Book& existing) {
        return existing.id() == book.id();
    });
    if (found == books.end()) {
        throw RecordNotFoundError(book.id());
    }
    // The record is replaced where it stands, so the order of the file does
    // not change and the user sees the list they had before.
    *found = book;
    writeAll(books);
}

void FileRecordStore::remove(int id) {
    std::vector<Book> books = all();
    const auto last = std::remove_if(books.begin(), books.end(),
                                     [id](const Book& book) { return book.id() == id; });
    if (last == books.end()) {
        throw RecordNotFoundError(id);
    }
    books.erase(last, books.end());
    writeAll(books);
}

void FileRecordStore::writeAll(const std::vector<Book>& books) const {
    const std::filesystem::path temporary = temporaryPath();
    {
        std::ofstream file(temporary, std::ios::trunc);
        if (!file) {
            throw StorageError("The temporary file " + temporary.string() + " cannot be written.");
        }
        file << kHeader << '\n';
        for (const Book& book : books) {
            file << codec_.encode(book) << '\n';
        }
        file.flush();
        if (!file) {
            throw StorageError("The records could not be written to " + temporary.string() + ".");
        }
    }

    // Only now, with a complete file on the disk, does the old one go. If the
    // program is killed before this line the old file is still whole.
    std::error_code code;
    std::filesystem::rename(temporary, path_, code);
    if (code) {
        std::filesystem::remove(temporary, code);
        throw StorageError("The data file " + path_.string() + " could not be replaced: " +
                           code.message());
    }
}

// --- the file itself ---------------------------------------------------------

void FileRecordStore::ensureFile() const {
    if (std::filesystem::exists(path_)) {
        return;
    }
    std::error_code code;
    if (path_.has_parent_path() && !path_.parent_path().empty()) {
        std::filesystem::create_directories(path_.parent_path(), code);
        if (code) {
            throw StorageError("The folder " + path_.parent_path().string() +
                               " could not be created: " + code.message());
        }
    }
    std::ofstream file(path_);
    if (!file) {
        throw StorageError("The data file " + path_.string() + " could not be created.");
    }
    file << kHeader << '\n';
}

std::filesystem::path FileRecordStore::temporaryPath() const {
    std::filesystem::path temporary = path_;
    temporary += ".tmp";
    return temporary;
}

std::string FileRecordStore::description() const {
    return "the file " + path_.string();
}

}  // namespace rms
