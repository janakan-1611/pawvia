#include "database/database_manager.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "services/password_hasher.hpp"

namespace pawvia {

DatabaseManager::DatabaseManager(const std::string& db_path, Logger& logger)
    : db_path_(db_path), logger_(logger) {}

DatabaseManager::~DatabaseManager() { close(); }

bool DatabaseManager::open() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (db_) return true;

    int rc = sqlite3_open(db_path_.c_str(), &db_);
    if (rc != SQLITE_OK) {
        logger_.error("SQLite open failed for " + db_path_ + ": " +
                      (db_ ? sqlite3_errmsg(db_) : "unknown error"));
        if (db_) {
            sqlite3_close(db_);
            db_ = nullptr;
        }
        return false;
    }

    sqlite3_busy_timeout(db_, 5000);
    sqlite3_exec(db_, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    sqlite3_exec(db_, "PRAGMA journal_mode = WAL;", nullptr, nullptr, nullptr);
    logger_.info("Opened SQLite database: " + db_path_);
    return true;
}

void DatabaseManager::close() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

std::string DatabaseManager::readFile(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return "";
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

bool DatabaseManager::execScript(const std::string& sql) {
    if (!db_ || sql.empty()) return false;
    char* err = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        logger_.error(std::string("SQLite exec failed: ") + (err ? err : "unknown"));
        if (err) sqlite3_free(err);
        return false;
    }
    return true;
}

bool DatabaseManager::beginTransaction() { return execScript("BEGIN TRANSACTION;"); }
bool DatabaseManager::commitTransaction() { return execScript("COMMIT;"); }
bool DatabaseManager::rollbackTransaction() { return execScript("ROLLBACK;"); }

bool DatabaseManager::initializeSchema(const std::string& schema_path) {
    std::string sql = readFile(schema_path);
    if (sql.empty()) {
        logger_.error("Could not read schema file: " + schema_path);
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    bool ok = execScript(sql);
    if (ok) logger_.info("Database schema initialized from " + schema_path);
    return ok;
}

bool DatabaseManager::seedDemoUsers() {
    sqlite3_stmt* count_stmt = nullptr;
    if (sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM users;", -1, &count_stmt, nullptr) !=
        SQLITE_OK) {
        return false;
    }
    ScopedStmt scoped_count(count_stmt);
    int user_count = 0;
    if (sqlite3_step(scoped_count.get()) == SQLITE_ROW) {
        user_count = sqlite3_column_int(scoped_count.get(), 0);
    }
    if (user_count > 0) {
        return false;  // Already seeded
    }

    struct SeedUser {
        int id;
        std::string username;
        std::string email;
        std::string password;
        std::string role;
        std::string area;
        std::string phone;
        int consent;
    };

    const std::vector<SeedUser> users = {
        {1, "PAWVIA Admin", "admin@pawvia.local", "Admin@1234", "admin", "Green Park", "", 0},
        {2, "Community Moderator", "moderator@pawvia.local", "Mod@1234", "moderator", "Oakwood Avenue", "", 0},
        {3, "Lokeshsan M L", "lokeshsan@pawvia.local", "Pawvia@123", "user", "Green Park", "90000-00001", 1},
        {4, "Ananya Sharma", "ananya@pawvia.local", "Pawvia@123", "user", "Oakwood Avenue", "90000-00002", 0},
    };

    const char* sql =
        "INSERT INTO users (id, username, email, password_hash, role, community_area, phone, share_contact_consent) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";

    for (const auto& u : users) {
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db_, sql, -1, &raw, nullptr) != SQLITE_OK) {
            return false;
        }
        ScopedStmt stmt(raw);
        std::string hashed = PasswordHasher::hashPassword(u.password);
        sqlite3_bind_int(stmt.get(), 1, u.id);
        bindText(stmt.get(), 2, u.username);
        bindText(stmt.get(), 3, u.email);
        bindText(stmt.get(), 4, hashed);
        bindText(stmt.get(), 5, u.role);
        bindText(stmt.get(), 6, u.area);
        bindText(stmt.get(), 7, u.phone);
        sqlite3_bind_int(stmt.get(), 8, u.consent);
        if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
            logger_.error("Failed to seed user " + u.email + ": " + sqlite3_errmsg(db_));
            return false;
        }
    }
    return true;
}

bool DatabaseManager::seedDatabase(const std::string& seed_path) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!beginTransaction()) return false;

    bool newly_seeded = seedDemoUsers();
    if (newly_seeded) {
        std::string sql = readFile(seed_path);
        if (sql.empty()) {
            rollbackTransaction();
            logger_.warn("Seed file not found or empty: " + seed_path);
            return false;
        }
        if (!execScript(sql)) {
            rollbackTransaction();
            return false;
        }
        if (!commitTransaction()) {
            rollbackTransaction();
            return false;
        }
        logger_.info("Demo users and sample community records seeded successfully.");
    } else {
        commitTransaction();
    }
    return true;
}

bool DatabaseManager::backupTo(const std::string& dest_path) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!db_) return false;

    try {
        std::filesystem::path p(dest_path);
        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path());
        }
    } catch (const std::exception& e) {
        logger_.error(std::string("Failed to create backup directory: ") + e.what());
        return false;
    }

    sqlite3* dest_db = nullptr;
    if (sqlite3_open(dest_path.c_str(), &dest_db) != SQLITE_OK) {
        if (dest_db) sqlite3_close(dest_db);
        return false;
    }

    sqlite3_backup* backup = sqlite3_backup_init(dest_db, "main", db_, "main");
    if (!backup) {
        sqlite3_close(dest_db);
        return false;
    }
    int rc = sqlite3_backup_step(backup, -1);
    sqlite3_backup_finish(backup);
    sqlite3_close(dest_db);

    if (rc == SQLITE_DONE) {
        logger_.info("Database backed up to " + dest_path);
        return true;
    }
    logger_.error("Database backup failed with code " + std::to_string(rc));
    return false;
}

std::string DatabaseManager::columnText(sqlite3_stmt* stmt, int col) {
    const unsigned char* text = sqlite3_column_text(stmt, col);
    if (!text) return "";
    return reinterpret_cast<const char*>(text);
}

int DatabaseManager::columnInt(sqlite3_stmt* stmt, int col) {
    return sqlite3_column_int(stmt, col);
}

bool DatabaseManager::columnIsNull(sqlite3_stmt* stmt, int col) {
    return sqlite3_column_type(stmt, col) == SQLITE_NULL;
}

bool DatabaseManager::bindText(sqlite3_stmt* stmt, int idx, const std::string& value) {
    return sqlite3_bind_text(stmt, idx, value.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK;
}

}  // namespace pawvia
