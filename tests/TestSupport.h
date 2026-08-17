#ifndef RMS_TESTS_TESTSUPPORT_H
#define RMS_TESTS_TESTSUPPORT_H

// The two things several test files both need.
//
// TempDir gives a test a folder of its own under the system temporary folder
// and takes it away again at the end, however the test finishes. No test ever
// writes near the real data file.
//
// MemoryRecordStore is a whole RecordStore that keeps the records in a vector.
// It is here rather than in src/ because the program has no use for it, but it
// makes the point that the interface is worth having: RecordService is tested
// against it without a file or a database anywhere.

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "domain/Book.h"
#include "domain/Errors.h"
#include "storage/RecordStore.h"

namespace testing {

/// A folder that exists for as long as the test does.
class TempDir {
public:
    TempDir() {
        static std::mt19937 generator(std::random_device{}());
        std::uniform_int_distribution<int> digits(100000, 999999);
        for (int attempt = 0; attempt < 20; ++attempt) {
            std::filesystem::path candidate = std::filesystem::temp_directory_path() /
                                              ("rms_test_" + std::to_string(digits(generator)));
            std::error_code code;
            if (std::filesystem::create_directory(candidate, code)) {
                path_ = std::move(candidate);
                return;
            }
        }
        throw rms::StorageError("A temporary folder for the tests could not be made.");
    }

    ~TempDir() {
        std::error_code code;
        std::filesystem::remove_all(path_, code);  // Nothing to do if it fails.
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const noexcept { return path_; }

    /// A path inside the folder. The file itself is not made.
    std::filesystem::path file(const std::string& name) const { return path_ / name; }

    /// Writes a file with exactly that content, for the tests that need a data
    /// file the program did not write.
    void writeFile(const std::string& name, const std::string& content) const {
        std::ofstream out(file(name), std::ios::binary | std::ios::trunc);
        out << content;
    }

    /// Reads a file back exactly as it is, line endings and all.
    std::string readFile(const std::string& name) const {
        std::ifstream in(file(name), std::ios::binary);
        std::ostringstream buffer;
        buffer << in.rdbuf();
        return buffer.str();
    }

private:
    std::filesystem::path path_;
};

/// A RecordStore that keeps everything in memory.
class MemoryRecordStore : public rms::RecordStore {
public:
    void add(const rms::Book& book) override {
        if (findById(book.id()).has_value()) {
            throw rms::DuplicateRecordError(book.id());
        }
        books_.push_back(book);
    }

    std::vector<rms::Book> all() const override { return books_; }

    std::optional<rms::Book> findById(int id) const override {
        const auto found = std::find_if(books_.begin(), books_.end(),
                                        [id](const rms::Book& book) { return book.id() == id; });
        if (found == books_.end()) {
            return std::nullopt;
        }
        return *found;
    }

    void update(const rms::Book& book) override {
        const auto found = std::find_if(books_.begin(), books_.end(),
                                        [&book](const rms::Book& existing) {
                                            return existing.id() == book.id();
                                        });
        if (found == books_.end()) {
            throw rms::RecordNotFoundError(book.id());
        }
        *found = book;
    }

    void remove(int id) override {
        const auto last = std::remove_if(books_.begin(), books_.end(),
                                         [id](const rms::Book& book) { return book.id() == id; });
        if (last == books_.end()) {
            throw rms::RecordNotFoundError(id);
        }
        books_.erase(last, books_.end());
    }

    std::string description() const override { return "memory"; }

private:
    std::vector<rms::Book> books_;
};

/// A book with sensible values, so a test only has to say what it cares about.
inline rms::Book makeBook(int id,
                          const std::string& title = "A Title",
                          const std::string& author = "An Author",
                          int year = 2000,
                          const std::string& genre = "Fiction",
                          bool available = true) {
    return rms::Book(id, title, author, year, genre, available);
}

}  // namespace testing

#endif  // RMS_TESTS_TESTSUPPORT_H
