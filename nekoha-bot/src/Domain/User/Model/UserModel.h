#pragma once
#include <string>
#include <string_view>
#include <dbng.hpp>

struct UserModel {
    std::string platform;
    std::string user_id;
    std::string osu_username;

    static constexpr std::string_view get_alias_struct_name(UserModel*) {
        return "users";
    }
};
YLT_REFL(UserModel, platform, user_id, osu_username)
REGISTER_CONFLICT_KEY(UserModel, platform, user_id)