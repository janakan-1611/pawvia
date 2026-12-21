#include "controllers/auth_controller.hpp"

#include "services/password_hasher.hpp"
#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

AuthController::AuthController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void AuthController::registerRoutes(httplib::Server& server) {
    // POST /api/auth/register
    server.Post("/api/auth/register", [this](const httplib::Request& req, httplib::Response& res) {
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string username = getString(body, "username");
        std::string email = toLower(getString(body, "email"));
        std::string password = getString(body, "password");
        std::string community_area = getString(body, "community_area", "Green Park");
        std::string phone = getString(body, "phone");
        bool share_consent = getBool(body, "share_contact_consent", false);

        if (username.size() < 2 || username.size() > 80) {
            return sendError(res, 400, "Username must be between 2 and 80 characters.");
        }
        if (!isValidEmail(email)) {
            return sendError(res, 400, "Please provide a valid email address.");
        }
        if (!isValidPassword(password)) {
            return sendError(res, 400, "Password must be at least 6 characters long.");
        }

        int new_user_id = 0;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* check_sql = "SELECT id FROM users WHERE email = ? LIMIT 1;";
            sqlite3_stmt* check_raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), check_sql, -1, &check_raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error while checking account.");
            }
            ScopedStmt check_stmt(check_raw);
            DatabaseManager::bindText(check_stmt.get(), 1, email);
            if (sqlite3_step(check_stmt.get()) == SQLITE_ROW) {
                return sendError(res, 409, "An account with this email already exists.");
            }

            std::string hashed = PasswordHasher::hashPassword(password);
            const char* ins_sql =
                "INSERT INTO users (username, email, password_hash, role, community_area, phone, share_contact_consent) "
                "VALUES (?, ?, ?, 'user', ?, ?, ?);";
            sqlite3_stmt* ins_raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), ins_sql, -1, &ins_raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error while creating user.");
            }
            ScopedStmt ins_stmt(ins_raw);
            DatabaseManager::bindText(ins_stmt.get(), 1, username);
            DatabaseManager::bindText(ins_stmt.get(), 2, email);
            DatabaseManager::bindText(ins_stmt.get(), 3, hashed);
            DatabaseManager::bindText(ins_stmt.get(), 4, community_area);
            DatabaseManager::bindText(ins_stmt.get(), 5, phone);
            sqlite3_bind_int(ins_stmt.get(), 6, share_consent ? 1 : 0);

            if (sqlite3_step(ins_stmt.get()) != SQLITE_DONE) {
                return sendError(res, 500, "Failed to register user account.");
            }
            new_user_id = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));

            // Automatically create welcome notification
            const char* notif_sql =
                "INSERT INTO notifications (user_id, title, message, notification_type, reference_type) "
                "VALUES (?, 'Welcome to PAWVIA', 'Register your pets to manage vaccinations, alerts, and community records.', 'welcome', 'system');";
            sqlite3_stmt* notif_raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), notif_sql, -1, &notif_raw, nullptr) == SQLITE_OK) {
                ScopedStmt notif_stmt(notif_raw);
                sqlite3_bind_int(notif_stmt.get(), 1, new_user_id);
                sqlite3_step(notif_stmt.get());
            }
        }

        std::string token = auth_.createSession(new_user_id);
        logger_.info("Registered new user: " + email + " (id=" + std::to_string(new_user_id) + ")");

        sendJson(res, 201,
                 json{{"success", true},
                      {"message", "Registration successful"},
                      {"token", token},
                      {"user",
                       {{"id", new_user_id},
                        {"username", username},
                        {"email", email},
                        {"role", "user"},
                        {"community_area", community_area},
                        {"share_contact_consent", share_consent}}}});
    });

    // POST /api/auth/login
    server.Post("/api/auth/login", [this](const httplib::Request& req, httplib::Response& res) {
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string email = toLower(getString(body, "email"));
        std::string password = getString(body, "password");

        if (!isValidEmail(email) || password.empty()) {
            return sendError(res, 400, "Valid email and password are required.");
        }

        int user_id = 0;
        std::string username, role, area, stored_hash, profile_image;
        bool is_active = false, share_consent = false, notifications_enabled = true, dark_mode = false;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "SELECT id, username, password_hash, role, community_area, profile_image, "
                "share_contact_consent, notifications_enabled, dark_mode_pref, is_active "
                "FROM users WHERE email = ? LIMIT 1;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error during login.");
            }
            ScopedStmt stmt(raw);
            DatabaseManager::bindText(stmt.get(), 1, email);

            if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
                return sendError(res, 401, "Invalid email or password.");
            }
            user_id = DatabaseManager::columnInt(stmt.get(), 0);
            username = DatabaseManager::columnText(stmt.get(), 1);
            stored_hash = DatabaseManager::columnText(stmt.get(), 2);
            role = DatabaseManager::columnText(stmt.get(), 3);
            area = DatabaseManager::columnText(stmt.get(), 4);
            profile_image = DatabaseManager::columnText(stmt.get(), 5);
            share_consent = DatabaseManager::columnInt(stmt.get(), 6) != 0;
            notifications_enabled = DatabaseManager::columnInt(stmt.get(), 7) != 0;
            dark_mode = DatabaseManager::columnInt(stmt.get(), 8) != 0;
            is_active = DatabaseManager::columnInt(stmt.get(), 9) != 0;
        }

        if (!is_active) {
            return sendError(res, 403, "This account has been deactivated.");
        }
        if (!PasswordHasher::verifyPassword(password, stored_hash)) {
            logger_.warn("Failed login attempt for " + email);
            return sendError(res, 401, "Invalid email or password.");
        }

        std::string token = auth_.createSession(user_id);
        if (token.empty()) {
            return sendError(res, 500, "Could not create session token.");
        }

        logger_.info("User logged in: " + email);
        sendJson(res, 200,
                 json{{"success", true},
                      {"message", "Login successful"},
                      {"token", token},
                      {"user",
                       {{"id", user_id},
                        {"username", username},
                        {"email", email},
                        {"role", role},
                        {"community_area", area},
                        {"profile_image", profile_image},
                        {"share_contact_consent", share_consent},
                        {"notifications_enabled", notifications_enabled},
                        {"dark_mode_pref", dark_mode}}}});
    });

    // POST /api/auth/logout
    server.Post("/api/auth/logout", [this](const httplib::Request& req, httplib::Response& res) {
        std::string token = auth_.extractBearerToken(req);
        if (token.empty()) {
            return sendError(res, 400, "Missing Authorization Bearer token.");
        }
        auth_.revokeSession(token);
        sendJson(res, 200, json{{"success", true}, {"message", "Logged out successfully."}});
    });

    // POST /api/auth/forgot-password (documented email provider placeholder)
    server.Post("/api/auth/forgot-password", [](const httplib::Request& req, httplib::Response& res) {
        json body;
        if (!parseJsonBody(req, body, res)) return;
        std::string email = toLower(getString(body, "email"));
        if (!isValidEmail(email)) {
            return sendError(res, 400, "Please provide a valid email address.");
        }
        sendJson(res, 200,
                 json{{"success", true},
                      {"message",
                       "If an account exists for that email, a password reset link would be sent. "
                       "SMTP email delivery is a documented configuration placeholder in local demo mode."}});
    });

    // GET /api/auth/me
    server.Get("/api/auth/me", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        sendJson(res, 200,
                 json{{"success", true},
                      {"user",
                       {{"id", user->id},
                        {"username", user->username},
                        {"email", user->email},
                        {"role", user->role},
                        {"community_area", user->community_area}}}});
    });
}

}  // namespace pawvia
