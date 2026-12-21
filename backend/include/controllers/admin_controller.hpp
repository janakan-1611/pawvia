#pragma once

#include <httplib.h>

#include "database/database_manager.hpp"
#include "middleware/auth_middleware.hpp"
#include "services/logger.hpp"
#include "services/reminder_service.hpp"

namespace pawvia {

class AdminController {
public:
    AdminController(DatabaseManager& db, AuthMiddleware& auth, Logger& logger,
                    ReminderService& reminders, const std::string& backup_dir);
    void registerRoutes(httplib::Server& server);

private:
    DatabaseManager& db_;
    AuthMiddleware& auth_;
    Logger& logger_;
    ReminderService& reminders_;
    std::string backup_dir_;
};

}  // namespace pawvia
