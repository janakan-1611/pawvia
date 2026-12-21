#include "middleware/auth_middleware.hpp"

#include "services/logger.hpp"
#include "services/password_hasher.hpp"
#include "services/validation.hpp"

namespace pawvia {

AuthMiddleware::AuthMiddleware(DatabaseManager& db) : db_(db) {}

std::string AuthMiddleware::extractBearerToken(const httplib::Request& req) const {
    auto it = req.headers.find("Authorization");
    if (it == req.headers.end()) return "";
    const std::string& val = it->second;
    const std::string prefix = "Bearer ";
    if (val.size() <= prefix.size() || val.compare(0, prefix.size(), prefix) != 0) {
        return "";
    }
    return validation::trim(val.substr(prefix.size()));
}

std::optional<AuthUser> AuthMiddleware::authenticate(const httplib::Request& req) const {
    std::string token = extractBearerToken(req);
    if (token.empty()) return std::nullopt;

    std::lock_guard<std::mutex> lock(db_.mutex());
    const char* sql =
        "SELECT u.id, u.username, u.email, u.role, u.community_area, u.is_active "
        "FROM auth_sessions s "
        "JOIN users u ON u.id = s.user_id "
        "WHERE s.token = ? AND s.expires_at > strftime('%Y-%m-%dT%H:%M:%SZ', 'now') "
        "AND u.is_active = 1 LIMIT 1;";

    sqlite3_stmt* raw = nullptr;
    if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
        return std::nullopt;
    }
    ScopedStmt stmt(raw);
    DatabaseManager::bindText(stmt.get(), 1, token);

    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        AuthUser user;
        user.id = DatabaseManager::columnInt(stmt.get(), 0);
        user.username = DatabaseManager::columnText(stmt.get(), 1);
        user.email = DatabaseManager::columnText(stmt.get(), 2);
        user.role = DatabaseManager::columnText(stmt.get(), 3);
        user.community_area = DatabaseManager::columnText(stmt.get(), 4);
        user.is_active = DatabaseManager::columnInt(stmt.get(), 5) != 0;
        return user;
    }
    return std::nullopt;
}

std::optional<AuthUser> AuthMiddleware::requireAuth(const httplib::Request& req,
                                                    httplib::Response& res) const {
    auto user = authenticate(req);
    if (!user) {
        validation::sendError(res, 401, "Authentication required. Please log in.");
        return std::nullopt;
    }
    return user;
}

std::optional<AuthUser> AuthMiddleware::requireAdmin(const httplib::Request& req,
                                                     httplib::Response& res) const {
    auto user = requireAuth(req, res);
    if (!user) return std::nullopt;
    if (!user->isAdmin()) {
        validation::sendError(res, 403, "Administrator privileges required.");
        return std::nullopt;
    }
    return user;
}

std::optional<AuthUser> AuthMiddleware::requireModeratorOrAdmin(const httplib::Request& req,
                                                                httplib::Response& res) const {
    auto user = requireAuth(req, res);
    if (!user) return std::nullopt;
    if (!user->isModeratorOrAdmin()) {
        validation::sendError(res, 403, "Moderator or administrator privileges required.");
        return std::nullopt;
    }
    return user;
}

std::string AuthMiddleware::createSession(int user_id, int valid_hours) {
    std::string token = PasswordHasher::generateToken(32);
    std::string expires_at = Logger::timestampHoursFromNow(valid_hours);

    std::lock_guard<std::mutex> lock(db_.mutex());
    const char* sql = "INSERT INTO auth_sessions (token, user_id, expires_at) VALUES (?, ?, ?);";
    sqlite3_stmt* raw = nullptr;
    if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
        return "";
    }
    ScopedStmt stmt(raw);
    DatabaseManager::bindText(stmt.get(), 1, token);
    sqlite3_bind_int(stmt.get(), 2, user_id);
    DatabaseManager::bindText(stmt.get(), 3, expires_at);

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        return "";
    }
    return token;
}

bool AuthMiddleware::revokeSession(const std::string& token) {
    if (token.empty()) return false;
    std::lock_guard<std::mutex> lock(db_.mutex());
    const char* sql = "DELETE FROM auth_sessions WHERE token = ?;";
    sqlite3_stmt* raw = nullptr;
    if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
        return false;
    }
    ScopedStmt stmt(raw);
    DatabaseManager::bindText(stmt.get(), 1, token);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

}  // namespace pawvia
