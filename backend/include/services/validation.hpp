#pragma once

#include <algorithm>
#include <cctype>
#include <regex>
#include <set>
#include <string>

#include <httplib.h>
#include <nlohmann/json.hpp>

namespace pawvia {

using json = nlohmann::json;

namespace validation {

inline std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

inline bool isValidEmail(const std::string& email) {
    static const std::regex pattern(R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)");
    return email.size() <= 150 && std::regex_match(email, pattern);
}

inline bool isValidPassword(const std::string& pwd) {
    return pwd.size() >= 6 && pwd.size() <= 128;
}

inline bool isValidDate(const std::string& date) {
    if (date.empty()) return true;
    static const std::regex pattern(R"(^\d{4}-\d{2}-\d{2}$)");
    return std::regex_match(date, pattern);
}

inline bool isValidCategory(const std::string& category) {
    static const std::set<std::string> allowed = {"Dog", "Cat", "Bird", "Rabbit", "Other"};
    return allowed.count(category) > 0;
}

inline bool isValidGender(const std::string& gender) {
    static const std::set<std::string> allowed = {"Male", "Female", "Unknown"};
    return allowed.count(gender) > 0;
}

inline bool isValidVaccinationStatus(const std::string& status) {
    static const std::set<std::string> allowed = {
        "Vaccinated", "Partially Vaccinated", "Due Soon", "Overdue", "Not Vaccinated"
    };
    return allowed.count(status) > 0;
}

inline bool isValidVaccinationRecordStatus(const std::string& status) {
    static const std::set<std::string> allowed = {"Completed", "Scheduled", "Due Soon", "Overdue"};
    return allowed.count(status) > 0;
}

inline bool isValidReportType(const std::string& t) {
    return t == "lost" || t == "found";
}

inline bool isValidReportStatus(const std::string& s) {
    static const std::set<std::string> allowed = {"open", "verified", "reunited", "rejected", "closed"};
    return allowed.count(s) > 0;
}

inline bool isValidAdoptionStatus(const std::string& s) {
    static const std::set<std::string> allowed = {
        "pending_approval", "available", "enquiry_received", "adopted", "rejected"
    };
    return allowed.count(s) > 0;
}

inline bool isValidAnnouncementCategory(const std::string& c) {
    static const std::set<std::string> allowed = {
        "notice", "awareness", "vaccination_camp", "event", "admin"
    };
    return allowed.count(c) > 0;
}

inline std::string getString(const json& j, const std::string& key, const std::string& fallback = "") {
    if (!j.contains(key) || j[key].is_null()) return fallback;
    if (j[key].is_string()) return trim(j[key].get<std::string>());
    return fallback;
}

inline int getInt(const json& j, const std::string& key, int fallback = 0) {
    if (!j.contains(key) || j[key].is_null()) return fallback;
    if (j[key].is_number_integer()) return j[key].get<int>();
    return fallback;
}

inline bool getBool(const json& j, const std::string& key, bool fallback = false) {
    if (!j.contains(key) || j[key].is_null()) return fallback;
    if (j[key].is_boolean()) return j[key].get<bool>();
    if (j[key].is_number_integer()) return j[key].get<int>() != 0;
    return fallback;
}

inline bool parsePositiveInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        long val = std::stol(s, &pos);
        if (pos != s.size() || val <= 0 || val > 2147483647L) return false;
        out = static_cast<int>(val);
        return true;
    } catch (...) {
        return false;
    }
}

inline bool parseJsonBody(const httplib::Request& req, json& out, httplib::Response& res) {
    try {
        out = json::parse(req.body);
        if (!out.is_object()) {
            res.status = 400;
            res.set_content(json{{"success", false}, {"error", "JSON body must be an object"}}.dump(),
                            "application/json");
            return false;
        }
        return true;
    } catch (const std::exception&) {
        res.status = 400;
        res.set_content(json{{"success", false}, {"error", "Invalid JSON payload"}}.dump(),
                        "application/json");
        return false;
    }
}

inline void sendJson(httplib::Response& res, int status, const json& payload) {
    res.status = status;
    res.set_content(payload.dump(), "application/json");
}

inline void sendError(httplib::Response& res, int status, const std::string& message) {
    sendJson(res, status, json{{"success", false}, {"error", message}});
}

}  // namespace validation
}  // namespace pawvia
