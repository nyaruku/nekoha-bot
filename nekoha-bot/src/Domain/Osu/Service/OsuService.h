#pragma once
#include <string>
#include <osu.h>
#include "Env.h"

namespace OsuService {
    inline void refresh_token() {
        osu::refresh_token(Env::OSU_API_CLIENT_ID, Env::OSU_API_CLIENT_SECRET);
    }

    inline nlohmann::json find_user_by_id(const int id) {
        return osu::get_user(std::to_string(id));
    }

    inline nlohmann::json find_user_by_username(const std::string& username) {
        return osu::get_user("@" + username);
    }
}