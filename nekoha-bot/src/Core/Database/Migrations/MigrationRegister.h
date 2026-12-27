#pragma once
#include <vector>
#include "001_CreateUsers.h"
#include "002_CreateCache.h"
#include "003_CreateServerConfig.h"
#include "Migration.h"

namespace Database::Migrations {
    inline const std::vector<Migration> all = {
        CreateUsers,
        CreateCache,
        CreateServerConfig
    };
}