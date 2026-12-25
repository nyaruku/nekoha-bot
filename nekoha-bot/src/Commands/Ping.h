#pragma once
#include "Command.h"

namespace Commands {
    inline const Command Ping = {
        .name = "ping",
        .description = "Check if the bot is alive",
        .group = Group::Misc,
        .execute = [](const Context& context) {
            context.reply("Pong!");
        }
    };
}