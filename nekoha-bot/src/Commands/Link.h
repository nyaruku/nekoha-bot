#pragma once
#include <regex>
#include <string>
#include "Core/Commands/Command.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline const Command Link = {
        .name = "link",
        .description = "Link your osu! account",
        .group = Group::Osu,
        .options = {
            {"username", "Your osu! username"}
        },
        .execute = [](const Context& context) {
            static const std::regex username_pattern(R"([A-Za-z0-9_\[\] -]{2,15})");

            const std::string username = context.options.at("username");
            if (!std::regex_match(username, username_pattern)) {
                context.reply(create_embed().set_description("That is not a valid osu! username."));
                return;
            }

            UserRepository::save({context.platform, context.user_id, username});
            context.reply(create_embed().set_description("Linked to `" + username + "`."));
        }
    };
}