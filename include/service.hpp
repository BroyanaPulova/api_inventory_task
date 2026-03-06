#pragma once
#include <nlohmann/json.hpp>
#include "db.hpp"
#include <iostream>

namespace service {

using json = nlohmann::json;

inline json ok_json() {
    return {{"statusCode", "0"}, {"statusMessage", "Successful operation. OK"}};
}

inline json err_json(const std::string& msg) {
    return {{"statusCode", "1"}, {"statusMessage", msg}};
}

// POST /ip-inventory/ip-pool
inline json add_pool(const json& body) {
    auto& arr = body.at("ipAddresses");
    auto c = db::connect();
    pqxx::work txn(c);
    for (const auto& item : arr) {
        txn.exec_params(
            "INSERT INTO ip_pool (ip, ip_type, status) VALUES ($1, $2, 'free') "
            "ON CONFLICT (ip) DO NOTHING",
            item.at("ip").get<std::string>(),
            item.at("ipType").get<std::string>());
    }
    txn.commit();
    std::cout << "[INFO] Добавени " << arr.size() << " IP в пула\n";
    return ok_json();
}

// POST /ip-inventory/reserve-ip
inline json reserve_ip(const json& body) {
    std::string sid = body.at("serviceId");
    std::string ipt = body.at("ipType");

    auto c = db::connect();
    pqxx::work txn(c);

    auto existing = txn.exec_params(
        "SELECT ip, ip_type FROM ip_pool "
        "WHERE service_id=$1 AND status IN ('reserved','assigned')", sid);

    if (!existing.empty()) {
        json arr = json::array();
        for (const auto& r : existing)
            arr.push_back({{"ip", r["ip"].as<std::string>()}, {"ipType", r["ip_type"].as<std::string>()}});
        txn.commit();
        return {{"ipAddresses", arr}};
    }

    json reserved = json::array();
    auto try_reserve = [&](const std::string& type) {
        auto r = txn.exec_params(
            "UPDATE ip_pool SET status='reserved', service_id=$1, reserved_at=NOW() "
            "WHERE id=(SELECT id FROM ip_pool WHERE status='free' AND ip_type=$2 "
            "ORDER BY id LIMIT 1 FOR UPDATE SKIP LOCKED) RETURNING ip, ip_type",
            sid, type);
        if (!r.empty())
            reserved.push_back({{"ip", r[0]["ip"].as<std::string>()}, {"ipType", r[0]["ip_type"].as<std::string>()}});
    };

    if (ipt == "IPv4" || ipt == "Both") try_reserve("IPv4");
    if (ipt == "IPv6" || ipt == "Both") try_reserve("IPv6");
    txn.commit();

    if (reserved.empty()) return err_json("Няма свободни IP от искания тип");
    std::cout << "[INFO] Резервирани " << reserved.size() << " IP за " << sid << "\n";
    return {{"ipAddresses", reserved}};
}

// POST /ip-inventory/assign-ip-serviceId
inline json assign_ip(const json& body) {
    std::string sid = body.at("serviceId");
    auto c = db::connect();
    pqxx::work txn(c);
    for (const auto& item : body.at("ipAddresses")) {
        std::string ip = item.at("ip");
        auto r = txn.exec_params(
            "UPDATE ip_pool SET status='assigned', service_id=$1, assigned_at=NOW(), reserved_at=NULL "
            "WHERE ip=$2 AND (status='reserved' OR status='free')", sid, ip);
        if (r.affected_rows() == 0) {
            txn.abort();
            return err_json("IP " + ip + " не е намерен или не е свободен");
        }
    }
    txn.commit();
    std::cout << "[INFO] Назначени IP към " << sid << "\n";
    return ok_json();
}

// POST /ip-inventory/terminate-ip-serviceId
inline json terminate_ip(const json& body) {
    std::string sid = body.at("serviceId");
    auto c = db::connect();
    pqxx::work txn(c);
    for (const auto& item : body.at("ipAddresses")) {
        std::string ip = item.at("ip");
        auto r = txn.exec_params(
            "UPDATE ip_pool SET status='free', service_id=NULL, assigned_at=NULL, reserved_at=NULL "
            "WHERE ip=$1 AND service_id=$2 AND status='assigned'", ip, sid);
        if (r.affected_rows() == 0) {
            txn.abort();
            return err_json("IP " + ip + " не е назначен към " + sid);
        }
    }
    txn.commit();
    std::cout << "[INFO] Прекратени IP от " << sid << "\n";
    return ok_json();
}

// POST /ip-inventory/serviceId-change
inline json change_service_id(const json& body) {
    std::string old_id = body.at("serviceIdOld");
    std::string new_id = body.at("serviceId");
    auto c = db::connect();
    pqxx::work txn(c);
    auto r = txn.exec_params(
        "UPDATE ip_pool SET service_id=$1 "
        "WHERE service_id=$2 AND status IN ('reserved','assigned')", new_id, old_id);
    if (r.affected_rows() == 0) {
        txn.abort();
        return err_json("Няма IP за serviceId " + old_id);
    }
    txn.commit();
    std::cout << "[INFO] Смяна: " << old_id << " -> " << new_id << "\n";
    return ok_json();
}

// GET /ip-inventory/serviceId?serviceId=xxx
inline json get_service(const std::string& sid) {
    auto c = db::connect();
    pqxx::work txn(c);
    auto rows = txn.exec_params(
        "SELECT ip, ip_type FROM ip_pool "
        "WHERE service_id=$1 AND status IN ('reserved','assigned')", sid);
    txn.commit();
    json arr = json::array();
    for (const auto& r : rows)
        arr.push_back({{"ip", r["ip"].as<std::string>()}, {"ipType", r["ip_type"].as<std::string>()}});
    return {{"ipAddresses", arr}};
}

// GET /ip-inventory/list
inline json list_all() {
    auto c = db::connect();
    pqxx::work txn(c);
    auto rows = txn.exec(
        "SELECT ip, ip_type, status::TEXT, COALESCE(service_id,'') AS service_id, "
        "COALESCE(TO_CHAR(reserved_at,'YYYY-MM-DD HH24:MI:SS'),'') AS reserved_at, "
        "COALESCE(TO_CHAR(assigned_at,'YYYY-MM-DD HH24:MI:SS'),'') AS assigned_at "
        "FROM ip_pool ORDER BY id");
    txn.commit();
    json arr = json::array();
    for (const auto& r : rows)
        arr.push_back({
            {"ip", r["ip"].as<std::string>()},
            {"ipType", r["ip_type"].as<std::string>()},
            {"status", r["status"].as<std::string>()},
            {"serviceId", r["service_id"].as<std::string>()},
            {"reservedAt", r["reserved_at"].as<std::string>()},
            {"assignedAt", r["assigned_at"].as<std::string>()}});
    return {{"ipAddresses", arr}};
}

// Освобождаване на изтекли резервации
inline void cleanup_expired(int timeout_seconds) {
    try {
        auto c = db::connect();
        pqxx::work txn(c);
        auto r = txn.exec_params(
            "UPDATE ip_pool SET status='free', service_id=NULL, reserved_at=NULL "
            "WHERE status='reserved' AND reserved_at < NOW() - INTERVAL '1 second' * $1",
            timeout_seconds);
        txn.commit();
        if (r.affected_rows() > 0)
            std::cout << "[INFO] Освободени " << r.affected_rows() << " изтекли резервации\n";
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Cleanup: " << e.what() << "\n";
    }
}

}
