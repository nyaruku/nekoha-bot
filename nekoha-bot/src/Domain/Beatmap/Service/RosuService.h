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
    struct Attributes {
        double stars = 0;
        double cs = 0;
        double ar = 0;
        double od = 0;
        double hp = 0;
        double clock_rate = 1;
        std::map<int, double> pp;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Attributes, stars, cs, ar, od, hp, clock_rate, pp)

    struct FcAttributes {
        double stars = 0;
        int max_combo = 0;
        double pp = 0;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(FcAttributes, stars, max_combo, pp)

    inline constexpr std::chrono::days CACHE_TIME{30};
    inline const std::vector<int> ACCURACIES = {95, 98, 99, 100};

    inline std::string clean_mods(const std::string& text) {
        rosu_pp_ModsHandle* parsed = nullptr;
        if (rosu_pp_mods_from_acronym(text.c_str(), &parsed) != rosu_pp_FfiResult_Ok) {
            return "";
        }
        const uint32_t bits = rosu_pp_mods_to_bits(parsed);
        rosu_pp_mods_free(parsed);

        rosu_pp_ModsHandle* known = rosu_pp_mods_from_bits(bits);
        char* acronyms = rosu_pp_mods_to_string(known);
        const std::string mods = acronyms;
        rosu_pp_mods_free_string(acronyms);
        rosu_pp_mods_free(known);
        if (mods == "NM") {
            return "";
        }
        return mods;
    }

    inline Attributes calculate(const std::string& osu_file, const std::string& mods) {
        Attributes attributes;
        if (osu_file.empty()) {
            return attributes;
        }

        const auto* bytes = reinterpret_cast<const uint8_t*>(osu_file.data());
        rosu_pp_BeatmapHandle* map = nullptr;
        if (rosu_pp_beatmap_from_bytes(bytes, osu_file.size(), &map) != rosu_pp_FfiResult_Ok) {
            return attributes;
        }
        rosu_pp_ModsHandle* mods_handle = nullptr;
        if (rosu_pp_mods_from_acronym(mods.c_str(), &mods_handle) != rosu_pp_FfiResult_Ok) {
            rosu_pp_beatmap_free(map);
            return attributes;
        }

        rosu_pp_DifficultyHandle* calculator = rosu_pp_difficulty_new();
        rosu_pp_difficulty_mods(calculator, mods_handle);
        rosu_pp_DifficultyAttributes difficulty;
        const auto status = rosu_pp_difficulty_checked_calculate(calculator, map, &difficulty);
        rosu_pp_difficulty_free(calculator);

        rosu_pp_BeatmapAttributesBuilderHandle* builder = rosu_pp_beatmap_attrs_builder_new();
        rosu_pp_beatmap_attrs_builder_map(builder, map);
        rosu_pp_beatmap_attrs_builder_mods(builder, mods_handle);
        rosu_pp_BeatmapAttributesHandle* map_attributes = rosu_pp_beatmap_attrs_builder_build(builder);
        rosu_pp_beatmap_free(map);
        if (status != rosu_pp_FfiResult_Ok || map_attributes == nullptr) {
            rosu_pp_beatmap_attrs_free(map_attributes);
            rosu_pp_mods_free(mods_handle);
            return attributes;
        }

        rosu_pp_AdjustedBeatmapAttributes adjusted;
        rosu_pp_beatmap_attrs_apply_clock_rate(map_attributes, &adjusted);
        attributes.stars = difficulty.stars;
        attributes.cs = adjusted.cs;
        attributes.ar = adjusted.ar;
        attributes.od = adjusted.od;
        attributes.hp = adjusted.hp;
        attributes.clock_rate = rosu_pp_beatmap_attrs_clock_rate(map_attributes);
        rosu_pp_beatmap_attrs_free(map_attributes);

        for (const int accuracy : ACCURACIES) {
            rosu_pp_PerformanceHandle* performance = rosu_pp_performance_new_from_diff_attrs(&difficulty);
            rosu_pp_performance_mods(performance, mods_handle);
            rosu_pp_performance_accuracy(performance, accuracy);
            rosu_pp_PerformanceAttributes result;
            if (rosu_pp_performance_calculate(performance, &result) == rosu_pp_FfiResult_Ok) {
                attributes.pp[accuracy] = result.pp;
            }
        }
        rosu_pp_mods_free(mods_handle);
        return attributes;
    }

    inline int get_count(const nlohmann::json& statistics, const std::string& name) {
        if (!statistics.contains(name) || statistics.at(name).is_null()) {
            return 0;
        }
        return statistics.at(name);
    }

    inline bool is_lazer(const std::string& mods) {
        return mods.find("CL") == std::string::npos;
    }

    inline rosu_pp_GameMode get_mode(const std::string& mode) {
        if (mode == "taiko") {
            return rosu_pp_GameMode_Taiko;
        }
        if (mode == "fruits") {
            return rosu_pp_GameMode_Catch;
        }
        if (mode == "mania") {
            return rosu_pp_GameMode_Mania;
        }
        return rosu_pp_GameMode_Osu;
    }

    inline FcAttributes calculate_fc(
        const std::string& osu_file,
        const std::string& mode,
        const std::string& mods,
        const nlohmann::json& statistics
    ) {
        FcAttributes attributes;
        if (osu_file.empty()) {
            return attributes;
        }

        const auto* bytes = reinterpret_cast<const uint8_t*>(osu_file.data());
        rosu_pp_BeatmapHandle* map = nullptr;
        if (rosu_pp_beatmap_from_bytes(bytes, osu_file.size(), &map) != rosu_pp_FfiResult_Ok) {
            return attributes;
        }
        rosu_pp_ModsHandle* mods_handle = nullptr;
        if (rosu_pp_mods_from_acronym(mods.c_str(), &mods_handle) != rosu_pp_FfiResult_Ok) {
            rosu_pp_beatmap_free(map);
            return attributes;
        }
        if (rosu_pp_beatmap_convert(map, get_mode(mode), mods_handle) != rosu_pp_FfiResult_Ok) {
            rosu_pp_mods_free(mods_handle);
            rosu_pp_beatmap_free(map);
            return attributes;
        }

        rosu_pp_DifficultyHandle* calculator = rosu_pp_difficulty_new();
        rosu_pp_difficulty_mods(calculator, mods_handle);
        rosu_pp_DifficultyAttributes difficulty;
        const auto status = rosu_pp_difficulty_checked_calculate(calculator, map, &difficulty);
        rosu_pp_difficulty_free(calculator);
        rosu_pp_beatmap_free(map);
        if (status != rosu_pp_FfiResult_Ok) {
            rosu_pp_mods_free(mods_handle);
            return attributes;
        }

        // misses and the rest of the map get filled up as 300s
        rosu_pp_PerformanceHandle* performance = rosu_pp_performance_new_from_diff_attrs(&difficulty);
        rosu_pp_performance_mods(performance, mods_handle);
        rosu_pp_performance_lazer(performance, is_lazer(mods));
        if (mode == "fruits") {
            rosu_pp_performance_n_katu(performance, get_count(statistics, "small_tick_miss"));
            rosu_pp_performance_n100(performance, get_count(statistics, "large_tick_hit"));
            rosu_pp_performance_n50(performance, get_count(statistics, "small_tick_hit"));
        } else {
            rosu_pp_performance_n_katu(performance, get_count(statistics, "good"));
            rosu_pp_performance_n100(performance, get_count(statistics, "ok"));
            rosu_pp_performance_n50(performance, get_count(statistics, "meh"));
        }
        rosu_pp_PerformanceAttributes result;
        if (rosu_pp_performance_calculate(performance, &result) == rosu_pp_FfiResult_Ok) {
            attributes.stars = difficulty.stars;
            attributes.max_combo = difficulty.max_combo;
            attributes.pp = result.pp;
        }
        rosu_pp_mods_free(mods_handle);
        return attributes;
    }

    inline double calculate_play_pp(
        const std::string& osu_file,
        const std::string& mode,
        const std::string& mods,
        const nlohmann::json& statistics,
        const int combo,
        const int passed_objects
    ) {
        if (osu_file.empty()) {
            return 0;
        }

        const auto* bytes = reinterpret_cast<const uint8_t*>(osu_file.data());
        rosu_pp_BeatmapHandle* map = nullptr;
        if (rosu_pp_beatmap_from_bytes(bytes, osu_file.size(), &map) != rosu_pp_FfiResult_Ok) {
            return 0;
        }
        rosu_pp_ModsHandle* mods_handle = nullptr;
        if (rosu_pp_mods_from_acronym(mods.c_str(), &mods_handle) != rosu_pp_FfiResult_Ok) {
            rosu_pp_beatmap_free(map);
            return 0;
        }
        if (rosu_pp_beatmap_convert(map, get_mode(mode), mods_handle) != rosu_pp_FfiResult_Ok) {
            rosu_pp_mods_free(mods_handle);
            rosu_pp_beatmap_free(map);
            return 0;
        }

        rosu_pp_PerformanceHandle* performance = rosu_pp_performance_new(map);
        rosu_pp_performance_mods(performance, mods_handle);
        rosu_pp_performance_lazer(performance, is_lazer(mods));
        if (mode == "fruits") {
            const int misses = get_count(statistics, "miss") + get_count(statistics, "large_tick_miss");
            rosu_pp_performance_n300(performance, get_count(statistics, "great"));
            rosu_pp_performance_n_katu(performance, get_count(statistics, "small_tick_miss"));
            rosu_pp_performance_n100(performance, get_count(statistics, "large_tick_hit"));
            rosu_pp_performance_n50(performance, get_count(statistics, "small_tick_hit"));
            rosu_pp_performance_misses(performance, misses);
        } else {
            rosu_pp_performance_n_geki(performance, get_count(statistics, "perfect"));
            rosu_pp_performance_n300(performance, get_count(statistics, "great"));
            rosu_pp_performance_n_katu(performance, get_count(statistics, "good"));
            rosu_pp_performance_n100(performance, get_count(statistics, "ok"));
            rosu_pp_performance_n50(performance, get_count(statistics, "meh"));
            rosu_pp_performance_misses(performance, get_count(statistics, "miss"));
        }
        rosu_pp_performance_combo(performance, combo);
        if (passed_objects > 0) {
            rosu_pp_performance_passed_objects(performance, passed_objects);
        }

        double pp = 0;
        rosu_pp_PerformanceAttributes result;
        if (rosu_pp_performance_calculate(performance, &result) == rosu_pp_FfiResult_Ok) {
            pp = result.pp;
        }
        rosu_pp_mods_free(mods_handle);
        rosu_pp_beatmap_free(map);
        return pp;
    }

    inline std::string get_osu_file(const std::string& id) {
        std::string osu_file = NekohaService::get_osu_file(id);
        if (osu_file.empty()) {
            osu_file = OsuService::get_osu_file(id);
        }
        return osu_file;
    }

    inline FcAttributes get_fc_attributes(
        const std::string& id,
        const std::string& checksum,
        const std::string& mode,
        const std::string& mods,
        const nlohmann::json& statistics
    ) {
        std::string key = "rosu_fc/" + checksum + "/" + mode + "/" + mods;
        key += "/" + statistics.dump();
        const nlohmann::json cached = Cache::get(key);
        if (!cached.is_null()) {
            return cached.get<FcAttributes>();
        }

        const FcAttributes attributes = calculate_fc(get_osu_file(id), mode, mods, statistics);
        if (attributes.max_combo > 0) {
            Cache::set(key, attributes, CACHE_TIME);
        }
        return attributes;
    }

    inline double get_play_pp(
        const std::string& id,
        const std::string& checksum,
        const std::string& mode,
        const std::string& mods,
        const nlohmann::json& statistics,
        const int combo,
        const int passed_objects
    ) {
        std::string key = "rosu_play/" + checksum + "/" + mode + "/" + mods + "/" + statistics.dump();
        key += "/" + std::to_string(combo) + "/" + std::to_string(passed_objects);
        const nlohmann::json cached = Cache::get(key);
        if (!cached.is_null()) {
            return cached;
        }

        const double pp = calculate_play_pp(get_osu_file(id), mode, mods, statistics, combo, passed_objects);
        if (pp > 0) {
            Cache::set(key, pp, CACHE_TIME);
        }
        return pp;
    }

    inline Attributes get_attributes(const std::string& id, const std::string& checksum, const std::string& mods) {
        const std::string key = "rosu/" + checksum + "/" + mods;
        const nlohmann::json cached = Cache::get(key);
        if (!cached.is_null()) {
            return cached.get<Attributes>();
        }

        const Attributes attributes = calculate(get_osu_file(id), mods);
        if (!attributes.pp.empty()) {
            Cache::set(key, attributes, CACHE_TIME);
        }
        return attributes;
    }
}