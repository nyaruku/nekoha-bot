#pragma once
#include <chrono>
#include <exception>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include <nlohmann/json.hpp>
#include <ixwebsocket/IXHttpClient.h>
#include <ixwebsocket/IXWebSocket.h>

namespace fluxer {
    struct Message {
        std::string channel_id;
        std::string guild_id;
        std::string author_id;
        std::vector<std::string> member_roles;
        bool author_is_bot;
        std::string content;
        nlohmann::json referenced_message;
    };

    struct Reaction {
        std::string channel_id;
        std::string message_id;
        std::string user_id;
        std::string emoji;
    };

    enum class Opcode {
        Dispatch = 0,
        Heartbeat = 1,
        Identify = 2,
        PresenceUpdate = 3,
        InvalidSession = 9,
        Hello = 10
    };
    
    inline constexpr const char* GATEWAY_URL = "wss://gateway.fluxer.com/?v=1&encoding=json";
    inline constexpr const char* API_URL = "https://fluxer.com/api/v1";
    inline constexpr int HEARTBEAT_SECONDS = 30;
    inline constexpr int HTTP_TIMEOUT_SECONDS = 10;
    inline constexpr std::chrono::seconds RECONNECT_DELAY{10};
    
    inline std::function<void(const std::string& username)> on_ready;
    inline std::function<void(const Message& message)> on_message;
    inline std::function<void(const Reaction& reaction)> on_reaction;
    inline std::function<void(const std::string& error)> on_error;

    inline std::string bot_token;
    inline ix::WebSocket websocket;

    inline std::string send_request(
        const std::string& method,
        const std::string& path,
        const std::string& body
    ) {
        ix::HttpClient http;
        const ix::HttpRequestArgsPtr request = http.createRequest();
        request->extraHeaders["Authorization"] = "Bot " + bot_token;
        request->extraHeaders["Content-Type"] = "application/json";
        request->connectTimeout = HTTP_TIMEOUT_SECONDS;
        request->transferTimeout = HTTP_TIMEOUT_SECONDS;

        const std::string url = API_URL + path;
        const ix::HttpResponsePtr response = http.request(url, method, body, request);
        if (response->statusCode != 200 && response->statusCode != 204) {
            const std::string status = std::to_string(response->statusCode);
            const std::string reason = response->errorMsg + response->body;
            on_error(method + " " + path + " failed, " + status + " " + reason);
            return "";
        }
        return response->body;
    }

    inline std::string create_message(const std::string& channel_id, const nlohmann::json& body) {
        const std::string path = "/channels/" + channel_id + "/messages";
        const std::string response = send_request("POST", path, body.dump());
        if (response.empty()) {
            return "";
        }
        return nlohmann::json::parse(response).at("id");
    }

    inline void edit_message(const std::string& channel_id, const std::string& message_id, const nlohmann::json& body) {
        const std::string path = "/channels/" + channel_id + "/messages/" + message_id;
        send_request("PATCH", path, body.dump());
    }

    inline void add_reaction(const std::string& channel_id, const std::string& message_id, const std::string& emoji) {
        const std::string encoded = ix::HttpClient().urlEncode(emoji);
        const std::string path = "/channels/" + channel_id + "/messages/" + message_id + "/reactions/" + encoded + "/@me";
        send_request("PUT", path, "");
    }

    inline void remove_reaction(const std::string& channel_id, const std::string& message_id, const std::string& emoji, const std::string& user_id) {
        const std::string encoded = ix::HttpClient().urlEncode(emoji);
        const std::string path = "/channels/" + channel_id + "/messages/" + message_id + "/reactions/" + encoded + "/" + user_id;
        send_request("DELETE", path, "");
    }

    inline nlohmann::json get_guild(const std::string& guild_id) {
        const std::string response = send_request("GET", "/guilds/" + guild_id, "");
        if (response.empty()) {
            return nullptr;
        }
        return nlohmann::json::parse(response);
    }

    inline nlohmann::json get_guild_roles(const std::string& guild_id) {
        const std::string response = send_request("GET", "/guilds/" + guild_id + "/roles", "");
        if (response.empty()) {
            return nlohmann::json::array();
        }
        return nlohmann::json::parse(response);
    }

    inline void identify() {
        const nlohmann::json payload = {
            {"op", Opcode::Identify},
            {"d", {
                {"token", bot_token},
                {"properties", {{"os", ""}, {"browser", ""}, {"device", ""}}}
            }}
        };
        websocket.send(payload.dump());
    }

    inline void set_status(const std::string& text) {
        const nlohmann::json payload = {
            {"op", Opcode::PresenceUpdate},
            {"d", {
                {"status", "online"},
                {"custom_status", {{"text", text}}}
            }}
        };
        websocket.send(payload.dump());
    }

    inline Message parse_message(const nlohmann::json& data) {
        const nlohmann::json& author = data.at("author");
        Message message;
        message.channel_id = data.at("channel_id");
        message.guild_id = data.value("guild_id", "");
        message.author_id = author.at("id");
        message.author_is_bot = author.value("bot", false);
        if (data.contains("member")) {
            message.member_roles = data.at("member").at("roles");
        }
        message.content = data.at("content");
        message.referenced_message = data.value("referenced_message", nlohmann::json());
        return message;
    }

    inline Reaction parse_reaction(const nlohmann::json& data) {
        Reaction reaction;
        reaction.channel_id = data.at("channel_id");
        reaction.message_id = data.at("message_id");
        reaction.user_id = data.at("user_id");
        reaction.emoji = data.at("emoji").at("name");
        return reaction;
    }

    inline void handle_payload(const nlohmann::json& payload) {
        const Opcode op = payload.at("op");
        if (op == Opcode::Hello || op == Opcode::InvalidSession) {
            identify();
            return;
        }
        if (op != Opcode::Dispatch) {
            return;
        }

        const std::string event = payload.at("t");
        const nlohmann::json& data = payload.at("d");
        if (event == "READY") {
            on_ready(data.at("user").at("username"));
        } else if (event == "MESSAGE_CREATE") {
            on_message(parse_message(data));
        } else if (event == "MESSAGE_REACTION_ADD") {
            on_reaction(parse_reaction(data));
        }
    }

    inline void handle_socket(const ix::WebSocketMessage& message) {
        if (message.type == ix::WebSocketMessageType::Message) {
            try {
                handle_payload(nlohmann::json::parse(message.str));
            } catch (const std::exception& e) {
                on_error(e.what());
            }
        } else if (message.type == ix::WebSocketMessageType::Error) {
            on_error(message.errorInfo.reason);
        } else if (message.type == ix::WebSocketMessageType::Close) {
            const std::string code = std::to_string(message.closeInfo.code);
            on_error("Disconnected, " + code + " " + message.closeInfo.reason);
            std::this_thread::sleep_for(RECONNECT_DELAY);
        }
    }

    inline void start(const std::string& token) {
        bot_token = token;
        websocket.setUrl(GATEWAY_URL);
        const nlohmann::json heartbeat = {
            {"op", Opcode::Heartbeat},
            {"d", nullptr}
        };
        websocket.setPingMessage(heartbeat.dump(), ix::SendMessageKind::Text);
        websocket.setPingInterval(HEARTBEAT_SECONDS);
        websocket.setOnMessageCallback([](const ix::WebSocketMessagePtr& message) {
            handle_socket(*message);
        });
        websocket.start();
    }
}