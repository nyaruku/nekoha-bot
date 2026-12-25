#pragma once
#include "Migration.h"

namespace Database::Migrations {
    inline const Migration CreateCache = {2, R"sql(
        CREATE TABLE IF NOT EXISTS public.cache (
            key TEXT PRIMARY KEY,
            data JSONB NOT NULL,
            expires_at TIMESTAMPTZ NOT NULL
        );
    )sql"};
}