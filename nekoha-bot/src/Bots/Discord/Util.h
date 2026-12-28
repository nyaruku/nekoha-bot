#pragma once
#include <string>
#include <vector>
#include <dpp/dpp.h>
#include "Core/Commands/CommandHandler.h"
#include "Core/Logging/Logger.h"

namespace Discord::Util {
    inline void register_commands(dpp::cluster& cluster) {
        std::vector<dpp::slashcommand> slash_commands;
        for (const Commands::Command& command : Commands::all) {
            std::vector<std::string> names = command.aliases;
            names.insert(names.begin(), command.name);
            for (const std::string& name : names) {
                dpp::slashcommand slash_command(name, command.description, cluster.me.id);
                for (const Commands::Option& option : command.options) {
                    slash_command.add_option(
                        dpp::command_option(dpp::co_string, option.name, option.description, option.required)
                    );
                }
                slash_commands.push_back(slash_command);
            }
        }
        cluster.global_bulk_command_create(slash_commands);
    }

    inline bool can_manage_server(const dpp::snowflake guild_id, const dpp::guild_member& member) {
        const dpp::guild* guild = dpp::find_guild(guild_id);
        if (guild == nullptr) {
            return false;
        }
        return guild->base_permissions(member).can(dpp::p_manage_guild);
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
}