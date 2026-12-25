#pragma once
#include <string>
#include <cpr/cpr.h>
#include "Core/Commands/Command.h"

namespace Commands {
    inline constexpr const char* DISCORD_PING_URL = "https://discord.com/api/v10/gateway";
    inline constexpr const char* FLUXER_PING_URL = "https://fluxer.com/api/v1/_health";
    inline constexpr int PING_TIMEOUT_MS = 1000;

    inline std::string get_latency(const std::string& url) {
        cpr::Session session;
        session.SetUrl(cpr::Url{url});
        session.SetTimeout(cpr::Timeout{PING_TIMEOUT_MS});

        cpr::Response response = session.Get();
        if (response.status_code == 200) {
            response = session.Get();
        }
        if (response.status_code != 200) {
            return "offline";
        }

        const int latency = response.elapsed * 1000;
        return std::to_string(latency) + " ms";
    }

    inline const Command Ping = {
        .name = "ping",
        .description = "Check if the bot is alive",
        .group = Group::Misc,
        .execute = [](const Context& context) {
            dpp::embed embed = create_embed();
            embed.title = "Pong!";
            embed.description = "Discord: " + get_latency(DISCORD_PING_URL);
            embed.description += "\nFluxer: " + get_latency(FLUXER_PING_URL);
            context.reply(embed);
        }
    };
}