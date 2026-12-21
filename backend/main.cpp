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

int main() {
    return 0;
}
