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

int main(int argc, char* argv[]) {
    int port = (argc > 1) ? std::stoi(argv[1]) : 8080;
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

    svr.Post("/api/pets", [](const Request& req, Response& res) {
        cors(res);
        try {
            auto body = json::parse(req.body);
            for (auto key : {"name", "species", "breed", "owner", "contact", "location", "status"}) {
                if (!body.contains(key) || !body[key].is_string() || body[key].get<std::string>().empty()) {
                    res.status = 400;
                    res.set_content(R"({"error":"All fields are required."})", "application/json");
                    return;
                }
            }
            std::lock_guard<std::mutex> lock(db_mutex);
            auto pets = load_pets();
            int next_id = 1;
            for (auto& p : pets) {
                if (p.value("id", 0) >= next_id) next_id = p.value("id", 0) + 1;
            }
            body["id"] = next_id;
            pets.push_back(body);
            save_pets(pets);
            res.status = 201;
            res.set_content(body.dump(), "application/json");
        } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON."})", "application/json");
        }
    });

    svr.Put(R"(/api/pets/(\d+))", [](const Request& req, Response& res) {
        cors(res);
        try {
            int id = std::stoi(req.matches[1]);
            auto update = json::parse(req.body);
            std::lock_guard<std::mutex> lock(db_mutex);
            auto pets = load_pets();
            bool found = false;
            for (auto& p : pets) {
                if (p.value("id", 0) == id) {
                    for (auto key : {"name", "species", "breed", "owner", "contact", "location", "status"}) {
                        if (update.contains(key) && update[key].is_string()) {
                            p[key] = update[key];
                        }
                    }
                    found = true;
                    save_pets(pets);
                    res.set_content(p.dump(), "application/json");
                    break;
                }
            }
            if (!found) {
                res.status = 404;
                res.set_content(R"({"error":"Pet not found."})", "application/json");
            }
        } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid request."})", "application/json");
        }
    });

    svr.Delete(R"(/api/pets/(\d+))", [](const Request& req, Response& res) {
        cors(res);
        int id = std::stoi(req.matches[1]);
        std::lock_guard<std::mutex> lock(db_mutex);
        auto pets = load_pets();
        auto old = pets.size();
        json filtered = json::array();
        for (auto& p : pets) {
            if (p.value("id", 0) != id) filtered.push_back(p);
        }
        if (filtered.size() == old) {
            res.status = 404;
            res.set_content(R"({"error":"Pet not found."})", "application/json");
            return;
        }
        save_pets(filtered);
        res.set_content(R"({"message":"Pet deleted."})", "application/json");
    });

    std::cout << "Pawvia API running at http://localhost:" << port << "\n" << std::flush;
    svr.listen("0.0.0.0", port);
}
