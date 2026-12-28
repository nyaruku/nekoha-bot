#pragma once
#include <exception>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include "CommandRegister.h"
#include "Core/Logging/Logger.h"
#include "Domain/ServerConfig/Repository/ServerConfigRepository.h"
#include "Env.h"

namespace Commands {
    inline const Command* find(const std::string& name) {
        for (const Command& command : all) {
            if (has_name(command, name)) {
                return &command;
            }
        }
        return nullptr;
    }

    inline std::string get_prefix(const std::string& platform, const std::string& server_id) {
        if (server_id.empty()) {
            return Env::COMMAND_PREFIX;
        }

        const std::string prefix = ServerConfigRepository::find(platform, server_id).prefix;
        if (prefix.empty()) {
            return Env::COMMAND_PREFIX;
        }
        return prefix;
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
        context.prefix = get_prefix(context.platform, context.server_id);
        if (!content.starts_with(context.prefix)) {
            return;
        }

        std::istringstream words(content.substr(context.prefix.size()));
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
            context.reply(create_embed().set_description("Usage: `" + get_usage(*command, context.prefix) + "`"));
            return;
        }

        args.resize(command->options.size() + 1);
        for (size_t i = 0; i < command->options.size(); i++) {
            context.options[command->options[i].name] = args[i + 1];
        }
        execute(*command, context);
    }
}