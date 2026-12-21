#pragma once

#include <mutex>
#include <string>

#include <sqlite3.h>

#include "services/logger.hpp"

namespace pawvia {

class ScopedStmt {
public:
    explicit ScopedStmt(sqlite3_stmt* stmt = nullptr) : stmt_(stmt) {}
    ~ScopedStmt() {
        if (stmt_) sqlite3_finalize(stmt_);
    }
    ScopedStmt(const ScopedStmt&) = delete;
    ScopedStmt& operator=(const ScopedStmt&) = delete;
    sqlite3_stmt* get() const { return stmt_; }
    explicit operator bool() const { return stmt_ != nullptr; }

private:
    sqlite3_stmt* stmt_;
};

class DatabaseManager {
public:
    DatabaseManager(const std::string& db_path, Logger& logger);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool open();
    void close();
    bool initializeSchema(const std::string& schema_path);
    bool seedDatabase(const std::string& seed_path);
    bool backupTo(const std::string& dest_path);

    sqlite3* handle() const { return db_; }
    std::mutex& mutex() { return mutex_; }

    bool execScript(const std::string& sql);
    bool beginTransaction();
    bool commitTransaction();
    bool rollbackTransaction();

    static std::string columnText(sqlite3_stmt* stmt, int col);
    static int columnInt(sqlite3_stmt* stmt, int col);
    static bool columnIsNull(sqlite3_stmt* stmt, int col);
    static bool bindText(sqlite3_stmt* stmt, int idx, const std::string& value);

private:
    bool seedDemoUsers();
    std::string readFile(const std::string& path);

    std::string db_path_;
    Logger& logger_;
    sqlite3* db_ = nullptr;
    std::mutex mutex_;
};

}  // namespace pawvia
