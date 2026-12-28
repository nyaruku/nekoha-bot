#pragma once
#include <stdexcept>
#include <string>
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

namespace osu {
    inline constexpr const char* TOKEN_URL = "https://osu.ppy.sh/oauth/token";
    inline constexpr const char* API_URL = "https://osu.ppy.sh/api/v2";
    inline constexpr const char* OSU_FILE_URL = "https://osu.ppy.sh/osu/";
    inline constexpr int TIMEOUT_MS = 10000;
    inline constexpr const char* SCORE_API_VERSION = "20261228";

    inline std::string token;

    inline void check_response(const cpr::Response& response) {
        if (response.status_code != 200) {
            const std::string status = std::to_string(response.status_code);
            throw std::runtime_error("osu! API request failed, " + status + " " + response.error.message);
        }
    }

    inline void refresh_token(const std::string& client_id, const std::string& client_secret) {
        const cpr::Response response = cpr::Post(
            cpr::Url{TOKEN_URL},
            cpr::Payload{
                {"client_id", client_id},
                {"client_secret", client_secret},
                {"grant_type", "client_credentials"},
                {"scope", "public"}
            },
            cpr::Timeout{TIMEOUT_MS}
        );
        check_response(response);
        token = nlohmann::json::parse(response.text).at("access_token");
    }

    inline cpr::Response get(const std::string& path) {
        return cpr::Get(
            cpr::Url{API_URL + path},
            cpr::Header{
                {"Accept", "application/json"},
                {"Authorization", "Bearer " + token}
            },
            cpr::Timeout{TIMEOUT_MS}
        );
    }

    // newer score format, has CL on stable scores
    inline cpr::Response get_scores(const std::string& path) {
        return cpr::Get(
            cpr::Url{API_URL + path},
            cpr::Header{
                {"Accept", "application/json"},
                {"Authorization", "Bearer " + token},
                {"x-api-version", SCORE_API_VERSION}
            },
            cpr::Timeout{TIMEOUT_MS}
        );
    }

    inline nlohmann::json get_user(const std::string& id_or_username, const std::string& mode) {
        const auto encoded = cpr::util::urlEncode(id_or_username);
        std::string path = "/users/" + std::string(encoded);
        if (!mode.empty()) {
            path += "/" + mode;
        }

        const cpr::Response response = get(path);
        if (response.status_code == 404) {
            return nullptr;
        }
        check_response(response);
        return nlohmann::json::parse(response.text);
    }

    inline nlohmann::json get_most_played(const std::string& user_id) {
        const cpr::Response response = get("/users/" + user_id + "/beatmapsets/most_played?limit=100");
        check_response(response);
        return nlohmann::json::parse(response.text);
    }

    inline nlohmann::json get_best_scores(const std::string& user_id, const std::string& mode) {
        const cpr::Response response = get_scores("/users/" + user_id + "/scores/best?mode=" + mode + "&limit=100");
        check_response(response);
        return nlohmann::json::parse(response.text);
    }

    inline nlohmann::json get_recent_scores(const std::string& user_id, const std::string& mode) {
        const cpr::Response response = get_scores("/users/" + user_id + "/scores/recent?mode=" + mode + "&include_fails=1&limit=100");
        check_response(response);
        return nlohmann::json::parse(response.text);
    }

    inline std::string get_osu_file(const std::string& id) {
        const cpr::Response response = cpr::Get(cpr::Url{OSU_FILE_URL + id}, cpr::Timeout{TIMEOUT_MS});
        if (response.status_code == 404) {
            return "";
        }
        check_response(response);
        return response.text;
    }
}