#pragma once
#include <string>
#include <vector>
#include "Core/Commands/Command.h"
#include "Core/Helper.h"

namespace Commands {
    extern const std::vector<Command> all;

    inline const Command Alias = {
        .name = "alias",
        .description = "Show all command aliases",
        .group = Group::General,
        .execute = [](const Context& context) {
            std::string text;
            for (const Command& command : all) {
                if (command.aliases.empty()) {
                    continue;
                }

                std::string aliases;
                for (const std::string& alias : command.aliases) {
                    aliases += " " + format_code(alias);
                }
                text += format_code(command.name) + ":" + aliases + "\n";
            }

            dpp::embed embed = create_embed();
            embed.title = "Aliases";
            embed.description = text;
            context.reply(embed);
        }
    };
}