#pragma once
#include <map>
#include <string>
#include <vector>
#include "Core/Commands/Command.h"
#include "Core/Helper.h"

namespace Commands {
    extern const std::vector<Command> all;

    inline const Command Help = {
        .name = "help",
        .description = "Show all commands",
        .group = Group::General,
        .options = {
            {"command", "Command to show the usage of", false}
        },
        .execute = [](const Context& context) {
            const std::string name = context.options.at("command");
            if (!name.empty()) {
                for (const Command& command : all) {
                    if (!has_name(command, name)) {
                        continue;
                    }

                    dpp::embed embed = create_embed();
                    embed.title = command.name;
                    embed.description = command.description + "\n\n";
                    if (!command.aliases.empty()) {
                        std::string aliases;
                        for (const std::string& alias : command.aliases) {
                            aliases += format_code(alias) + " ";
                        }
                        embed.description += "**Aliases**\n" + aliases + "\n";
                    }
                    embed.description += "**Usage**\n" + format_code(get_usage(command, context.prefix)) + "\n";
                    for (const Option& option : command.options) {
                        embed.description += format_code(option.name) + ": " + option.description + "\n";
                    }
                    context.reply(embed);
                    return;
                }

                context.reply(create_embed().set_description("Could not find the command `" + name + "`."));
                return;
            }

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