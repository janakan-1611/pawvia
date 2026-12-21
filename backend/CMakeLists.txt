cmake_minimum_required(VERSION 3.16)
project(pawvia_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json REQUIRED)

set(PAWVIA_CORE_SOURCES
    src/database/database_manager.cpp
    src/services/password_hasher.cpp
    src/services/reminder_service.cpp
    src/middleware/auth_middleware.cpp
    src/controllers/auth_controller.cpp
    src/controllers/user_controller.cpp
    src/controllers/pet_controller.cpp
    src/controllers/vaccination_controller.cpp
    src/controllers/lost_found_controller.cpp
    src/controllers/adoption_controller.cpp
    src/controllers/announcement_controller.cpp
    src/controllers/admin_controller.cpp
)

add_library(pawvia_core STATIC ${PAWVIA_CORE_SOURCES})
target_include_directories(pawvia_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)
target_link_libraries(pawvia_core PUBLIC
    SQLite3::SQLite3
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    Threads::Threads
)
if(WIN32)
    target_compile_definitions(pawvia_core PUBLIC _WIN32_WINNT=0x0A00 NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(pawvia_core PUBLIC ws2_32 crypt32)
endif()

add_executable(pawvia_server src/main.cpp)
target_link_libraries(pawvia_server PRIVATE pawvia_core)

enable_testing()
add_executable(pawvia_tests tests/backend_tests.cpp)
target_link_libraries(pawvia_tests PRIVATE pawvia_core)
add_test(NAME pawvia_backend_tests COMMAND pawvia_tests)
