#include "controllers/pet_controller.hpp"

#include "services/validation.hpp"

namespace pawvia {

using namespace validation;

PetController::PetController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger)
    : db_(db), auth_(auth), logger_(logger) {}

void PetController::registerRoutes(httplib::Server& server) {
    // GET /api/pets?search=&category=&area=
    server.Get("/api/pets", [this](const httplib::Request& req, httplib::Response& res) {
        auto current_user = auth_.authenticate(req);
        int viewer_id = current_user ? current_user->id : -1;

        std::string search = req.has_param("search") ? trim(req.get_param_value("search")) : "";
        std::string category = req.has_param("category") ? trim(req.get_param_value("category")) : "";
        std::string area = req.has_param("area") ? trim(req.get_param_value("area")) : "";

        std::string sql =
            "SELECT p.id, p.owner_id, u.username, p.name, p.category, p.breed, "
            "p.age_years, p.age_months, p.gender, p.community_area, p.vaccination_status, "
            "p.medical_notes, p.primary_photo_url, p.contact_consent, p.owner_contact_display, "
            "p.description, p.created_at, p.updated_at, "
            "CASE WHEN f.id IS NOT NULL THEN 1 ELSE 0 END AS is_fav "
            "FROM pets p "
            "JOIN users u ON u.id = p.owner_id "
            "LEFT JOIN favourites f ON f.pet_id = p.id AND f.user_id = ? "
            "WHERE p.is_deleted = 0 ";

        std::vector<std::string> binds;
        if (!search.empty()) {
            sql += "AND (LOWER(p.name) LIKE LOWER(?) OR LOWER(p.breed) LIKE LOWER(?)) ";
            std::string pattern = "%" + search + "%";
            binds.push_back(pattern);
            binds.push_back(pattern);
        }
        if (!category.empty() && category != "All") {
            sql += "AND p.category = ? ";
            binds.push_back(category);
        }
        if (!area.empty() && area != "All") {
            sql += "AND p.community_area = ? ";
            binds.push_back(area);
        }
        sql += "ORDER BY p.created_at DESC;";

        json pets = json::array();
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql.c_str(), -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error fetching pets.");
            }
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, viewer_id);
            for (size_t i = 0; i < binds.size(); ++i) {
                DatabaseManager::bindText(stmt.get(), static_cast<int>(i + 2), binds[i]);
            }
            while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                bool consent = DatabaseManager::columnInt(stmt.get(), 13) != 0;
                pets.push_back({
                    {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                    {"owner_id", DatabaseManager::columnInt(stmt.get(), 1)},
                    {"owner_name", DatabaseManager::columnText(stmt.get(), 2)},
                    {"name", DatabaseManager::columnText(stmt.get(), 3)},
                    {"category", DatabaseManager::columnText(stmt.get(), 4)},
                    {"breed", DatabaseManager::columnText(stmt.get(), 5)},
                    {"age_years", DatabaseManager::columnInt(stmt.get(), 6)},
                    {"age_months", DatabaseManager::columnInt(stmt.get(), 7)},
                    {"gender", DatabaseManager::columnText(stmt.get(), 8)},
                    {"community_area", DatabaseManager::columnText(stmt.get(), 9)},
                    {"vaccination_status", DatabaseManager::columnText(stmt.get(), 10)},
                    {"medical_notes", DatabaseManager::columnText(stmt.get(), 11)},
                    {"primary_photo_url", DatabaseManager::columnText(stmt.get(), 12)},
                    {"contact_consent", consent},
                    {"owner_contact_display",
                     consent ? DatabaseManager::columnText(stmt.get(), 14) : ""},
                    {"description", DatabaseManager::columnText(stmt.get(), 15)},
                    {"created_at", DatabaseManager::columnText(stmt.get(), 16)},
                    {"updated_at", DatabaseManager::columnText(stmt.get(), 17)},
                    {"is_favourite", DatabaseManager::columnInt(stmt.get(), 18) != 0},
                });
            }
        }
        sendJson(res, 200, json{{"success", true}, {"count", pets.size()}, {"pets", pets}});
    });

    // GET /api/pets/{id}
    server.Get(R"(/api/pets/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        int pet_id = 0;
        if (!parsePositiveInt(req.matches[1], pet_id)) {
            return sendError(res, 400, "Invalid pet ID.");
        }
        auto current_user = auth_.authenticate(req);
        int viewer_id = current_user ? current_user->id : -1;

        json pet;
        json vaccinations = json::array();
        json medical_records = json::array();
        json photos = json::array();

        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            const char* sql =
                "SELECT p.id, p.owner_id, u.username, p.name, p.category, p.breed, "
                "p.age_years, p.age_months, p.gender, p.community_area, p.vaccination_status, "
                "p.medical_notes, p.primary_photo_url, p.contact_consent, p.owner_contact_display, "
                "p.description, p.created_at, p.updated_at, "
                "CASE WHEN f.id IS NOT NULL THEN 1 ELSE 0 END AS is_fav "
                "FROM pets p JOIN users u ON u.id = p.owner_id "
                "LEFT JOIN favourites f ON f.pet_id = p.id AND f.user_id = ? "
                "WHERE p.id = ? AND p.is_deleted = 0 LIMIT 1;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error loading pet.");
            }
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, viewer_id);
            sqlite3_bind_int(stmt.get(), 2, pet_id);
            if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
                return sendError(res, 404, "Pet not found.");
            }
            bool consent = DatabaseManager::columnInt(stmt.get(), 13) != 0;
            pet = {
                {"id", DatabaseManager::columnInt(stmt.get(), 0)},
                {"owner_id", DatabaseManager::columnInt(stmt.get(), 1)},
                {"owner_name", DatabaseManager::columnText(stmt.get(), 2)},
                {"name", DatabaseManager::columnText(stmt.get(), 3)},
                {"category", DatabaseManager::columnText(stmt.get(), 4)},
                {"breed", DatabaseManager::columnText(stmt.get(), 5)},
                {"age_years", DatabaseManager::columnInt(stmt.get(), 6)},
                {"age_months", DatabaseManager::columnInt(stmt.get(), 7)},
                {"gender", DatabaseManager::columnText(stmt.get(), 8)},
                {"community_area", DatabaseManager::columnText(stmt.get(), 9)},
                {"vaccination_status", DatabaseManager::columnText(stmt.get(), 10)},
                {"medical_notes", DatabaseManager::columnText(stmt.get(), 11)},
                {"primary_photo_url", DatabaseManager::columnText(stmt.get(), 12)},
                {"contact_consent", consent},
                {"owner_contact_display",
                 consent ? DatabaseManager::columnText(stmt.get(), 14) : ""},
                {"description", DatabaseManager::columnText(stmt.get(), 15)},
                {"created_at", DatabaseManager::columnText(stmt.get(), 16)},
                {"updated_at", DatabaseManager::columnText(stmt.get(), 17)},
                {"is_favourite", DatabaseManager::columnInt(stmt.get(), 18) != 0},
            };

            // Vaccinations
            sqlite3_stmt* v_raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT id, vaccine_name, vaccination_date, next_due_date, status, vet_name, clinic_name, notes "
                    "FROM vaccinations WHERE pet_id = ? ORDER BY vaccination_date DESC;",
                    -1, &v_raw, nullptr) == SQLITE_OK) {
                ScopedStmt vs(v_raw);
                sqlite3_bind_int(vs.get(), 1, pet_id);
                while (sqlite3_step(vs.get()) == SQLITE_ROW) {
                    vaccinations.push_back({
                        {"id", DatabaseManager::columnInt(vs.get(), 0)},
                        {"vaccine_name", DatabaseManager::columnText(vs.get(), 1)},
                        {"vaccination_date", DatabaseManager::columnText(vs.get(), 2)},
                        {"next_due_date", DatabaseManager::columnText(vs.get(), 3)},
                        {"status", DatabaseManager::columnText(vs.get(), 4)},
                        {"vet_name", DatabaseManager::columnText(vs.get(), 5)},
                        {"clinic_name", DatabaseManager::columnText(vs.get(), 6)},
                        {"notes", DatabaseManager::columnText(vs.get(), 7)},
                    });
                }
            }

            // Medical records
            sqlite3_stmt* m_raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT id, record_type, diagnosis, treatment, vet_name, visit_date, notes "
                    "FROM medical_records WHERE pet_id = ? ORDER BY visit_date DESC;",
                    -1, &m_raw, nullptr) == SQLITE_OK) {
                ScopedStmt ms(m_raw);
                sqlite3_bind_int(ms.get(), 1, pet_id);
                while (sqlite3_step(ms.get()) == SQLITE_ROW) {
                    medical_records.push_back({
                        {"id", DatabaseManager::columnInt(ms.get(), 0)},
                        {"record_type", DatabaseManager::columnText(ms.get(), 1)},
                        {"diagnosis", DatabaseManager::columnText(ms.get(), 2)},
                        {"treatment", DatabaseManager::columnText(ms.get(), 3)},
                        {"vet_name", DatabaseManager::columnText(ms.get(), 4)},
                        {"visit_date", DatabaseManager::columnText(ms.get(), 5)},
                        {"notes", DatabaseManager::columnText(ms.get(), 6)},
                    });
                }
            }

            // Photos
            sqlite3_stmt* p_raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT id, photo_url, caption, is_primary FROM pet_photos WHERE pet_id = ?;",
                    -1, &p_raw, nullptr) == SQLITE_OK) {
                ScopedStmt ps(p_raw);
                sqlite3_bind_int(ps.get(), 1, pet_id);
                while (sqlite3_step(ps.get()) == SQLITE_ROW) {
                    photos.push_back({
                        {"id", DatabaseManager::columnInt(ps.get(), 0)},
                        {"photo_url", DatabaseManager::columnText(ps.get(), 1)},
                        {"caption", DatabaseManager::columnText(ps.get(), 2)},
                        {"is_primary", DatabaseManager::columnInt(ps.get(), 3) != 0},
                    });
                }
            }
        }

        pet["vaccinations"] = vaccinations;
        pet["medical_records"] = medical_records;
        pet["photos"] = photos;
        sendJson(res, 200, json{{"success", true}, {"pet", pet}});
    });

    // POST /api/pets
    server.Post("/api/pets", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::string name = getString(body, "name");
        std::string category = getString(body, "category", "Dog");
        std::string breed = getString(body, "breed", "Mixed");
        int age_years = getInt(body, "age_years", 0);
        int age_months = getInt(body, "age_months", 0);
        std::string gender = getString(body, "gender", "Unknown");
        std::string area = getString(body, "community_area", user->community_area);
        std::string vac_status = getString(body, "vaccination_status", "Not Vaccinated");
        std::string medical_notes = getString(body, "medical_notes");
        std::string photo_url = getString(body, "primary_photo_url");
        bool contact_consent = getBool(body, "contact_consent", false);
        std::string owner_contact = contact_consent ? getString(body, "owner_contact_display") : "";
        std::string description = getString(body, "description");

        if (name.empty() || name.size() > 80) {
            return sendError(res, 400, "Pet name is required (max 80 characters).");
        }
        if (!isValidCategory(category)) {
            return sendError(res, 400, "Invalid category. Use Dog, Cat, Bird, Rabbit, or Other.");
        }
        if (!isValidGender(gender)) {
            return sendError(res, 400, "Invalid gender. Use Male, Female, or Unknown.");
        }
        if (!isValidVaccinationStatus(vac_status)) {
            return sendError(res, 400, "Invalid vaccination status.");
        }
        if (age_years < 0 || age_years > 40 || age_months < 0 || age_months > 11) {
            return sendError(res, 400, "Age must be valid (years 0-40, months 0-11).");
        }
        if (area.empty()) {
            return sendError(res, 400, "Community area is required.");
        }

        int new_id = 0;
        {
            std::lock_guard<std::mutex> lock(db_.mutex());
            if (!db_.beginTransaction()) {
                return sendError(res, 500, "Failed to start database transaction.");
            }
            const char* sql =
                "INSERT INTO pets (owner_id, name, category, breed, age_years, age_months, gender, "
                "community_area, vaccination_status, medical_notes, primary_photo_url, contact_consent, "
                "owner_contact_display, description) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) != SQLITE_OK) {
                db_.rollbackTransaction();
                return sendError(res, 500, "Database error preparing pet insert.");
            }
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, user->id);
            DatabaseManager::bindText(stmt.get(), 2, name);
            DatabaseManager::bindText(stmt.get(), 3, category);
            DatabaseManager::bindText(stmt.get(), 4, breed);
            sqlite3_bind_int(stmt.get(), 5, age_years);
            sqlite3_bind_int(stmt.get(), 6, age_months);
            DatabaseManager::bindText(stmt.get(), 7, gender);
            DatabaseManager::bindText(stmt.get(), 8, area);
            DatabaseManager::bindText(stmt.get(), 9, vac_status);
            DatabaseManager::bindText(stmt.get(), 10, medical_notes);
            DatabaseManager::bindText(stmt.get(), 11, photo_url);
            sqlite3_bind_int(stmt.get(), 12, contact_consent ? 1 : 0);
            DatabaseManager::bindText(stmt.get(), 13, owner_contact);
            DatabaseManager::bindText(stmt.get(), 14, description);

            if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
                db_.rollbackTransaction();
                return sendError(res, 500, "Failed to save pet record.");
            }
            new_id = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));

            if (!photo_url.empty()) {
                sqlite3_stmt* ph_raw = nullptr;
                if (sqlite3_prepare_v2(
                        db_.handle(),
                        "INSERT INTO pet_photos (pet_id, photo_url, caption, is_primary) VALUES (?, ?, ?, 1);",
                        -1, &ph_raw, nullptr) == SQLITE_OK) {
                    ScopedStmt ps(ph_raw);
                    sqlite3_bind_int(ps.get(), 1, new_id);
                    DatabaseManager::bindText(ps.get(), 2, photo_url);
                    DatabaseManager::bindText(ps.get(), 3, name);
                    sqlite3_step(ps.get());
                }
            }
            db_.commitTransaction();
        }

        logger_.info("Created pet id=" + std::to_string(new_id) + " by user_id=" +
                     std::to_string(user->id));
        sendJson(res, 201,
                 json{{"success", true},
                      {"message", "Pet registered successfully."},
                      {"pet_id", new_id}});
    });

    // PUT /api/pets/{id}
    server.Put(R"(/api/pets/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        int pet_id = 0;
        if (!parsePositiveInt(req.matches[1], pet_id)) {
            return sendError(res, 400, "Invalid pet ID.");
        }
        json body;
        if (!parseJsonBody(req, body, res)) return;

        std::lock_guard<std::mutex> lock(db_.mutex());
        int owner_id = 0;
        std::string cur_name, cur_cat, cur_breed, cur_gender, cur_area, cur_vac, cur_med,
            cur_photo, cur_contact, cur_desc;
        int cur_years = 0, cur_months = 0, cur_consent = 0;

        {
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(
                    db_.handle(),
                    "SELECT owner_id, name, category, breed, age_years, age_months, gender, "
                    "community_area, vaccination_status, medical_notes, primary_photo_url, "
                    "contact_consent, owner_contact_display, description "
                    "FROM pets WHERE id = ? AND is_deleted = 0 LIMIT 1;",
                    -1, &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error.");
            }
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, pet_id);
            if (sqlite3_step(stmt.get()) != SQLITE_ROW) {
                return sendError(res, 404, "Pet not found.");
            }
            owner_id = DatabaseManager::columnInt(stmt.get(), 0);
            cur_name = DatabaseManager::columnText(stmt.get(), 1);
            cur_cat = DatabaseManager::columnText(stmt.get(), 2);
            cur_breed = DatabaseManager::columnText(stmt.get(), 3);
            cur_years = DatabaseManager::columnInt(stmt.get(), 4);
            cur_months = DatabaseManager::columnInt(stmt.get(), 5);
            cur_gender = DatabaseManager::columnText(stmt.get(), 6);
            cur_area = DatabaseManager::columnText(stmt.get(), 7);
            cur_vac = DatabaseManager::columnText(stmt.get(), 8);
            cur_med = DatabaseManager::columnText(stmt.get(), 9);
            cur_photo = DatabaseManager::columnText(stmt.get(), 10);
            cur_consent = DatabaseManager::columnInt(stmt.get(), 11);
            cur_contact = DatabaseManager::columnText(stmt.get(), 12);
            cur_desc = DatabaseManager::columnText(stmt.get(), 13);
        }

        if (owner_id != user->id && !user->isModeratorOrAdmin()) {
            return sendError(res, 403, "You can only edit your own pet records.");
        }

        std::string name = getString(body, "name", cur_name);
        std::string category = getString(body, "category", cur_cat);
        std::string breed = getString(body, "breed", cur_breed);
        int age_years = body.contains("age_years") ? getInt(body, "age_years", cur_years) : cur_years;
        int age_months =
            body.contains("age_months") ? getInt(body, "age_months", cur_months) : cur_months;
        std::string gender = getString(body, "gender", cur_gender);
        std::string area = getString(body, "community_area", cur_area);
        std::string vac_status = getString(body, "vaccination_status", cur_vac);
        std::string medical_notes =
            body.contains("medical_notes") ? getString(body, "medical_notes") : cur_med;
        std::string photo_url =
            body.contains("primary_photo_url") ? getString(body, "primary_photo_url") : cur_photo;
        bool contact_consent = body.contains("contact_consent")
                                   ? getBool(body, "contact_consent", false)
                                   : (cur_consent != 0);
        std::string owner_contact =
            contact_consent ? (body.contains("owner_contact_display")
                                   ? getString(body, "owner_contact_display")
                                   : cur_contact)
                            : "";
        std::string description =
            body.contains("description") ? getString(body, "description") : cur_desc;

        if (name.empty() || !isValidCategory(category) || !isValidGender(gender) ||
            !isValidVaccinationStatus(vac_status) || age_years < 0 || age_years > 40 ||
            age_months < 0 || age_months > 11) {
            return sendError(res, 400, "Invalid pet details provided.");
        }

        sqlite3_stmt* raw = nullptr;
        const char* upd_sql =
            "UPDATE pets SET name=?, category=?, breed=?, age_years=?, age_months=?, gender=?, "
            "community_area=?, vaccination_status=?, medical_notes=?, primary_photo_url=?, "
            "contact_consent=?, owner_contact_display=?, description=? WHERE id=?;";
        if (sqlite3_prepare_v2(db_.handle(), upd_sql, -1, &raw, nullptr) != SQLITE_OK) {
            return sendError(res, 500, "Database error updating pet.");
        }
        ScopedStmt stmt(raw);
        DatabaseManager::bindText(stmt.get(), 1, name);
        DatabaseManager::bindText(stmt.get(), 2, category);
        DatabaseManager::bindText(stmt.get(), 3, breed);
        sqlite3_bind_int(stmt.get(), 4, age_years);
        sqlite3_bind_int(stmt.get(), 5, age_months);
        DatabaseManager::bindText(stmt.get(), 6, gender);
        DatabaseManager::bindText(stmt.get(), 7, area);
        DatabaseManager::bindText(stmt.get(), 8, vac_status);
        DatabaseManager::bindText(stmt.get(), 9, medical_notes);
        DatabaseManager::bindText(stmt.get(), 10, photo_url);
        sqlite3_bind_int(stmt.get(), 11, contact_consent ? 1 : 0);
        DatabaseManager::bindText(stmt.get(), 12, owner_contact);
        DatabaseManager::bindText(stmt.get(), 13, description);
        sqlite3_bind_int(stmt.get(), 14, pet_id);

        if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
            return sendError(res, 500, "Failed to update pet.");
        }
        sendJson(res, 200, json{{"success", true}, {"message", "Pet updated successfully."}});
    });

    // DELETE /api/pets/{id}
    server.Delete(R"(/api/pets/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = auth_.requireAuth(req, res);
        if (!user) return;
        int pet_id = 0;
        if (!parsePositiveInt(req.matches[1], pet_id)) {
            return sendError(res, 400, "Invalid pet ID.");
        }

        std::lock_guard<std::mutex> lock(db_.mutex());
        int owner_id = -1;
        {
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(),
                                   "SELECT owner_id FROM pets WHERE id = ? AND is_deleted = 0;", -1,
                                   &raw, nullptr) != SQLITE_OK) {
                return sendError(res, 500, "Database error.");
            }
            ScopedStmt s(raw);
            sqlite3_bind_int(s.get(), 1, pet_id);
            if (sqlite3_step(s.get()) != SQLITE_ROW) {
                return sendError(res, 404, "Pet not found.");
            }
            owner_id = DatabaseManager::columnInt(s.get(), 0);
        }

        if (owner_id != user->id && !user->isAdmin()) {
            return sendError(res, 403, "You can only delete your own pet records.");
        }

        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db_.handle(), "UPDATE pets SET is_deleted = 1 WHERE id = ?;", -1,
                               &raw, nullptr) == SQLITE_OK) {
            ScopedStmt s(raw);
            sqlite3_bind_int(s.get(), 1, pet_id);
            sqlite3_step(s.get());
        }
        logger_.info("Deleted pet id=" + std::to_string(pet_id) + " by user_id=" +
                     std::to_string(user->id));
        sendJson(res, 200, json{{"success", true}, {"message", "Pet deleted successfully."}});
    });

    // POST /api/pets/{id}/favourite (toggle)
    server.Post(R"(/api/pets/(\d+)/favourite)",
                [this](const httplib::Request& req, httplib::Response& res) {
                    auto user = auth_.requireAuth(req, res);
                    if (!user) return;
                    int pet_id = 0;
                    if (!parsePositiveInt(req.matches[1], pet_id)) {
                        return sendError(res, 400, "Invalid pet ID.");
                    }

                    std::lock_guard<std::mutex> lock(db_.mutex());
                    bool exists = false;
                    {
                        sqlite3_stmt* raw = nullptr;
                        if (sqlite3_prepare_v2(
                                db_.handle(),
                                "SELECT 1 FROM favourites WHERE user_id = ? AND pet_id = ?;", -1,
                                &raw, nullptr) == SQLITE_OK) {
                            ScopedStmt s(raw);
                            sqlite3_bind_int(s.get(), 1, user->id);
                            sqlite3_bind_int(s.get(), 2, pet_id);
                            exists = (sqlite3_step(s.get()) == SQLITE_ROW);
                        }
                    }

                    if (exists) {
                        sqlite3_stmt* raw = nullptr;
                        if (sqlite3_prepare_v2(
                                db_.handle(),
                                "DELETE FROM favourites WHERE user_id = ? AND pet_id = ?;", -1,
                                &raw, nullptr) == SQLITE_OK) {
                            ScopedStmt s(raw);
                            sqlite3_bind_int(s.get(), 1, user->id);
                            sqlite3_bind_int(s.get(), 2, pet_id);
                            sqlite3_step(s.get());
                        }
                        sendJson(res, 200, json{{"success", true}, {"is_favourite", false}});
                    } else {
                        sqlite3_stmt* raw = nullptr;
                        if (sqlite3_prepare_v2(
                                db_.handle(),
                                "INSERT OR IGNORE INTO favourites (user_id, pet_id) VALUES (?, ?);",
                                -1, &raw, nullptr) == SQLITE_OK) {
                            ScopedStmt s(raw);
                            sqlite3_bind_int(s.get(), 1, user->id);
                            sqlite3_bind_int(s.get(), 2, pet_id);
                            sqlite3_step(s.get());
                        }
                        sendJson(res, 200, json{{"success", true}, {"is_favourite", true}});
                    }
                });
}

}  // namespace pawvia
