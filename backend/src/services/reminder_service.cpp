#include "services/reminder_service.hpp"

#include <chrono>
#include <vector>

#include "services/logger.hpp"

namespace pawvia {

ReminderService::ReminderService(DatabaseManager& db, Logger& logger, int interval_seconds)
    : db_(db), logger_(logger), interval_seconds_(interval_seconds) {}

ReminderService::~ReminderService() { stop(); }

void ReminderService::start() {
    if (running_.exchange(true)) return;
    worker_ = std::thread([this]() {
        runOnce();
        while (running_) {
            for (int i = 0; i < interval_seconds_ && running_; ++i) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            if (running_) runOnce();
        }
    });
}

void ReminderService::stop() {
    if (!running_.exchange(false)) return;
    if (worker_.joinable()) {
        worker_.join();
    }
}

int ReminderService::runOnce() {
    std::string today = Logger::dateNow();
    std::string soon = Logger::dateDaysFromNow(14);
    int created_notifications = 0;

    std::lock_guard<std::mutex> lock(db_.mutex());
    if (!db_.handle()) return 0;

    // 1. Mark overdue vaccinations automatically
    {
        const char* sql =
            "UPDATE vaccinations SET status = 'Overdue' "
            "WHERE next_due_date != '' AND next_due_date < ? AND status != 'Overdue';";
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) == SQLITE_OK) {
            ScopedStmt stmt(raw);
            DatabaseManager::bindText(stmt.get(), 1, today);
            sqlite3_step(stmt.get());
        }
    }

    // 2. Mark due-soon vaccinations (next 14 days)
    {
        const char* sql =
            "UPDATE vaccinations SET status = 'Due Soon' "
            "WHERE next_due_date != '' AND next_due_date >= ? AND next_due_date <= ? "
            "AND status = 'Completed';";
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) == SQLITE_OK) {
            ScopedStmt stmt(raw);
            DatabaseManager::bindText(stmt.get(), 1, today);
            DatabaseManager::bindText(stmt.get(), 2, soon);
            sqlite3_step(stmt.get());
        }
    }

    // 3. Synchronize parent pets' vaccination_status when overdue/due soon exists
    {
        db_.execScript(
            "UPDATE pets SET vaccination_status = 'Overdue' "
            "WHERE is_deleted = 0 AND EXISTS ("
            "  SELECT 1 FROM vaccinations v WHERE v.pet_id = pets.id AND v.status = 'Overdue'"
            ");");
        db_.execScript(
            "UPDATE pets SET vaccination_status = 'Due Soon' "
            "WHERE is_deleted = 0 AND vaccination_status != 'Overdue' AND EXISTS ("
            "  SELECT 1 FROM vaccinations v WHERE v.pet_id = pets.id AND v.status = 'Due Soon'"
            ");");
    }

    // 4. Create de-duplicated notifications for owners with overdue/due soon vaccinations
    struct ReminderRow {
        int owner_id;
        int pet_id;
        std::string pet_name;
        std::string vaccine_name;
        std::string due_date;
        std::string status;
    };
    std::vector<ReminderRow> rows;
    {
        const char* sql =
            "SELECT p.owner_id, p.id, p.name, v.vaccine_name, v.next_due_date, v.status "
            "FROM vaccinations v "
            "JOIN pets p ON p.id = v.pet_id "
            "WHERE p.is_deleted = 0 AND v.status IN ('Overdue', 'Due Soon');";
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db_.handle(), sql, -1, &raw, nullptr) == SQLITE_OK) {
            ScopedStmt stmt(raw);
            while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
                rows.push_back({
                    DatabaseManager::columnInt(stmt.get(), 0),
                    DatabaseManager::columnInt(stmt.get(), 1),
                    DatabaseManager::columnText(stmt.get(), 2),
                    DatabaseManager::columnText(stmt.get(), 3),
                    DatabaseManager::columnText(stmt.get(), 4),
                    DatabaseManager::columnText(stmt.get(), 5),
                });
            }
        }
    }

    for (const auto& r : rows) {
        std::string ntype = (r.status == "Overdue") ? "vaccination_overdue" : "vaccination";
        std::string title = (r.status == "Overdue")
                                ? "Overdue Vaccination Alert"
                                : "Vaccination Due Soon";
        std::string msg = r.pet_name + " - " + r.vaccine_name + " (" + r.status +
                          ", due " + r.due_date + ").";

        bool exists = false;
        {
            const char* check_sql =
                "SELECT 1 FROM notifications "
                "WHERE user_id = ? AND notification_type = ? AND reference_type = 'pet' "
                "AND reference_id = ? AND message = ? LIMIT 1;";
            sqlite3_stmt* raw = nullptr;
            if (sqlite3_prepare_v2(db_.handle(), check_sql, -1, &raw, nullptr) == SQLITE_OK) {
                ScopedStmt stmt(raw);
                sqlite3_bind_int(stmt.get(), 1, r.owner_id);
                DatabaseManager::bindText(stmt.get(), 2, ntype);
                sqlite3_bind_int(stmt.get(), 3, r.pet_id);
                DatabaseManager::bindText(stmt.get(), 4, msg);
                exists = (sqlite3_step(stmt.get()) == SQLITE_ROW);
            }
        }
        if (exists) continue;

        const char* ins_sql =
            "INSERT INTO notifications (user_id, title, message, notification_type, reference_type, reference_id) "
            "VALUES (?, ?, ?, ?, 'pet', ?);";
        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db_.handle(), ins_sql, -1, &raw, nullptr) == SQLITE_OK) {
            ScopedStmt stmt(raw);
            sqlite3_bind_int(stmt.get(), 1, r.owner_id);
            DatabaseManager::bindText(stmt.get(), 2, title);
            DatabaseManager::bindText(stmt.get(), 3, msg);
            DatabaseManager::bindText(stmt.get(), 4, ntype);
            sqlite3_bind_int(stmt.get(), 5, r.pet_id);
            if (sqlite3_step(stmt.get()) == SQLITE_DONE) {
                ++created_notifications;
            }
        }
    }

    if (created_notifications > 0) {
        logger_.info("ReminderService created " + std::to_string(created_notifications) +
                     " vaccination reminder notification(s).");
    }
    return created_notifications;
}

}  // namespace pawvia
