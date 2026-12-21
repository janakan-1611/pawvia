#pragma once

#include <optional>
#include <string>

#include <httplib.h>

#include "database/database_manager.hpp"
#include "models/models.hpp"

namespace pawvia {

class AuthMiddleware {
public:
    explicit AuthMiddleware(DatabaseManager& db);

    std::string extractBearerToken(const httplib::Request& req) const;
    std::optional<AuthUser> authenticate(const httplib::Request& req) const;
    std::optional<AuthUser> requireAuth(const httplib::Request& req, httplib::Response& res) const;
    std::optional<AuthUser> requireAdmin(const httplib::Request& req, httplib::Response& res) const;
    std::optional<AuthUser> requireModeratorOrAdmin(const httplib::Request& req,
                                                    httplib::Response& res) const;

    std::string createSession(int user_id, int valid_hours = 168);
    bool revokeSession(const std::string& token);

private:
    DatabaseManager& db_;
};

}  // namespace pawvia
