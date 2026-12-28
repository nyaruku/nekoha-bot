#pragma once
#include <format>
#include <string>
#include "Core/Commands/Command.h"
#include "Core/Emotes/Emotes.h"
#include "Core/Helper.h"
#include "Domain/Beatmap/Service/RosuService.h"
#include "Domain/Osu/Service/OsuService.h"

namespace Commands {
    inline dpp::embed create_recent_embed(
        const nlohmann::json& user,
        const nlohmann::json& score,
        const std::string& mode,
        const int page,
        const int page_count,
        const std::string& platform
    ) {
        const std::string id = user.at("id").dump();
        const std::string country = user.at("country").at("code");

        const nlohmann::json& map = score.at("beatmap");
        const nlohmann::json& set = score.at("beatmapset");
        const std::string artist = set.at("artist");
        const std::string title = set.at("title");
        const std::string version = map.at("version");
        const bool passed = score.at("passed");
        std::string rank = score.at("rank");
        if (!passed) {
            rank = "F";
        }
        const double accuracy = score.at("accuracy").get<double>() * 100;
        const int combo = score.at("max_combo");
        const nlohmann::json& statistics = score.at("statistics");
        const int misses = RosuService::get_count(statistics, "miss");

        std::string mods;
        for (const nlohmann::json& mod : score.at("mods")) {
            mods += mod.at("acronym").get<std::string>();
        }
        std::string mods_text = mods;
        if (mods_text.empty()) {
            mods_text = "NM";
        }

        double stars = map.at("difficulty_rating");
        double cs = map.at("cs");
        double ar = map.at("ar");
        double od = map.at("accuracy");
        double hp = map.at("drain");
        double length = map.at("hit_length");
        double bpm = map.at("bpm");
        const std::string map_id = map.at("id").dump();
        const std::string checksum = map.at("checksum");
        const RosuService::Attributes attributes = RosuService::get_attributes(map_id, checksum, mods);
        const RosuService::FcAttributes fc = RosuService::get_fc_attributes(map_id, checksum, mode, mods, statistics);
        if (fc.max_combo > 0) {
            stars = fc.stars;
        }
        if (!attributes.pp.empty()) {
            cs = attributes.cs;
            ar = attributes.ar;
            od = attributes.od;
            hp = attributes.hp;
            length = length / attributes.clock_rate;
            bpm = bpm * attributes.clock_rate;
        }

        int hit_count = 0;
        for (const std::string name : {"perfect", "great", "good", "ok", "meh", "miss"}) {
            hit_count += RosuService::get_count(statistics, name);
        }

        int passed_objects = 0;
        if (rank == "F") {
            passed_objects = hit_count;
        }

        double pp = 0;
        if (score.at("pp").is_null()) {
            pp = RosuService::get_play_pp(map_id, checksum, mode, mods, statistics, combo, passed_objects);
        } else {
            pp = score.at("pp");
        }

        nlohmann::json total_score = score.at("total_score");
        if (!RosuService::is_lazer(mods)) {
            total_score = score.at("legacy_total_score");
        }

        std::string grade = get_grade_emote(rank, platform);
        if (rank == "F") {
            const int circles = map.at("count_circles");
            const int sliders = map.at("count_sliders");
            const int spinners = map.at("count_spinners");
            const int object_count = circles + sliders + spinners;
            grade += " @" + std::to_string(hit_count * 100 / object_count) + "%";
        }

        std::string text;
        text += grade + " +" + mods_text;
        text += " \u2022 " + format_number(total_score);
        text += " \u2022 " + std::format("{:.2f}%", accuracy);
        text += " \u2022 " + format_code(format_time_ago(score.at("ended_at"))) + "\n";
        text += "**" + std::format("{:.2f}", pp) + "**/" + std::format("{:.2f}PP", fc.pp);
        text += " \u2022 **" + std::to_string(combo) + "x**/" + std::to_string(fc.max_combo) + "x";
        text += " \u2022 " + std::to_string(misses) + " " + Emotes::get(platform, "hit_miss") + "\n";

        std::string map_stats = "CS: " + format_decimal(cs);
        map_stats += " AR: " + format_decimal(ar);
        map_stats += " OD: " + format_decimal(od);
        map_stats += " HP: " + format_decimal(hp);

        text += format_code(format_length(length)) + " \u2022 " + format_code(map_stats);
        text += " \u2022 " + Emotes::get(platform, "map_bpm") + " " + format_decimal(bpm);

        std::string embed_title = artist + " - " + title + " [" + version + "]";
        embed_title += " [" + std::format("{:.2f}", stars) + "\u2605]";

        const std::string creator = set.at("creator");
        const std::string map_status = set.at("status");
        const std::string creator_avatar = "https://a.ppy.sh/" + set.at("user_id").dump();

        std::string footer = "Mapset by " + creator + " \u2022 " + capitalize(map_status);
        footer += " \u2022 Page " + std::to_string(page + 1) + "/" + std::to_string(page_count);
        const std::string profile_url = "https://osu.ppy.sh/users/" + id + "/" + mode;
        const std::string flag_url = "https://assets.ppy.sh/old-flags/" + country + ".png";

        dpp::embed embed = create_embed();
        embed.set_author(format_user_header(user), profile_url, flag_url);
        embed.set_title(embed_title);
        embed.set_url("https://osu.ppy.sh/beatmaps/" + map.at("id").dump());
        embed.set_description(text);
        embed.set_footer(dpp::embed_footer().set_text(footer).set_icon(creator_avatar));
        return embed;
    }

    inline void reply_recent(const Context& context, std::string username, std::string mode) {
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

        const nlohmann::json scores = OsuService::get_recent_scores(user.at("id").dump(), mode);
        if (scores.empty()) {
            context.reply(create_embed().set_description("No recent plays found."));
            return;
        }

        Pagination::Pages pages;
        pages.count = scores.size();
        pages.current = 0;
        pages.user_id = context.user_id;

        const std::string platform = context.platform;
        const int page_count = pages.count;
        pages.create = [user, scores, mode, page_count, platform](const int page) {
            return create_recent_embed(user, scores[page], mode, page, page_count, platform);
        };

        if (pages.count == 1) {
            context.reply(pages.create(0));
        } else {
            context.reply_pages(pages);
        }
    }

    inline const Command Recent = {
        .name = "recent",
        .aliases = {"rs"},
        .description = "Show the recent plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_recent(context, context.options.at("username"), "");
        }
    };

    inline const Command RecentTaiko = {
        .name = "recentt",
        .aliases = {"rst"},
        .description = "Show the recent taiko plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_recent(context, context.options.at("username"), "taiko");
        }
    };

    inline const Command RecentCtb = {
        .name = "recentc",
        .aliases = {"rsc"},
        .description = "Show the recent ctb plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_recent(context, context.options.at("username"), "fruits");
        }
    };

    inline const Command RecentMania = {
        .name = "recentm",
        .aliases = {"rsm"},
        .description = "Show the recent mania plays of a user",
        .group = Group::Osu,
        .options = {
            {"username", "osu! username or mention of a linked user, leave empty for your own", false}
        },
        .execute = [](const Context& context) {
            reply_recent(context, context.options.at("username"), "mania");
        }
    };
}