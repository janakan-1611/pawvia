#include "controllers/announcement_controller.hpp"

#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

AnnouncementController::AnnouncementController(DatabaseManager& db, AuthMiddleware& auth,
                                                 Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void AnnouncementController::registerRoutes(httplib::Server& server) {
    // GET /api/announcements?category=
    server.Get("/api/announcements", [this](const httplib::Request& req, httplib::Response& res) {
        std::string category =
            req.has_param("category") ? trim(req.get_param_value("category")) : "";

        std::string sql =
            "SELECT a.id, a.author_id, u.username, a.title, a.content, a.category, "
            "a.community_area, a.event_date, a.is_pinned, a.created_at, a.updated_at "
            "FROM announcements a JOIN users u ON u.id = a.author_id WHERE 1=1 ";
        if (!category.empty() && category != "all") {
            sql += "AND a.category = ? ";
        }
        sql += "ORDER BY a.is_pinned DESC, a.created_at DESC;";

        json items = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql.c_str(), -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error loading announcements.");
            }
            ScopedStmt stmt(raw);
            if (!category.empty() && category != "all") {
                DatabaseManager::bindText(stmt.get(), 1, category);
            }
            while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                items.push_back({
                    {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                    {"author_id", DatabaseManager::columnInt(stmt.get(), 1)},
                    {"author_name", DatabaseManager::columnText(stmt.get(), 2)},
                    {"title", DatabaseManager::columnText(stmt.get(), 3)},
                    {"content", DatabaseManager::columnText(stmt.get(), 4)},
                    {"category", DatabaseManager::columnText(stmt.get(), 5)},
                    {"community_area", DatabaseManager::columnText(stmt.get(), 6)},
                    {"event_date", DatabaseManager::columnText(stmt.get(), 7)},
                    {"is_pinned", DatabaseManager::columnInt(stmt.get(), 8) != 0},
                    {"created_at", DatabaseManager::columnText(stmt.get(), 9)},
                    {"updated_at", DatabaseManager::columnText(stmt.get(), 10)},
                });
            }
        }
        sendJson(res, 200,
                 json{{"success", true}, {"count", items.size()}, {"announcements", items}});
    });

    // POST /api/announcements (moderator or admin)
    server.Post("/api/announcements", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireModeratorOrAdmin(req, res);
        if (!user) return;
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string title = getString(body, "title");
        std::string content = getString(body, "content");
        std::string category = getString(body, "category", "notice");
        std::string area = getString(body, "community_area", "All Areas");
        std::string event_date = getString(body, "event_date");
        bool is_pinned = getBool(body, "is_pinned", false);

        if (title.empty() || content.empty()) {
            return sendError(res, 400, "Title and content are required.");
        }
        if (!isValidAnnouncementCategory(category) || !isValidDate(event_date)) {
            return sendError(res, 400, "Invalid category or event_date format (YYYY-MM-DD).");
        }

        int new_id = 0;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "INSERT INTO announcements (author_id, title, content, category, community_area, event_date, is_pinned) "
                "VALUES (?, ?, ?, ?, ?, ?, ?);";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error creating announcement.");
            }
            ScopedStmt s(raw);
            sqlite3_bind_int(s.get(), 1, user->id);
            DatabaseManager::bindText(s.get(), 2, title);
            DatabaseManager::bindText(s.get(), 3, content);
            DatabaseManager::bindText(s.get(), 4, category);
            DatabaseManager::bindText(s.get(), 5, area);
            DatabaseManager::bindText(s.get(), 6, event_date);
            sqlite3_bind_int(s.get(), 7, is_pinned ? 1 : 0);
            if (sqlite3_step(s.get()) != SQLITE_DONE) {
                return sendError(res, 500, "Failed to save announcement.");
            }
            new_id = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));

            // Notify active community users automatically
            const char* nsql =
                "INSERT INTO notifications (user_id, title, message, notification_type, reference_type, reference_id) "
                "SELECT id, ?, ?, 'announcement', 'announcement', ? FROM users WHERE is_active = 1;";
            sqlite3_stmt* nraw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), nsql, -1, &nraw, nullptr) == SQLITE_OK) {
                ScopedStmt ns(nraw);
                DatabaseManager::bindText(ns.get(), 1, title);
                DatabaseManager::bindText(ns.get(), 2,
                                          content.size() > 140 ? content.substr(0, 137) + "..."
                                                               : content);
                sqlite3_bind_int(ns.get(), 3, new_id);
                sqlite3_step(ns.get());
            }
        }
        logger_.info("Published announcement id=" + std::to_string(new_id));
        sendJson(res, 201,
                 json{{"success", true},
                      {"message", "Announcement published."},
                      {"announcement_id", new_id}});
    });
}

}  // namespace pawvia
