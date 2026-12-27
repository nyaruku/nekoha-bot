#pragma once
#include <stdexcept>
#include <string>
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

namespace RespektiveService {
    inline constexpr const char* BASE_URL = "https://score.respektive.pw";
    inline constexpr int TIMEOUT_MS = 10000;

    inline nlohmann::json get_score_rank(const std::string& user_id, const std::string& mode) {
        const cpr::Response response = cpr::Get(
            cpr::Url{BASE_URL + std::string("/u/") + user_id},
            cpr::Parameters{{"mode", mode}},
            cpr::Timeout{TIMEOUT_MS}
        );
        if (response.status_code != 200) {
            const std::string status = std::to_string(response.status_code);
            throw std::runtime_error("respektive request failed, " + status + " " + response.error.message);
        }

        const nlohmann::json rank = nlohmann::json::parse(response.text).at(0).at("rank");
        if (rank == 0) {
            return nullptr;
        }
        return rank;
    }
}