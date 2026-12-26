#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <dpp/message.h>
#include "Env.h"
#include "Pagination.h"

namespace Commands {
    enum class Group {
        General,
        Osu,
        Misc
    };

    struct Context {
        std::string platform;
        std::string user_id;
        std::string channel_id;
        std::string message_id;
        std::string reply_id;
        std::map<std::string, std::string> options;
        std::function<void(const dpp::embed&)> reply;
        std::function<void(const Pagination::Pages&)> reply_pages;
    };

    struct Option {
        std::string name;
        std::string description;
        bool required = true;
    };

    struct Command {
        std::string name;
        std::string description;
        Group group;
        std::vector<Option> options;
        std::function<void(const Context&)> execute;
    };

    inline dpp::embed create_embed() {
        return dpp::embed().set_color(0xFF66AA);
    }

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
            if (option.required) {
                usage += " <" + option.name + ">";
            } else {
                usage += " [" + option.name + "]";
            }
        }
        return usage;
    }
}