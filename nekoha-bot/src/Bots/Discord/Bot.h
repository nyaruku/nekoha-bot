#pragma once
#include <cstdint>
#include <string>
#include <variant>
#include <vector>
#include <dpp/dpp.h>
#include "Core/Commands/CommandHandler.h"
#include "Core/Emotes/Emotes.h"
#include "Core/Logging/Logger.h"
#include "Env.h"

namespace Discord {
    inline constexpr uint32_t INTENTS =
        dpp::i_guilds |
        dpp::i_guild_messages |
        dpp::i_direct_messages |
        dpp::i_message_content;

    inline void register_commands(dpp::cluster& cluster) {
        std::vector<dpp::slashcommand> slash_commands;
        for (const Commands::Command& command : Commands::all) {
            dpp::slashcommand slash_command(command.name, command.description, cluster.me.id);
            for (const Commands::Option& option : command.options) {
                slash_command.add_option(
                    dpp::command_option(dpp::co_string, option.name, option.description, true)
                );
            }
            slash_commands.push_back(slash_command);
        }
        cluster.global_bulk_command_create(slash_commands);
    }

    inline void handle_slash(const dpp::slashcommand_t& event) {
        const Commands::Command* command = Commands::find(event.command.get_command_name());
        if (command == nullptr) {
            return;
        }

        Commands::Context context;
        context.platform = "discord";
        context.user_id = event.command.get_issuing_user().id.str();
        context.reply = [&event](const dpp::embed& embed) {
            event.reply(dpp::message(embed));
        };
        for (const Commands::Option& option : command->options) {
            const dpp::command_value value = event.get_parameter(option.name);
            context.options[option.name] = std::get<std::string>(value);
        }
        Commands::execute(*command, context);
    }

    inline void handle_message(const dpp::message_create_t& event) {
        if (event.msg.author.is_bot()) {
            return;
        }

        Commands::Context context;
        context.platform = "discord";
        context.user_id = event.msg.author.id.str();
        context.reply = [&event](const dpp::embed& embed) {
            event.reply(dpp::message(embed));
        };
        Commands::handle_classic(event.msg.content, context);
    }

    inline void start() {
        dpp::cluster cluster(Env::DISCORD_BOT_TOKEN, INTENTS);

        cluster.on_log([](const dpp::log_t& event) {
            if (event.severity >= dpp::ll_error) {
                Logger::log(Logger::Category::Error, "Discord: " + event.message);
            } else if (event.severity >= dpp::ll_info) {
                Logger::log(Logger::Category::Discord, event.message);
            }
        });

        cluster.on_ready([&cluster](const dpp::ready_t&) {
            Logger::log(Logger::Category::Discord, "Logged in as " + cluster.me.username);
            cluster.set_presence(dpp::presence(dpp::ps_online, dpp::at_game, Env::COMMAND_PREFIX + "help"));
            if (dpp::run_once<struct register_slash_commands>()) {
                register_commands(cluster);
                Emotes::sync_discord(cluster);
            }
        });

        cluster.on_slashcommand([](const dpp::slashcommand_t& event) {
            handle_slash(event);
        });

        cluster.on_message_create([](const dpp::message_create_t& event) {
            handle_message(event);
        });

        cluster.start(dpp::st_wait);
    }
}