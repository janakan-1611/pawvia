#include "controllers/vaccination_controller.hpp"

#include "services/logger.hpp"
#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

VaccinationController::VaccinationController(DatabaseManager& db, AuthMiddleware& auth,
                                             Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void VaccinationController::registerRoutes(httplib::Server& server) {
    // GET /api/vaccinations?pet_id=
    server.Get("/api/vaccinations", [this](const httplib::Request& req, httplib::Response& res) {
        int pet_id = 0;
        bool filter_pet = false;
        if (req.has_param("pet_id") && !req.get_param_value("pet_id").empty()) {
            if (!parsePositiveInt(req.get_param_value("pet_id"), pet_id)) {
                return sendError(res, 400, "Invalid pet_id filter.");
            }
            filter_pet = true;
        }

        std::string sql =
            "SELECT v.id, v.pet_id, p.name, p.category, v.vaccine_name, v.vaccination_date, "
            "v.next_due_date, v.status, v.vet_name, v.clinic_name, v.notes, v.created_at "
            "FROM vaccinations v JOIN pets p ON p.id = v.pet_id "
            "WHERE p.is_deleted = 0 ";
        if (filter_pet) sql += "AND v.pet_id = ? ";
        sql += "ORDER BY CASE v.status WHEN 'Overdue' THEN 0 WHEN 'Due Soon' THEN 1 "
               "WHEN 'Scheduled' THEN 2 ELSE 3 END, v.next_due_date ASC;";

        json records = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql.c_str(), -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error loading vaccinations.");
            }
            ScopedStmt stmt(raw);
            if (filter_pet) sqlite3_bind_int(stmt.get(), 1, pet_id);

            while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                records.push_back({
                    {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                    {"pet_id", DatabaseManager::columnInt(stmt.get(), 1)},
                    {"pet_name", DatabaseManager::columnText(stmt.get(), 2)},
                    {"pet_category", DatabaseManager::columnText(stmt.get(), 3)},
                    {"vaccine_name", DatabaseManager::columnText(stmt.get(), 4)},
                    {"vaccination_date", DatabaseManager::columnText(stmt.get(), 5)},
                    {"next_due_date", DatabaseManager::columnText(stmt.get(), 6)},
                    {"status", DatabaseManager::columnText(stmt.get(), 7)},
                    {"vet_name", DatabaseManager::columnText(stmt.get(), 8)},
                    {"clinic_name", DatabaseManager::columnText(stmt.get(), 9)},
                    {"notes", DatabaseManager::columnText(stmt.get(), 10)},
                    {"created_at", DatabaseManager::columnText(stmt.get(), 11)},
                });
            }
        }
        sendJson(res, 200, json{{"success", true}, {"vaccinations", records}});
    });

    // POST /api/vaccinations
    server.Post("/api/vaccinations", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        json body;
        if (!parseJsonBody(req, body, res)) return;

        int pet_id = getInt(body, "pet_id", 0);
        std::string vaccine_name = getString(body, "vaccine_name");
        std::string vac_date = getString(body, "vaccination_date", Logger::dateNow());
        std::string next_due = getString(body, "next_due_date");
        std::string status = getString(body, "status", "Completed");
        std::string vet_name = getString(body, "vet_name");
        std::string clinic_name = getString(body, "clinic_name");
        std::string notes = getString(body, "notes");

        if (pet_id <= 0 || vaccine_name.empty()) {
            return sendError(res, 400, "pet_id and vaccine_name are required.");
        }
        if (!isValidDate(vac_date) || !isValidDate(next_due)) {
            return sendError(res, 400, "Dates must use YYYY-MM-DD format.");
        }
        if (!isValidVaccinationRecordStatus(status)) {
            return sendError(res, 400, "Invalid vaccination status.");
        }

        // Automatically classify overdue if next_due_date is in the past
        std::string today = Logger::dateNow();
        if (!next_due.empty() && next_due < today && status == "Completed") {
            status = "Overdue";
        }

        int new_id = 0;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            int owner_id = -1;
            {
                sqlite3_stmt* chk = nullptr;
                if (sqlite3_prepare_v2(db_.handle(),
                                       "SELECT owner_id FROM pets WHERE id = ? AND is_deleted = 0;",
                                       -1, &chk, nullptr) != SQLITE_OK) {
                    return sendError(res, 500, "Database error.");
                }
                ScopedStmt cs(chk);
                sqlite3_bind_int(cs.get(), 1, pet_id);
                if (sqlite3_step(cs.get()) != SQLITE_ROW) {
                    return sendError(res, 404, "Pet not found.");
                }
                owner_id = DatabaseManager::columnInt(cs.get(), 0);
            }
            if (owner_id != user->id && !user->isModeratorOrAdmin()) {
                return sendError(res, 403, "You can only manage vaccinations for your own pets.");
            }

            if (!db_.beginTransaction()) {
                return sendError(res, 500, "Transaction start failed.");
            }
            const char* sql =
                "INSERT INTO vaccinations (pet_id, vaccine_name, vaccination_date, next_due_date, "
                "status, vet_name, clinic_name, notes, created_by) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                db_.rollbackTransaction();
                return sendError(res, 500, "Database error.");
            }
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, pet_id);
            DatabaseManager::bindText(stmt.get(), 2, vaccine_name);
            DatabaseManager::bindText(stmt.get(), 3, vac_date);
            DatabaseManager::bindText(stmt.get(), 4, next_due);
            DatabaseManager::bindText(stmt.get(), 5, status);
            DatabaseManager::bindText(stmt.get(), 6, vet_name);
            DatabaseManager::bindText(stmt.get(), 7, clinic_name);
            DatabaseManager::bindText(stmt.get(), 8, notes);
            sqlite3_bind_int(stmt.get(), 9, user->id);

            if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
                db_.rollbackTransaction();
                return sendError(res, 500, "Failed to insert vaccination record.");
            }
            new_id = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));

            // Update parent pet summary vaccination status
            std::string pet_status = (status == "Overdue")
                                         ? "Overdue"
                                         : (status == "Due Soon" ? "Due Soon" : "Vaccinated");
            sqlite3_stmt* upd = nullptr;
            if (sqlite3_prepare_v2(db_.handle(),
                                   "UPDATE pets SET vaccination_status = ? WHERE id = ?;", -1, &upd,
                                   nullptr) == SQLITE_OK) {
                ScopedStmt us(upd);
                DatabaseManager::bindText(us.get(), 1, pet_status);
                sqlite3_bind_int(us.get(), 2, pet_id);
                sqlite3_step(us.get());
            }
            db_.commitTransaction();
        }

        logger_.info("Added vaccination record id=" + std::to_string(new_id) +
                     " for pet_id=" + std::to_string(pet_id));
        sendJson(res, 201,
                 json{{"success", true},
                      {"message", "Vaccination record added."},
                      {"vaccination_id", new_id}});
    });

    // PUT /api/vaccinations/{id}
    server.Put(R"(/api/vaccinations/(\d+))",
               [this](const httplib::Request& req, httplib::Response& res) {
                   auto user = auth_.requireAuth(req, res);
                   if (!user) return;
                   int vid = 0;
                   if (!parsePositiveInt(req.matches[1], vid)) {
                       return sendError(res, 400, "Invalid vaccination ID.");
                   }
                   json body;
                   if (!parseJsonBody(req, body, res)) return;

                   std::lock_guard<std::mutex> lock(db_.mutex());
                   int owner_id = -1, pet_id = -1;
                   std::string cur_name, cur_date, cur_due, cur_status, cur_vet, cur_clinic,
                       cur_notes;
                   {
                       sqlite3_stmt* raw = nullptr;
                       const char* q =
                           "SELECT p.owner_id, v.pet_id, v.vaccine_name, v.vaccination_date, "
                           "v.next_due_date, v.status, v.vet_name, v.clinic_name, v.notes "
                           "FROM vaccinations v JOIN pets p ON p.id = v.pet_id WHERE v.id = ?;";
                       if (sqlite3_prepare_v2(db_.handle(), q, -1, &raw, nullptr) != SQLITE_OK) {
                           return sendError(res, 500, "Database error.");
                       }
                       ScopedStmt s(raw);
                       sqlite3_bind_int(s.get(), 1, vid);
                       if (sqlite3_step(s.get()) != SQLITE_ROW) {
                           return sendError(res, 404, "Vaccination record not found.");
                       }
                       owner_id = DatabaseManager::columnInt(s.get(), 0);
                       pet_id = DatabaseManager::columnInt(s.get(), 1);
                       cur_name = DatabaseManager::columnText(s.get(), 2);
                       cur_date = DatabaseManager::columnText(s.get(), 3);
                       cur_due = DatabaseManager::columnText(s.get(), 4);
                       cur_status = DatabaseManager::columnText(s.get(), 5);
                       cur_vet = DatabaseManager::columnText(s.get(), 6);
                       cur_clinic = DatabaseManager::columnText(s.get(), 7);
                       cur_notes = DatabaseManager::columnText(s.get(), 8);
                   }

                   if (owner_id != user->id && !user->isModeratorOrAdmin()) {
                       return sendError(res, 403, "Not authorized to edit this record.");
                   }

                   std::string name = getString(body, "vaccine_name", cur_name);
                   std::string vdate = getString(body, "vaccination_date", cur_date);
                   std::string due = body.contains("next_due_date")
                                         ? getString(body, "next_due_date")
                                         : cur_due;
                   std::string status = getString(body, "status", cur_status);
                   std::string vet =
                       body.contains("vet_name") ? getString(body, "vet_name") : cur_vet;
                   std::string clinic =
                       body.contains("clinic_name") ? getString(body, "clinic_name") : cur_clinic;
                   std::string notes =
                       body.contains("notes") ? getString(body, "notes") : cur_notes;

                   if (!isValidVaccinationRecordStatus(status) || !isValidDate(vdate) ||
                       !isValidDate(due)) {
                       return sendError(res, 400, "Invalid vaccination data.");
                   }

                   sqlite3_stmt* raw = nullptr;
                   const char* u =
                       "UPDATE vaccinations SET vaccine_name=?, vaccination_date=?, next_due_date=?, "
                       "status=?, vet_name=?, clinic_name=?, notes=? WHERE id=?;";
                   if (sqlite3_prepare_v2(db_.handle(), u, -1, &raw, nullptr) != SQLITE_OK) {
                       return sendError(res, 500, "Database error updating vaccination.");
                   }
                   ScopedStmt s(raw);
                   DatabaseManager::bindText(s.get(), 1, name);
                   DatabaseManager::bindText(s.get(), 2, vdate);
                   DatabaseManager::bindText(s.get(), 3, due);
                   DatabaseManager::bindText(s.get(), 4, status);
                   DatabaseManager::bindText(s.get(), 5, vet);
                   DatabaseManager::bindText(s.get(), 6, clinic);
                   DatabaseManager::bindText(s.get(), 7, notes);
                   sqlite3_bind_int(s.get(), 8, vid);
                   sqlite3_step(s.get());

                   // Recompute parent pet vaccination_status
                   sqlite3_stmt* pet_upd = nullptr;
                   const char* sync_sql =
                       "UPDATE pets SET vaccination_status = CASE "
                       "WHEN EXISTS (SELECT 1 FROM vaccinations WHERE pet_id = ? AND status = 'Overdue') THEN 'Overdue' "
                       "WHEN EXISTS (SELECT 1 FROM vaccinations WHERE pet_id = ? AND status = 'Due Soon') THEN 'Due Soon' "
                       "ELSE 'Vaccinated' END WHERE id = ?;";
                   if (sqlite3_prepare_v2(db_.handle(), sync_sql, -1, &pet_upd, nullptr) ==
                       SQLITE_OK) {
                       ScopedStmt ps(pet_upd);
                       sqlite3_bind_int(ps.get(), 1, pet_id);
                       sqlite3_bind_int(ps.get(), 2, pet_id);
                       sqlite3_bind_int(ps.get(), 3, pet_id);
                       sqlite3_step(ps.get());
                   }

                   sendJson(res, 200,
                            json{{"success", true}, {"message", "Vaccination record updated."}});
               });
}

}  // namespace pawvia
