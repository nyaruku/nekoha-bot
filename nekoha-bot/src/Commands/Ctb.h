#pragma once
#include "Core/Commands/Command.h"
#include "Profile.h"

namespace Commands {
    inline const Command Ctb = {
        .name = "ctb",
        .description = "Show the ctb stats of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_profile(context, context.options.at("username"), "fruits");
        }
    };
}