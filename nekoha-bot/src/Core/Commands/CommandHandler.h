#pragma once
#include <exception>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include "CommandRegister.h"
#include "Core/Logging/Logger.h"
#include "Env.h"

namespace Commands {
    inline const Command* find(const std::string& name) {
        for (const Command& command : all) {
            if (command.name == name) {
                return &command;
            }
        }
        return nullptr;
    }

    inline void execute(const Command& command, const Context& context) {
        try {
            command.execute(context);
        } catch (const std::exception& e) {
            Logger::log(Logger::Category::Error, "Command " + command.name + " failed: " + e.what());
            context.reply(create_embed().set_description("Something went wrong running that command."));
        }
    }

    inline void handle_classic(const std::string& content, Context context) {
        remember_map_link(context, content);
        if (!content.starts_with(Env::COMMAND_PREFIX)) {
            return;
        }

        std::istringstream words(content.substr(Env::COMMAND_PREFIX.size()));
        std::vector<std::string> args;
        std::string word;
        while (words >> std::quoted(word)) {
            args.push_back(word);
        }
        if (args.empty()) {
            return;
        }

        const Command* command = find(args[0]);
        if (command == nullptr) {
            return;
        }
        if (args.size() > command->options.size() + 1) {
            context.reply(create_embed().set_description("Usage: `" + get_usage(*command) + "`"));
            return;
        }

        args.resize(command->options.size() + 1);
        for (size_t i = 0; i < command->options.size(); i++) {
            context.options[command->options[i].name] = args[i + 1];
        }
        execute(*command, context);
    }
}