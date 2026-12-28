#pragma once
#include <chrono>
#include <string>
#include <tuple>
#include <vector>
#include <nlohmann/json.hpp>
#include "Core/Database/Connection.h"
#include "Core/Logging/Logger.h"

namespace Cache {
    inline nlohmann::json get(const std::string& key) {
        const std::vector<std::tuple<std::string>> rows = Database::run([&key](Database::Client& client) {
            return client.query_s<std::tuple<std::string>>(
                "SELECT data FROM cache WHERE key = $1 AND expires_at > now()",
                key
            );
        });
        if (rows.empty()) {
            return nullptr;
        }
        return nlohmann::json::parse(std::get<0>(rows.front()));
    }

    inline void set(const std::string& key, const nlohmann::json& data, const std::chrono::seconds duration) {
        const std::string json = data.dump();
        const int seconds = duration.count();
        const std::vector<std::tuple<std::string>> saved = Database::run([&](Database::Client& client) {
            return client.query_s<std::tuple<std::string>>(R"sql(
                INSERT INTO cache (key, data, expires_at)
                VALUES ($1, $2, now() + make_interval(secs => $3))
                ON CONFLICT (key) DO UPDATE SET data = EXCLUDED.data, expires_at = EXCLUDED.expires_at
                RETURNING key
            )sql", key, json, seconds);
        });
        if (saved.empty()) {
            Logger::log(Logger::Category::Error, "Could not cache " + key);
        }
    }

    inline std::string count() {
        const std::vector<std::tuple<std::string>> rows = Database::run([](Database::Client& client) {
            return client.query_s<std::tuple<std::string>>("SELECT count(*)::text FROM cache");
        });
        return std::get<0>(rows.front());
    }

    inline std::string get_size() {
        const std::vector<std::tuple<std::string>> rows = Database::run([](Database::Client& client) {
            return client.query_s<std::tuple<std::string>>("SELECT pg_size_pretty(pg_total_relation_size('cache'))");
        });
        return std::get<0>(rows.front());
    }

    inline void delete_expired() {
        const bool deleted = Database::run([](Database::Client& client) {
            return client.execute("DELETE FROM cache WHERE expires_at <= now()");
        });
        if (!deleted) {
            Logger::log(Logger::Category::Error, "Could not clean up the cache");
        }
    }
}