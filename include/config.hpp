#pragma once
#include <string>
#include <cstdlib>

struct Config {
    std::string db_conn;
    int port;
    int cleanup_interval;
    int cleanup_timeout;

    static Config from_env() {
        Config c;
        c.db_conn = env("DB_CONN_STRING", "host=db port=5432 dbname=ip_inventory user=postgres password=postgres");
        c.port = std::stoi(env("SERVER_PORT", "8000"));
        c.cleanup_interval = std::stoi(env("RESERVATION_CHECK_INTERVAL", "60"));
        c.cleanup_timeout = std::stoi(env("RESERVATION_TIMEOUT", "300"));
        return c;
    }

private:
    static std::string env(const char* name, const char* fallback) {
        const char* v = std::getenv(name);
        return v ? v : fallback;
    }
};
