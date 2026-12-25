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
            std::string text = "**nekoha-bot**";
            text += "\nAn osu! bot for Discord and Fluxer.";
            text += "\nUse `" + Env::COMMAND_PREFIX + "help` to see all commands.";
            text += "\nGitHub: https://github.com/nyaruku/nekoha-bot";
            context.reply(text);
        }
    };
}