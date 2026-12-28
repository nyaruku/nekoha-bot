#pragma once
#include <cctype>
#include <ctime>
#include <format>
#include <iomanip>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <nlohmann/json.hpp>
#include "Core/Commands/Command.h"
#include "Core/Emotes/Emotes.h"
#include "Domain/User/Repository/UserRepository.h"

namespace Commands {
    inline std::string get_osu_username(const Context& context, const std::string& input) {
        static const std::regex mention_pattern(R"(<@!?(\d+)>)");
        std::smatch mention;

        if (input.empty()) {
            return UserRepository::find(context.platform, context.user_id).osu_username;
        }
        if (std::regex_match(input, mention, mention_pattern)) {
            const std::string user_id = mention[1];
            return UserRepository::find(context.platform, user_id).osu_username;
        }
        return input;
    }

    inline std::string capitalize(std::string text) {
        if (!text.empty()) {
            text[0] = std::toupper(text[0]);
        }
        return text;
    }

    inline std::string get_message_text(const nlohmann::json& message) {
        if (!message.is_object()) {
            return "";
        }

        std::string text = message.value("content", "");
        for (const nlohmann::json& embed : message.value("embeds", nlohmann::json::array())) {
            text += " " + embed.value("url", "");
        }
        return text;
    }

    inline time_t parse_time(const std::string& text) {
        std::tm time = {};
        std::istringstream stream(text);
        stream >> std::get_time(&time, "%Y-%m-%dT%H:%M:%S");
        return timegm(&time);
    }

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

    inline std::string format_user_header(const nlohmann::json& user) {
        const std::string username = user.at("username");
        const std::string country = user.at("country").at("code");
        const nlohmann::json& statistics = user.at("statistics");
        const double pp = statistics.at("pp");

        std::string header = username + ": " + std::format("{:.2f}pp", pp);
        header += " (" + format_rank(statistics.at("global_rank"));
        header += " " + country + " " + format_rank(statistics.at("country_rank")) + ")";
        return header;
    }

    inline std::string format_time_ago(const std::string& date) {
        const time_t seconds = std::time(nullptr) - parse_time(date);
        const time_t minutes = seconds / 60;
        const time_t hours = minutes / 60;
        const time_t days = hours / 24;
        const time_t months = days / 30;
        const time_t years = days / 365;

        if (years > 0) {
            return std::to_string(years) + "y ago";
        }
        if (months > 0) {
            return std::to_string(months) + "mo ago";
        }
        if (days > 0) {
            return std::to_string(days) + "d ago";
        }
        if (hours > 0) {
            return std::to_string(hours) + "h ago";
        }
        return std::to_string(minutes) + "m ago";
    }

    inline std::string format_peak_rank(const nlohmann::json& peak) {
        if (peak.is_null()) {
            return "-";
        }
        const std::string date = peak.at("updated_at");
        return format_rank(peak.at("rank")) + " (" + date.substr(0, 7) + ")";
    }
    inline std::string format_length(const int seconds) {
        return std::format("{}:{:02}", seconds / 60, seconds % 60);
    }

    inline std::string format_pp(const std::map<int, double>& results) {
        if (results.empty()) {
            return "-";
        }

        std::string text;
        for (const auto& [accuracy, pp] : results) {
            text += std::format("{}%: `{:.2f}pp`\n", accuracy, pp);
        }
        return text;
    }

    inline std::string format_decimal(const double value) {
        std::string text = std::format("{:.2f}", value);
        text.erase(text.find_last_not_of('0') + 1);
        if (text.back() == '.') {
            text.pop_back();
        }
        return text;
    }

    inline std::string format_code(const std::string& text) {
        return "`" + text + "`";
    }

    inline std::string get_grade_emote(const std::string& rank, const std::string& platform) {
        if (rank == "F") {
            return "**F**";
        }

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
}