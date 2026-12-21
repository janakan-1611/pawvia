#include "controllers/adoption_controller.hpp"

#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

AdoptionController::AdoptionController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void AdoptionController::registerRoutes(httplib::Server& server) {
    // GET /api/adoptions?status=&include_pending=1
    server.Get("/api/adoptions", [this](const httplib::Request& req, httplib::Response& res) {
        auto current_user = auth_.authenticate(req);
        bool is_mod = current_user && current_user->isModeratorOrAdmin();
        std::string status = req.has_param("status") ? trim(req.get_param_value("status")) : "";

        std::string sql =
            "SELECT a.id, a.posted_by, u.username, a.pet_name, a.category, a.breed, a.age_label, "
            "a.gender, a.description, a.photo_url, a.community_area, a.status, "
            "a.moderator_approved, a.created_at, a.updated_at, "
            "(SELECT COUNT(*) FROM adoption_enquiries e WHERE e.adoption_id = a.id) AS enquiry_count "
            "FROM adoptions a JOIN users u ON u.id = a.posted_by WHERE 1=1 ";

        std::vector<std::string> binds;
        if (!status.empty() && status != "all") {
            sql += "AND a.status = ? ";
            binds.push_back(status);
        } else if (!is_mod) {
            sql += "AND a.status IN ('available', 'enquiry_received', 'adopted') ";
        }
        sql += "ORDER BY a.created_at DESC;";

        json items = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql.c_str(), -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error fetching adoptions.");
            }
            ScopedStmt stmt(raw);
            for (size_t i = 0; i < binds.size(); ++i) {
                DatabaseManager::bindText(stmt.get(), static_cast<int>(i + 1), binds[i]);
            }
            while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                items.push_back({
                    {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                    {"posted_by", DatabaseManager::columnInt(stmt.get(), 1)},
                    {"posted_by_name", DatabaseManager::columnText(stmt.get(), 2)},
                    {"pet_name", DatabaseManager::columnText(stmt.get(), 3)},
                    {"category", DatabaseManager::columnText(stmt.get(), 4)},
                    {"breed", DatabaseManager::columnText(stmt.get(), 5)},
                    {"age_label", DatabaseManager::columnText(stmt.get(), 6)},
                    {"gender", DatabaseManager::columnText(stmt.get(), 7)},
                    {"description", DatabaseManager::columnText(stmt.get(), 8)},
                    {"photo_url", DatabaseManager::columnText(stmt.get(), 9)},
                    {"community_area", DatabaseManager::columnText(stmt.get(), 10)},
                    {"status", DatabaseManager::columnText(stmt.get(), 11)},
                    {"moderator_approved", DatabaseManager::columnInt(stmt.get(), 12) != 0},
                    {"created_at", DatabaseManager::columnText(stmt.get(), 13)},
                    {"updated_at", DatabaseManager::columnText(stmt.get(), 14)},
                    {"enquiry_count", DatabaseManager::columnInt(stmt.get(), 15)},
                });
            }
        }
        sendJson(res, 200, json{{"success", true}, {"count", items.size()}, {"adoptions", items}});
    });

    // POST /api/adoptions
    server.Post("/api/adoptions", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string pet_name = getString(body, "pet_name");
        std::string category = getString(body, "category", "Dog");
        std::string breed = getString(body, "breed", "Mixed");
        std::string age_label = getString(body, "age_label", "1 year");
        std::string gender = getString(body, "gender", "Unknown");
        std::string description = getString(body, "description");
        std::string photo_url = getString(body, "photo_url");
        std::string area = getString(body, "community_area", user->community_area);

        if (pet_name.empty() || description.empty() || area.empty()) {
            return sendError(res, 400, "pet_name, description, and community_area are required.");
        }
        if (!isValidCategory(category) || !isValidGender(gender)) {
            return sendError(res, 400, "Invalid category or gender.");
        }

        // Moderator/admin posts are automatically approved; regular user posts wait approval.
        std::string initial_status = user->isModeratorOrAdmin() ? "available" : "pending_approval";
        int approved = user->isModeratorOrAdmin() ? 1 : 0;

        int new_id = 0;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "INSERT INTO adoptions (posted_by, pet_name, category, breed, age_label, gender, "
                "description, photo_url, community_area, status, moderator_approved, approved_by) "
                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, CASE WHEN ?=1 THEN ? ELSE NULL END);";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error creating adoption listing.");
            }
            ScopedStmt s(raw);
            sqlite3_bind_int(s.get(), 1, user->id);
            DatabaseManager::bindText(s.get(), 2, pet_name);
            DatabaseManager::bindText(s.get(), 3, category);
            DatabaseManager::bindText(s.get(), 4, breed);
            DatabaseManager::bindText(s.get(), 5, age_label);
            DatabaseManager::bindText(s.get(), 6, gender);
            DatabaseManager::bindText(s.get(), 7, description);
            DatabaseManager::bindText(s.get(), 8, photo_url);
            DatabaseManager::bindText(s.get(), 9, area);
            DatabaseManager::bindText(s.get(), 10, initial_status);
            sqlite3_bind_int(s.get(), 11, approved);
            sqlite3_bind_int(s.get(), 12, approved);
            sqlite3_bind_int(s.get(), 13, user->id);

            if (sqlite3_step(s.get()) != SQLITE_DONE) {
                return sendError(res, 500, "Failed to save adoption listing.");
            }
            new_id = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));
        }

        sendJson(res, 201,
                 json{{"success", true},
                      {"message", approved ? "Adoption listing published."
                                           : "Adoption listing submitted for moderator approval."},
                      {"adoption_id", new_id},
                      {"status", initial_status}});
    });

    // PUT /api/adoptions/{id}
    server.Put(R"(/api/adoptions/(\d+))",
               [this](const httplib::Request& req, httplib::Response& res) {
                   auto user = auth_.requireAuth(req, res);
                   if (!user) return;
                   int aid = 0;
                   if (!parsePositiveInt(req.matches[1], aid)) {
                       return sendError(res, 400, "Invalid adoption ID.");
                   }
                   json body;
                   if (!parseJsonBody(req, body, res)) return;

                   std::lock_guard<std::mutex> lock(db_.mutex());
                   int posted_by = -1;
                   std::string cur_status;
                   {
                       sqlite3_stmt* raw = nullptr;
                       if (sqlite3_prepare_v2(
                               db_.handle(), "SELECT posted_by, status FROM adoptions WHERE id = ?;",
                               -1, &raw, nullptr) != SQLITE_OK) {
                           return sendError(res, 500, "Database error.");
                       }
                       ScopedStmt s(raw);
                       sqlite3_bind_int(s.get(), 1, aid);
                       if (sqlite3_step(s.get()) != SQLITE_ROW) {
                           return sendError(res, 404, "Adoption listing not found.");
                       }
                       posted_by = DatabaseManager::columnInt(s.get(), 0);
                       cur_status = DatabaseManager::columnText(s.get(), 1);
                   }

                   // Submitting an adoption enquiry (any logged-in user)
                   if (body.contains("enquiry_message")) {
                       std::string msg = getString(body, "enquiry_message");
                       std::string contact = getString(body, "preferred_contact", "PAWVIA inbox");
                       if (msg.empty()) {
                           return sendError(res, 400, "Enquiry message cannot be empty.");
                       }
                       const char* esql =
                           "INSERT OR REPLACE INTO adoption_enquiries (adoption_id, applicant_id, message, preferred_contact, status) "
                           "VALUES (?, ?, ?, ?, 'pending');";
                       sqlite3_stmt* eraw = nullptr;
                       if (sqlite3_prepare_v2(db_.handle(), esql, -1, &eraw, nullptr) !=
                           SQLITE_OK) {
                           return sendError(res, 500, "Database error saving enquiry.");
                       }
                       ScopedStmt es(eraw);
                       sqlite3_bind_int(es.get(), 1, aid);
                       sqlite3_bind_int(es.get(), 2, user->id);
                       DatabaseManager::bindText(es.get(), 3, msg);
                       DatabaseManager::bindText(es.get(), 4, contact);
                       sqlite3_step(es.get());

                       // Automatically update adoption status from available -> enquiry_received
                       if (cur_status == "available") {
                           sqlite3_stmt* u = nullptr;
                           if (sqlite3_prepare_v2(
                                   db_.handle(),
                                   "UPDATE adoptions SET status = 'enquiry_received' WHERE id = ?;",
                                   -1, &u, nullptr) == SQLITE_OK) {
                               ScopedStmt us(u);
                               sqlite3_bind_int(us.get(), 1, aid);
                               sqlite3_step(us.get());
                           }
                       }

                       // Notify listing owner automatically
                       sqlite3_stmt* nraw = nullptr;
                       if (sqlite3_prepare_v2(
                               db_.handle(),
                               "INSERT INTO notifications (user_id, title, message, notification_type, reference_type, reference_id) "
                               "VALUES (?, 'New Adoption Enquiry', ?, 'adoption', 'adoption', ?);",
                               -1, &nraw, nullptr) == SQLITE_OK) {
                           ScopedStmt ns(nraw);
                           sqlite3_bind_int(ns.get(), 1, posted_by);
                           DatabaseManager::bindText(ns.get(), 2,
                                                     user->username + " enquired about your adoption listing.");
                           sqlite3_bind_int(ns.get(), 3, aid);
                           sqlite3_step(ns.get());
                       }

                       return sendJson(res, 200,
                                       json{{"success", true},
                                            {"message", "Adoption enquiry submitted."}});
                   }

                   if (posted_by != user->id && !user->isModeratorOrAdmin()) {
                       return sendError(res, 403, "Not authorized to update this listing.");
                   }

                   std::string new_status = getString(body, "status", cur_status);
                   if (!isValidAdoptionStatus(new_status)) {
                       return sendError(res, 400, "Invalid adoption status.");
                   }
                   if ((new_status == "available" || new_status == "rejected") &&
                       cur_status == "pending_approval" && !user->isModeratorOrAdmin()) {
                       return sendError(res, 403, "Moderator approval required.");
                   }

                   int approved = (new_status == "available" || new_status == "enquiry_received" ||
                                   new_status == "adopted")
                                      ? 1
                                      : 0;
                   sqlite3_stmt* raw = nullptr;
                   if (sqlite3_prepare_v2(
                           db_.handle(),
                           "UPDATE adoptions SET status = ?, moderator_approved = ?, "
                           "approved_by = CASE WHEN ? = 1 THEN ? ELSE approved_by END WHERE id = ?;",
                           -1, &raw, nullptr) == SQLITE_OK) {
                       ScopedStmt s(raw);
                       DatabaseManager::bindText(s.get(), 1, new_status);
                       sqlite3_bind_int(s.get(), 2, approved);
                       sqlite3_bind_int(s.get(), 3, user->isModeratorOrAdmin() ? 1 : 0);
                       sqlite3_bind_int(s.get(), 4, user->id);
                       sqlite3_bind_int(s.get(), 5, aid);
                       sqlite3_step(s.get());
                   }

                   sendJson(res, 200,
                            json{{"success", true}, {"message", "Adoption listing updated."}});
               });
}

}  // namespace pawvia
