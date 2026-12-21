#include "services/password_hasher.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

namespace pawvia {

namespace {

constexpr int kIterations = 100000;
constexpr size_t kSaltBytes = 16;
constexpr size_t kHashBytes = 32;

std::string toHex(const unsigned char* data, size_t len) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i) {
        oss << std::setw(2) << static_cast<unsigned int>(data[i]);
    }
    return oss.str();
}

bool fromHex(const std::string& hex, std::vector<unsigned char>& out) {
    if (hex.size() % 2 != 0) return false;
    out.clear();
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        unsigned int byte = 0;
        std::istringstream iss(hex.substr(i, 2));
        if (!(iss >> std::hex >> byte)) return false;
        out.push_back(static_cast<unsigned char>(byte));
    }
    return true;
}

}  // namespace

std::string PasswordHasher::hashPassword(const std::string& password) {
    std::vector<unsigned char> salt(kSaltBytes);
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) {
        throw std::runtime_error("Failed to generate random salt");
    }

    std::vector<unsigned char> derived(kHashBytes);
    if (PKCS5_PBKDF2_HMAC(password.c_str(), static_cast<int>(password.size()),
                          salt.data(), static_cast<int>(salt.size()),
                          kIterations, EVP_sha256(),
                          static_cast<int>(derived.size()), derived.data()) != 1) {
        throw std::runtime_error("PBKDF2 password hashing failed");
    }

    return "pbkdf2_sha256$" + std::to_string(kIterations) + "$" +
           toHex(salt.data(), salt.size()) + "$" +
           toHex(derived.data(), derived.size());
}

bool PasswordHasher::verifyPassword(const std::string& password, const std::string& stored_hash) {
    std::vector<std::string> parts;
    std::istringstream iss(stored_hash);
    std::string part;
    while (std::getline(iss, part, '$')) {
        parts.push_back(part);
    }
    if (parts.size() != 4 || parts[0] != "pbkdf2_sha256") {
        return false;
    }

    int iterations = 0;
    try {
        iterations = std::stoi(parts[1]);
    } catch (...) {
        return false;
    }
    if (iterations < 1000 || iterations > 2000000) return false;

    std::vector<unsigned char> salt;
    std::vector<unsigned char> expected;
    if (!fromHex(parts[2], salt) || !fromHex(parts[3], expected) || expected.empty()) {
        return false;
    }

    std::vector<unsigned char> derived(expected.size());
    if (PKCS5_PBKDF2_HMAC(password.c_str(), static_cast<int>(password.size()),
                          salt.data(), static_cast<int>(salt.size()),
                          iterations, EVP_sha256(),
                          static_cast<int>(derived.size()), derived.data()) != 1) {
        return false;
    }

    return CRYPTO_memcmp(derived.data(), expected.data(), expected.size()) == 0;
}

std::string PasswordHasher::generateToken(size_t byte_length) {
    std::vector<unsigned char> buf(byte_length);
    if (RAND_bytes(buf.data(), static_cast<int>(buf.size())) != 1) {
        throw std::runtime_error("Failed to generate secure random token");
    }
    return toHex(buf.data(), buf.size());
}

}  // namespace pawvia
