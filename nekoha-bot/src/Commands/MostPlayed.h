#pragma once
#include <format>
#include <string>
#include <vector>
#include "Core/Commands/Command.h"
#include "Core/Emotes/Emotes.h"
#include "Core/Helper.h"
#include "Domain/Osu/Service/OsuService.h"

namespace Commands {
    inline constexpr int MOST_PLAYED_PAGE_SIZE = 10;

    inline dpp::embed create_most_played_embed(
        const nlohmann::json& user,
        const std::vector<nlohmann::json>& maps,
        const int page,
        const int page_count,
        const std::string& platform
    ) {
        const std::string id = user.at("id").dump();
        const std::string username = user.at("username");

        const int start = page * MOST_PLAYED_PAGE_SIZE;
        int end = start + MOST_PLAYED_PAGE_SIZE;
        if (end > maps.size()) {
            end = maps.size();
        }

        std::string text;
        for (int i = start; i < end; i++) {
            const nlohmann::json& map = maps[i].at("beatmap");
            const nlohmann::json& set = maps[i].at("beatmapset");
            const std::string artist = set.at("artist");
            const std::string title = set.at("title");
            const std::string version = map.at("version");
            const std::string mode = map.at("mode");
            const double stars = map.at("difficulty_rating");
            const std::string url = "https://osu.ppy.sh/beatmaps/" + map.at("id").dump();

            text += "**" + std::to_string(i + 1) + ".** [" + artist + " - " + title + "](" + url + ") ";
            text += "[" + version + "]\n";
            text += Emotes::get(platform, "mode_" + mode) + " " + Emotes::get(platform, "star") + " ";
            text += format_code(std::format("{:.2f}", stars)) + " | ";
            text += format_code(format_number(maps[i].at("count"))) + " plays\n";
        }

        const std::string footer = "Page " + std::to_string(page + 1) + " of " + std::to_string(page_count);

        dpp::embed embed = create_embed();
        embed.set_author(username + ": most played maps", "https://osu.ppy.sh/users/" + id, "https://a.ppy.sh/" + id);
        embed.set_description(text);
        embed.set_footer(dpp::embed_footer().set_text(footer));
        return embed;
    }

    inline const Command MostPlayed = {
        .name = "mostplayed",
        .description = "Show the most played maps of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false},
            {"mode", "osu, taiko, fruits or mania, leave empty for all", false}
        },
        .execute = [](const Context& context) {
            const std::string username = get_osu_username(context, context.options.at("username"));
            if (username.empty()) {
                context.reply(create_embed().set_description("No osu! account linked yet, use the link command first."));
                return;
            }

            const nlohmann::json user = OsuService::find_user_by_username(username, "");
            if (user.is_null()) {
                context.reply(create_embed().set_description("Could not find `" + username + "` on osu!."));
                return;
            }

            std::string mode = context.options.at("mode");
            if (mode == "ctb") {
                mode = "fruits";
            }

            std::vector<nlohmann::json> maps;
            for (const nlohmann::json& item : OsuService::get_most_played(user.at("id").dump())) {
                if (mode.empty() || item.at("beatmap").at("mode") == mode) {
                    maps.push_back(item);
                }
            }
            if (maps.empty()) {
                context.reply(create_embed().set_description("No most played maps found."));
                return;
            }

            Pagination::Pages pages;
            pages.count = (maps.size() + MOST_PLAYED_PAGE_SIZE - 1) / MOST_PLAYED_PAGE_SIZE;
            pages.current = 0;
            pages.user_id = context.user_id;

            const std::string platform = context.platform;
            const int page_count = pages.count;
            pages.create = [user, maps, page_count, platform](const int page) {
                return create_most_played_embed(user, maps, page, page_count, platform);
            };

            if (pages.count == 1) {
                context.reply(pages.create(0));
            } else {
                context.reply_pages(pages);
            }
        }
    };
}