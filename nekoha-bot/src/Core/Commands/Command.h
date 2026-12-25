#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "Env.h"

namespace Commands {
    enum class Group {
        General,
        Osu,
        Misc
    };

    struct Embed {
        std::string title;
        std::string description;
        int color = 0xFF66AA;
    };

    struct Context {
        std::string platform;
        std::string user_id;
        std::map<std::string, std::string> options;
        std::function<void(const std::string&)> reply;
        std::function<void(const Embed&)> reply_embed;
    };

    struct Option {
        std::string name;
        std::string description;
    };

    struct Command {
        std::string name;
        std::string description;
        Group group;
        std::vector<Option> options;
        std::function<void(const Context&)> execute;
    };

    inline std::string get_group_name(const Group group) {
        switch (group) {
            case Group::General:
                return "General";
            case Group::Osu:
                return "osu!";
            default:
                return "Misc";
        }
    }

    inline std::string get_usage(const Command& command) {
        std::string usage = Env::COMMAND_PREFIX + command.name;
        for (const Option& option : command.options) {
            usage += " <" + option.name + ">";
        }
        return usage;
    }
}