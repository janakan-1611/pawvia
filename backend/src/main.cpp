#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include <httplib.h>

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
#include "models/models.hpp"
#include "services/logger.hpp"
#include "services/reminder_service.hpp"
#include "services/validation.hpp"

namespace {
httplib::Server* g_server = nullptr;
void handleSignal(int) {
    if (g_server) g_server->stop();
}

std::string resolvePath(const std::vector<std::string>& candidates) {
    for (const auto& c : candidates) {
        if (std::filesystem::exists(c)) return c;
    }
    return candidates.front();
}
}  // namespace

int main(int argc, char* argv[]) {
    pawvia::AppConfig config;
    // Hosting platforms (Render, Railway, Fly.io, Koyeb) provide PORT automatically.
    if (const char* env_port = std::getenv("PORT")) {
        int p = std::atoi(env_port);
        if (p > 0 && p < 65536) config.port = p;
    } else if (const char* env_pawvia_port = std::getenv("PAWVIA_PORT")) {
        int p = std::atoi(env_pawvia_port);
        if (p > 0 && p < 65536) config.port = p;
    }
    if (const char* env_db = std::getenv("PAWVIA_DB_PATH")) {
        if (std::string(env_db).size() > 0) config.db_path = env_db;
    }
    if (const char* env_backup = std::getenv("PAWVIA_BACKUP_DIR")) {
        if (std::string(env_backup).size() > 0) config.backup_dir = env_backup;
    }
    if (const char* env_log = std::getenv("PAWVIA_LOG_FILE")) {
        if (std::string(env_log).size() > 0) config.log_file = env_log;
    }
    std::string allowed_origin = "*";
    if (const char* env_origin = std::getenv("PAWVIA_ALLOWED_ORIGIN")) {
        std::string o(env_origin);
        if (!o.empty()) allowed_origin = o;
    }
    if (argc > 1) {
        int p = std::atoi(argv[1]);
        if (p > 0 && p < 65536) config.port = p;
    }
    if (argc > 2) {
        config.db_path = argv[2];
    }

    // Ensure parent directory exists for persistent volume paths (e.g. /data/pawvia.db)
    try {
        std::filesystem::path db_fs(config.db_path);
        if (db_fs.has_parent_path()) {
            std::filesystem::create_directories(db_fs.parent_path());
        }
        std::filesystem::create_directories(config.backup_dir);
    } catch (const std::exception& e) {
        std::cerr << "[WARN] Could not ensure data/backup directory: " << e.what() << std::endl;
    }

    config.schema_path = resolvePath(
        {"database/schema.sql", "../database/schema.sql", "../../database/schema.sql"});
    config.seed_path = resolvePath(
        {"database/seed.sql", "../database/seed.sql", "../../database/seed.sql"});

    pawvia::Logger logger(config.log_file);
    logger.info("Starting PAWVIA C++17 REST API backend...");

    pawvia::DatabaseManager db(config.db_path, logger);
    if (!db.open()) return 1;
    if (!db.initializeSchema(config.schema_path)) return 1;
    if (!db.seedDatabase(config.seed_path)) {
        logger.warn("Database seed step returned a warning (check logs if fresh DB).");
    }

    pawvia::AuthMiddleware auth(db);
    pawvia::ReminderService reminders(db, logger, config.reminder_interval_seconds);
    reminders.start();

    httplib::Server server;
    g_server = &server;
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    // CORS headers for localhost dev and deployed GitHub Pages frontend
    server.set_pre_routing_handler(
        [allowed_origin](const httplib::Request& req, httplib::Response& res) {
            res.set_header("Access-Control-Allow-Origin", allowed_origin);
            res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
            res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
            if (allowed_origin != "*") {
                res.set_header("Vary", "Origin");
            }
            if (req.method == "OPTIONS") {
                res.status = 204;
                return httplib::Server::HandlerResponse::Handled;
            }
            return httplib::Server::HandlerResponse::Unhandled;
        });

    // API logging
    server.set_logger([&logger](const httplib::Request& req, const httplib::Response& res) {
        logger.info(req.method + " " + req.path + " -> " + std::to_string(res.status));
    });

    // Global JSON error handler
    server.set_exception_handler(
        [&logger](const httplib::Request& req, httplib::Response& res, std::exception_ptr ep) {
            std::string msg = "Internal server error";
            try {
                if (ep) std::rethrow_exception(ep);
            } catch (const std::exception& e) {
                msg = e.what();
            }
            logger.error("Unhandled exception on " + req.path + ": " + msg);
            pawvia::validation::sendError(res, 500, "Internal server error.");
        });

    // Serve PAWVIA localhost interactive web interface from backend/public
    std::string public_dir = resolvePath({"public", "../public", "../../backend/public"});
    if (std::filesystem::exists(public_dir)) {
        server.set_mount_point("/", public_dir);
        logger.info("Serving PAWVIA web dashboard from: " + public_dir);
    }

    // Health endpoint
    server.Get("/api/health", [](const httplib::Request&, httplib::Response& res) {
        pawvia::validation::sendJson(
            res, 200,
            pawvia::json{{"success", true},
                         {"service", "PAWVIA Community Pet Directory API"},
                         {"version", "1.0.0"},
                         {"timestamp", pawvia::Logger::timestampNow()}});
    });

    pawvia::AuthController auth_ctrl(db, auth, logger);
    pawvia::UserController user_ctrl(db, auth, logger);
    pawvia::PetController pet_ctrl(db, auth, logger);
    pawvia::VaccinationController vac_ctrl(db, auth, logger);
    pawvia::LostFoundController lf_ctrl(db, auth, logger);
    pawvia::AdoptionController adopt_ctrl(db, auth, logger);
    pawvia::AnnouncementController ann_ctrl(db, auth, logger);
    pawvia::AdminController admin_ctrl(db, auth, logger, reminders, config.backup_dir);

    auth_ctrl.registerRoutes(server);
    user_ctrl.registerRoutes(server);
    pet_ctrl.registerRoutes(server);
    vac_ctrl.registerRoutes(server);
    lf_ctrl.registerRoutes(server);
    adopt_ctrl.registerRoutes(server);
    ann_ctrl.registerRoutes(server);
    admin_ctrl.registerRoutes(server);

    logger.info("PAWVIA server listening on http://" + config.host + ":" +
                std::to_string(config.port));
    server.listen(config.host, config.port);

    reminders.stop();
    db.close();
    logger.info("PAWVIA server stopped cleanly.");
    return 0;
}
