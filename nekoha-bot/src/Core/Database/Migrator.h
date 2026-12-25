#pragma once
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
#include "Connection.h"
#include "Core/Logging/Logger.h"
#include "Migrations/MigrationRegister.h"

namespace Database::Migrator {
    inline int get_version(Client& client) {
        const std::vector<std::tuple<int>> rows = client.query_s<std::tuple<int>>(
            "SELECT COALESCE(MAX(version), 0) FROM schemaversion"
        );
        if (rows.empty()) {
            throw std::runtime_error("Could not read the schema version");
        }
        return std::get<0>(rows.front());
    }

    inline void apply(Client& client, const Migration& migration) {
        const std::string version = std::to_string(migration.version);
        const std::string save_version = "INSERT INTO schemaversion (version) VALUES (" + version + ")";

        client.begin();
        if (!client.execute(migration.sql) || !client.execute(save_version) || !client.commit()) {
            client.rollback();
            throw std::runtime_error("Migration " + version + " failed");
        }
        Logger::log(Logger::Category::Database, "Applied migration " + version);
    }

    inline void run() {
        const int version = Database::run([](Client& client) {
            client.execute("CREATE TABLE IF NOT EXISTS schemaversion (version INTEGER PRIMARY KEY)");
            const int current_version = get_version(client);
            for (const Migration& migration : Migrations::all) {
                if (migration.version > current_version) {
                    apply(client, migration);
                }
            }
            return get_version(client);
        });
        Logger::log(Logger::Category::Database, "Schema at version " + std::to_string(version));
    }
}