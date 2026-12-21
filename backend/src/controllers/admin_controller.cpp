#include "controllers/admin_controller.hpp"

#include "services/logger.hpp"
#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

AdminController::AdminController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger,
                                 ReminderService& reminders, const std::string& backup_dir)
    : db_(db), auth_(auth), logger_(logger), reminders_(reminders), backup_dir_(backup_dir) {}

void AdminController::registerRoutes(httplib::Server& server) {
    // GET /api/admin/dashboard
    server.Get("/api/admin/dashboard", [this](const httplib::Request& req, httplib::Response& res) {
        auto admin = auth_.requireAdmin(req, res);
        if (!admin) return;

        std::lock_guard<std::mutex> lock(db_.mutex());
        auto scalar = [this](const char* sql) -> int {
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) return 0;
            ScopedStmt s(raw);
            return (sqlite3_step(s.get()) == SQLITE_ROW) ? sqlite3_column_int(s.get(), 0) : 0;
        };

        json recent_actions = json::array();
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(
                db_.handle(),
                "SELECT a.id, u.username, a.action_type, a.target_type, a.target_id, a.reason, a.created_at "
                "FROM admin_actions a JOIN users u ON u.id = a.admin_id "
                "ORDER BY a.created_at DESC LIMIT 20;",
                -1, &raw, nullptr) == SQLITE_OK) {
            ScopedStmt s(raw);
            while (sqlite3_step(s.get()) == SQLITE_ROW) {
                recent_actions.push_back({
                    {"id", DatabaseManager::columnInt(s.get(), 0)},
                    {"admin_name", DatabaseManager::columnText(s.get(), 1)},
                    {"action_type", DatabaseManager::columnText(s.get(), 2)},
                    {"target_type", DatabaseManager::columnText(s.get(), 3)},
                    {"target_id", DatabaseManager::columnInt(s.get(), 4)},
                    {"reason", DatabaseManager::columnText(s.get(), 5)},
                    {"created_at", DatabaseManager::columnText(s.get(), 6)},
                });
            }
        }

        sendJson(res, 200,
                 json{{"success", true},
                      {"dashboard",
                       {{"total_users", scalar("SELECT COUNT(*) FROM users;")},
                        {"total_pets", scalar("SELECT COUNT(*) FROM pets WHERE is_deleted = 0;")},
                        {"pending_reports",
                         scalar("SELECT COUNT(*) FROM lost_found_reports WHERE status = 'open' OR is_flagged = 1;")},
                        {"pending_adoptions",
                         scalar("SELECT COUNT(*) FROM adoptions WHERE status = 'pending_approval';")},
                        {"overdue_vaccinations",
                         scalar("SELECT COUNT(*) FROM vaccinations WHERE status = 'Overdue';")},
                        {"total_announcements", scalar("SELECT COUNT(*) FROM announcements;")},
                        {"flagged_reports",
                         scalar("SELECT COUNT(*) FROM lost_found_reports WHERE is_flagged = 1;")}}},
                      {"recent_actions", recent_actions}});
    });

    // GET /api/admin/users
    server.Get("/api/admin/users", [this](const httplib::Request& req, httplib::Response& res) {
        auto admin = auth_.requireAdmin(req, res);
        if (!admin) return;

        json users = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "SELECT u.id, u.username, u.email, u.role, u.community_area, u.is_active, u.created_at, "
                "(SELECT COUNT(*) FROM pets p WHERE p.owner_id = u.id AND p.is_deleted = 0) AS pet_count "
                "FROM users u ORDER BY u.created_at DESC;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) == SQLITE_OK) {
                ScopedStmt s(raw);
                while (sqlite3_step(s.get()) == SQLITE_ROW) {
                    users.push_back({
                        {"id", DatabaseManager::columnInt(s.get(), 0)},
                        {"username", DatabaseManager::columnText(s.get(), 1)},
                        {"email", DatabaseManager::columnText(s.get(), 2)},
                        {"role", DatabaseManager::columnText(s.get(), 3)},
                        {"community_area", DatabaseManager::columnText(s.get(), 4)},
                        {"is_active", DatabaseManager::columnInt(s.get(), 5) != 0},
                        {"created_at", DatabaseManager::columnText(s.get(), 6)},
                        {"pet_count", DatabaseManager::columnInt(s.get(), 7)},
                    });
                }
            }
        }
        sendJson(res, 200, json{{"success", true}, {"count", users.size()}, {"users", users}});
    });

    // GET /api/admin/reports
    server.Get("/api/admin/reports", [this](const httplib::Request& req, httplib::Response& res) {
        auto admin = auth_.requireAdmin(req, res);
        if (!admin) return;

        json reports = json::array();
        json pending_adoptions = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT r.id, r.report_type, r.pet_name, r.last_seen_area, r.status, "
                    "r.moderator_verified, r.is_flagged, r.flag_reason, u.username, r.date_reported "
                    "FROM lost_found_reports r JOIN users u ON u.id = r.reporter_id "
                    "ORDER BY r.is_flagged DESC, CASE r.status WHEN 'open' THEN 0 ELSE 1 END, r.created_at DESC;",
                    -1, &raw, nullptr) == SQLITE_OK) {
                ScopedStmt s(raw);
                while (sqlite3_step(s.get()) == SQLITE_ROW) {
                    reports.push_back({
                        {"id", DatabaseManager::columnInt(s.get(), 0)},
                        {"report_type", DatabaseManager::columnText(s.get(), 1)},
                        {"pet_name", DatabaseManager::columnText(s.get(), 2)},
                        {"last_seen_area", DatabaseManager::columnText(s.get(), 3)},
                        {"status", DatabaseManager::columnText(s.get(), 4)},
                        {"moderator_verified", DatabaseManager::columnInt(s.get(), 5) != 0},
                        {"is_flagged", DatabaseManager::columnInt(s.get(), 6) != 0},
                        {"flag_reason", DatabaseManager::columnText(s.get(), 7)},
                        {"reporter_name", DatabaseManager::columnText(s.get(), 8)},
                        {"date_reported", DatabaseManager::columnText(s.get(), 9)},
                    });
                }
            }

            sqlite3_stmt* araw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT a.id, a.pet_name, a.category, a.breed, a.community_area, a.status, u.username "
                    "FROM adoptions a JOIN users u ON u.id = a.posted_by "
                    "ORDER BY CASE a.status WHEN 'pending_approval' THEN 0 ELSE 1 END, a.created_at DESC;",
                    -1, &araw, nullptr) == SQLITE_OK) {
                ScopedStmt s(araw);
                while (sqlite3_step(s.get()) == SQLITE_ROW) {
                    pending_adoptions.push_back({
                        {"id", DatabaseManager::columnInt(s.get(), 0)},
                        {"pet_name", DatabaseManager::columnText(s.get(), 1)},
                        {"category", DatabaseManager::columnText(s.get(), 2)},
                        {"breed", DatabaseManager::columnText(s.get(), 3)},
                        {"community_area", DatabaseManager::columnText(s.get(), 4)},
                        {"status", DatabaseManager::columnText(s.get(), 5)},
                        {"posted_by_name", DatabaseManager::columnText(s.get(), 6)},
                    });
                }
            }
        }
        sendJson(res, 200,
                 json{{"success", true},
                      {"reports", reports},
                      {"adoptions", pending_adoptions}});
    });

    // POST /api/admin/backup
    server.Post("/api/admin/backup", [this](const httplib::Request& req, httplib::Response& res) {
        auto admin = auth_.requireAdmin(req, res);
        if (!admin) return;
        std::string filename = backup_dir_ + "/pawvia_backup_" + Logger::dateNow() + ".db";
        if (!db_.backupTo(filename)) {
            return sendError(res, 500, "Database backup failed.");
        }
        sendJson(res, 200, json{{"success", true}, {"backup_path", filename}});
    });

    // POST /api/admin/run-reminders
    server.Post("/api/admin/run-reminders",
                [this](const httplib::Request& req, httplib::Response& res) {
                    auto admin = auth_.requireAdmin(req, res);
                    if (!admin) return;
                    int created = reminders_.runOnce();
                    sendJson(res, 200,
                             json{{"success", true}, {"notifications_created", created}});
                });
}

}  // namespace pawvia
