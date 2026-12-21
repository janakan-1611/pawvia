cmake_minimum_required(VERSION 3.15)
project(pawvia_backend)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(pawvia main.cpp)
target_include_directories(pawvia PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
target_link_libraries(pawvia PRIVATE Threads::Threads)
if(WIN32)
  target_link_libraries(pawvia PRIVATE ws2_32)
endif()
