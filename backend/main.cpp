#include "httplib.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>

using json = nlohmann::json;
using namespace httplib;

const std::string DB_FILE = "pets.json";
std::mutex db_mutex;

json load_pets() {
    std::ifstream in(DB_FILE);
    if (!in.good()) return json::array();
    try {
        json data;
        in >> data;
        return data.is_array() ? data : json::array();
    } catch (...) {
        return json::array();
    }
}

void save_pets(const json& data) {
    std::ofstream out(DB_FILE);
    out << data.dump(2);
}

void cors(Response& res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
}

int main() {
    Server svr;

    svr.Options(R"(.*)", [](const Request&, Response& res) {
        cors(res);
        res.status = 204;
    });

    svr.Get("/api/pets", [](const Request&, Response& res) {
        std::lock_guard<std::mutex> lock(db_mutex);
        cors(res);
        res.set_content(load_pets().dump(), "application/json");
    });
}
