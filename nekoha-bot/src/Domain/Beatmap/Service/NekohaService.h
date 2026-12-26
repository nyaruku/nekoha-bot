#pragma once
#include <stdexcept>
#include <string>
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

namespace NekohaService {
    // inline constexpr const char* BASE_URL = "https://mirror.nekoha.moe/api";
    inline constexpr const char* BASE_URL = "http://127.0.0.1:30727/api";
    inline constexpr const char* PUBLIC_URL = "https://mirror.nekoha.moe";
    inline constexpr int TIMEOUT_MS = 10000;

    inline std::string get(const std::string& path) {
        const cpr::Response response = cpr::Get(cpr::Url{BASE_URL + path}, cpr::Timeout{TIMEOUT_MS});
        if (response.status_code == 404) {
            return "";
        }
        if (response.status_code != 200) {
            const std::string status = std::to_string(response.status_code);
            throw std::runtime_error("Mirror request failed, " + status + " " + response.error.message);
        }
        return response.text;
    }

    inline nlohmann::json get_json(const std::string& path) {
        const std::string text = get(path);
        if (text.empty()) {
            return nullptr;
        }
        return nlohmann::json::parse(text);
    }

    inline nlohmann::json get_beatmap(const std::string& id) {
        return get_json("/beatmaps/" + id);
    }

    inline nlohmann::json get_beatmapset(const std::string& id) {
        return get_json("/beatmapsets/" + id);
    }

    inline std::string get_osu_file(const std::string& id) {
        return get("/osu/" + id);
    }
}