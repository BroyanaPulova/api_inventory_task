#pragma once
#include <boost/beast.hpp>
#include <nlohmann/json.hpp>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include "service.hpp"
#include "swagger.hpp"

namespace router {

namespace beast = boost::beast;
namespace http = beast::http;
using json = nlohmann::json;

using Request = http::request<http::string_body>;
using Response = http::response<http::string_body>;

inline std::string get_query_param(const std::string& target, const std::string& key) {
    auto pos = target.find('?');
    if (pos == std::string::npos) return "";
    std::string query = target.substr(pos + 1);
    std::string prefix = key + "=";
    auto kpos = query.find(prefix);
    if (kpos == std::string::npos) return "";
    auto vstart = kpos + prefix.size();
    auto vend = query.find('&', vstart);
    return query.substr(vstart, vend == std::string::npos ? std::string::npos : vend - vstart);
}

inline std::string path_only(const std::string& target) {
    auto pos = target.find('?');
    return pos == std::string::npos ? target : target.substr(0, pos);
}

inline Response make_json(unsigned version, http::status st, const json& j) {
    Response res{st, version};
    res.set(http::field::content_type, "application/json");
    res.set(http::field::access_control_allow_origin, "*");
    res.set(http::field::access_control_allow_methods, "GET, POST, OPTIONS");
    res.set(http::field::access_control_allow_headers, "Content-Type");
    res.body() = j.dump();
    res.prepare_payload();
    return res;
}

inline Response make_html(unsigned version, const std::string& body) {
    Response res{http::status::ok, version};
    res.set(http::field::content_type, "text/html; charset=utf-8");
    res.body() = body;
    res.prepare_payload();
    return res;
}

inline std::string read_file(const std::string& path) {
    std::ifstream f(path);
    if (!f) return "";
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

inline Response handle(Request& req) {
    auto ver = req.version();

    // CORS preflight
    if (req.method() == http::verb::options) {
        Response res{http::status::no_content, ver};
        res.set(http::field::access_control_allow_origin, "*");
        res.set(http::field::access_control_allow_methods, "GET, POST, OPTIONS");
        res.set(http::field::access_control_allow_headers, "Content-Type");
        res.prepare_payload();
        return res;
    }

    std::string target(req.target());
    std::string path = path_only(target);

    try {
        if (req.method() == http::verb::post) {
            auto body = json::parse(req.body());
            if (path == "/ip-inventory/ip-pool")               return make_json(ver, http::status::ok, service::add_pool(body));
            if (path == "/ip-inventory/reserve-ip")             return make_json(ver, http::status::ok, service::reserve_ip(body));
            if (path == "/ip-inventory/assign-ip-serviceId")    return make_json(ver, http::status::ok, service::assign_ip(body));
            if (path == "/ip-inventory/terminate-ip-serviceId") return make_json(ver, http::status::ok, service::terminate_ip(body));
            if (path == "/ip-inventory/serviceId-change")       return make_json(ver, http::status::ok, service::change_service_id(body));
        }

        if (req.method() == http::verb::get) {
            if (path == "/ip-inventory/serviceId") {
                std::string sid = get_query_param(target, "serviceId");
                if (sid.empty()) return make_json(ver, http::status::bad_request, service::err_json("Липсва параметър serviceId"));
                return make_json(ver, http::status::ok, service::get_service(sid));
            }
            if (path == "/ip-inventory/list")  return make_json(ver, http::status::ok, service::list_all());
            if (path == "/api-docs")           return make_json(ver, http::status::ok, swagger::openapi_spec());
            if (path == "/swagger")            return make_html(ver, swagger::swagger_ui_html());
            if (path == "/") {
                std::string html = read_file("static/index.html");
                if (!html.empty()) return make_html(ver, html);
            }
        }

        return make_json(ver, http::status::not_found, service::err_json("Маршрутът не е намерен"));
    } catch (const json::exception& e) {
        return make_json(ver, http::status::bad_request, service::err_json(std::string("Невалиден JSON: ") + e.what()));
    } catch (const pqxx::sql_error& e) {
        std::cerr << "[ERROR] SQL: " << e.what() << "\n";
        return make_json(ver, http::status::internal_server_error, service::err_json(std::string("Грешка в базата: ") + e.what()));
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] " << e.what() << "\n";
        return make_json(ver, http::status::internal_server_error, service::err_json(e.what()));
    }
}

}
