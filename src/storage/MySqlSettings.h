#ifndef RMS_STORAGE_MYSQLSETTINGS_H
#define RMS_STORAGE_MYSQLSETTINGS_H

// Where the MySQL server is and how to sign in to it.
//
// The user gives all of that as one string on the command line:
//
//     --mysql root:secret@localhost:3306/library
//     --mysql root@localhost/library
//
// The user, the password and the port may be left out and then stand at root,
// nothing and 3306. The host and the name of the database have to be there.
//
// This class is compiled whether or not the MySQL store is, because reading
// that string apart has nothing to do with the connector and everything to do
// with getting it right: it is the part a user is most likely to mistype, and
// the tests can go over it without a server anywhere in sight.

#include <string>

namespace rms {

class MySqlSettings {
public:
    static constexpr unsigned short kDefaultPort = 3306;
    static constexpr const char* kDefaultUser = "root";

    /// Reads the string above apart. Throws ValidationError, saying which part
    /// is wrong, when it cannot be read.
    static MySqlSettings parse(const std::string& dsn);

    const std::string& user() const noexcept { return user_; }
    const std::string& password() const noexcept { return password_; }
    const std::string& host() const noexcept { return host_; }
    unsigned short port() const noexcept { return port_; }
    const std::string& database() const noexcept { return database_; }

    /// What the connector wants as the address: "tcp://localhost:3306".
    std::string url() const;

    /// The settings put back together for printing, with the password left
    /// out. Nothing that could end up in a screenshot should hold it.
    std::string describe() const;

    /// True when the name is only letters, digits and underscores. The name of
    /// a database cannot be a parameter of a prepared statement, so it is the
    /// one piece of user text that reaches the server as text and the one
    /// piece that has to be checked by hand.
    static bool isSafeIdentifier(const std::string& name) noexcept;

private:
    std::string user_ = kDefaultUser;
    std::string password_;
    std::string host_;
    unsigned short port_ = kDefaultPort;
    std::string database_;
};

}  // namespace rms

#endif  // RMS_STORAGE_MYSQLSETTINGS_H
