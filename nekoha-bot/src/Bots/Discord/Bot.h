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
                    dpp::command_option(dpp::co_string, option.name, option.description, option.required)
                );
            }
            slash_commands.push_back(slash_command);
        }
        cluster.global_bulk_command_create(slash_commands);
    }

    inline dpp::component create_button(const std::string& emoji) {
        dpp::component button;
        button.set_type(dpp::cot_button);
        button.set_style(dpp::cos_secondary);
        button.set_emoji(emoji);
        button.set_id(emoji);
        return button;
    }

    inline dpp::message create_page_message(const dpp::embed& embed) {
        dpp::component row;
        for (const std::string& emoji : Pagination::BUTTONS) {
            row.add_component(create_button(emoji));
        }

        dpp::message message(embed);
        message.add_component(row);
        return message;
    }

    inline void start_pages(const dpp::confirmation_callback_t& event, const Pagination::Pages& pages) {
        if (event.is_error()) {
            Logger::log(Logger::Category::Error, "Discord: " + event.get_error().message);
            return;
        }
        const dpp::message message = event.get<dpp::message>();
        Pagination::add("discord", message.id.str(), pages);
    }

    inline void handle_button(const dpp::button_click_t& event) {
        const std::string message_id = event.command.msg.id.str();
        const std::string user_id = event.command.get_issuing_user().id.str();

        dpp::embed embed;
        if (Pagination::turn("discord", message_id, user_id, event.custom_id, embed)) {
            event.reply(dpp::ir_update_message, create_page_message(embed));
        } else {
            // discord shows "interaction failed" if we don't answer
            event.reply(dpp::ir_deferred_update_message, dpp::message());
        }
    }

    inline void handle_slash(const dpp::slashcommand_t& event) {
        const Commands::Command* command = Commands::find(event.command.get_command_name());
        if (command == nullptr) {
            return;
        }

        Commands::Context context;
        context.platform = "discord";
        context.user_id = event.command.get_issuing_user().id.str();
        context.channel_id = event.command.channel_id.str();
        context.reply = [&event](const dpp::embed& embed) {
            event.reply(dpp::message(embed));
        };
        context.reply_pages = [&event](const Pagination::Pages& pages) {
            const dpp::message message = create_page_message(pages.create(pages.current));
            event.reply(message, [event, pages](const dpp::confirmation_callback_t&) {
                event.get_original_response([pages](const dpp::confirmation_callback_t& response) {
                    start_pages(response, pages);
                });
            });
        };
        for (const Commands::Option& option : command->options) {
            const dpp::command_value value = event.get_parameter(option.name);
            if (std::holds_alternative<std::string>(value)) {
                context.options[option.name] = std::get<std::string>(value);
            } else {
                context.options[option.name] = "";
            }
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
        context.channel_id = event.msg.channel_id.str();
        context.message_id = event.msg.id.str();
        if (!event.msg.message_reference.message_id.empty()) {
            context.reply_id = event.msg.message_reference.message_id.str();
        }
        context.reply = [&event](const dpp::embed& embed) {
            event.reply(dpp::message(embed));
        };
        context.reply_pages = [&event](const Pagination::Pages& pages) {
            const dpp::message message = create_page_message(pages.create(pages.current));
            event.reply(message, false, [pages](const dpp::confirmation_callback_t& response) {
                start_pages(response, pages);
            });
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

        cluster.on_button_click([](const dpp::button_click_t& event) {
            handle_button(event);
        });

        cluster.start(dpp::st_wait);
    }
}