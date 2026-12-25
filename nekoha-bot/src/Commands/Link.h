#pragma once
#include <regex>
#include <string>
#include "Command.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline const Command Link = {
        "link",
        "Link your osu! account",
        Group::Osu,
        {
            {"username", "Your osu! username"}
        },
        [](const Context& context) {
            static const std::regex username_pattern(R"([A-Za-z0-9_\[\] -]{2,15})");

            const std::string username = context.options.at("username");
            if (!std::regex_match(username, username_pattern)) {
                context.reply("That is not a valid osu! username.");
                return;
            }

            UserRepository::save({context.platform, context.user_id, username});
            context.reply("Linked to `" + username + "`.");
        }
    };
}