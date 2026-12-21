#include "controllers/lost_found_controller.hpp"

#include "services/logger.hpp"
#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

LostFoundController::LostFoundController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void LostFoundController::registerRoutes(httplib::Server& server) {
    // GET /api/reports?type=&status=&search=&area=
    server.Get("/api/reports", [this](const httplib::Request& req, httplib::Response& res) {
        std::string rtype = req.has_param("type") ? trim(req.get_param_value("type")) : "";
        std::string status = req.has_param("status") ? trim(req.get_param_value("status")) : "";
        std::string search = req.has_param("search") ? trim(req.get_param_value("search")) : "";
        std::string area = req.has_param("area") ? trim(req.get_param_value("area")) : "";

        std::string sql =
            "SELECT r.id, r.reporter_id, u.username, r.pet_id, r.report_type, r.pet_name, "
            "r.category, r.breed, r.description, r.photo_url, r.last_seen_area, r.date_reported, "
            "r.status, r.moderator_verified, r.contact_consent, r.contact_info, r.is_flagged, "
            "r.flag_reason, r.created_at, r.updated_at "
            "FROM lost_found_reports r JOIN users u ON u.id = r.reporter_id WHERE 1=1 ";

        std::vector<std::string> binds;
        if (!rtype.empty() && rtype != "all") {
            sql += "AND r.report_type = ? ";
            binds.push_back(rtype);
        }
        if (!status.empty() && status != "all") {
            sql += "AND r.status = ? ";
            binds.push_back(status);
        }
        if (!area.empty() && area != "All") {
            sql += "AND r.last_seen_area = ? ";
            binds.push_back(area);
        }
        if (!search.empty()) {
            sql += "AND (LOWER(r.pet_name) LIKE LOWER(?) OR LOWER(r.description) LIKE LOWER(?) OR LOWER(r.last_seen_area) LIKE LOWER(?)) ";
            std::string pat = "%" + search + "%";
            binds.push_back(pat);
            binds.push_back(pat);
            binds.push_back(pat);
        }
        sql += "ORDER BY r.created_at DESC;";

        json reports = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql.c_str(), -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error fetching reports.");
            }
            ScopedStmt stmt(raw);
            for (size_t i = 0; i < binds.size(); ++i) {
                DatabaseManager::bindText(stmt.get(), static_cast<int>(i + 1), binds[i]);
            }
            while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                bool consent = DatabaseManager::columnInt(stmt.get(), 14) != 0;
                reports.push_back({
                    {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                    {"reporter_id", DatabaseManager::columnInt(stmt.get(), 1)},
                    {"reporter_name", DatabaseManager::columnText(stmt.get(), 2)},
                    {"pet_id", DatabaseManager::columnIsNull(stmt.get(), 3)
                                   ? json(nullptr)
                                   : json(DatabaseManager::columnInt(stmt.get(), 3))},
                    {"report_type", DatabaseManager::columnText(stmt.get(), 4)},
                    {"pet_name", DatabaseManager::columnText(stmt.get(), 5)},
                    {"category", DatabaseManager::columnText(stmt.get(), 6)},
                    {"breed", DatabaseManager::columnText(stmt.get(), 7)},
                    {"description", DatabaseManager::columnText(stmt.get(), 8)},
                    {"photo_url", DatabaseManager::columnText(stmt.get(), 9)},
                    {"last_seen_area", DatabaseManager::columnText(stmt.get(), 10)},
                    {"date_reported", DatabaseManager::columnText(stmt.get(), 11)},
                    {"status", DatabaseManager::columnText(stmt.get(), 12)},
                    {"moderator_verified", DatabaseManager::columnInt(stmt.get(), 13) != 0},
                    {"contact_consent", consent},
                    {"contact_info",
                     consent ? DatabaseManager::columnText(stmt.get(), 15) : ""},
                    {"is_flagged", DatabaseManager::columnInt(stmt.get(), 16) != 0},
                    {"flag_reason", DatabaseManager::columnText(stmt.get(), 17)},
                    {"created_at", DatabaseManager::columnText(stmt.get(), 18)},
                    {"updated_at", DatabaseManager::columnText(stmt.get(), 19)},
                });
            }
        }
        sendJson(res, 200, json{{"success", true}, {"count", reports.size()}, {"reports", reports}});
    });

    // POST /api/reports
    server.Post("/api/reports", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string rtype = toLower(getString(body, "report_type", "lost"));
        std::string pet_name = getString(body, "pet_name");
        std::string category = getString(body, "category", "Dog");
        std::string breed = getString(body, "breed", "Unknown");
        std::string description = getString(body, "description");
        std::string photo_url = getString(body, "photo_url");
        std::string area = getString(body, "last_seen_area", user->community_area);
        std::string date_reported = getString(body, "date_reported", Logger::dateNow());
        bool contact_consent = getBool(body, "contact_consent", false);
        std::string contact_info = contact_consent ? getString(body, "contact_info") : "";

        if (!isValidReportType(rtype)) {
            return sendError(res, 400, "report_type must be 'lost' or 'found'.");
        }
        if (pet_name.empty() || description.empty() || area.empty()) {
            return sendError(res, 400, "pet_name, description, and last_seen_area are required.");
        }
        if (!isValidCategory(category) || !isValidDate(date_reported)) {
            return sendError(res, 400, "Invalid category or date format (YYYY-MM-DD).");
        }

        int new_id = 0;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "INSERT INTO lost_found_reports (reporter_id, report_type, pet_name, category, "
                "breed, description, photo_url, last_seen_area, date_reported, status, "
                "contact_consent, contact_info) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 'open', ?, ?);";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error creating report.");
            }
            ScopedStmt s(raw);
            sqlite3_bind_int(s.get(), 1, user->id);
            DatabaseManager::bindText(s.get(), 2, rtype);
            DatabaseManager::bindText(s.get(), 3, pet_name);
            DatabaseManager::bindText(s.get(), 4, category);
            DatabaseManager::bindText(s.get(), 5, breed);
            DatabaseManager::bindText(s.get(), 6, description);
            DatabaseManager::bindText(s.get(), 7, photo_url);
            DatabaseManager::bindText(s.get(), 8, area);
            DatabaseManager::bindText(s.get(), 9, date_reported);
            sqlite3_bind_int(s.get(), 10, contact_consent ? 1 : 0);
            DatabaseManager::bindText(s.get(), 11, contact_info);
            if (sqlite3_step(s.get()) != SQLITE_DONE) {
                return sendError(res, 500, "Failed to save report.");
            }
            new_id = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));

            // Notify community users about lost pet alert automatically
            if (rtype == "lost") {
                const char* nsql =
                    "INSERT INTO notifications (user_id, title, message, notification_type, reference_type, reference_id) "
                    "SELECT id, ?, ?, 'lost_pet', 'report', ? FROM users WHERE id != ? AND is_active = 1;";
                sqlite3_stmt* nraw = nullptr;
                if (sqlite3_prepare_v2(db_.handle(), nsql, -1, &nraw, nullptr) == SQLITE_OK) {
                    ScopedStmt ns(nraw);
                    DatabaseManager::bindText(ns.get(), 1, "Lost Pet Alert: " + pet_name);
                    DatabaseManager::bindText(ns.get(), 2,
                                              pet_name + " (" + category + ") reported lost near " + area + ".");
                    sqlite3_bind_int(ns.get(), 3, new_id);
                    sqlite3_bind_int(ns.get(), 4, user->id);
                    sqlite3_step(ns.get());
                }
            }
        }
        logger_.info("Created lost/found report id=" + std::to_string(new_id));
        sendJson(res, 201,
                 json{{"success", true},
                      {"message", "Report submitted successfully."},
                      {"report_id", new_id}});
    });

    // PUT /api/reports/{id}
    server.Put(R"(/api/reports/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        int rid = 0;
        if (!parsePositiveInt(req.matches[1], rid)) {
            return sendError(res, 400, "Invalid report ID.");
        }
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::lock_guard<std::mutex> lock(db_.mutex());
        int reporter_id = -1;
        std::string cur_status;
        int cur_verified = 0;
        {
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(),
                                   "SELECT reporter_id, status, moderator_verified FROM lost_found_reports WHERE id = ?;",
                                   -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error.");
            }
            ScopedStmt s(raw);
            sqlite3_bind_int(s.get(), 1, rid);
            if (sqlite3_step(s.get()) != SQLITE_ROW) {
                return sendError(res, 404, "Report not found.");
            }
            reporter_id = DatabaseManager::columnInt(s.get(), 0);
            cur_status = DatabaseManager::columnText(s.get(), 1);
            cur_verified = DatabaseManager::columnInt(s.get(), 2);
        }

        // Allow any authenticated user to flag inappropriate content
        if (getBool(body, "flag", false)) {
            std::string reason = getString(body, "flag_reason", "Reported for moderator review");
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "UPDATE lost_found_reports SET is_flagged = 1, flag_reason = ? WHERE id = ?;",
                    -1, &raw, nullptr) == SQLITE_OK) {
                ScopedStmt s(raw);
                DatabaseManager::bindText(s.get(), 1, reason);
                sqlite3_bind_int(s.get(), 2, rid);
                sqlite3_step(s.get());
            }
            return sendJson(res, 200,
                            json{{"success", true}, {"message", "Report flagged for review."}});
        }

        if (reporter_id != user->id && !user->isModeratorOrAdmin()) {
            return sendError(res, 403, "You can only update your own reports.");
        }

        std::string new_status = getString(body, "status", cur_status);
        if (!isValidReportStatus(new_status)) {
            return sendError(res, 400, "Invalid report status.");
        }
        bool verified = cur_verified != 0;
        if (body.contains("moderator_verified")) {
            if (!user->isModeratorOrAdmin()) {
                return sendError(res, 403, "Only moderators or admins can verify reports.");
            }
            verified = getBool(body, "moderator_verified", verified);
        }
        if ((new_status == "verified" || new_status == "rejected") && !user->isModeratorOrAdmin()) {
            return sendError(res, 403, "Only moderators or admins can verify or reject reports.");
        }

        sqlite3_stmt* raw = nullptr;
        const char* upd =
            "UPDATE lost_found_reports SET status = ?, moderator_verified = ?, "
            "verified_by = CASE WHEN ? = 1 THEN ? ELSE verified_by END, "
            "is_flagged = CASE WHEN ? IN ('verified','rejected') THEN 0 ELSE is_flagged END "
            "WHERE id = ?;";
        if (sqlite3_prepare_v2(db_.handle(), upd, -1, &raw, nullptr) != SQLITE_OK) {
            return sendError(res, 500, "Database error updating report.");
        }
        ScopedStmt s(raw);
        DatabaseManager::bindText(s.get(), 1, new_status);
        sqlite3_bind_int(s.get(), 2, verified ? 1 : 0);
        sqlite3_bind_int(s.get(), 3, verified ? 1 : 0);
        sqlite3_bind_int(s.get(), 4, user->id);
        DatabaseManager::bindText(s.get(), 5, new_status);
        sqlite3_bind_int(s.get(), 6, rid);
        sqlite3_step(s.get());

        if (user->isModeratorOrAdmin() && (new_status == "verified" || new_status == "rejected")) {
            sqlite3_stmt* araw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "INSERT INTO admin_actions (admin_id, action_type, target_type, target_id, reason) "
                    "VALUES (?, ?, 'lost_found_report', ?, ?);",
                    -1, &araw, nullptr) == SQLITE_OK) {
                ScopedStmt as(araw);
                sqlite3_bind_int(as.get(), 1, user->id);
                DatabaseManager::bindText(as.get(), 2, new_status);
                sqlite3_bind_int(as.get(), 3, rid);
                DatabaseManager::bindText(as.get(), 4, getString(body, "reason", "Moderation review"));
                sqlite3_step(as.get());
            }
        }

        sendJson(res, 200, json{{"success", true}, {"message", "Report updated successfully."}});
    });

    // DELETE /api/reports/{id}
    server.Delete(R"(/api/reports/(\d+))",
                  [this](const httplib::Request& req, httplib::Response& res) {
                      auto user = auth_.requireAuth(req, res);
                      if (!user) return;
                      int rid = 0;
                      if (!parsePositiveInt(req.matches[1], rid)) {
                          return sendError(res, 400, "Invalid report ID.");
                      }

                      std::lock_guard<std::mutex> lock(db_.mutex());
                      int reporter_id = -1;
                      {
                          sqlite3_stmt* raw = nullptr;
                          if (sqlite3_prepare_v2(
                                  db_.handle(),
                                  "SELECT reporter_id FROM lost_found_reports WHERE id = ?;", -1,
                                  &raw, nullptr) != SQLITE_OK) {
                              return sendError(res, 500, "Database error.");
                          }
                          ScopedStmt s(raw);
                          sqlite3_bind_int(s.get(), 1, rid);
                          if (sqlite3_step(s.get()) != SQLITE_ROW) {
                              return sendError(res, 404, "Report not found.");
                          }
                          reporter_id = DatabaseManager::columnInt(s.get(), 0);
                      }
                      if (reporter_id != user->id && !user->isAdmin()) {
                          return sendError(res, 403, "You can only delete your own reports.");
                      }
                      sqlite3_stmt* raw = nullptr;
                      if (sqlite3_prepare_v2(db_.handle(),
                                             "DELETE FROM lost_found_reports WHERE id = ?;", -1, &raw,
                                             nullptr) == SQLITE_OK) {
                          ScopedStmt s(raw);
                          sqlite3_bind_int(s.get(), 1, rid);
                          sqlite3_step(s.get());
                      }
                      sendJson(res, 200, json{{"success", true}, {"message", "Report deleted."}});
                  });
}

}  // namespace pawvia
