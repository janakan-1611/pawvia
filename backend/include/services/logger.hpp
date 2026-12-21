#pragma once

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

namespace pawvia {

class Logger {
public:
    explicit Logger(const std::string& file_path = "pawvia_api.log") : file_path_(file_path) {
        file_.open(file_path_, std::ios::app);
    }

    static std::string timestampNow() {
        auto now = std::chrono::system_clock::now();
        std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm tm_buf{};
#ifdef _WIN32
        gmtime_s(&tm_buf, &tt);
#else
        gmtime_r(&tt, &tm_buf);
#endif
        std::ostringstream oss;
        oss << std::put_time(&tm_buf, "%Y-%m-%dT%H:%M:%SZ");
        return oss.str();
    }

    static std::string dateNow() {
        auto now = std::chrono::system_clock::now();
        std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm tm_buf{};
#ifdef _WIN32
        gmtime_s(&tm_buf, &tt);
#else
        gmtime_r(&tt, &tm_buf);
#endif
        std::ostringstream oss;
        oss << std::put_time(&tm_buf, "%Y-%m-%d");
        return oss.str();
    }

    static std::string dateDaysFromNow(int days) {
        auto now = std::chrono::system_clock::now() + std::chrono::hours(24 * days);
        std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm tm_buf{};
#ifdef _WIN32
        gmtime_s(&tm_buf, &tt);
#else
        gmtime_r(&tt, &tm_buf);
#endif
        std::ostringstream oss;
        oss << std::put_time(&tm_buf, "%Y-%m-%d");
        return oss.str();
    }

    static std::string timestampHoursFromNow(int hours) {
        auto future = std::chrono::system_clock::now() + std::chrono::hours(hours);
        std::time_t tt = std::chrono::system_clock::to_time_t(future);
        std::tm tm_buf{};
#ifdef _WIN32
        gmtime_s(&tm_buf, &tt);
#else
        gmtime_r(&tt, &tm_buf);
#endif
        std::ostringstream oss;
        oss << std::put_time(&tm_buf, "%Y-%m-%dT%H:%M:%SZ");
        return oss.str();
    }

    void log(const std::string& level, const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::string line = "[" + timestampNow() + "] [" + level + "] " + message;
        std::cout << line << std::endl;
        if (file_.is_open()) {
            file_ << line << std::endl;
            file_.flush();
        }
    }

    void info(const std::string& msg) { log("INFO", msg); }
    void warn(const std::string& msg) { log("WARN", msg); }
    void error(const std::string& msg) { log("ERROR", msg); }

private:
    std::string file_path_;
    std::ofstream file_;
    std::mutex mutex_;
};

}  // namespace pawvia
