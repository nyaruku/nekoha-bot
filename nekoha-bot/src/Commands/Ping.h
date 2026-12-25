#pragma once
#include "Command.h"

namespace Commands {
    inline const Command Ping = {
        "ping",
        "Check if the bot is alive",
        {},
        [](const Context& context) {
            context.reply("Pong!");
        }
    };
}