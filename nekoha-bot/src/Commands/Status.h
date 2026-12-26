#pragma once
#include <chrono>
#include <string>
#include "Core/Cache/Cache.h"
#include "Core/Commands/Command.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline const std::chrono::steady_clock::time_point START_TIME = std::chrono::steady_clock::now();

    inline std::string get_uptime() {
        const auto uptime = std::chrono::steady_clock::now() - START_TIME;
        const long total_minutes = std::chrono::duration_cast<std::chrono::minutes>(uptime).count();
        const long days = total_minutes / 1440;
        const long hours = total_minutes / 60 % 24;
        const long minutes = total_minutes % 60;
        return std::to_string(days) + "d " + std::to_string(hours) + "h " + std::to_string(minutes) + "m";
    }

    inline const Command Status = {
        .name = "status",
        .description = "Show bot status",
        .group = Group::General,
        .execute = [](const Context& context) {
            dpp::embed embed = create_embed();
            embed.title = "Status";
            std::string text = "Uptime: " + get_uptime() + "\n";
            text += "Cache: " + Cache::count() + " entries, " + Cache::get_size() + "\n";
            text += "Discord users: " + UserRepository::count("discord") + "\n";
            text += "Fluxer users: " + UserRepository::count("fluxer");
            embed.description = text;
            context.reply(embed);
        }
    };
}