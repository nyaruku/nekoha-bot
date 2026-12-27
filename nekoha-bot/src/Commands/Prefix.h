#pragma once
#include <string>
#include "Core/Commands/Command.h"
#include "Domain/ServerConfig/Repository/ServerConfigRepository.h"

namespace Commands {
    inline const Command Prefix = {
        .name = "prefix",
        .description = "Set the command prefix of this server",
        .group = Group::Config,
        .options = {
            {"prefix", "New prefix for this server"}
        },
        .execute = [](const Context& context) {
            if (context.server_id.empty()) {
                context.reply(create_embed().set_description("The prefix can only be set in a server."));
                return;
            }
            if (!context.can_manage_server()) {
                std::string permission = "Manage Server";
                if (context.platform == "fluxer") {
                    permission = "Manage Community";
                }
                context.reply(create_embed().set_description("You need the " + permission + " permission for that."));
                return;
            }

            const std::string prefix = context.options.at("prefix");
            if (prefix.empty() || prefix.find(" ") != std::string::npos) {
                context.reply(create_embed().set_description("The prefix can not be empty or contain spaces."));
                return;
            }

            ServerConfigRepository::save({context.platform, context.server_id, prefix});
            context.reply(create_embed().set_description("Prefix set to `" + prefix + "`."));
        }
    };
}