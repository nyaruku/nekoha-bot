#pragma once
#include <chrono>
#include <exception>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include <dpp/message.h>
#include "Core/Logging/Logger.h"

namespace Pagination {
    inline const std::string FIRST = "\u23EE\uFE0F";
    inline const std::string LAST = "\u23ED\uFE0F";
    inline const std::string NEXT = "\u27A1\uFE0F";
    inline const std::string PREVIOUS = "\u2B05\uFE0F";
    inline const std::vector<std::string> BUTTONS = {FIRST, PREVIOUS, NEXT, LAST};
    inline constexpr std::chrono::minutes LIFETIME{10};

    struct Pages {
        int count;
        int current;
        std::string user_id;
        std::function<dpp::embed(int)> create;
        std::chrono::steady_clock::time_point expires_at;
    };

    inline std::mutex mutex;
    inline std::map<std::string, Pages> active;

    inline void add(const std::string& platform, const std::string& message_id, Pages pages) {
        std::lock_guard lock(mutex);
        const auto now = std::chrono::steady_clock::now();
        std::erase_if(active, [now](const auto& entry) {
            return entry.second.expires_at <= now;
        });
        pages.expires_at = now + LIFETIME;
        active[platform + "/" + message_id] = pages;
    }

    inline bool turn(const std::string& platform, const std::string& message_id, const std::string& user_id, const std::string& emoji, dpp::embed& embed) {
        Pages pages;
        {
            std::lock_guard lock(mutex);
            const auto entry = active.find(platform + "/" + message_id);
            if (entry == active.end() || entry->second.user_id != user_id) {
                return false;
            }

            Pages& found = entry->second;
            if (emoji.starts_with("\u23EE")) {
                found.current = 0;
            } else if (emoji.starts_with("\u2B05")) {
                found.current = (found.current + found.count - 1) % found.count;
            } else if (emoji.starts_with("\u27A1")) {
                found.current = (found.current + 1) % found.count;
            } else if (emoji.starts_with("\u23ED")) {
                found.current = found.count - 1;
            } else {
                return false;
            }
            pages = found;
        }
        try {
            embed = pages.create(pages.current);
            return true;
        } catch (const std::exception& e) {
            Logger::log(Logger::Category::Error, "Switching pages failed: " + std::string(e.what()));
            return false;
        }
    }
}