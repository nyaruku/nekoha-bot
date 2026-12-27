#pragma once
#include <string>
#include "Core/Commands/Command.h"

namespace Commands {
    inline const Command Info = {
        .name = "info",
        .description = "Show info about the bot",
        .group = Group::General,
        .execute = [](const Context& context) {
            dpp::embed embed = create_embed();
            embed.title = "nekoha-bot";
            embed.description = "An osu! bot for Discord and Fluxer.";
            embed.description += "\nUse `" + context.prefix + "help` to see all commands.";
            embed.description += "\n**Fluxer**: `railgun#8472`";
            embed.description += "\n**Discord**: `railgun_osu`";
            embed.description += "\n**osu!**: `Railgun_`";
            embed.description += "\n**Website**: https://bot.nekoha.moe";
            embed.description += "\n**Support server**: https://fluxer.gg/XySJAvc0";
            embed.description += "\n**GitHub**: https://github.com/nyaruku/nekoha-bot";
            context.reply(embed);
        }
    };
}