#pragma once
#include <chrono>
#include <exception>
#include <string>
#include <thread>
#include "Cache.h"
#include "Core/Logging/Logger.h"

namespace CacheCleanupTask {
    inline constexpr std::chrono::hours CLEANUP_INTERVAL{1};

    inline void run() {
        while (true) {
            try {
                Cache::delete_expired();
            } catch (const std::exception& e) {
                Logger::log(Logger::Category::Error, "Cache: " + std::string(e.what()));
            }
            std::this_thread::sleep_for(CLEANUP_INTERVAL);
        }
    }

    inline void start() {
        std::thread(run).detach();
    }
}