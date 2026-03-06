# IP Inventory API

REST API за управление на IP инвентар. Boost.Beast + libpqxx + nlohmann/json.

## Стартиране

```bash
docker compose up --build
```

- **API**: http://localhost:8000
- **GUI**: http://localhost:8000/

## Endpoints

| Метод | Път                                    | Описание                      |
|-------|----------------------------------------|-------------------------------|
| POST  | `/ip-inventory/ip-pool`                | Добавяне на IP адреси в пула  |
| POST  | `/ip-inventory/reserve-ip`             | Резервиране на IP             |
| POST  | `/ip-inventory/assign-ip-serviceId`    | Назначаване на IP             |
| POST  | `/ip-inventory/terminate-ip-serviceId` | Освобождаване на IP           |
| POST  | `/ip-inventory/serviceId-change`       | Смяна на Service ID           |
| GET   | `/ip-inventory/serviceId?serviceId=X`  | Търсене по Service ID         |
| GET   | `/ip-inventory/list`                   | Всички IP (за GUI)            |

## Стек

- **C++17** с Boost.Beast (HTTP), nlohmann/json (JSON), libpqxx (PostgreSQL)
- **PostgreSQL 16** (Alpine)
- **Alpine Linux** базов Docker образ (~5 MB)
- Multi-stage Docker build (минимален финален образ)
- Автоматично освобождаване на изтекли резервации (5 мин по подразбиране)
