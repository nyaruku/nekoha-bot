#pragma once
#include <chrono>
#include <exception>
#include <functional>
#include <string>
#include <thread>
#include <nlohmann/json.hpp>
#include <ixwebsocket/IXHttpClient.h>
#include <ixwebsocket/IXWebSocket.h>

namespace fluxer {
    struct Message {
        std::string channel_id;
        std::string author_id;
        bool author_is_bot;
        std::string content;
    };

    inline constexpr const char* GATEWAY_URL = "wss://gateway.fluxer.com/?v=1&encoding=json";
    inline constexpr const char* API_URL = "https://fluxer.com/api/v1";
    inline constexpr int HEARTBEAT_SECONDS = 30;
    inline constexpr int HTTP_TIMEOUT_SECONDS = 10;
    inline constexpr std::chrono::seconds RECONNECT_DELAY{10};

    inline constexpr int OP_DISPATCH = 0;
    inline constexpr int OP_IDENTIFY = 2;
    inline constexpr int OP_PRESENCE_UPDATE = 3;
    inline constexpr int OP_INVALID_SESSION = 9;
    inline constexpr int OP_HELLO = 10;

    inline std::function<void(const std::string& username)> on_ready;
    inline std::function<void(const Message& message)> on_message;
    inline std::function<void(const std::string& error)> on_error;

    inline std::string bot_token;
    inline ix::WebSocket websocket;

    inline void create_message(const std::string& channel_id, const nlohmann::json& body) {
        const std::string url = std::string(API_URL) + "/channels/" + channel_id + "/messages";

        ix::HttpClient http;
        const ix::HttpRequestArgsPtr request = http.createRequest();
        request->extraHeaders["Authorization"] = "Bot " + bot_token;
        request->extraHeaders["Content-Type"] = "application/json";
        request->connectTimeout = HTTP_TIMEOUT_SECONDS;
        request->transferTimeout = HTTP_TIMEOUT_SECONDS;

        const ix::HttpResponsePtr response = http.post(url, body.dump(), request);
        if (response->statusCode != 200) {
            const std::string status = std::to_string(response->statusCode);
            on_error("Sending a message failed, " + status + " " + response->errorMsg + response->body);
        }
    }

    inline void send_message(const std::string& channel_id, const std::string& text) {
        create_message(channel_id, {{"content", text}});
    }

    inline void identify() {
        const nlohmann::json payload = {
            {"op", OP_IDENTIFY},
            {"d", {
                {"token", bot_token},
                {"properties", {{"os", ""}, {"browser", ""}, {"device", ""}}}
            }}
        };
        websocket.send(payload.dump());
    }

    inline void set_status(const std::string& text) {
        const nlohmann::json payload = {
            {"op", OP_PRESENCE_UPDATE},
            {"d", {
                {"status", "online"},
                {"custom_status", {{"text", text}}}
            }}
        };
        websocket.send(payload.dump());
    }

    inline void handle_payload(const nlohmann::json& payload) {
        const int op = payload.at("op");
        if (op == OP_HELLO || op == OP_INVALID_SESSION) {
            identify();
            return;
        }
        if (op != OP_DISPATCH) {
            return;
        }

        const std::string event = payload.at("t");
        const nlohmann::json& data = payload.at("d");
        if (event == "READY") {
            on_ready(data.at("user").at("username"));
        } else if (event == "MESSAGE_CREATE") {
            const nlohmann::json& author = data.at("author");
            Message message;
            message.channel_id = data.at("channel_id");
            message.author_id = author.at("id");
            message.author_is_bot = author.value("bot", false);
            message.content = data.at("content");
            on_message(message);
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
            // fluxer only allows 6 logins per minute
            std::this_thread::sleep_for(RECONNECT_DELAY);
        }
    }

    inline void start(const std::string& token) {
        bot_token = token;
        websocket.setUrl(GATEWAY_URL);
        websocket.setPingMessage(R"({"op":1,"d":null})", ix::SendMessageKind::Text);
        websocket.setPingInterval(HEARTBEAT_SECONDS);
        websocket.setOnMessageCallback([](const ix::WebSocketMessagePtr& message) {
            handle_socket(*message);
        });
        websocket.start();
    }
}