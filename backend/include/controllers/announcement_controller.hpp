#pragma once

#include <httplib.h>

#include "database/database_manager.hpp"
#include "middleware/auth_middleware.hpp"
#include "services/logger.hpp"

namespace pawvia {

class AnnouncementController {
public:
    AnnouncementController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger);
    void registerRoutes(httplib::Server& server);

private:
    DatabaseManager& db_;
    AuthMiddleware& auth_;
    Logger& logger_;
};

}  // namespace pawvia
