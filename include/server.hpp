#pragma once
#include <boost/beast.hpp>
#include <boost/asio.hpp>
#include <thread>
#include <atomic>
#include <iostream>

#include "router.hpp"

namespace server {

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

static constexpr int MAX_THREADS = 1024;
inline std::atomic<int> g_active_threads{0};

struct ThreadGuard {
    ~ThreadGuard() { --g_active_threads; }
};

inline void session(tcp::socket socket) {
    ThreadGuard guard; // Гарантира, че ще се намали броя на тредовете дори при изключение

    beast::flat_buffer buffer;
    http::request<http::string_body> req;
    beast::error_code ec;

    http::read(socket, buffer, req, ec);
    if (ec) return;

    auto res = router::handle(req);
    http::write(socket, res, ec);
}

inline void reject_overloaded(tcp::socket& socket) {
    beast::flat_buffer buffer;
    http::request<http::string_body> req;
    beast::error_code ec;

    http::read(socket, buffer, req, ec);
    if (ec) return;

    http::response<http::string_body> res{http::status::service_unavailable, req.version()};
    res.set(http::field::content_type, "application/json");
    res.set(http::field::retry_after, "5");
    res.body() = R"({"statusCode":"1","statusMessage":"Сървърът е претоварен, опитайте отново"})";
    res.prepare_payload();
    http::write(socket, res, ec);
}

inline void run(int port) {
    net::io_context ioc{1};
    tcp::acceptor acceptor{ioc, tcp::endpoint{tcp::v4(), static_cast<unsigned short>(port)}};

    std::cout << "[INFO] HTTP сървър слуша на порт " << port << "\n";
    std::cout << "[INFO] Макс. конкурентни заявки: " << MAX_THREADS << "\n";

    while (true) {
        tcp::socket socket{ioc};
        acceptor.accept(socket);

        if (g_active_threads.load() >= MAX_THREADS) {
            reject_overloaded(socket);
            continue;
        }

        ++g_active_threads;
        std::thread(session, std::move(socket)).detach();
    }
}

}
