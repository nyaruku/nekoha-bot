#pragma once
#include <cctype>
#include <format>
#include <string>
#include "Core/Commands/Command.h"
#include "Core/Emotes/Emotes.h"
#include "Core/Helper.h"
#include "Domain/Beatmap/Service/RosuService.h"
#include "Domain/Osu/Service/OsuService.h"

namespace Commands {
    inline constexpr int TOP_PAGE_SIZE = 5;

    inline std::string get_grade_emote(const std::string& rank, const std::string& platform) {
        std::string grade = rank;
        if (rank == "XH") {
            grade = "SSH";
        } else if (rank == "X") {
            grade = "SS";
        }

        for (char& letter : grade) {
            letter = std::tolower(letter);
        }
        return Emotes::get(platform, "grade_" + grade);
    }

    inline std::string get_hits_text(const nlohmann::json& statistics, const std::string& mode) {
        std::string text = "{";
        if (mode == "mania") {
            text += statistics.at("count_geki").dump() + "/";
        }
        text += statistics.at("count_300").dump() + "/";
        if (mode == "mania") {
            text += statistics.at("count_katu").dump() + "/";
        }
        text += statistics.at("count_100").dump() + "/";
        if (mode != "taiko") {
            text += statistics.at("count_50").dump() + "/";
        }
        text += statistics.at("count_miss").dump() + "}";
        return text;
    }

    inline dpp::embed create_top_embed(
        const nlohmann::json& user,
        const nlohmann::json& scores,
        const std::string& mode,
        const int page,
        const int page_count,
        const std::string& platform
    ) {
        const std::string id = user.at("id").dump();
        const std::string country = user.at("country").at("code");

        const int start = page * TOP_PAGE_SIZE;
        int end = start + TOP_PAGE_SIZE;
        if (end > scores.size()) {
            end = scores.size();
        }

        std::string text;
        for (int i = start; i < end; i++) {
            const nlohmann::json& score = scores[i];
            const nlohmann::json& map = score.at("beatmap");
            const nlohmann::json& set = score.at("beatmapset");
            const std::string map_id = map.at("id").dump();
            const std::string title = set.at("title");
            const std::string version = map.at("version");
            const std::string url = "https://osu.ppy.sh/beatmaps/" + map_id;
            const double pp = score.at("pp");
            const double accuracy = score.at("accuracy").get<double>() * 100;
            const int combo = score.at("max_combo");

            std::string mods;
            for (const std::string mod : score.at("mods")) {
                mods += mod;
            }

            const RosuService::FcAttributes fc = RosuService::get_fc_attributes(
                map_id, map.at("checksum"), mode, mods, accuracy
            );

            std::string mods_text = mods;
            if (mods_text.empty()) {
                mods_text = "NM";
            }

            text += "**#" + std::to_string(i + 1) + " [" + title + " [" + version + "]](" + url + ")";
            text += " +" + mods_text + "** [" + std::format("{:.2f}", fc.stars) + "\u2605]\n";

            text += get_grade_emote(score.at("rank"), platform) + " ";
            text += "**" + std::format("{:.2f}", pp) + "**/" + std::format("{:.2f}PP", fc.pp);
            text += " \u2022 " + std::format("{:.2f}%", accuracy);
            text += " \u2022 " + format_number(score.at("score")) + "\n";

            text += "[ **" + std::to_string(combo) + "x**/" + std::to_string(fc.max_combo) + "x ]";
            text += " \u2022 " + get_hits_text(score.at("statistics"), mode);
            text += " \u2022 " + format_code(format_time_ago(score.at("created_at"))) + "\n";
        }

        std::string footer = "Page " + std::to_string(page + 1) + "/" + std::to_string(page_count);
        footer += " \u2022 Mode: " + mode;
        const std::string profile_url = "https://osu.ppy.sh/users/" + id + "/" + mode;
        const std::string flag_url = "https://assets.ppy.sh/old-flags/" + country + ".png";

        dpp::embed embed = create_embed();
        embed.set_author(format_user_header(user), profile_url, flag_url);
        embed.set_thumbnail("https://a.ppy.sh/" + id);
        embed.set_description(text);
        embed.set_footer(dpp::embed_footer().set_text(footer));
        return embed;
    }

    inline void reply_top(const Context& context, std::string username, std::string mode) {
        username = get_osu_username(context, username);
        if (username.empty()) {
            context.reply(create_embed().set_description("No osu! account linked yet, use the link command first."));
            return;
        }

        const nlohmann::json user = OsuService::find_user_by_username(username, mode);
        if (user.is_null()) {
            context.reply(create_embed().set_description("Could not find `" + username + "` on osu!."));
            return;
        }

        if (mode.empty()) {
            mode = user.at("playmode");
        }

        const nlohmann::json scores = OsuService::get_best_scores(user.at("id").dump(), mode);
        if (scores.empty()) {
            context.reply(create_embed().set_description("No top plays found."));
            return;
        }

        Pagination::Pages pages;
        pages.count = (scores.size() + TOP_PAGE_SIZE - 1) / TOP_PAGE_SIZE;
        pages.current = 0;
        pages.user_id = context.user_id;

        const std::string platform = context.platform;
        const int page_count = pages.count;
        pages.create = [user, scores, mode, page_count, platform](const int page) {
            return create_top_embed(user, scores, mode, page, page_count, platform);
        };

        if (pages.count == 1) {
            context.reply(pages.create(0));
        } else {
            context.reply_pages(pages);
        }
    }

    inline const Command Top = {
        .name = "top",
        .description = "Show the top plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_top(context, context.options.at("username"), "");
        }
    };

    inline const Command TopTaiko = {
        .name = "topt",
        .description = "Show the top taiko plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_top(context, context.options.at("username"), "taiko");
        }
    };

    inline const Command TopCtb = {
        .name = "topc",
        .description = "Show the top ctb plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_top(context, context.options.at("username"), "fruits");
        }
    };

    inline const Command TopMania = {
        .name = "topm",
        .description = "Show the top mania plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_top(context, context.options.at("username"), "mania");
        }
    };
}