#ifndef RMS_STORAGE_MYSQLRECORDSTORE_H
#define RMS_STORAGE_MYSQLRECORDSTORE_H

// The same records, kept in a MySQL table instead of a file.
//
// This class is the reason RecordStore is an abstract class rather than the
// file store with a nicer name. Nothing above it changes: RecordService, the
// menu, the sorting and the CSV export all carry on calling the same six
// functions, and the program is told which store to build by one option on the
// command line.
//
// It is only built when the connector is there:
//
//     make MYSQL=1
//
// Without that flag the whole file compiles away to nothing and the program
// needs no MySQL library at all. The SQL itself sits outside the guard, so the
// statements can be read, and tested, whether or not the connector is present.

#include <memory>
#include <string>
#include <vector>

#include "storage/MySqlSettings.h"
#include "storage/RecordStore.h"

namespace rms {

/// The statements the store runs. They are named constants rather than text
/// buried in the functions so that they can be looked over in one place, and
/// so a test can check them without a server.
///
/// Every value the user has any hand in travels as a `?` parameter, never as
/// text pasted into the statement. A title of `"; DROP TABLE records; --` is
/// therefore stored and handed back as those characters and nothing else.
struct RecordSql {
    static constexpr const char* kTable = "records";

    static constexpr const char* kSelectAll =
        "SELECT id, title, author, year, genre, available FROM records ORDER BY id";

    static constexpr const char* kSelectById =
        "SELECT id, title, author, year, genre, available FROM records WHERE id = ?";

    static constexpr const char* kInsert =
        "INSERT INTO records (id, title, author, year, genre, available) "
        "VALUES (?, ?, ?, ?, ?, ?)";

    static constexpr const char* kUpdate =
        "UPDATE records SET title = ?, author = ?, year = ?, genre = ?, available = ? "
        "WHERE id = ?";

    static constexpr const char* kDelete = "DELETE FROM records WHERE id = ?";

    static constexpr const char* kCount = "SELECT COUNT(*) FROM records";

    /// Run once when the store opens, so a fresh database is usable straight
    /// away and sql/schema.sql is a convenience rather than a requirement.
    static constexpr const char* kCreateTable =
        "CREATE TABLE IF NOT EXISTS records ("
        "  id       INT           NOT NULL PRIMARY KEY,"
        "  title    VARCHAR(120)  NOT NULL,"
        "  author   VARCHAR(80)   NOT NULL,"
        "  year     SMALLINT      NOT NULL,"
        "  genre    VARCHAR(40)   NOT NULL DEFAULT '',"
        "  available BOOLEAN      NOT NULL DEFAULT TRUE"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4";
};

#ifdef RMS_WITH_MYSQL

class MySqlRecordStore : public RecordStore {
public:
    /// Opens the connection and makes the table if it is not there yet.
    /// Throws StorageError when the server cannot be reached.
    explicit MySqlRecordStore(MySqlSettings settings);
    ~MySqlRecordStore() override;

    // A connection cannot be copied, and there is no reason to want to.
    MySqlRecordStore(const MySqlRecordStore&) = delete;
    MySqlRecordStore& operator=(const MySqlRecordStore&) = delete;

    void add(const Book& book) override;
    std::vector<Book> all() const override;
    std::optional<Book> findById(int id) const override;
    void update(const Book& book) override;
    void remove(int id) override;
    std::size_t count() const override;
    std::string description() const override;

private:
    /// Holds the connector types, so no header of this program has to include
    /// a connector header. Anything above this file compiles the same whether
    /// the connector is installed or not.
    struct Connection;

    MySqlSettings settings_;
    std::unique_ptr<Connection> connection_;
};

#endif  // RMS_WITH_MYSQL

}  // namespace rms

#endif  // RMS_STORAGE_MYSQLRECORDSTORE_H
