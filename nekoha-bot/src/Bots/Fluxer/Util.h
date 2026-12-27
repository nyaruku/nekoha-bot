#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include <dpp/message.h>
#include <fluxer.h>

namespace Fluxer::Util {
    inline nlohmann::json create_body(const dpp::embed& embed) {
        nlohmann::json embeds = dpp::message(embed).to_json().at("embeds");
        // fluxer rejects empty strings
        if (embeds[0].contains("footer") && embeds[0]["footer"].value("icon_url", "").empty()) {
            embeds[0]["footer"].erase("icon_url");
        }
        return {{"embeds", embeds}};
    }

    enum class Permission : uint64_t {
        Administrator = 8,
        ManageGuild = 32
    };

    inline bool has_permission(const uint64_t permissions, const Permission permission) {
        return (permissions & static_cast<uint64_t>(permission)) != 0;
    }

    inline bool can_manage_server(const fluxer::Message& message) {
        const nlohmann::json guild = fluxer::get_guild(message.guild_id);
        if (guild.is_null()) {
            return false;
        }
        if (guild.at("owner_id") == message.author_id) {
            return true;
        }

        const std::vector<std::string>& roles = message.member_roles;
        uint64_t permissions = 0;
        // everyone role has the guild id
        for (const nlohmann::json& role : fluxer::get_guild_roles(message.guild_id)) {
            const std::string role_id = role.at("id");
            const bool has_role = std::find(roles.begin(), roles.end(), role_id) != roles.end();
            if (role_id == message.guild_id || has_role) {
                permissions |= std::stoull(role.at("permissions").get<std::string>());
            }
        }
        if (has_permission(permissions, Permission::Administrator)) {
            return true;
        }
        return has_permission(permissions, Permission::ManageGuild);
    }
}