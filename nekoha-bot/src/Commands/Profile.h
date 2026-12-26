#pragma once
#include <format>
#include <regex>
#include <string>
#include "Core/Commands/Command.h"
#include "Core/Emotes/Emotes.h"
#include "Domain/Osu/Service/OsuService.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline std::string format_number(const nlohmann::json& number) {
        if (number.is_null()) {
            return "-";
        }

        std::string text = number.dump();
        for (int i = text.size() - 3; i > 0; i -= 3) {
            text.insert(i, ",");
        }
        return text;
    }

    inline std::string format_rank(const nlohmann::json& rank) {
        if (rank.is_null()) {
            return "-";
        }
        return "#" + format_number(rank);
    }

    inline std::string format_grades(const nlohmann::json& grades, const std::string& platform) {
        std::string text;
        for (const std::string grade : {"ssh", "ss", "sh", "s", "a"}) {
            text += Emotes::get(platform, "grade_" + grade) + " " + format_number(grades.at(grade)) + " ";
        }
        return text;
    }

    inline std::string format_peak_rank(const nlohmann::json& peak) {
        if (peak.is_null()) {
            return "-";
        }
        const std::string date = peak.at("updated_at");
        return format_rank(peak.at("rank")) + " (" + date.substr(0, 7) + ")";
    }

    inline dpp::embed create_profile_embed(
        const nlohmann::json& user,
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
        embed.set_description(Emotes::get(platform, "mode_" + mode) + " " + mode);
        embed.set_thumbnail("https://a.ppy.sh/" + id);
        embed.add_field("Peak rank", format_peak_rank(user.at("rank_highest")), true);
        embed.add_field("Accuracy", std::format("{:.2f}%", accuracy * 100), true);
        embed.add_field("Level", std::format("{}.{:02}", level, level_progress), true);
        embed.add_field("Total score", format_number(statistics.at("total_score")), true);
        embed.add_field("Ranked score", format_number(statistics.at("ranked_score")), true);
        embed.add_field("Max combo", format_number(statistics.at("maximum_combo")), true);
        embed.add_field("Total hits", format_number(statistics.at("total_hits")), true);
        embed.add_field("Hits per play", std::format("{:.2f}", hits_per_play), true);
        embed.add_field("First places", format_number(user.at("scores_first_count")), true);
        embed.add_field("Medals", format_number(user.at("user_achievements").size()), true);
        embed.add_field("Badges", format_number(user.at("badges").size()), true);
        embed.add_field("Followers", format_number(user.at("follower_count")), true);
        embed.add_field("Play count / time", format_number(play_count) + " / " + format_number(play_hours) + "h", true);
        embed.add_field("Replays watched", format_number(statistics.at("replays_watched_by_others")), true);
        embed.add_field("Joined", join_date.substr(0, 10), true);
        embed.add_field("Grades", format_grades(statistics.at("grade_counts"), platform));
        return embed;
    }

    inline void reply_profile(const Context& context, std::string username, std::string mode) {
        static const std::regex mention_pattern(R"(<@!?(\d+)>)");
        std::smatch mention;

        if (username.empty()) {
            username = UserRepository::find(context.platform, context.user_id).osu_username;
        } else if (std::regex_match(username, mention, mention_pattern)) {
            const std::string user_id = mention[1];
            username = UserRepository::find(context.platform, user_id).osu_username;
        }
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
        context.reply(create_profile_embed(user, mode, context.platform));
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