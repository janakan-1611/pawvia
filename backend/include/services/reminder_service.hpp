#pragma once

#include <atomic>
#include <thread>

#include "database/database_manager.hpp"
#include "services/logger.hpp"

namespace pawvia {

class ReminderService {
public:
    ReminderService(DatabaseManager& db, Logger& logger, int interval_seconds = 3600);
    ~ReminderService();

    void start();
    void stop();

    // Runs one vaccination reminder check immediately (also usable from tests/admin).
    int runOnce();

private:
    DatabaseManager& db_;
    Logger& logger_;
    int interval_seconds_;
    std::atomic<bool> running_{false};
    std::thread worker_;
};

}  // namespace pawvia
