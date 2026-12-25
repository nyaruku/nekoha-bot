#pragma once
#include <map>
#include <string>
#include <vector>
#include "Core/Commands/Command.h"

namespace Commands {
    extern const std::vector<Command> all;

    inline const Command Help = {
        .name = "help",
        .description = "Show all commands",
        .group = Group::General,
        .execute = [](const Context& context) {
            std::map<Group, std::string> groups;
            for (const Command& command : all) {
                groups[command.group] += " `" + command.name + "`";
            }

            dpp::embed embed = create_embed();
            embed.title = "Commands";
            for (const auto& [group, names] : groups) {
                embed.description += "**" + get_group_name(group) + "**" + "\n" + names + "\n";
            }
            context.reply(embed);
        }
    };
}