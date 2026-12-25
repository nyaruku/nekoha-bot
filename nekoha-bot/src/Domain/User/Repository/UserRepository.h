#pragma once
#include <stdexcept>
#include <string>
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
}