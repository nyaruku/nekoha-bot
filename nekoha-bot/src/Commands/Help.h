#pragma once
#include <string>
#include <vector>
#include "Command.h"

namespace Commands {
    extern const std::vector<Command> all;

    inline const Command Help = {
        "help",
        "Show all commands",
        {},
        [](const Context& context) {
            std::string text = "**Commands**";
            for (const Command& command : all) {
                text += "\n`" + get_usage(command) + "` " + command.description;
            }
            context.reply(text);
        }
    };
}