#pragma once
#include <dpp/utility.h>
#include "Core/Commands/Command.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline const Command Profile = {
        .name = "profile",
        .description = "Show your linked osu! profile",
        .group = Group::Osu,
        .execute = [](const Context& context) {
            const UserModel user = UserRepository::find(context.platform, context.user_id);
            if (user.osu_username.empty()) {
                context.reply("No osu! account linked yet, use the link command first.");
                return;
            }
            context.reply("https://osu.ppy.sh/users/@" + dpp::utility::url_encode(user.osu_username));
        }
    };
}