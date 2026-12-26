#pragma once
#include <string>
#include <dpp/message.h>
#include <fluxer.h>
#include "Core/Commands/CommandHandler.h"
#include "Core/Emotes/Emotes.h"
#include "Core/Logging/Logger.h"
#include "Env.h"

namespace Fluxer {
    inline void handle_message(const fluxer::Message& message) {
        if (message.author_is_bot) {
            return;
        }

        Commands::Context context;
        context.platform = "fluxer";
        context.user_id = message.author_id;
        context.reply = [&message](const dpp::embed& embed) {
            const nlohmann::json json = dpp::message(embed).to_json();
            fluxer::create_message(message.channel_id, {{"embeds", json.at("embeds")}});
        };
        Commands::handle_classic(message.content, context);
    }

    inline void start() {
        fluxer::on_ready = [](const std::string& username) {
            Logger::log(Logger::Category::Fluxer, "Logged in as " + username);
            fluxer::set_status(Env::COMMAND_PREFIX + "help");
            Emotes::sync_fluxer();
        };
        fluxer::on_error = [](const std::string& error) {
            Logger::log(Logger::Category::Error, "Fluxer: " + error);
        };
        fluxer::on_message = [](const fluxer::Message& message) {
            handle_message(message);
        };
        fluxer::start(Env::FLUXER_BOT_TOKEN);
    }
}