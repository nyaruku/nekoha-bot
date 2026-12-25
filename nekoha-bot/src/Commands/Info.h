#pragma once
#include <string>
#include "Core/Commands/Command.h"
#include "Env.h"

namespace Commands {
    inline const Command Info = {
        .name = "info",
        .description = "Show info about the bot",
        .group = Group::General,
        .execute = [](const Context& context) {
            dpp::embed embed = create_embed();
            embed.title = "nekoha-bot";
            embed.description = "An osu! bot for Discord and Fluxer.";
            embed.description += "\nUse `" + Env::COMMAND_PREFIX + "help` to see all commands.";
            embed.description += "\nGitHub: https://github.com/nyaruku/nekoha-bot";
            context.reply(embed);
        }
    };
}