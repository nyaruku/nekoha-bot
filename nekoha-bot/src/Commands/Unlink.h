#pragma once
#include <string>
#include "Core/Commands/Command.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline const Command Unlink = {
        .name = "unlink",
        .description = "Unlink your osu! account",
        .group = Group::Osu,
        .execute = [](const Context& context) {
            if (!UserRepository::remove(context.platform, context.user_id)) {
                context.reply(create_embed().set_description("No osu! account linked."));
                return;
            }
            context.reply(create_embed().set_description("Unlinked your osu! account."));
        }
    };
}