#pragma once
#include <string>
#include <string_view>
#include <dbng.hpp>

struct ServerConfigModel {
    std::string platform;
    std::string server_id;
    std::string prefix;

    static constexpr std::string_view get_alias_struct_name(ServerConfigModel*) {
        return "server_config";
    }
};
YLT_REFL(ServerConfigModel, platform, server_id, prefix)
REGISTER_CONFLICT_KEY(ServerConfigModel, platform, server_id)