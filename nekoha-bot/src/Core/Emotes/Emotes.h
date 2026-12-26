#pragma once
#include <exception>
#include <filesystem>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
#include <cpr/cpr.h>
#include <dpp/dpp.h>
#include <nlohmann/json.hpp>
#include "Core/Logging/Logger.h"
#include "Env.h"

namespace Emotes {
    inline constexpr const char* FOLDER = "emotes";
    inline constexpr const char* FLUXER_API_URL = "https://fluxer.com/api/v1";
    inline constexpr int TIMEOUT_MS = 30000;

    inline std::mutex mutex;
    inline std::map<std::string, std::string> mentions;

    inline std::string get(const std::string& platform, const std::string& name) {
        std::lock_guard lock(mutex);
        const auto mention = mentions.find(platform + "/" + name);
        if (mention == mentions.end()) {
            return name;
        }
        return mention->second;
    }

    inline void save(const std::string& platform, const std::string& name, const std::string& id) {
        std::lock_guard lock(mutex);
        mentions[platform + "/" + name] = "<:" + name + ":" + id + ">";
    }

    inline std::vector<std::filesystem::path> get_missing(const std::string& platform) {
        std::lock_guard lock(mutex);
        std::vector<std::filesystem::path> missing;
        for (const auto& file : std::filesystem::directory_iterator(FOLDER)) {
            if (!mentions.contains(platform + "/" + file.path().stem().string())) {
                missing.push_back(file.path());
            }
        }
        return missing;
    }

    inline void upload_discord(dpp::cluster& cluster, const std::filesystem::path& path) {
        dpp::emoji emoji(path.stem().string());
        emoji.load_image(dpp::utility::read_file(path.string()), dpp::i_png);

        cluster.application_emoji_create(emoji, [](const dpp::confirmation_callback_t& event) {
            if (event.is_error()) {
                Logger::log(Logger::Category::Error, "Discord emote failed: " + event.get_error().message);
                return;
            }
            const dpp::emoji created = event.get<dpp::emoji>();
            save("discord", created.name, created.id.str());
            Logger::log(Logger::Category::Discord, "Uploaded emote " + created.name);
        });
    }

    inline void sync_discord(dpp::cluster& cluster) {
        cluster.application_emojis_get([&cluster](const dpp::confirmation_callback_t& event) {
            if (event.is_error()) {
                Logger::log(Logger::Category::Error, "Discord emotes: " + event.get_error().message);
                return;
            }
            const dpp::emoji_map existing = event.get<dpp::emoji_map>();
            for (const auto& [id, emoji] : existing) {
                save("discord", emoji.name, id.str());
            }
            for (const std::filesystem::path& path : get_missing("discord")) {
                upload_discord(cluster, path);
            }
        });
    }

    inline nlohmann::json parse_response(const cpr::Response& response) {
        if (response.status_code != 200) {
            const std::string status = std::to_string(response.status_code);
            throw std::runtime_error(status + " " + response.error.message + response.text);
        }
        return nlohmann::json::parse(response.text);
    }

    inline void upload_fluxer(const std::string& url, const cpr::Header& header) {
        nlohmann::json emotes = nlohmann::json::array();
        for (const std::filesystem::path& path : get_missing("fluxer")) {
            const std::string image = dpp::utility::read_file(path.string());
            const auto* bytes = reinterpret_cast<const unsigned char*>(image.data());

            nlohmann::json emote;
            emote["name"] = path.stem().string();
            emote["image"] = dpp::base64_encode(bytes, image.size());
            emotes.push_back(emote);
        }
        if (emotes.empty()) {
            return;
        }

        const nlohmann::json body = {{"emojis", emotes}};
        const cpr::Response response = cpr::Post(
            cpr::Url{url + "/bulk"},
            header,
            cpr::Body{body.dump()},
            cpr::Timeout{TIMEOUT_MS}
        );
        const nlohmann::json result = parse_response(response);
        for (const nlohmann::json& emote : result.at("success")) {
            const std::string name = emote.at("name");
            save("fluxer", name, emote.at("id"));
            Logger::log(Logger::Category::Fluxer, "Uploaded emote " + name);
        }
        for (const nlohmann::json& emote : result.at("failed")) {
            Logger::log(Logger::Category::Error, "Fluxer emote failed: " + emote.dump());
        }
    }

    inline void sync_fluxer() {
        const std::string url = std::string(FLUXER_API_URL) + "/guilds/" + Env::FLUXER_EMOTE_GUILD_ID + "/emojis";
        const cpr::Header header = {
            {"Authorization", "Bot " + Env::FLUXER_BOT_TOKEN},
            {"Content-Type", "application/json"}
        };

        try {
            const cpr::Response response = cpr::Get(cpr::Url{url}, header, cpr::Timeout{TIMEOUT_MS});
            for (const nlohmann::json& emote : parse_response(response)) {
                save("fluxer", emote.at("name"), emote.at("id"));
            }
            upload_fluxer(url, header);
        } catch (const std::exception& e) {
            Logger::log(Logger::Category::Error, "Fluxer emotes: " + std::string(e.what()));
        }
    }
}