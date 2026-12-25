#pragma once
#include <mutex>
#include <stdexcept>
#include <string>
#include <dbng.hpp>
#include <postgresql.hpp>
#include "Core/Logging/Logger.h"
#include "Env.h"

namespace Database {
    using Client = ormpp::dbng<ormpp::postgresql>;

    inline constexpr int CONNECT_TIMEOUT = 2;

    inline std::mutex mutex;
    inline Client client;

    inline void connect() {
        if (client.ping()) {
            return;
        }

        client.disconnect();
        const int port = std::stoi(Env::PG_PORT);
        const bool connected = client.connect(
            Env::PG_HOSTNAME,
            Env::PG_USERNAME,
            Env::PG_PASSWORD,
            Env::PG_DATABASE,
            CONNECT_TIMEOUT,
            port
        );
        if (!connected) {
            throw std::runtime_error("Could not connect to the database");
        }
        Logger::log(Logger::Category::Database, "Connected");
    }

    template <typename Query>
    auto run(Query query) {
        std::lock_guard lock(mutex);
        connect();
        auto result = query(client);

        if (!client.ping()) {
            connect();
            result = query(client);
        }
        return result;
    }
}