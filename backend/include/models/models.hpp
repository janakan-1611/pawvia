#pragma once

#include <string>

namespace pawvia {

struct AuthUser {
    int id = 0;
    std::string username;
    std::string email;
    std::string role;
    std::string community_area;
    bool is_active = true;

    bool isAdmin() const { return role == "admin"; }
    bool isModeratorOrAdmin() const { return role == "admin" || role == "moderator"; }
};

struct AppConfig {
    std::string host = "0.0.0.0";
    int port = 8080;
    std::string db_path = "pawvia.db";
    std::string schema_path = "../database/schema.sql";
    std::string seed_path = "../database/seed.sql";
    std::string backup_dir = "backups";
    std::string log_file = "pawvia_api.log";
    int reminder_interval_seconds = 3600;
};

}  // namespace pawvia
