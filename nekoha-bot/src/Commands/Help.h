#pragma once
#include <map>
#include <string>
#include <vector>
#include "Command.h"

namespace Commands {
    extern const std::vector<Command> all;

    inline const Command Help = {
        "help",
        "Show all commands",
        Group::General,
        {},
        [](const Context& context) {
            std::map<Group, std::string> groups;
            for (const Command& command : all) {
                groups[command.group] += " `" + command.name + "`";
            }

            std::string text = "**Commands**";
            for (const auto& [group, names] : groups) {
                text += "\n" + get_group_name(group) + ":" + names;
            }
            context.reply(text);
        }
    };
}