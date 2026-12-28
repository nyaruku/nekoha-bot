#pragma once
#include <chrono>
#include <string>
#include <osu.h>
#include "Core/Cache/Cache.h"
#include "Env.h"

namespace OsuService {
    inline constexpr std::chrono::hours USER_CACHE_TIME{1};
    inline constexpr std::chrono::seconds RECENT_CACHE_TIME{15};

    inline void refresh_token() {
        osu::refresh_token(Env::OSU_API_CLIENT_ID, Env::OSU_API_CLIENT_SECRET);
    }

    inline nlohmann::json find_user(const std::string& id_or_username, const std::string& mode) {
        const std::string key = "/users/" + id_or_username + "/" + mode;
        nlohmann::json user = Cache::get(key);
        if (user.is_null()) {
            user = osu::get_user(id_or_username, mode);
            if (!user.is_null()) {
                Cache::set(key, user, USER_CACHE_TIME);
            }
        }
        return user;
    }

    inline nlohmann::json find_user_by_id(const int id, const std::string& mode) {
        return find_user(std::to_string(id), mode);
    }

    inline nlohmann::json find_user_by_username(const std::string& username, const std::string& mode) {
        return find_user("@" + username, mode);
    }

    inline nlohmann::json get_most_played(const std::string& user_id) {
        const std::string key = "/users/" + user_id + "/beatmapsets/most_played";
        nlohmann::json most_played = Cache::get(key);
        if (most_played.is_null()) {
            most_played = osu::get_most_played(user_id);
            Cache::set(key, most_played, USER_CACHE_TIME);
        }
        return most_played;
    }

    inline nlohmann::json get_best_scores(const std::string& user_id, const std::string& mode) {
        const std::string key = "/users/" + user_id + "/scores/best/" + mode + "/v2";
        nlohmann::json scores = Cache::get(key);
        if (scores.is_null()) {
            scores = osu::get_best_scores(user_id, mode);
            Cache::set(key, scores, USER_CACHE_TIME);
        }
        return scores;
    }

    inline nlohmann::json get_recent_scores(const std::string& user_id, const std::string& mode) {
        const std::string key = "/users/" + user_id + "/scores/recent/" + mode + "/v2";
        nlohmann::json scores = Cache::get(key);
        if (scores.is_null()) {
            scores = osu::get_recent_scores(user_id, mode);
            Cache::set(key, scores, RECENT_CACHE_TIME);
        }
        return scores;
    }

    inline std::string get_osu_file(const std::string& id) {
        return osu::get_osu_file(id);
    }
}