#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <dpp/message.h>
#include "Pagination.h"

namespace Commands {
    enum class Group {
        General,
        Osu,
        Config,
        Misc
    };

    struct Context {
        std::string platform;
        std::string user_id;
        std::string channel_id;
        std::string server_id;
        std::string prefix;
        std::function<bool()> can_manage_server;
        std::string reply_text;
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
        std::vector<std::string> aliases;
        std::string description;
        Group group;
        std::vector<Option> options;
        std::function<void(const Context&)> execute;
    };

    inline bool has_name(const Command& command, const std::string& name) {
        if (command.name == name) {
            return true;
        }
        for (const std::string& alias : command.aliases) {
            if (alias == name) {
                return true;
            }
        }
        return false;
    }

    inline dpp::embed create_embed() {
        return dpp::embed().set_color(0xFF66AA);
    }

    inline std::string get_group_name(const Group group) {
        switch (group) {
            case Group::General:
                return "General";
            case Group::Osu:
                return "osu!";
            case Group::Config:
                return "Config";
            default:
                return "Misc";
        }
    }

    inline std::string get_usage(const Command& command, const std::string& prefix) {
        std::string usage = prefix + command.name;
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