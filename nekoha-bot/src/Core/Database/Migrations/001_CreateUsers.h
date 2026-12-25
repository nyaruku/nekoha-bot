#pragma once
#include "Migration.h"

namespace Database::Migrations {
    inline const Migration CreateUsers = {1, R"sql(
        CREATE TABLE IF NOT EXISTS public.users (
            platform TEXT NOT NULL,
            user_id TEXT NOT NULL,
            osu_username TEXT NOT NULL,
            PRIMARY KEY (platform, user_id)
        );
    )sql"};
}