#include "config.hpp"
#include "db.hpp"
#include "service.hpp"
#include "server.hpp"

#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>

static std::atomic<bool> g_running{true};

static void cleanup_loop(int interval, int timeout) {
    std::cout << "[INFO] Почистване: интервал=" << interval << "с, таймаут=" << timeout << "с\n";
    while (g_running.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(interval));
        if (!g_running.load()) break;
        service::cleanup_expired(timeout);
    }
}

int main() {
    auto cfg = Config::from_env();
    db::init(cfg.db_conn);

    std::cout << "[INFO] IP Inventory API стартира на порт " << cfg.port << "\n";
    std::cout << "[INFO] GUI:     http://localhost:" << cfg.port << "/\n";
    std::cout << "[INFO] Swagger: http://localhost:" << cfg.port << "/swagger\n";
    std::cout << "[INFO] OpenAPI: http://localhost:" << cfg.port << "/api-docs\n";

    std::thread cleanup(cleanup_loop, cfg.cleanup_interval, cfg.cleanup_timeout);

    server::run(cfg.port);

    g_running.store(false);
    cleanup.join();
    return 0;
}
