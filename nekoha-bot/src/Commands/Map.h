#pragma once
#include <algorithm>
#include <chrono>
#include <format>
#include <map>
#include <regex>
#include <string>
#include <vector>
#include "Core/Cache/Cache.h"
#include "Core/Commands/Command.h"
#include "Core/Helper.h"
#include "Core/Emotes/Emotes.h"
#include "Domain/Beatmap/Service/NekohaService.h"
#include "Domain/Beatmap/Service/RosuService.h"

namespace Commands {
    inline constexpr std::chrono::days MAP_LINK_CACHE_TIME{1};

    inline std::string get_map_link_key(const Context& context) {
        return "map_link/" + context.platform + "/" + context.channel_id;
    }

    inline std::string find_map_link(const std::string& text) {
        static const std::regex link_pattern(R"((osu\.ppy\.sh|mirror\.nekoha\.moe)/(beatmapsets|beatmaps|b|s)/[\w#/]+)");
        std::smatch match;
        if (!std::regex_search(text, match, link_pattern)) {
            return "";
        }
        return match[0];
    }

    inline void remember_map_link(const Context& context, const std::string& content) {
        const std::string link = find_map_link(content);
        if (!link.empty()) {
            Cache::set(get_map_link_key(context), link, MAP_LINK_CACHE_TIME);
        }
    }

    inline std::string get_map_link(const Context& context) {
        if (!context.reply_text.empty()) {
            return find_map_link(context.reply_text);
        }

        const nlohmann::json link = Cache::get(get_map_link_key(context));
        if (link.is_null()) {
            return "";
        }
        return link;
    }

    inline std::string get_song_preview(const nlohmann::json& set) {
        const std::string id = set.at("id").dump();
        if (set.at("mirror").at("downloaded")) {
            return std::string(NekohaService::PUBLIC_URL) + "/api/media/" + id + "/preview";
        }
        return set.at("preview_url");
    }

    inline dpp::embed create_map_embed(
        const nlohmann::json& set,
        const nlohmann::json& map,
        const RosuService::Attributes& attributes,
        const std::string& mods,
        const std::string& platform,
        const int page,
        const int count
    ) {
        const std::string artist = set.at("artist");
        const std::string title = set.at("title");
        const std::string creator = set.at("creator");
        const std::string version = map.at("version");
        const std::string mode = map.at("mode");
        const std::string map_status = map.at("status");
        const std::string cover = set.at("covers").at("cover");
        double stars = map.at("difficulty_rating");
        double cs = map.at("cs");
        double ar = map.at("ar");
        double od = map.at("accuracy");
        double hp = map.at("drain");
        if (!attributes.pp.empty()) {
            stars = attributes.stars;
            cs = attributes.cs;
            ar = attributes.ar;
            od = attributes.od;
            hp = attributes.hp;
        }
        const double bpm = map.at("bpm").get<double>() * attributes.clock_rate;
        const int length = map.at("total_length").get<int>() / attributes.clock_rate;

        const std::string download_url = std::string(NekohaService::PUBLIC_URL) + "/d/" + set.at("id").dump();
        const std::string map_preview_url = "https://preview.tryz.id.vn/?b=" + map.at("id").dump();

        std::string text = Emotes::get(platform, "mode_" + mode) + " " + Emotes::get(platform, "star") + " ";
        text += format_code(std::format("{:.2f}", stars)) + " | " + capitalize(map_status);
        text += " | mapped by " + creator + "\n";
        text += Emotes::get(platform, "map_length") + " " + format_code(format_length(length)) + " ";
        text += Emotes::get(platform, "map_bpm") + " " + format_code(format_decimal(bpm)) + " ";
        text += Emotes::get(platform, "map_circles") + " " + format_code(format_number(map.at("count_circles"))) + " ";
        text += Emotes::get(platform, "map_sliders") + " " + format_code(format_number(map.at("count_sliders"))) + "\n";
        text += "[Song preview](" + get_song_preview(set) + ") | ";
        text += "[Map preview](" + map_preview_url + ")";

        std::string difficulty = "CS: " + format_code(format_decimal(cs)) + "\n";
        difficulty += "AR: " + format_code(format_decimal(ar)) + "\n";
        difficulty += "OD: " + format_code(format_decimal(od)) + "\n";
        difficulty += "HP: " + format_code(format_decimal(hp));

        std::string stats = "Max combo: " + format_code(format_number(map.at("max_combo")) + "x") + "\n";
        stats += "Plays: " + format_code(format_number(map.at("playcount"))) + "\n";
        stats += "Favourites: " + format_code(format_number(set.at("favourite_count")));

        dpp::embed embed = create_embed();
        std::string embed_title = artist + " - " + title + " [" + version + "]";
        if (!mods.empty()) {
            embed_title += " +" + mods;
        }
        embed.set_title(embed_title);
        embed.set_url("https://osu.ppy.sh/beatmaps/" + map.at("id").dump());
        embed.set_description(text);
        embed.set_image(cover);
        embed.add_field("Difficulty", difficulty, true);
        embed.add_field("PP", format_pp(attributes.pp), true);
        embed.add_field("Stats", stats, true);
        embed.add_field("Download", "[nekoha](" + download_url + ")", true);

        std::string footer = "Map " + std::to_string(page + 1) + " out of " + std::to_string(count);
        footer += " in the mapset, " + capitalize(map_status);
        embed.set_footer(dpp::embed_footer().set_text(footer));

        std::string date = set.at("last_updated");
        if (!set.at("ranked_date").is_null()) {
            date = set.at("ranked_date");
        }
        embed.set_timestamp(parse_time(date));
        return embed;
    }

    inline void reply_map(const Context& context, const nlohmann::json& set, const std::string& map_id, const std::string& mods) {
        std::vector<nlohmann::json> maps = set.at("beatmaps");
        std::sort(maps.begin(), maps.end(), [](const nlohmann::json& a, const nlohmann::json& b) {
            return a.at("difficulty_rating") < b.at("difficulty_rating");
        });

        Pagination::Pages pages;
        pages.count = maps.size();
        pages.current = pages.count - 1;
        pages.user_id = context.user_id;
        for (int i = 0; i < pages.count; i++) {
            if (maps[i].at("id").dump() == map_id) {
                pages.current = i;
            }
        }

        const std::string platform = context.platform;
        pages.create = [set, maps, mods, platform](const int page) {
            const nlohmann::json& map = maps[page];
            const std::string id = map.at("id").dump();
            const RosuService::Attributes attributes = RosuService::get_attributes(id, map.at("checksum"), mods);
            return create_map_embed(set, map, attributes, mods, platform, page, maps.size());
        };

        if (pages.count == 1) {
            context.reply(pages.create(0));
        } else {
            context.reply_pages(pages);
        }
    }

    inline const Command Map = {
        .name = "map",
        .description = "Show the data of a beatmap",
        .group = Group::Osu,
        .options = {
            {"map", "Beatmap ID or link, leave empty for the last link in this channel", false},
            {"mods", "Mods like +HDDT", false}
        },
        .execute = [](const Context& context) {
            // 75, /beatmaps/75, /b/75 or /beatmapsets/1#osu/75
            static const std::regex map_pattern(R"((?:^|/beatmaps/|/b/|#\w+/)(\d+))");
            static const std::regex set_pattern(R"((?:/beatmapsets/|/s/)(\d+))");
            std::string input = context.options.at("map");
            std::string mods_input = context.options.at("mods");
            if (input.starts_with("+")) {
                mods_input = input;
                input = "";
            }
            if (mods_input.starts_with("+")) {
                mods_input = mods_input.substr(1);
            }

            const std::string mods = RosuService::clean_mods(mods_input);

            if (input.empty()) {
                input = get_map_link(context);
            }

            std::smatch match;
            std::string map_id;
            std::string set_id;
            if (std::regex_search(input, match, map_pattern)) {
                map_id = match[1];
                const nlohmann::json map = NekohaService::get_beatmap(map_id);
                if (!map.is_null()) {
                    set_id = map.at("beatmapset_id").dump();
                }
            } else if (std::regex_search(input, match, set_pattern)) {
                set_id = match[1];
            } else {
                context.reply(create_embed().set_description("Use a beatmap ID or link."));
                return;
            }

            nlohmann::json set;
            if (!set_id.empty()) {
                set = NekohaService::get_beatmapset(set_id);
            }
            if (set.is_null() || set.at("beatmaps").empty()) {
                context.reply(create_embed().set_description("Could not find that beatmap."));
                return;
            }
            reply_map(context, set, map_id, mods);
        }
    };
}