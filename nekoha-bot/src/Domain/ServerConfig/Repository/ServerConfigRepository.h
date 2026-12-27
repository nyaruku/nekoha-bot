#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include "Core/Database/Connection.h"
#include "Domain/ServerConfig/Model/ServerConfigModel.h"

namespace ServerConfigRepository {
    inline void save(const ServerConfigModel& config) {
        const int saved = Database::run([&config](Database::Client& client) {
            return client.replace(config);
        });
        if (saved != 1) {
            throw std::runtime_error("Could not save the server config");
        }
    }

    inline ServerConfigModel find(const std::string& platform, const std::string& server_id) {
        const std::vector<ServerConfigModel> configs = Database::run([&](Database::Client& client) {
            return client.query_s<ServerConfigModel>("platform=$1 and server_id=$2", platform, server_id);
        });
        if (configs.empty()) {
            return {};
        }
        return configs.front();
    }
}