#pragma once
#include <chrono>
#include <exception>
#include <string>
#include <thread>
#include "Core/Logging/Logger.h"
#include "Domain/Osu/Service/OsuService.h"

namespace OsuAuthTask {
    inline constexpr std::chrono::hours REFRESH_INTERVAL{6};
    inline constexpr std::chrono::minutes RETRY_INTERVAL{1};

    inline void run() {
        while (true) {
            try {
                OsuService::refresh_token();
                Logger::log(Logger::Category::Osu, "Refreshed token");
                std::this_thread::sleep_for(REFRESH_INTERVAL);
            } catch (const std::exception& e) {
                Logger::log(Logger::Category::Error, "osu!: " + std::string(e.what()));
                std::this_thread::sleep_for(RETRY_INTERVAL);
            }
        }
    }

    inline void start() {
        std::thread(run).detach();
    }
}