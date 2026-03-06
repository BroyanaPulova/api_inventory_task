cmake_minimum_required(VERSION 3.10)
project(ip-inventory-api LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(Boost REQUIRED COMPONENTS system)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBPQXX REQUIRED IMPORTED_TARGET libpqxx)
pkg_check_modules(LIBPQ REQUIRED IMPORTED_TARGET libpq)

add_executable(ip-inventory-api src/main.cpp)

target_include_directories(ip-inventory-api PRIVATE ${CMAKE_SOURCE_DIR}/include)

target_link_libraries(ip-inventory-api PRIVATE
    Boost::system
    PkgConfig::LIBPQXX
    PkgConfig::LIBPQ
    pthread)

add_custom_command(TARGET ip-inventory-api POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/static $<TARGET_FILE_DIR:ip-inventory-api>/static)
