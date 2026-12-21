#pragma once

#include <string>

namespace pawvia {

class PasswordHasher {
public:
    static std::string hashPassword(const std::string& password);
    static bool verifyPassword(const std::string& password, const std::string& stored_hash);
    static std::string generateToken(size_t byte_length = 32);
};

}  // namespace pawvia
