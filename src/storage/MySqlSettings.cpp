#include "storage/MySqlSettings.h"

#include <algorithm>
#include <cctype>
#include <string>

#include "domain/Errors.h"

namespace rms {

namespace {

/// A whole number between 1 and 65535, or ValidationError.
unsigned short parsePort(const std::string& text) {
    if (text.empty() ||
        !std::all_of(text.begin(), text.end(), [](unsigned char character) {
            return std::isdigit(character) != 0;
        })) {
        throw ValidationError("port", "The port \"" + text + "\" is not a number.");
    }
    const unsigned long value = std::stoul(text);
    if (value == 0 || value > 65535) {
        throw ValidationError("port", "The port must be between 1 and 65535.");
    }
    return static_cast<unsigned short>(value);
}

}  // namespace

MySqlSettings MySqlSettings::parse(const std::string& dsn) {
    if (dsn.empty()) {
        throw ValidationError("mysql", "No MySQL connection was given.");
    }

    // The database comes after the first slash; everything before it says who
    // is connecting and where to.
    const std::size_t slash = dsn.find('/');
    if (slash == std::string::npos) {
        throw ValidationError("mysql",
                              "The connection must end in /database, as in "
                              "root@localhost/library.");
    }
    const std::string authority = dsn.substr(0, slash);
    const std::string database = dsn.substr(slash + 1);

    if (database.empty()) {
        throw ValidationError("mysql", "No database was named after the slash.");
    }
    if (!isSafeIdentifier(database)) {
        throw ValidationError("mysql",
                              "The database name \"" + database +
                                  "\" may only hold letters, digits and underscores.");
    }

    MySqlSettings settings;
    settings.database_ = database;

    // The last @ divides the sign-in from the address, so a password with an @
    // in it still lands in the right half.
    std::string hostPart = authority;
    const std::size_t at = authority.rfind('@');
    if (at != std::string::npos) {
        const std::string credentials = authority.substr(0, at);
        hostPart = authority.substr(at + 1);

        // The first colon divides them, so a password with a colon survives.
        const std::size_t colon = credentials.find(':');
        if (colon == std::string::npos) {
            settings.user_ = credentials;
        } else {
            settings.user_ = credentials.substr(0, colon);
            settings.password_ = credentials.substr(colon + 1);
        }
        if (settings.user_.empty()) {
            throw ValidationError("mysql", "No user was given before the @.");
        }
    }

    // The last colon divides the host from the port.
    const std::size_t colon = hostPart.rfind(':');
    if (colon == std::string::npos) {
        settings.host_ = hostPart;
    } else {
        settings.host_ = hostPart.substr(0, colon);
        settings.port_ = parsePort(hostPart.substr(colon + 1));
    }
    if (settings.host_.empty()) {
        throw ValidationError("mysql", "No host was given before the slash.");
    }

    return settings;
}

std::string MySqlSettings::url() const {
    return "tcp://" + host_ + ":" + std::to_string(port_);
}

std::string MySqlSettings::describe() const {
    return "the MySQL database " + database_ + " on " + host_ + ":" + std::to_string(port_) +
           " as " + user_;
}

bool MySqlSettings::isSafeIdentifier(const std::string& name) noexcept {
    if (name.empty() || name.size() > 64) {
        return false;
    }
    return std::all_of(name.begin(), name.end(), [](unsigned char character) {
        return std::isalnum(character) != 0 || character == '_';
    });
}

}  // namespace rms
