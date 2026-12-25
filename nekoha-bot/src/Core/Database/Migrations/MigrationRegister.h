#pragma once
#include <vector>
#include "001_CreateUsers.h"
#include "Migration.h"

namespace Database::Migrations {
    inline const std::vector<Migration> all = {
        CreateUsers
    };
}