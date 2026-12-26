#pragma once
#include <string>
#include <dpp/message.h>
#include <fluxer.h>
#include "Core/Commands/CommandHandler.h"
#include "Core/Emotes/Emotes.h"
#include "Core/Logging/Logger.h"
#include "Env.h"

namespace Fluxer {
    inline nlohmann::json create_body(const dpp::embed& embed) {
        nlohmann::json embeds = dpp::message(embed).to_json().at("embeds");
        // fluxer rejects empty strings
        if (embeds[0].contains("footer") && embeds[0]["footer"].value("icon_url", "").empty()) {
            embeds[0]["footer"].erase("icon_url");
        }
        return {{"embeds", embeds}};
    }

    inline void handle_message(const fluxer::Message& message) {
        if (message.author_is_bot) {
            return;
        }

        Commands::Context context;
        context.platform = "fluxer";
        context.user_id = message.author_id;
        context.channel_id = message.channel_id;
        context.reply_text = Commands::get_message_text(message.referenced_message);
        context.reply = [&message](const dpp::embed& embed) {
            fluxer::create_message(message.channel_id, create_body(embed));
        };
        context.reply_pages = [&message](const Pagination::Pages& pages) {
            const dpp::embed embed = pages.create(pages.current);
            const std::string message_id = fluxer::create_message(message.channel_id, create_body(embed));
            if (!message_id.empty()) {
                Pagination::add("fluxer", message_id, pages);
                for (const std::string& emoji : Pagination::BUTTONS) {
                    fluxer::add_reaction(message.channel_id, message_id, emoji);
                }
            }
        };
        Commands::handle_classic(message.content, context);
    }

    inline void handle_reaction(const fluxer::Reaction& reaction) {
        dpp::embed embed;
        if (Pagination::turn("fluxer", reaction.message_id, reaction.user_id, reaction.emoji, embed)) {
            fluxer::edit_message(reaction.channel_id, reaction.message_id, create_body(embed));
            fluxer::remove_reaction(reaction.channel_id, reaction.message_id, reaction.emoji, reaction.user_id);
        }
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
        fluxer::on_reaction = [](const fluxer::Reaction& reaction) {
            handle_reaction(reaction);
        };
        fluxer::start(Env::FLUXER_BOT_TOKEN);
    }
}