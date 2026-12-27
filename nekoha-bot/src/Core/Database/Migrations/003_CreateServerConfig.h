#pragma once
#include "Migration.h"

namespace Database::Migrations {
    inline const Migration CreateServerConfig = {3, R"sql(
        CREATE TABLE IF NOT EXISTS public.server_config (
            platform TEXT NOT NULL,
            server_id TEXT NOT NULL,
            prefix TEXT NOT NULL,
            PRIMARY KEY (platform, server_id)
        );
    )sql"};
}