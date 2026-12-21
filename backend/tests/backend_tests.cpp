#include <cassert>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#include <httplib.h>
#include <nlohmann/json.hpp>

#include "controllers/admin_controller.hpp"
#include "controllers/adoption_controller.hpp"
#include "controllers/announcement_controller.hpp"
#include "controllers/auth_controller.hpp"
#include "controllers/lost_found_controller.hpp"
#include "controllers/pet_controller.hpp"
#include "controllers/user_controller.hpp"
#include "controllers/vaccination_controller.hpp"
#include "database/database_manager.hpp"
#include "middleware/auth_middleware.hpp"
#include "services/logger.hpp"
#include "services/password_hasher.hpp"
#include "services/reminder_service.hpp"
#include "services/validation.hpp"

using json = nlohmann::json;

namespace {
int g_passed = 0;

void check(bool condition, const std::string& label) {
    if (!condition) {
        std::cerr << "[FAIL] " << label << std::endl;
        std::exit(1);
    }
    ++g_passed;
    std::cout << "[PASS] " << label << std::endl;
}

std::string findFile(const std::vector<std::string>& options) {
    for (const auto& o : options) {
        if (std::filesystem::exists(o)) return o;
    }
    return options.front();
}
}  // namespace

int main() {
    // 1. Password hashing tests
    std::string hash = pawvia::PasswordHasher::hashPassword("SecretPass@123");
    check(hash.rfind("pbkdf2_sha256$", 0) == 0, "PasswordHasher outputs PBKDF2-SHA256 format");
    check(pawvia::PasswordHasher::verifyPassword("SecretPass@123", hash),
          "PasswordHasher verifies matching password");
    check(!pawvia::PasswordHasher::verifyPassword("WrongPass", hash),
          "PasswordHasher rejects wrong password");

    // 2. Validation tests
    check(pawvia::validation::isValidEmail("lokeshsan@pawvia.local"), "Valid email accepted");
    check(!pawvia::validation::isValidEmail("not-an-email"), "Invalid email rejected");
    check(pawvia::validation::isValidCategory("Dog"), "Valid pet category accepted");
    check(!pawvia::validation::isValidCategory("Dragon"), "Invalid pet category rejected");
    check(pawvia::validation::isValidDate("2026-12-21"), "Valid ISO date accepted");
    check(!pawvia::validation::isValidDate("21/12/2026"), "Invalid date format rejected");

    // 3. Database & REST API integration tests
    const std::string test_db = "pawvia_unit_test.db";
    const std::string test_log = "pawvia_unit_test.log";
    std::filesystem::remove(test_db);
    std::filesystem::remove(test_log);

    pawvia::Logger logger(test_log);
    pawvia::DatabaseManager db(test_db, logger);
    check(db.open(), "SQLite test DB opens");

    std::string schema_path =
        findFile({"../../database/schema.sql", "../database/schema.sql", "database/schema.sql"});
    std::string seed_path =
        findFile({"../../database/seed.sql", "../database/seed.sql", "database/seed.sql"});
    check(db.initializeSchema(schema_path), "Schema initializes cleanly");
    check(db.seedDatabase(seed_path), "Seed data populates cleanly");

    pawvia::AuthMiddleware auth(db);
    pawvia::ReminderService reminders(db, logger, 3600);
    check(reminders.runOnce() >= 0, "ReminderService runs overdue check safely");

    httplib::Server server;
    pawvia::AuthController auth_ctrl(db, auth, logger);
    pawvia::UserController user_ctrl(db, auth, logger);
    pawvia::PetController pet_ctrl(db, auth, logger);
    pawvia::VaccinationController vac_ctrl(db, auth, logger);
    pawvia::LostFoundController lf_ctrl(db, auth, logger);
    pawvia::AdoptionController adopt_ctrl(db, auth, logger);
    pawvia::AnnouncementController ann_ctrl(db, auth, logger);
    pawvia::AdminController admin_ctrl(db, auth, logger, reminders, "test_backups");

    auth_ctrl.registerRoutes(server);
    user_ctrl.registerRoutes(server);
    pet_ctrl.registerRoutes(server);
    vac_ctrl.registerRoutes(server);
    lf_ctrl.registerRoutes(server);
    adopt_ctrl.registerRoutes(server);
    ann_ctrl.registerRoutes(server);
    admin_ctrl.registerRoutes(server);

    const int port = 18089;
    std::thread server_thread([&server]() { server.listen("127.0.0.1", port); });
    server.wait_until_ready();

    httplib::Client client("127.0.0.1", port);
    client.set_connection_timeout(5);

    // Register user
    auto reg_res = client.Post(
        "/api/auth/register",
        json{{"username", "Test Member"},
             {"email", "testmember@pawvia.local"},
             {"password", "Pawvia@999"},
             {"community_area", "Green Park"}}
            .dump(),
        "application/json");
    check(reg_res && reg_res->status == 201,
          "POST /api/auth/register returns 201 (got: " +
              (reg_res ? std::to_string(reg_res->status) + " " + reg_res->body
                       : std::string("null/error=") + httplib::to_string(reg_res.error())) +
              ")");
    auto reg_json = json::parse(reg_res->body);
    std::string user_token = reg_json["token"].get<std::string>();

    // Duplicate registration
    auto dup_res = client.Post(
        "/api/auth/register",
        json{{"username", "Dup"}, {"email", "testmember@pawvia.local"}, {"password", "Pawvia@999"}}
            .dump(),
        "application/json");
    check(dup_res && dup_res->status == 409, "Duplicate registration rejected with 409");

    // Unauthorized access blocked
    auto unauth_res = client.Post("/api/pets", json{{"name", "Ghost"}}.dump(), "application/json");
    check(unauth_res && unauth_res->status == 401, "Unauthenticated POST /api/pets blocked (401)");

    httplib::Headers user_hdr = {{"Authorization", "Bearer " + user_token}};

    // Create Pet CRUD
    auto create_pet = client.Post(
        "/api/pets", user_hdr,
        json{{"name", "Tiger"},
             {"category", "Dog"},
             {"breed", "Indie"},
             {"age_years", 2},
             {"gender", "Male"},
             {"community_area", "Green Park"},
             {"vaccination_status", "Vaccinated"},
             {"contact_consent", true},
             {"owner_contact_display", "Community inbox"}}
            .dump(),
        "application/json");
    check(create_pet && create_pet->status == 201, "POST /api/pets creates record (201)");
    int new_pet_id = json::parse(create_pet->body)["pet_id"].get<int>();

    auto get_pets = client.Get("/api/pets?search=Tiger");
    check(get_pets && get_pets->status == 200 &&
              json::parse(get_pets->body)["count"].get<int>() == 1,
          "GET /api/pets?search=Tiger finds newly created pet");

    auto upd_pet = client.Put("/api/pets/" + std::to_string(new_pet_id), user_hdr,
                              json{{"breed", "Indian Pariah"}}.dump(), "application/json");
    check(upd_pet && upd_pet->status == 200, "PUT /api/pets/{id} updates own pet");

    // Add vaccination
    auto add_vac = client.Post("/api/vaccinations", user_hdr,
                               json{{"pet_id", new_pet_id},
                                    {"vaccine_name", "Rabies"},
                                    {"vaccination_date", "2026-12-01"},
                                    {"next_due_date", "2027-12-01"},
                                    {"status", "Completed"}}
                                   .dump(),
                               "application/json");
    check(add_vac && add_vac->status == 201, "POST /api/vaccinations creates record");

    // RBAC: regular user cannot access admin dashboard
    auto forbidden = client.Get("/api/admin/dashboard", user_hdr);
    check(forbidden && forbidden->status == 403, "Non-admin blocked from /api/admin/dashboard (403)");

    // Admin login & dashboard
    auto admin_login = client.Post(
        "/api/auth/login",
        json{{"email", "admin@pawvia.local"}, {"password", "Admin@1234"}}.dump(),
        "application/json");
    check(admin_login && admin_login->status == 200, "Seeded admin login succeeds");
    std::string admin_token = json::parse(admin_login->body)["token"].get<std::string>();
    httplib::Headers admin_hdr = {{"Authorization", "Bearer " + admin_token}};

    auto admin_dash = client.Get("/api/admin/dashboard", admin_hdr);
    check(admin_dash && admin_dash->status == 200, "Admin dashboard accessible by admin");

    // Delete Pet CRUD
    auto del_pet = client.Delete("/api/pets/" + std::to_string(new_pet_id), user_hdr);
    check(del_pet && del_pet->status == 200, "DELETE /api/pets/{id} removes own pet");

    // Logout revokes token
    auto logout_res = client.Post("/api/auth/logout", user_hdr, "", "application/json");
    check(logout_res && logout_res->status == 200, "POST /api/auth/logout succeeds");
    auto after_logout = client.Get("/api/auth/me", user_hdr);
    check(after_logout && after_logout->status == 401, "Revoked token rejected after logout (401)");

    // Invalid JSON returns 400
    auto bad_json = client.Post("/api/auth/login", "{bad json", "application/json");
    check(bad_json && bad_json->status == 400, "Malformed JSON returns 400");

    server.stop();
    server_thread.join();
    db.close();
    std::error_code ec;
    std::filesystem::remove(test_db, ec);
    std::filesystem::remove(test_db + "-wal", ec);
    std::filesystem::remove(test_db + "-shm", ec);
    std::filesystem::remove(test_log, ec);

    std::cout << "\nAll " << g_passed << " PAWVIA backend tests passed!" << std::endl;
    return 0;
}
