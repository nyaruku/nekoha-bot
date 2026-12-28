#pragma once
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
#include "Core/Database/Connection.h"
#include "Domain/User/Model/UserModel.h"

namespace UserRepository {
    inline void save(const UserModel& user) {
        const int saved = Database::run([&user](Database::Client& client) {
            return client.replace(user);
        });
        if (saved != 1) {
            throw std::runtime_error("Could not save the user");
        }
    }

    inline UserModel find(const std::string& platform, const std::string& user_id) {
        const std::vector<UserModel> users = Database::run([&](Database::Client& client) {
            return client.query_s<UserModel>("platform=$1 and user_id=$2", platform, user_id);
        });
        if (users.empty()) {
            return {};
        }
        return users.front();
    }

    inline bool remove(const std::string& platform, const std::string& user_id) {
        const uint64_t removed = Database::run([&](Database::Client& client) {
            return client.delete_records_s<UserModel>("platform=$1 and user_id=$2", platform, user_id);
        });
        return removed > 0;
    }

    inline std::string count(const std::string& platform) {
        const std::vector<std::tuple<std::string>> rows = Database::run([&platform](Database::Client& client) {
            return client.query_s<std::tuple<std::string>>(
                "SELECT count(*)::text FROM users WHERE platform = $1",
                platform
            );
        });
        return std::get<0>(rows.front());
    }
}