#include <exception>
#include "Bots/Discord/Bot.h"
#include "Bots/Fluxer/Bot.h"
#include "Core/Cache/CacheCleanupTask.h"
#include "Core/Database/Migrator.h"
#include "Core/Logging/Logger.h"
#include "Domain/Osu/Task/OsuAuthTask.h"

int main() {
    try {
        Database::Migrator::run();
        CacheCleanupTask::start();
        OsuAuthTask::start();
        Fluxer::start();
        Discord::start();
    } catch (const std::exception& e) {
        Logger::log(Logger::Category::Error, e.what());
        return 1;
    }
    return 0;
}