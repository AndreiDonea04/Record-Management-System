#include "storage/MySqlRecordStore.h"

#ifdef RMS_WITH_MYSQL

#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <mysql_driver.h>

#include <utility>

#include "domain/Errors.h"

namespace rms {

/// The connector types live here and nowhere else in the program.
struct MySqlRecordStore::Connection {
    std::unique_ptr<sql::Connection> handle;
};

namespace {

/// Turns the connector's own exception into one of ours, so the menu catches
/// a database that has gone away exactly as it catches a file that will not
/// open, and prints it in the same place.
[[noreturn]] void rethrow(const sql::SQLException& error, const std::string& doing) {
    throw StorageError("MySQL could not " + doing + ": " + error.what());
}

/// One row of a result as a Book.
Book readRow(sql::ResultSet& row) {
    return Book(row.getInt("id"), row.getString("title"), row.getString("author"),
                row.getInt("year"), row.getString("genre"), row.getBoolean("available"));
}

}  // namespace

MySqlRecordStore::MySqlRecordStore(MySqlSettings settings)
    : settings_(std::move(settings)), connection_(std::make_unique<Connection>()) {
    try {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        connection_->handle.reset(
            driver->connect(settings_.url(), settings_.user(), settings_.password()));

        // The name of a database cannot travel as a `?`, so it was checked
        // against isSafeIdentifier while the command line was being read.
        connection_->handle->setSchema(settings_.database());

        std::unique_ptr<sql::Statement> statement(connection_->handle->createStatement());
        statement->execute(RecordSql::kCreateTable);
    } catch (const sql::SQLException& error) {
        rethrow(error, "open " + settings_.describe());
    }
}

MySqlRecordStore::~MySqlRecordStore() = default;

// --- reading -----------------------------------------------------------------

std::vector<Book> MySqlRecordStore::all() const {
    std::vector<Book> books;
    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->handle->prepareStatement(RecordSql::kSelectAll));
        std::unique_ptr<sql::ResultSet> rows(statement->executeQuery());
        while (rows->next()) {
            books.push_back(readRow(*rows));
        }
    } catch (const sql::SQLException& error) {
        rethrow(error, "read the records");
    }
    return books;
}

std::optional<Book> MySqlRecordStore::findById(int id) const {
    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->handle->prepareStatement(RecordSql::kSelectById));
        statement->setInt(1, id);
        std::unique_ptr<sql::ResultSet> rows(statement->executeQuery());
        if (!rows->next()) {
            return std::nullopt;
        }
        return readRow(*rows);
    } catch (const sql::SQLException& error) {
        rethrow(error, "look for the record with ID " + std::to_string(id));
    }
}

std::size_t MySqlRecordStore::count() const {
    // The server can count without sending every row over the wire, which is
    // the one place where this store can do better than reading everything.
    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->handle->prepareStatement(RecordSql::kCount));
        std::unique_ptr<sql::ResultSet> rows(statement->executeQuery());
        if (!rows->next()) {
            return 0;
        }
        return static_cast<std::size_t>(rows->getInt(1));
    } catch (const sql::SQLException& error) {
        rethrow(error, "count the records");
    }
}

// --- writing -----------------------------------------------------------------

void MySqlRecordStore::add(const Book& book) {
    if (findById(book.id()).has_value()) {
        throw DuplicateRecordError(book.id());
    }
    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->handle->prepareStatement(RecordSql::kInsert));
        statement->setInt(1, book.id());
        statement->setString(2, book.title());
        statement->setString(3, book.author());
        statement->setInt(4, book.year());
        statement->setString(5, book.genre());
        statement->setBoolean(6, book.available());
        statement->executeUpdate();
    } catch (const sql::SQLException& error) {
        rethrow(error, "add the record " + book.summary());
    }
}

void MySqlRecordStore::update(const Book& book) {
    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->handle->prepareStatement(RecordSql::kUpdate));
        statement->setString(1, book.title());
        statement->setString(2, book.author());
        statement->setInt(3, book.year());
        statement->setString(4, book.genre());
        statement->setBoolean(5, book.available());
        statement->setInt(6, book.id());
        if (statement->executeUpdate() == 0) {
            // No row carried that ID, so there was nothing to change.
            throw RecordNotFoundError(book.id());
        }
    } catch (const sql::SQLException& error) {
        rethrow(error, "change the record with ID " + std::to_string(book.id()));
    }
}

void MySqlRecordStore::remove(int id) {
    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->handle->prepareStatement(RecordSql::kDelete));
        statement->setInt(1, id);
        if (statement->executeUpdate() == 0) {
            throw RecordNotFoundError(id);
        }
    } catch (const sql::SQLException& error) {
        rethrow(error, "delete the record with ID " + std::to_string(id));
    }
}

std::string MySqlRecordStore::description() const {
    return settings_.describe();
}

}  // namespace rms

#endif  // RMS_WITH_MYSQL
