#pragma once
#include <format>
#include <map>
#include <string>
#include <nlohmann/json.hpp>
#include "Core/Emotes/Emotes.h"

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
}