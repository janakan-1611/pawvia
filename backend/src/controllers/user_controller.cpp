#include "controllers/user_controller.hpp"

#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

UserController::UserController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void UserController::registerRoutes(httplib::Server& server) {
    // GET /api/users/profile
    server.Get("/api/users/profile", [this](const httplib::Request& req, httplib::Response& res) {
        auto auth_user = auth_.requireAuth(req, res);
        if (!auth_user) return;

        json profile;
        json my_pets = json::array();
        json my_reports = json::array();
        json my_enquiries = json::array();
        int unread_notifications = 0;

        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "SELECT id, username, email, role, community_area, phone, profile_image, "
                "share_contact_consent, notifications_enabled, dark_mode_pref, created_at, updated_at "
                "FROM users WHERE id = ? LIMIT 1;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error loading profile.");
            }
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, auth_user->id);
            if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
                return sendError(res, 404, "User not found.");
            }
            profile = {
                {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                {"username", DatabaseManager::columnText(stmt.get(), 1)},
                {"email", DatabaseManager::columnText(stmt.get(), 2)},
                {"role", DatabaseManager::columnText(stmt.get(), 3)},
                {"community_area", DatabaseManager::columnText(stmt.get(), 4)},
                {"phone", DatabaseManager::columnText(stmt.get(), 5)},
                {"profile_image", DatabaseManager::columnText(stmt.get(), 6)},
                {"share_contact_consent", DatabaseManager::columnInt(stmt.get(), 7) != 0},
                {"notifications_enabled", DatabaseManager::columnInt(stmt.get(), 8) != 0},
                {"dark_mode_pref", DatabaseManager::columnInt(stmt.get(), 9) != 0},
                {"created_at", DatabaseManager::columnText(stmt.get(), 10)},
                {"updated_at", DatabaseManager::columnText(stmt.get(), 11)},
            };

            // My pets
            sqlite3_stmt* pets_raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT id, name, category, breed, community_area, vaccination_status, primary_photo_url "
                    "FROM pets WHERE owner_id = ? AND is_deleted = 0 ORDER BY created_at DESC;",
                    -1, &pets_raw, nullptr) == SQLITE_OK) {
                ScopedStmt ps(pets_raw);
                sqlite3_bind_int(ps.get(), 1, auth_user->id);
                while (sqlite3_step(ps.get()) == SQLITE_ROW) {
                    my_pets.push_back({
                        {"id", DatabaseManager::columnInt(ps.get(), 0)},
                        {"name", DatabaseManager::columnText(ps.get(), 1)},
                        {"category", DatabaseManager::columnText(ps.get(), 2)},
                        {"breed", DatabaseManager::columnText(ps.get(), 3)},
                        {"community_area", DatabaseManager::columnText(ps.get(), 4)},
                        {"vaccination_status", DatabaseManager::columnText(ps.get(), 5)},
                        {"primary_photo_url", DatabaseManager::columnText(ps.get(), 6)},
                    });
                }
            }

            // My lost/found reports
            sqlite3_stmt* rep_raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT id, report_type, pet_name, last_seen_area, date_reported, status "
                    "FROM lost_found_reports WHERE reporter_id = ? ORDER BY created_at DESC;",
                    -1, &rep_raw, nullptr) == SQLITE_OK) {
                ScopedStmt rs(rep_raw);
                sqlite3_bind_int(rs.get(), 1, auth_user->id);
                while (sqlite3_step(rs.get()) == SQLITE_ROW) {
                    my_reports.push_back({
                        {"id", DatabaseManager::columnInt(rs.get(), 0)},
                        {"report_type", DatabaseManager::columnText(rs.get(), 1)},
                        {"pet_name", DatabaseManager::columnText(rs.get(), 2)},
                        {"last_seen_area", DatabaseManager::columnText(rs.get(), 3)},
                        {"date_reported", DatabaseManager::columnText(rs.get(), 4)},
                        {"status", DatabaseManager::columnText(rs.get(), 5)},
                    });
                }
            }

            // My adoption enquiries
            sqlite3_stmt* enq_raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT e.id, e.adoption_id, a.pet_name, e.message, e.status, e.created_at "
                    "FROM adoption_enquiries e JOIN adoptions a ON a.id = e.adoption_id "
                    "WHERE e.applicant_id = ? ORDER BY e.created_at DESC;",
                    -1, &enq_raw, nullptr) == SQLITE_OK) {
                ScopedStmt es(enq_raw);
                sqlite3_bind_int(es.get(), 1, auth_user->id);
                while (sqlite3_step(es.get()) == SQLITE_ROW) {
                    my_enquiries.push_back({
                        {"id", DatabaseManager::columnInt(es.get(), 0)},
                        {"adoption_id", DatabaseManager::columnInt(es.get(), 1)},
                        {"pet_name", DatabaseManager::columnText(es.get(), 2)},
                        {"message", DatabaseManager::columnText(es.get(), 3)},
                        {"status", DatabaseManager::columnText(es.get(), 4)},
                        {"created_at", DatabaseManager::columnText(es.get(), 5)},
                    });
                }
            }

            sqlite3_stmt* n_raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(),
                                   "SELECT COUNT(*) FROM notifications WHERE user_id = ? AND is_read = 0;",
                                   -1, &n_raw, nullptr) == SQLITE_OK) {
                ScopedStmt ns(n_raw);
                sqlite3_bind_int(ns.get(), 1, auth_user->id);
                if (sqlite3_step(ns.get()) == SQLITE_ROW) {
                    unread_notifications = DatabaseManager::columnInt(ns.get(), 0);
                }
            }
        }

        sendJson(res, 200,
                 json{{"success", true},
                      {"profile", profile},
                      {"my_pets", my_pets},
                      {"my_reports", my_reports},
                      {"my_enquiries", my_enquiries},
                      {"unread_notifications", unread_notifications}});
    });

    // PUT /api/users/profile
    server.Put("/api/users/profile", [this](const httplib::Request& req, httplib::Response& res) {
        auto auth_user = auth_.requireAuth(req, res);
        if (!auth_user) return;
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string username = getString(body, "username", auth_user->username);
        std::string area = getString(body, "community_area", auth_user->community_area);
        std::string phone = getString(body, "phone");
        std::string profile_image = getString(body, "profile_image");
        bool share_consent = getBool(body, "share_contact_consent", false);
        bool notifications_enabled = getBool(body, "notifications_enabled", true);
        bool dark_mode_pref = getBool(body, "dark_mode_pref", false);

        if (username.size() < 2 || username.size() > 80) {
            return sendError(res, 400, "Username must be between 2 and 80 characters.");
        }

        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "UPDATE users SET username = ?, community_area = ?, phone = ?, profile_image = ?, "
                "share_contact_consent = ?, notifications_enabled = ?, dark_mode_pref = ? "
                "WHERE id = ?;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error updating profile.");
            }
            ScopedStmt stmt(raw);
            DatabaseManager::bindText(stmt.get(), 1, username);
            DatabaseManager::bindText(stmt.get(), 2, area);
            DatabaseManager::bindText(stmt.get(), 3, phone);
            DatabaseManager::bindText(stmt.get(), 4, profile_image);
            sqlite3_bind_int(stmt.get(), 5, share_consent ? 1 : 0);
            sqlite3_bind_int(stmt.get(), 6, notifications_enabled ? 1 : 0);
            sqlite3_bind_int(stmt.get(), 7, dark_mode_pref ? 1 : 0);
            sqlite3_bind_int(stmt.get(), 8, auth_user->id);

            if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
                return sendError(res, 500, "Failed to save profile changes.");
            }
        }

        logger_.info("Updated profile for user_id=" + std::to_string(auth_user->id));
        sendJson(res, 200, json{{"success", true}, {"message", "Profile updated successfully."}});
    });

    // GET /api/notifications (current user notifications)
    server.Get("/api/notifications", [this](const httplib::Request& req, httplib::Response& res) {
        auto auth_user = auth_.requireAuth(req, res);
        if (!auth_user) return;
        json items = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "SELECT id, title, message, notification_type, reference_type, reference_id, is_read, created_at "
                "FROM notifications WHERE user_id = ? ORDER BY created_at DESC LIMIT 50;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) == SQLITE_OK) {
                ScopedStmt stmt(raw);
                sqlite3_bind_int(stmt.get(), 1, auth_user->id);
                while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                    json item = {
                        {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                        {"title", DatabaseManager::columnText(stmt.get(), 1)},
                        {"message", DatabaseManager::columnText(stmt.get(), 2)},
                        {"notification_type", DatabaseManager::columnText(stmt.get(), 3)},
                        {"reference_type", DatabaseManager::columnText(stmt.get(), 4)},
                        {"reference_id", DatabaseManager::columnIsNull(stmt.get(), 5)
                                             ? json(nullptr)
                                             : json(DatabaseManager::columnInt(stmt.get(), 5))},
                        {"is_read", DatabaseManager::columnInt(stmt.get(), 6) != 0},
                        {"created_at", DatabaseManager::columnText(stmt.get(), 7)},
                    };
                    items.push_back(item);
                }
            }
        }
        sendJson(res, 200, json{{"success", true}, {"notifications", items}});
    });

    // PUT /api/notifications/{id}/read
    server.Put(R"(/api/notifications/(\d+)/read)",
               [this](const httplib::Request& req, httplib::Response& res) {
                   auto auth_user = auth_.requireAuth(req, res);
                   if (!auth_user) return;
                   int nid = 0;
                   if (!parsePositiveInt(req.matches[1], nid)) {
                       return sendError(res, 400, "Invalid notification ID.");
                   }
                   std::lock_guard<std::mutex> lock(db_.mutex());
                   sqlite3_stmt* raw = nullptr;
                   if (sqlite3_prepare_v2(
                           db_.handle(),
                           "UPDATE notifications SET is_read = 1 WHERE id = ? AND user_id = ?;", -1,
                           &raw, nullptr) == SQLITE_OK) {
                       ScopedStmt stmt(raw);
                       sqlite3_bind_int(stmt.get(), 1, nid);
                       sqlite3_bind_int(stmt.get(), 2, auth_user->id);
                       sqlite3_step(stmt.get());
                   }
                   sendJson(res, 200, json{{"success", true}, {"message", "Marked as read."}});
               });

    // GET /api/dashboard/stats (automatically calculated live statistics)
    server.Get("/api/dashboard/stats", [this](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(db_.mutex());
        auto scalar = [this](const char* sql) -> int {
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) return 0;
            ScopedStmt s(raw);
            return (sqlite3_step(s.get()) == SQLITE_ROW) ? sqlite3_column_int(s.get(), 0) : 0;
        };

        int total_pets = scalar("SELECT COUNT(*) FROM pets WHERE is_deleted = 0;");
        int dogs_count =
            scalar("SELECT COUNT(*) FROM pets WHERE is_deleted = 0 AND category = 'Dog';");
        int cats_count =
            scalar("SELECT COUNT(*) FROM pets WHERE is_deleted = 0 AND category = 'Cat';");
        int vaccinated_count = scalar(
            "SELECT COUNT(*) FROM pets WHERE is_deleted = 0 AND vaccination_status = 'Vaccinated';");
        int overdue_vaccinations =
            scalar("SELECT COUNT(*) FROM vaccinations WHERE status = 'Overdue';");
        int open_lost_reports = scalar(
            "SELECT COUNT(*) FROM lost_found_reports WHERE report_type = 'lost' AND status IN ('open','verified');");
        int available_adoptions =
            scalar("SELECT COUNT(*) FROM adoptions WHERE status = 'available';");
        int announcements_count = scalar("SELECT COUNT(*) FROM announcements;");

        sendJson(res, 200,
                 json{{"success", true},
                      {"stats",
                       {{"total_pets", total_pets},
                        {"dogs_count", dogs_count},
                        {"cats_count", cats_count},
                        {"vaccinated_count", vaccinated_count},
                        {"overdue_vaccinations", overdue_vaccinations},
                        {"open_lost_reports", open_lost_reports},
                        {"available_adoptions", available_adoptions},
                        {"announcements_count", announcements_count}}}});
    });
}

}  // namespace pawvia
