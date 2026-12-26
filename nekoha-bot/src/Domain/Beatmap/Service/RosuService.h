#pragma once
#include <chrono>
#include <map>
#include <string>
#include <vector>
#include "Core/Cache/Cache.h"
#include "NekohaService.h"
#include "Domain/Osu/Service/OsuService.h"

extern "C" {
    #include <rosu_pp.h>
}

namespace RosuService {
    inline constexpr std::chrono::days CACHE_TIME{30};
    inline const std::vector<int> ACCURACIES = {95, 98, 99, 100};

    inline std::map<int, double> calculate(const std::string& osu_file) {
        std::map<int, double> results;
        if (osu_file.empty()) {
            return results;
        }

        const auto* bytes = reinterpret_cast<const uint8_t*>(osu_file.data());
        rosu_pp_BeatmapHandle* map = nullptr;
        if (rosu_pp_beatmap_from_bytes(bytes, osu_file.size(), &map) != rosu_pp_FfiResult_Ok) {
            return results;
        }

        rosu_pp_DifficultyHandle* calculator = rosu_pp_difficulty_new();
        rosu_pp_DifficultyAttributes difficulty;
        const auto status = rosu_pp_difficulty_checked_calculate(calculator, map, &difficulty);
        rosu_pp_difficulty_free(calculator);
        rosu_pp_beatmap_free(map);
        if (status != rosu_pp_FfiResult_Ok) {
            return results;
        }

        for (const int accuracy : ACCURACIES) {
            rosu_pp_PerformanceHandle* performance = rosu_pp_performance_new_from_diff_attrs(&difficulty);
            rosu_pp_PerformanceAttributes attributes;
            rosu_pp_performance_accuracy(performance, accuracy);
            if (rosu_pp_performance_calculate(performance, &attributes) == rosu_pp_FfiResult_Ok) {
                results[accuracy] = attributes.pp;
            }
        }
        return results;
    }

    inline std::map<int, double> get_pp(const std::string& id, const std::string& checksum) {
        const std::string key = "pp/" + checksum;
        const nlohmann::json cached = Cache::get(key);
        if (!cached.is_null()) {
            return cached.get<std::map<int, double>>();
        }

        std::string osu_file = NekohaService::get_osu_file(id);
        if (osu_file.empty()) {
            osu_file = OsuService::get_osu_file(id);
        }

        const std::map<int, double> results = calculate(osu_file);
        if (!results.empty()) {
            Cache::set(key, results, CACHE_TIME);
        }
        return results;
    }
}