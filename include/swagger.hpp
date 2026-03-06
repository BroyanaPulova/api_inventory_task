#pragma once
#include <nlohmann/json.hpp>
#include <string>

namespace swagger {

using json = nlohmann::json;

// OpenAPI 3.0 спецификация, дефинирана в код
inline json openapi_spec() {
    json ip_with_type = {
        {"type", "object"},
        {"properties", {
            {"ip", {{"type", "string"}, {"example", "95.44.73.19"}}},
            {"ipType", {{"type", "string"}, {"enum", {"IPv4", "IPv6"}}}}}},
        {"required", {"ip", "ipType"}}};

    json status_response = {
        {"type", "object"},
        {"properties", {
            {"statusCode", {{"type", "string"}}},
            {"statusMessage", {{"type", "string"}}}}}};

    json ip_list_response = {
        {"type", "object"},
        {"properties", {
            {"ipAddresses", {{"type", "array"}, {"items", ip_with_type}}}}}};

    return {
        {"openapi", "3.0.3"},
        {"info", {
            {"title", "IP Inventory API"},
            {"version", "1.0.0"},
            {"description", "REST API за управление на IP инвентар"}}},
        {"servers", {{{"url", "/"}}}},
        {"paths", {
            {"/ip-inventory/ip-pool", {
                {"post", {
                    {"summary", "Добавяне на IP адреси в пула"},
                    {"tags", {"IP Pool"}},
                    {"requestBody", {{"required", true}, {"content", {
                        {"application/json", {{"schema", {
                            {"type", "object"},
                            {"properties", {
                                {"ipAddresses", {{"type", "array"}, {"items", ip_with_type}}}}},
                            {"required", {"ipAddresses"}}}}}}}}}},
                    {"responses", {
                        {"200", {{"description", "Успешно"}, {"content", {
                            {"application/json", {{"schema", status_response}}}}}}}}}}}}},
            {"/ip-inventory/reserve-ip", {
                {"post", {
                    {"summary", "Резервиране на IP адрес"},
                    {"tags", {"IP Operations"}},
                    {"requestBody", {{"required", true}, {"content", {
                        {"application/json", {{"schema", {
                            {"type", "object"},
                            {"properties", {
                                {"serviceId", {{"type", "string"}, {"example", "svc-001"}}},
                                {"ipType", {{"type", "string"}, {"enum", {"IPv4", "IPv6", "Both"}}}}}},
                            {"required", {"serviceId", "ipType"}}}}}}}}}},
                    {"responses", {
                        {"200", {{"description", "Резервирани IP"}, {"content", {
                            {"application/json", {{"schema", ip_list_response}}}}}}}}}}}}},
            {"/ip-inventory/assign-ip-serviceId", {
                {"post", {
                    {"summary", "Назначаване на IP към serviceId"},
                    {"tags", {"IP Operations"}},
                    {"requestBody", {{"required", true}, {"content", {
                        {"application/json", {{"schema", {
                            {"type", "object"},
                            {"properties", {
                                {"serviceId", {{"type", "string"}}},
                                {"ipAddresses", {{"type", "array"}, {"items", {{"type", "object"}, {"properties", {{"ip", {{"type", "string"}}}}}}}}}}},
                            {"required", {"serviceId", "ipAddresses"}}}}}}}}}},
                    {"responses", {
                        {"200", {{"description", "Успешно"}, {"content", {
                            {"application/json", {{"schema", status_response}}}}}}}}}}}}},
            {"/ip-inventory/terminate-ip-serviceId", {
                {"post", {
                    {"summary", "Прекратяване на IP назначение"},
                    {"tags", {"IP Operations"}},
                    {"requestBody", {{"required", true}, {"content", {
                        {"application/json", {{"schema", {
                            {"type", "object"},
                            {"properties", {
                                {"serviceId", {{"type", "string"}}},
                                {"ipAddresses", {{"type", "array"}, {"items", {{"type", "object"}, {"properties", {{"ip", {{"type", "string"}}}}}}}}}}},
                            {"required", {"serviceId", "ipAddresses"}}}}}}}}}},
                    {"responses", {
                        {"200", {{"description", "Успешно"}, {"content", {
                            {"application/json", {{"schema", status_response}}}}}}}}}}}}},
            {"/ip-inventory/serviceId-change", {
                {"post", {
                    {"summary", "Смяна на serviceId"},
                    {"tags", {"IP Operations"}},
                    {"requestBody", {{"required", true}, {"content", {
                        {"application/json", {{"schema", {
                            {"type", "object"},
                            {"properties", {
                                {"serviceIdOld", {{"type", "string"}}},
                                {"serviceId", {{"type", "string"}}}}},
                            {"required", {"serviceIdOld", "serviceId"}}}}}}}}}},
                    {"responses", {
                        {"200", {{"description", "Успешно"}, {"content", {
                            {"application/json", {{"schema", status_response}}}}}}}}}}}}},
            {"/ip-inventory/serviceId", {
                {"get", {
                    {"summary", "Търсене по serviceId"},
                    {"tags", {"IP Operations"}},
                    {"parameters", {{
                        {"name", "serviceId"},
                        {"in", "query"},
                        {"required", true},
                        {"schema", {{"type", "string"}}}}}},
                    {"responses", {
                        {"200", {{"description", "Намерени IP"}, {"content", {
                            {"application/json", {{"schema", ip_list_response}}}}}}}}}}}}},
            {"/ip-inventory/list", {
                {"get", {
                    {"summary", "Всички IP в пула"},
                    {"tags", {"IP Pool"}},
                    {"responses", {
                        {"200", {{"description", "Списък"}, {"content", {
                            {"application/json", {{"schema", ip_list_response}}}}}}}}}}}}}
        }}
    };
}

// Swagger UI HTML -- зарежда swagger-ui от CDN, сочи към /api-docs
inline std::string swagger_ui_html() {
    return R"html(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <title>IP Inventory API - Swagger</title>
  <link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/swagger-ui-dist@5/swagger-ui.css">
</head>
<body>
  <div id="swagger-ui"></div>
  <script src="https://cdn.jsdelivr.net/npm/swagger-ui-dist@5/swagger-ui-bundle.js"></script>
  <script>
    SwaggerUIBundle({ url: '/api-docs', dom_id: '#swagger-ui', presets: [SwaggerUIBundle.presets.apis] });
  </script>
</body>
</html>)html";
}

}
