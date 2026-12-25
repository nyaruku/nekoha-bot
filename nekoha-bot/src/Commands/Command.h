#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "Env.h"

namespace Commands {
    struct Context {
        std::string platform;
        std::string user_id;
        std::map<std::string, std::string> options;
        std::function<void(const std::string&)> reply;
    };

    struct Option {
        std::string name;
        std::string description;
    };

    struct Command {
        std::string name;
        std::string description;
        std::vector<Option> options;
        std::function<void(const Context&)> execute;
    };

    inline std::string get_usage(const Command& command) {
        std::string usage = Env::COMMAND_PREFIX + command.name;
        for (const Option& option : command.options) {
            usage += " <" + option.name + ">";
        }
        return usage;
    }
}