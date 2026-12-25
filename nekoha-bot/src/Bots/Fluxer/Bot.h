#pragma once
#include <string>
#include <fluxer.h>
#include "Core/Commands/CommandHandler.h"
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
        context.reply = [&message](const std::string& text) {
            fluxer::send_message(message.channel_id, text);
        };
        context.reply_embed = [&message](const Commands::Embed& embed) {
            fluxer::Embed fluxer_embed;
            fluxer_embed.title = embed.title;
            fluxer_embed.description = embed.description;
            fluxer_embed.color = embed.color;
            fluxer::send_embed(message.channel_id, fluxer_embed);
        };
        Commands::handle_classic(message.content, context);
    }

    inline void start() {
        fluxer::on_ready = [](const std::string& username) {
            Logger::log(Logger::Category::Fluxer, "Logged in as " + username);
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