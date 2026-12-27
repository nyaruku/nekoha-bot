#pragma once
#include <format>
#include <string>
#include "Core/Commands/Command.h"
#include "Core/Helper.h"
#include "Core/Emotes/Emotes.h"
#include "Domain/Osu/Service/OsuService.h"
#include "Domain/Osu/Service/RespektiveService.h"

namespace Commands {
    inline dpp::embed create_profile_embed(
        const nlohmann::json& user,
        const nlohmann::json& score_rank,
        const std::string& mode,
        const std::string& platform
    ) {
        const std::string id = user.at("id").dump();
        const std::string username = user.at("username");
        const std::string country = user.at("country").at("code");
        const std::string join_date = user.at("join_date");

        const nlohmann::json& statistics = user.at("statistics");
        const double pp = statistics.at("pp");
        const double accuracy = statistics.at("accuracy");
        const double total_hits = statistics.at("total_hits");
        const int play_count = statistics.at("play_count");
        const int play_hours = statistics.at("play_time").get<int>() / 3600;
        const int level = statistics.at("level").at("current");
        const int level_progress = statistics.at("level").at("progress");

        const nlohmann::json& grades = statistics.at("grade_counts");
        const int total_ss = grades.at("ss").get<int>() + grades.at("ssh").get<int>();
        const int total_s = grades.at("s").get<int>() + grades.at("sh").get<int>();

        double hits_per_play = 0;
        if (play_count > 0) {
            hits_per_play = total_hits / play_count;
        }

        std::string header = username + ": " + std::format("{:.2f}pp", pp);
        header += " (" + format_rank(statistics.at("global_rank"));
        header += " " + country + " " + format_rank(statistics.at("country_rank")) + ")";

        const std::string profile_url = "https://osu.ppy.sh/users/" + id + "/" + mode;
        const std::string flag_url = "https://assets.ppy.sh/old-flags/" + country + ".png";
        dpp::embed embed = create_embed();
        embed.set_author(header, profile_url, flag_url);

        const std::string mode_emote = Emotes::get(platform, "mode_" + mode);
        std::string mode_name = mode;
        if (mode == "osu") {
            mode_name = "std";
        } else if (mode == "fruits") {
            mode_name = "ctb";
        }
        const std::string description = mode_emote + " **__osu! " + mode_name + " stats:__**";
        embed.set_description(description);

        const std::string avatar_url = "https://a.ppy.sh/" + id;
        embed.set_thumbnail(avatar_url);

        const std::string peak_rank = format_peak_rank(user.at("rank_highest"));
        const std::string level_text = std::format("{}.{:02}", level, level_progress);
        const std::string accuracy_text = std::format("{:.2f}%", accuracy * 100);
        embed.add_field("Peak rank", peak_rank, true);
        embed.add_field("Level", level_text, true);
        embed.add_field("Accuracy", accuracy_text, true);

        const std::string total_score = format_number(statistics.at("total_score"));
        const std::string ranked_score = format_number(statistics.at("ranked_score"));
        const std::string score_rank_text = format_rank(score_rank);
        embed.add_field("Total score", total_score, true);
        embed.add_field("Ranked score", ranked_score, true);
        embed.add_field("Score rank", score_rank_text, true);

        const std::string total_hits_text = format_number(statistics.at("total_hits"));
        const std::string hits_per_play_text = std::format("{:.2f}", hits_per_play);
        const std::string max_combo = format_number(statistics.at("maximum_combo"));
        embed.add_field("Total hits", total_hits_text, true);
        embed.add_field("Hits per play", hits_per_play_text, true);
        embed.add_field("Max combo", max_combo, true);

        const std::string first_places = format_number(user.at("scores_first_count"));
        const std::string medals = format_number(user.at("user_achievements").size());
        const std::string badges = format_number(user.at("badges").size());
        embed.add_field("First places", first_places, true);
        embed.add_field("Medals", medals, true);
        embed.add_field("Badges", badges, true);

        std::string combined_grades;
        combined_grades += Emotes::get(platform, "grade_ss") + " " + format_number(total_ss) + "\n";
        combined_grades += Emotes::get(platform, "grade_s") + " " + format_number(total_s);
        embed.add_field("Combined grades", combined_grades);

        const std::string grade_text = format_grades(grades, platform);
        embed.add_field("Grades", grade_text);

        const std::string play_text = format_number(play_count) + " / " + format_number(play_hours) + "h";
        const std::string replays_watched = format_number(statistics.at("replays_watched_by_others"));
        const std::string followers = format_number(user.at("follower_count"));
        embed.add_field("Play count / time", play_text, true);
        embed.add_field("Replays watched", replays_watched, true);
        embed.add_field("Followers", followers, true);

        const std::string footer = "Joined osu! " + join_date.substr(0, 10);
        embed.set_footer(dpp::embed_footer().set_text(footer));
        return embed;
    }

    inline void reply_profile(const Context& context, std::string username, std::string mode) {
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
        const nlohmann::json score_rank = RespektiveService::get_score_rank(user.at("id").dump(), mode);
        context.reply(create_profile_embed(user, score_rank, mode, context.platform));
    }

    inline const Command Profile = {
        .name = "profile",
        .description = "Show your linked osu! profile",
        .group = Group::Osu,
        .execute = [](const Context& context) {
            reply_profile(context, "", "");
        }
    };
}