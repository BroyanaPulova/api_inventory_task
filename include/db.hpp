#pragma once
#include <pqxx/pqxx>
#include <string>

namespace db {

inline std::string g_conn_string;

inline void init(const std::string& conn_string) {
    g_conn_string = conn_string;
}

inline pqxx::connection connect() {
    return pqxx::connection(g_conn_string);
}

}
