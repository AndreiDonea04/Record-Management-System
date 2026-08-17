#include "storage/StoreFactory.h"

#include "domain/Errors.h"
#include "storage/FileRecordStore.h"
#include "storage/MySqlRecordStore.h"
#include "storage/MySqlSettings.h"

namespace rms {

std::unique_ptr<RecordStore> StoreFactory::openFile(const std::filesystem::path& path) {
    return std::make_unique<FileRecordStore>(path);
}

bool StoreFactory::hasMySqlSupport() noexcept {
#ifdef RMS_WITH_MYSQL
    return true;
#else
    return false;
#endif
}

std::unique_ptr<RecordStore> StoreFactory::openMySql(const std::string& dsn) {
    // Reading the string apart happens either way, so a mistyped connection is
    // answered with the same clear message in both kinds of build.
    const MySqlSettings settings = MySqlSettings::parse(dsn);

#ifdef RMS_WITH_MYSQL
    return std::make_unique<MySqlRecordStore>(settings);
#else
    throw StorageError("This build cannot talk to MySQL. Build it again with "
                       "\"make MYSQL=1\", which needs MySQL Connector/C++. "
                       "Asked for: " +
                       settings.describe());
#endif
}

}  // namespace rms
